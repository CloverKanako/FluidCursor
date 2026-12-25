using System.IO.Compression;
using System.Text.Json.Nodes;
using System.Security.Cryptography;

static class Tests
{
    static void Assert(bool ok, string label)
    {
        if (!ok) throw new Exception(label);
        Console.WriteLine("PASS " + label);
    }

    static void TestSchedule(string root)
    {
        var now = DateTime.UtcNow;
        Assert(Program.NextCheck(now.AddHours(-6), now) == TimeSpan.FromHours(18) &&
               Program.NextCheck(now.AddHours(-24), now) == TimeSpan.Zero &&
               Program.NextCheck(DateTime.MinValue, now) == TimeSpan.Zero, "24-hour schedule across launches");
        var stamp = Path.Combine(root, ".last-update-check");
        File.WriteAllText(stamp, "");
        using var exit = new ManualResetEvent(false);
        using var check = new AutoResetEvent(true);
        using var restart = new AutoResetEvent(false);
        var idle = Program.WaitForUpdate(stamp, exit, check, restart, _ => null, (state, alert) =>
        {
            if (state == Program.State.Idle && alert) exit.Set();
        });
        Assert(idle == null && exit.WaitOne(0), "manual check bypasses schedule, no update returns to idle");
        foreach (bool explicitRestart in new[] { false, true })
        {
            var states = new List<Program.State>();
            exit.Reset();
            check.Set();
            var ready = Program.WaitForUpdate(stamp, exit, check, restart,
                downloading => { downloading(); return (new Version(3, 0, 0), new byte[] { 1 }); },
                (state, _) => {
                    states.Add(state);
                    if (state == Program.State.Ready)
                    {
                        if (explicitRestart) restart.Set();
                        else exit.Set();
                    }
                });
            Assert(ready?.relaunch == explicitRestart && states.SequenceEqual(
                [Program.State.Checking, Program.State.Downloading, Program.State.Ready]),
                explicitRestart ? "verified update with explicit restart" : "normal exit without restart");
        }
        exit.Reset();
        check.Set();
        var failed = Program.WaitForUpdate(stamp, exit, check, restart,
            _ => throw new InvalidDataException("mock bad digest"),
            (state, alert) => { if (state == Program.State.Failed && alert) exit.Set(); });
        Assert(failed == null && exit.WaitOne(0), "failed verification never offers restart");
    }

    static void Main(string[] args)
    {
        var defaults = JsonNode.Parse(File.ReadAllText("config.json"))!.AsObject();
        defaults["futureSetting"] = "new";
        var old = JsonNode.Parse("""
            {"arrowSize":22.137,"preset":"adaptive","enableTrail":false,"keepArrowOrientation":false,
             "trailWidth":300,"trailOpacity":"bad","disabledProcesses":["a.exe",5,"中文.exe"],
             "customSkinPath":"C:\\中文\\a.png","toggleHotkey":"off","morphStartSpeed":1100,
             "morphFullSpeed":450,"hideSystemArrow":false,"plugin":{"k":3}}
            """)!.AsObject();
        var merged = Configuration.Merge(old, defaults);
        Assert(merged["arrowSize"]!.GetValue<double>() == 22.137 && !(bool)merged["enableTrail"]! &&
            (string?)merged["toggleHotkey"] == "off" && JsonNode.DeepEquals(old["plugin"], merged["plugin"]) &&
            JsonNode.DeepEquals(old["customSkinPath"], merged["customSkinPath"]), "custom settings and unknown fields");
        Assert((string?)merged["morphAnimation"] == "spin" && !merged.ContainsKey("keepArrowOrientation") &&
            !merged.ContainsKey("hideSystemArrow") && (bool)merged["realInvertCursor"]!, "legacy mapping");
        Assert((double)merged["trailWidth"]! == 32 && (double)merged["morphFullSpeed"]! == 1220 &&
            (double)merged["trailOpacity"]! == .48 && merged["disabledProcesses"]!.AsArray().Count == 2 &&
            (string?)merged["futureSetting"] == "new", "repair and add");
        Assert(JsonNode.DeepEquals(merged, Configuration.Merge(merged, defaults)), "idempotence");
        var local = new Version(2, 1, 0);
        Assert(Program.NewVersion("v2.10.0", local) != null && Program.NewVersion("v2.1.0", local) == null &&
            Program.NewVersion("v3.0.0-beta", local) == null, "stable versions only");

        var root = Directory.CreateDirectory(Path.Combine("build", Guid.NewGuid().ToString())).FullName;
        try
        {
            TestSchedule(root);
            var exe = Path.Combine(root, "FluidCursor.exe");
            var config = Path.Combine(root, "config.json");
            var latest = Package.VersionOf("build/FluidCursor.exe");
            File.Copy(Environment.ProcessPath!, exe);
            var previous = Package.VersionOf(exe);
            using var stream = new MemoryStream();
            using (var zip = new ZipArchive(stream, ZipArchiveMode.Create, true))
            {
                zip.CreateEntryFromFile("build/FluidCursor.exe", "FluidCursor.exe");
                zip.CreateEntryFromFile("config.json", "config.json");
                zip.CreateEntryFromFile("locales/en.json", "locales/en.json");
                zip.CreateEntryFromFile("config.json", "../escape-" + Path.GetFileName(root));
            }
            byte[] bytes = stream.ToArray();
            Package.Verify(bytes, "sha256:" + Convert.ToHexString(SHA256.HashData(bytes)));
            try { Package.Verify(bytes, "invalid"); throw new Exception("digest accepted"); }
            catch (InvalidDataException) { Console.WriteLine("PASS bad digest rejected"); }
            File.WriteAllText(config, "{bad");
            try { Package.Install(root, bytes, latest); throw new Exception("invalid JSON accepted"); }
            catch (System.Text.Json.JsonException) { }
            Assert(File.ReadAllText(config) == "{bad" && Package.VersionOf(exe) == previous, "corrupt JSON protected");
            File.WriteAllText(config, old.ToJsonString());
            using (File.Open(exe, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                try { Package.Install(root, bytes, latest); throw new Exception("locked file replaced"); }
                catch (IOException) { }
            }
            Assert(File.ReadAllText(config) == old.ToJsonString() && !File.Exists(Path.Combine(root,"locales/en.json")), "rollback");
            Package.Install(root, bytes, latest);
            Assert(Package.VersionOf(exe) == latest && File.ReadAllText(config).Contains("中文") &&
                !File.Exists(Path.Combine("build","escape-" + Path.GetFileName(root))), "portable install and path filtering");
            File.Copy(Environment.ProcessPath!, exe, true);
            var unchanged = File.ReadAllText(config) + "  ";
            File.WriteAllText(config, unchanged);
            Package.Install(root, bytes, latest);
            Assert(File.ReadAllText(config) == unchanged, "unchanged file preserved byte for byte");
            File.Copy(Environment.ProcessPath!, exe, true);
            File.Delete(config);
            Package.Install(root, bytes, latest);
            Assert(File.Exists(config), "missing config created");
            if (args.Contains("--live"))
            {
                var update = Program.Check(previous).GetAwaiter().GetResult()!.Value;
                File.Copy(Environment.ProcessPath!, exe, true);
                Package.Install(root, update.Item2, update.Item1);
                Assert(Package.VersionOf(exe) == update.Item1, "GitHub release " + update.Item1);
            }
        }
        finally { Directory.Delete(root, true); }
    }
}
