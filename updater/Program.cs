using System.Diagnostics;
using System.Security.Principal;
using System.Text.Json;
using System.Text.RegularExpressions;

static class Program
{
    const string Repo = "lyfiiu/FluidCursor";
    const string Asset = "FluidCursor-win64-portable.zip";
    static readonly string Root = AppContext.BaseDirectory;
    static readonly string Exe = Path.Combine(Root, "FluidCursor.exe");
    static bool Disabled => File.Exists(Path.Combine(Root, "disable-auto-update"));

    static void Report(string status)
    {
        try { File.WriteAllText(Path.Combine(Root, "update.log"), $"{DateTime.Now:u} {status}\n"); }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
    }

    internal static Version? NewVersion(string tag, Version local)
    {
        if (!Regex.IsMatch(tag, @"\Av\d+\.\d+\.\d+\z")) return null;
        return Version.TryParse(tag[1..], out var remote) && remote > local ? remote : null;
    }

    internal static async Task<(Version, byte[])?> Check(Version local, Action? downloading = null)
    {
        using var http = new HttpClient { Timeout = TimeSpan.FromSeconds(90), MaxResponseContentBufferSize = 32 << 20 };
        http.DefaultRequestHeaders.UserAgent.ParseAdd("FluidCursor/" + local);
        using var release = JsonDocument.Parse(await http.GetByteArrayAsync(
            $"https://api.github.com/repos/{Repo}/releases/latest"));
        var data = release.RootElement;
        if (data.GetProperty("draft").GetBoolean() || data.GetProperty("prerelease").GetBoolean()) return null;
        string tag = data.GetProperty("tag_name").GetString()!;
        var version = NewVersion(tag, local);
        if (version == null) return null;
        var asset = data.GetProperty("assets").EnumerateArray()
            .Single(a => a.GetProperty("name").GetString() == Asset);
        string digest = asset.GetProperty("digest").GetString() ?? throw new InvalidDataException("Missing SHA-256");
        downloading?.Invoke();
        var zip = await http.GetByteArrayAsync($"https://github.com/{Repo}/releases/download/{tag}/{Asset}");
        Package.Verify(zip, digest);
        return (version, zip);
    }

    // Shared with src/tray_ui.h. Only a separate, explicit restart signal may close the app.
    internal enum State { Idle, Failed, Restart, Checking, Downloading, Ready }

