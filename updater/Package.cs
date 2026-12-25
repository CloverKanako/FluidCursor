using System.Diagnostics;
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text.Encodings.Web;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;

static class Package
{
    const string Receipt = ".fluidcursor-version";
    static string Fingerprint(string path) => Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path)));

    // v2.1.0 predates VERSIONINFO. Bind the verified release tag to that exact binary.
    static void RecordLegacyVersion(string stage, Version expected, List<string> files)
    {
        var path = Path.Combine(stage, "FluidCursor.exe");
        var info = FileVersionInfo.GetVersionInfo(path);
        if (!string.IsNullOrEmpty(info.ProductName) || !string.IsNullOrEmpty(info.FileVersion)) return;
        using var stream = File.OpenRead(path);
        using var pe = new System.Reflection.PortableExecutable.PEReader(stream);
        if (pe.PEHeaders.CoffHeader.Machine != System.Reflection.PortableExecutable.Machine.Amd64 ||
            pe.PEHeaders.PEHeader?.Subsystem != System.Reflection.PortableExecutable.Subsystem.WindowsGui ||
            File.ReadAllBytes(path).AsSpan().IndexOf(System.Text.Encoding.Unicode.GetBytes(expected + "\0")) < 0)
            throw new InvalidDataException("Unexpected legacy executable");
        File.WriteAllLines(Path.Combine(stage, Receipt), [expected.ToString(), Fingerprint(path)]);
        files.Add(Receipt);
    }

    public static Version VersionOf(string path)
    {
        var info = FileVersionInfo.GetVersionInfo(path);
        if (string.IsNullOrEmpty(info.ProductName) && string.IsNullOrEmpty(info.FileVersion))
        {
            var receipt = File.ReadAllLines(Path.Combine(Path.GetDirectoryName(path)!, Receipt));
            if (receipt.Length == 2 && receipt[1] == Fingerprint(path)) return Version.Parse(receipt[0]);
        }
        if (info.ProductName != "FluidCursor") throw new InvalidDataException("Unexpected product");
        return new(info.FileMajorPart, info.FileMinorPart, info.FileBuildPart);
    }

    public static void Verify(byte[] zip, string digest)
    {
        if (!string.Equals("sha256:" + Convert.ToHexString(SHA256.HashData(zip)), digest,
                           StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Release digest mismatch");
    }

    static readonly JsonSerializerOptions Format = new() {
        WriteIndented = true, Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping
    };

    public static void Install(string root, byte[] zip, Version expected)
    {
        const string exe = "FluidCursor.exe", config = "config.json";
        var stage = System.IO.Directory.CreateDirectory(Path.Combine(root, ".stage-" + Guid.NewGuid().ToString("N"))).FullName;
        try
        {
            var files = new List<string>();
            using var archive = new ZipArchive(new MemoryStream(zip));
            long remaining = 64 << 20;
            foreach (var entry in archive.Entries)
            {
                string name = entry.FullName.Replace('\\', '/');
                if (name != exe && name != config && !Regex.IsMatch(name, @"\Alocales/[a-zA-Z0-9-]{1,35}\.json\z"))
                    continue;
                if (entry.Length > remaining) throw new InvalidDataException("Oversized package");
                remaining -= entry.Length;
                string dest = Path.Combine(stage, name);
                Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                entry.ExtractToFile(dest);
                if (name != config && name != exe) files.Add(name);
            }
            RecordLegacyVersion(stage, expected, files);
            if (VersionOf(Path.Combine(stage, exe)) != expected ||
                VersionOf(Path.Combine(root, exe)) >= expected)
                throw new InvalidDataException("Version mismatch or downgrade");

            string current = Path.Combine(root, config);
            string incoming = Path.Combine(stage, config);
            var template = JsonNode.Parse(File.ReadAllText(incoming))!.AsObject();
            // Read only after the app exits, including edits made during download.
            string? original = null;
            try { original = File.ReadAllText(current, new System.Text.UTF8Encoding(false, true)); }
            catch (FileNotFoundException) { }
            var user = original == null ? new JsonObject() : JsonNode.Parse(original)!.AsObject();
            var merged = Configuration.Merge(user, template);
            if (original == null || !JsonNode.DeepEquals(user, merged))
            {
                File.WriteAllText(incoming, merged.ToJsonString(Format) + Environment.NewLine);
                files.Add(config);
            }
            files.Add(exe);
            Commit(root, stage, files);
        }
        finally { System.IO.Directory.Delete(stage, true); }
    }

    static void Commit(string root, string stage, List<string> files)
    {
        var applied = new Stack<(string path, string? backup)>();
        var backupRoot = Path.Combine(root, ".backup-" + Guid.NewGuid().ToString("N"));
        try
        {
            foreach (string name in files)
            {
                var dest = Path.Combine(root, name);
                var source = Path.Combine(stage, name);
                var parent = Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                if (parent.Attributes.HasFlag(FileAttributes.ReparsePoint))
                    throw new IOException("Linked update directory");
                string? backup = null;
                if (File.Exists(dest))
                {
                    if (File.GetAttributes(dest).HasFlag(FileAttributes.ReparsePoint))
                        throw new IOException("Linked update file");
                    backup = Path.Combine(backupRoot, name);
                    Directory.CreateDirectory(Path.GetDirectoryName(backup)!);
                    File.Replace(source, dest, backup);
                }
                else File.Move(source, dest);
                applied.Push((dest, backup));
            }
        }
        catch
        {
            var errors = new List<Exception>();
            foreach (var (path, backup) in applied)
            {
                try
                {
                    if (backup == null) File.Delete(path);
                    else File.Replace(backup, path, null);
                }
                catch (Exception e) { errors.Add(e); }
            }
            if (errors.Count > 0) throw new AggregateException("Recover from " + backupRoot, errors);
            throw;
        }
    }
}