    [System.Runtime.InteropServices.DllImport("user32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode)]
    static extern nint FindWindowW(string className, string? title);
    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern uint GetWindowThreadProcessId(nint hwnd, out uint pid);
    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern bool PostMessageW(nint hwnd, uint msg, nuint wParam, nint lParam);

    [System.Runtime.InteropServices.DllImport("user32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode)]
    static extern int MessageBoxW(nint owner, string message, string title, uint flags);

    static bool Notify(Process app, State state, bool alert = false)
    {
        var hwnd = FindWindowW("FluidCursorHostWindowClass", null);
        return hwnd != 0 && GetWindowThreadProcessId(hwnd, out var pid) != 0 && pid == app.Id &&
               PostMessageW(hwnd, 0x8000 + 24, (nuint)state, alert ? 1 : 0);
    }

    internal static TimeSpan NextCheck(DateTime last, DateTime now)
    {
        var age = now - last;
        return age < TimeSpan.Zero || age >= TimeSpan.FromDays(1) ? TimeSpan.Zero : TimeSpan.FromDays(1) - age;
    }

    static bool Watch(Process app)
    {
        var local = Package.VersionOf(Exe);
        var stamp = Path.Combine(Root, ".last-update-check");
        using var check = new EventWaitHandle(false, EventResetMode.AutoReset, @"Local\FluidCursor_Check_" + app.Id);
        using var restart = new EventWaitHandle(false, EventResetMode.AutoReset, @"Local\FluidCursor_Restart_" + app.Id);
        // The Process owns this handle and outlives the wait.
        using var exited = new ManualResetEvent(false);
        exited.SafeWaitHandle = new Microsoft.Win32.SafeHandles.SafeWaitHandle(app.Handle, false);
        var pending = WaitForUpdate(stamp, exited, check, restart,
            onDownload => Check(local, onDownload).GetAwaiter().GetResult(),
            (state, alert) => Notify(app, state, alert));
        if (pending is not { } update) return false;
        bool relaunch = update.relaunch;
        if (relaunch)
        {
            if (Disabled || !Notify(app, State.Restart)) return false;
            app.WaitForExit();
        }
        if (Disabled || app.ExitCode != 0) return false;
        using var guard = new Mutex(true, @"Local\FluidCursor_SingleInstance_Mutex", out bool idle);
        if (!idle) return false;
        try
        {
            // The recovery guardian maps the same executable until shortly after exit.
            for (int attempt = 0; ; attempt++)
            {
                try
                {
                    using var handle = File.Open(Exe, FileMode.Open, FileAccess.ReadWrite, FileShare.None);
                    break;
                }
                catch (IOException) when (attempt < 20) { Thread.Sleep(250); }
            }
            Package.Install(Root, update.zip, update.version);
            Report($"Installed {update.version}");
        }
        catch (Exception e)
        {
            Report(e.ToString());
            if (relaunch && File.Exists(Exe))
                MessageBoxW(0, "Update failed. See update.log.", "FluidCursor", 0x30);
        }
        return relaunch && File.Exists(Exe);
    }

    internal static (Version version, byte[] zip, bool relaunch)? WaitForUpdate(
        string stamp, WaitHandle exited, WaitHandle check, WaitHandle restart,
        Func<Action, (Version version, byte[] zip)?> fetch, Action<State, bool> notify)
    {
        var delay = NextCheck(File.GetLastWriteTimeUtc(stamp), DateTime.UtcNow);
        if (delay < TimeSpan.FromSeconds(5)) delay = TimeSpan.FromSeconds(5);
        while (true)
        {
            var signal = WaitHandle.WaitAny([exited, check], delay);
            if (signal == 0 || Disabled) return null;
            bool manual = signal == 1;
            notify(State.Checking, false);
            (Version version, byte[] zip)? pending = null;
            State result = State.Idle;
            try
            {
                File.WriteAllText(stamp, DateTime.UtcNow.ToString("O"));
                pending = fetch(() => notify(State.Downloading, false));
            }
            catch (Exception e) { Report(e.Message); result = State.Failed; }
            manual |= check.WaitOne(0);
            if (pending is not { } update)
            {
                notify(result, manual);
                delay = TimeSpan.FromDays(1);
                continue;
            }
            Report($"Verified {update.version}, waiting for exit");
            notify(State.Ready, false);
            bool relaunch = WaitHandle.WaitAny([exited, restart]) == 1;
            return (update.version, update.zip, relaunch);
        }
    }

    static void Main(string[] args)
    {
        try
        {
            if (!OperatingSystem.IsWindows()) return;
            using var worker = new Mutex(true, @"Local\FluidCursor_AutoUpdate", out bool owner);
            while (true)
            {
                using var app = args switch {
                    ["--watch", var pid] => Process.GetProcessById(int.Parse(pid)),
                    [] => Process.Start(new ProcessStartInfo(Exe) { WorkingDirectory = Root }),
                    _ => null
                };
                if (app == null || !owner || Disabled || app.HasExited ||
                    !string.Equals(app.MainModule?.FileName, Exe, StringComparison.OrdinalIgnoreCase)) return;
                using var identity = WindowsIdentity.GetCurrent();
                if (new WindowsPrincipal(identity).IsInRole(WindowsBuiltInRole.Administrator)) return;
                if (!Watch(app)) return;
                args = []; // Relaunch only after releasing the single-instance guard.
            }
        }
        catch (Exception e) { Report(e.ToString()); }
    }
}
