using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.Win32;

internal static class Installer
{
    const string ClientHash = "002b36487fec7c98882929fbccdb506d0146bbf3270cbb964a4d21c5edf7eebc";
    const string AppId = "1237970";
    const string Dll = "AimAssistScale.dll";
    const string Mod = "AimAssistScale";
    static readonly string[] Payload = {
        "plugins/AimAssistScale.dll",
        "mods/AimAssistScale/mod.json",
        "mods/AimAssistScale/mod/scripts/vscripts/ui/aimassist_scale_settings.nut",
        "mods/AimAssistScale/mod/resource/ui/menus/aimassist_scale.menu"
    };

    // Tokenize KeyValues without flattening unrelated apps or account settings.
    static readonly Regex VdfToken = new Regex(
        @"//[^\r\n]*|""((?:\\.|[^""\\])*)""|[{}]|[^\s{}""]+",
        RegexOptions.CultureInvariant);
    static Dictionary<string, object> ParseVdf(string value)
    {
        var tokens = VdfToken.Matches(value).Cast<Match>()
            .Where(m => !m.Value.StartsWith("//", StringComparison.Ordinal)).ToArray();
        int at = 0;
        return ReadBlock(tokens, ref at, false, 0);
    }

    static string Unquote(Match token)
    {
        return token.Groups[1].Success
            ? Regex.Replace(token.Groups[1].Value, @"\\([""\\])", "$1")
            : token.Value;
    }

    static Dictionary<string, object> ReadBlock(Match[] tokens, ref int at, bool nested, int depth)
    {
        if (depth > 64) throw new InvalidDataException("Steam VDF nesting is too deep.");
        var result = new Dictionary<string, object>(StringComparer.OrdinalIgnoreCase);
        while (at < tokens.Length)
        {
            Match key = tokens[at++];
            if (nested && key.Value == "}") return result;
            if (key.Value == "}" || key.Value == "{" || at == tokens.Length)
                throw new InvalidDataException("Invalid Steam VDF.");
            Match val = tokens[at++];
            if (val.Value == "}") throw new InvalidDataException("Missing Steam VDF value.");
            result[Unquote(key)] = val.Value == "{"
                ? (object)ReadBlock(tokens, ref at, true, depth + 1) : Unquote(val);
        }
        if (nested) throw new InvalidDataException("Unclosed Steam VDF block.");
        return result;
    }

    static object At(object value, params string[] path)
    {
        foreach (string segment in path)
        {
            var node = value as Dictionary<string, object>;
            if (node == null || !node.TryGetValue(segment, out value)) return null;
        }
        return value;
    }

    internal static string ReadLaunchOptions(string value)
    {
        object root = ParseVdf(value);
        object app = At(root, "UserLocalConfigStore", "Software", "Valve", "Steam", "apps", AppId);
        return app == null ? null : (At(app, "LaunchOptions") as string ?? "");
    }

    static string ReadSteamOptions(out string evidence)
    {
        string steam = Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam", "SteamPath", null) as string;
        if (String.IsNullOrWhiteSpace(steam) || !Directory.Exists(Path.Combine(steam, "userdata")))
        {
            evidence = "Steam userdata was not found.";
            return null;
        }

        object active = Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam\ActiveProcess", "ActiveUser", null);
        string owner = active is int && (int)active != 0
            ? unchecked((uint)(int)active).ToString(CultureInfo.InvariantCulture) : null;
        string loginUsers = Path.Combine(steam, "config", "loginusers.vdf");
        if (owner == null && File.Exists(loginUsers))
        {
            try
            {
                var accounts = At(ParseVdf(File.ReadAllText(loginUsers)), "users") as Dictionary<string, object>;
                if (accounts != null)
                {
                    var recent = accounts.Where(pair => (At(pair.Value, "MostRecent") as string) == "1").ToArray();
                    ulong steamId;
                    if (recent.Length == 1 && UInt64.TryParse(recent[0].Key, out steamId))
                        owner = unchecked((uint)steamId).ToString(CultureInfo.InvariantCulture);
                }
            }
            catch (InvalidDataException) { }
        }

        var matches = new Dictionary<string, string>(StringComparer.Ordinal);
        foreach (string account in Directory.GetDirectories(Path.Combine(steam, "userdata")))
        {
            string id = Path.GetFileName(account);
            uint accountId;
            if (!UInt32.TryParse(id, out accountId)) continue;
            if (owner != null && id != owner) continue;
            string config = Path.Combine(account, "config", "localconfig.vdf");
            if (!File.Exists(config)) continue;
            string launch = ReadLaunchOptions(File.ReadAllText(config));
            if (launch != null) matches.Add(id, launch);
        }

        string[] options = matches.Values.Distinct(StringComparer.Ordinal).ToArray();
        if (options.Length != 1)
        {
            evidence = options.Length == 0
                ? "Titanfall 2 launch options were not found for the selected Steam account."
                : "Steam accounts disagree on launch options. Select the profile explicitly.";
            return null;
        }
        evidence = owner == null ? "Steam Titanfall 2 launch options (unambiguous local values)"
            : "Steam Titanfall 2 launch options (current or most recent account)";
        return options[0];
    }

    [DllImport("shell32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern IntPtr CommandLineToArgvW(string commandLine, out int count);
    [DllImport("kernel32.dll")]
    static extern IntPtr LocalFree(IntPtr pointer);

    static bool ValidProfile(string name)
    {
        return name != null && Regex.IsMatch(name, @"\A[A-Za-z0-9_-][A-Za-z0-9_.-]{0,63}\z")
            && !name.EndsWith(".", StringComparison.Ordinal)
            && !Regex.IsMatch(name, @"\A(?:CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])(?:\.|$)", RegexOptions.IgnoreCase);
    }

    internal static string SelectProfile(string launch)
    {
        if (launch == null) return null;
        int count;
        IntPtr argv = CommandLineToArgvW("Titanfall2.exe " + launch, out count);
        if (argv == IntPtr.Zero) return null;
        try
        {
            bool northstar = false;
            string profile = null;
            for (int i = 1; i < count; ++i)
            {
                string arg = Marshal.PtrToStringUni(Marshal.ReadIntPtr(argv, i * IntPtr.Size));
                if (String.Equals(arg, "-northstar", StringComparison.OrdinalIgnoreCase))
                    northstar = true;

                if (String.Equals(arg, "-profile", StringComparison.OrdinalIgnoreCase))
                    return null; // The supported proxy syntax is -profile=NAME.
                if (!arg.StartsWith("-profile=", StringComparison.OrdinalIgnoreCase)) continue;
                if (!arg.StartsWith("-profile=", StringComparison.Ordinal)) return null;
                string next = arg.Substring("-profile=".Length);

                if (!ValidProfile(next) || next.StartsWith("-", StringComparison.Ordinal)
                    || (profile != null && !String.Equals(profile, next, StringComparison.OrdinalIgnoreCase)))
                    return null;
                profile = next;
            }
            return northstar ? profile ?? "R2Northstar" : null;
        }
        finally { LocalFree(argv); }
    }

    internal static string CorePath(string root, string profile)
    {
        string inProfile = Path.Combine(root, profile, "Northstar.dll");
        if (File.Exists(inProfile)) return inProfile;
        string fallback = Path.Combine(root, "Northstar.dll");
        return File.Exists(fallback) ? fallback : null;
    }

    internal static bool HasPluginAbi(byte[] bytes)
    {
        string all = Encoding.GetEncoding(28591).GetString(bytes);
        return all.Contains("PluginId001\0") && all.Contains("PluginCallbacks001\0");
    }

    static string KnownCore(string digest)
    {
        switch (digest)
        {
            case "3670757506c9f83cc2cc165b00db1c224df05e29334d0ab721a1c638f617b8f4": return "NSEN 1.31.16";
            case "51909f8c4c25220fc8d0215cd496e9fdb3d3b56b364651fc1bdcfd4e243a591a": return "Ion 1.31.15 Patch 1";
            case "7958eee31412d89bfac01fc8e58acc935aaabf90f3fdac178aba8821a23d6032": return "NSCN 1.18.0";
            default: return null;
        }
    }

    static string FindVanillaPlus(string profile)
    {
        if (File.Exists(Path.Combine(profile, "mods", "NP.VanillaPlus", "mod.json")))
            return "NP.VanillaPlus (loose mod)";
        string packages = Path.Combine(profile, "packages");
        if (!Directory.Exists(packages)) return null;
        return Directory.EnumerateDirectories(packages, "NachosChipeados-VanillaPlus-*")
            .Where(path => File.Exists(Path.Combine(path, "mods", "NP.VanillaPlus", "mod.json")))
            .Select(Path.GetFileName).FirstOrDefault();
    }

    static string Hash(Stream stream)
    {
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "").ToLowerInvariant();
    }

    static string HashFile(string path)
    {
        using (Stream stream = File.OpenRead(path)) return Hash(stream);
    }

    static void VerifyOpenZip(Stream zip)
    {
        if (!String.Equals(Hash(zip), ReleasePayload.ZipSha256, StringComparison.Ordinal))
            throw new InvalidDataException("ZIP SHA-256 mismatch. Use the matching GitHub release asset.");
        zip.Position = 0;
    }

    internal static void VerifyZip(string zip)
    {
        using (Stream stream = File.OpenRead(zip)) VerifyOpenZip(stream);
    }

    // Refuse junctions and symlinks on the paths an elevated install will use.
    static void CheckPath(string path)
    {
        for (string current = Path.GetFullPath(path); !String.IsNullOrEmpty(current); current = Path.GetDirectoryName(current))
        {
            try
            {
                if ((File.GetAttributes(current) & FileAttributes.ReparsePoint) != 0)
                    throw new InvalidDataException("Reparse point on install path: " + current);
            }
            catch (FileNotFoundException) { }
            catch (DirectoryNotFoundException) { }
        }
    }

    static void EnsureClosed()
    {
        foreach (string name in new[] { "Titanfall2", "NorthstarLauncher" })
        {
            Process[] found = Process.GetProcessesByName(name);
            foreach (Process process in found) process.Dispose();
            if (found.Length != 0) throw new InvalidOperationException("Close Titanfall 2 and NorthstarLauncher first.");
        }
    }

    static void CheckPackagedCopies(string profile)
    {
        string packages = Path.Combine(profile, "packages");
        CheckPath(packages);
        if (!Directory.Exists(packages)) return;
        foreach (string package in Directory.GetDirectories(packages))
        {
            string dll = Path.Combine(package, "plugins", Dll);
            string mod = Path.Combine(package, "mods", Mod);
            CheckPath(dll);
            CheckPath(mod);
            if (File.Exists(dll) || Directory.Exists(mod))
                throw new InvalidDataException("Existing AimAssistScale package: " + package +
                    ". Move it outside packages before using this installer.");
        }
    }

    internal static string Install(string profile, string zipPath)
    {
        EnsureClosed();
        CheckPackagedCopies(profile);
        string plugin = Path.Combine(profile, "plugins", Dll);
        string mod = Path.Combine(profile, "mods", Mod);
        string backupBase = Path.Combine(profile, "AimAssistScale-backups");
        CheckPath(plugin);
        CheckPath(mod);
        CheckPath(backupBase);
        CheckPath(zipPath);
        if (plugin.Length >= 260 || Path.Combine(mod, "mod", "scripts", "vscripts", "ui", "aimassist_scale_settings.nut").Length >= 260)
            throw new PathTooLongException("The selected profile path is too long for the Windows installer.");
        if (Directory.Exists(plugin) || File.Exists(mod))
            throw new InvalidDataException("DLL or mod destination is occupied by the wrong file type.");

        using (Stream stream = File.OpenRead(zipPath))
        {
            VerifyOpenZip(stream);
            using (var archive = new ZipArchive(stream, ZipArchiveMode.Read))
            {
                string transaction = Path.Combine(backupBase, DateTime.Now.ToString("yyyyMMdd-HHmmss", CultureInfo.InvariantCulture)
                    + "-" + Guid.NewGuid().ToString("N").Substring(0, 12));
                string staged = Path.Combine(transaction, "new");
                string old = Path.Combine(transaction, "old");
                string longest = Path.Combine(staged, Mod, "mod", "scripts", "vscripts", "ui", "aimassist_scale_settings.nut");
                if (longest.Length >= 260)
                    throw new PathTooLongException("The selected profile path is too long for the installation backup.");
                foreach (string name in Payload)
                {
                    ZipArchiveEntry entry = archive.GetEntry(name);
                    if (entry == null) throw new InvalidDataException("Missing ZIP entry: " + name);
                    // Use the final leaf path under staging to keep upgrades within Win32 path limits.
                    string relative = name == Payload[0] ? Dll : name.Substring("mods/".Length);
                    string file = Path.Combine(staged, relative.Replace('/', Path.DirectorySeparatorChar));
                    Directory.CreateDirectory(Path.GetDirectoryName(file));
                    using (Stream source = entry.Open())
                    using (Stream target = new FileStream(file, FileMode.CreateNew)) source.CopyTo(target);
                }

                string stagedDll = Path.Combine(staged, Dll);
                string stagedMod = Path.Combine(staged, Mod);
                string oldDll = Path.Combine(old, Dll);
                string oldMod = Path.Combine(old, Mod);
                Directory.CreateDirectory(old);
                Directory.CreateDirectory(Path.GetDirectoryName(plugin));
                Directory.CreateDirectory(Path.GetDirectoryName(mod));
                EnsureClosed();
                bool oldDllMoved = false, oldModMoved = false, newDllMoved = false, newModMoved = false;
                try
                {
                    if (File.Exists(plugin)) { File.Move(plugin, oldDll); oldDllMoved = true; }
                    if (Directory.Exists(mod)) { Directory.Move(mod, oldMod); oldModMoved = true; }
                    File.Move(stagedDll, plugin);
                    newDllMoved = true;
                    Directory.Move(stagedMod, mod);
                    newModMoved = true;
                    return transaction;
                }
                catch
                {
                    try
                    {
                        if (newModMoved) Directory.Move(mod, stagedMod);
                        if (newDllMoved) File.Move(plugin, stagedDll);
                        if (oldModMoved) Directory.Move(oldMod, mod);
                        if (oldDllMoved) File.Move(oldDll, plugin);
                    }
                    catch (Exception rollback)
                    {
                        throw new IOException("Rollback requires manual recovery from " + transaction, rollback);
                    }
                    throw;
                }
            }
        }
    }

    static string SelectExistingProfile(string root, string suggestion)
    {
        var candidates = Directory.GetDirectories(root)
            .Where(path => ValidProfile(Path.GetFileName(path))
                && (Path.GetFileName(path).StartsWith("R2", StringComparison.OrdinalIgnoreCase)
                    || Directory.Exists(Path.Combine(path, "mods"))
                    || Directory.Exists(Path.Combine(path, "plugins"))
                    || File.Exists(Path.Combine(path, "Northstar.dll"))))
            .Select(Path.GetFileName).OrderBy(name => name, StringComparer.OrdinalIgnoreCase).ToArray();
        if (candidates.Length == 0) throw new InvalidDataException("No existing Northstar profile found.");
        int preferred = Array.FindIndex(candidates, name => String.Equals(name, suggestion, StringComparison.OrdinalIgnoreCase));
        Console.WriteLine("Select your existing launch profile / 选择实际启动使用的 profile:");
        for (int i = 0; i < candidates.Length; ++i)
            Console.WriteLine("  {0}. {1}{2}", i + 1, candidates[i], i == preferred ? " (Steam)" : "");
        Console.Write(preferred < 0 ? "Number: " : "Number or Enter for Steam profile: ");
        string input = Console.ReadLine();
        if (String.IsNullOrWhiteSpace(input) && preferred >= 0) return candidates[preferred];
        int selection;
        if (!Int32.TryParse(input, out selection) || selection < 1 || selection > candidates.Length)
            throw new InvalidOperationException("Installation cancelled.");
        return candidates[selection - 1];
    }

    static int Run()
    {
        string root = AppDomain.CurrentDomain.BaseDirectory;
        CheckPath(root);
        if (!File.Exists(Path.Combine(root, "Titanfall2.exe")))
            throw new InvalidDataException("Place this EXE and its matching ZIP next to Titanfall2.exe.");
        string zip = Path.Combine(root, ReleasePayload.ZipName);
        VerifyZip(zip);

        string evidence;
        string launch;
        try { launch = ReadSteamOptions(out evidence); }
        catch (InvalidDataException) { launch = null; evidence = "Steam configuration could not be parsed."; }
        catch (IOException) { launch = null; evidence = "Steam configuration is unavailable."; }
        Console.WriteLine(evidence);
        string suggestion = SelectProfile(launch);
        if (suggestion != null) Console.WriteLine("Detected Steam profile: " + suggestion);
        else Console.WriteLine("No profile could be inferred from Steam. Use the profile selected by your actual launcher.");
        string profile = SelectExistingProfile(root, suggestion);
        string target = Path.Combine(root, profile);
        CheckPath(target);
        string core = CorePath(root, profile);
        if (core == null) throw new InvalidDataException("Northstar.dll not found in the selected profile or game root.");
        CheckPath(core);
        byte[] coreBytes = File.ReadAllBytes(core);
        if (!HasPluginAbi(coreBytes))
            throw new InvalidDataException("Loader lacks the required PluginId001 / PluginCallbacks001 interface markers.");
        var coreVersion = FileVersionInfo.GetVersionInfo(core);
        string version = coreVersion.FileVersion;
        if (String.IsNullOrWhiteSpace(version)) version = "(unreported)";
        Console.WriteLine("Loader core: " + core);
        Console.WriteLine("Loader file version: " + version);
        using (var coreStream = new MemoryStream(coreBytes, false))
        {
            string digest = Hash(coreStream);
            Console.WriteLine("Loader SHA-256: " + digest);
            string known = KnownCore(digest);
            if (known != null) Console.WriteLine("Matched loader release: " + known);
        }
        string vanillaPlus = FindVanillaPlus(target);
        if (vanillaPlus != null) Console.WriteLine("VanillaPlus package: " + vanillaPlus);
        Console.WriteLine("Plugin interface: PluginId001 / PluginCallbacks001");
        string client = Path.Combine(root, "bin", "x64_retail", "client.dll");
        CheckPath(client);
        if (HashFile(client) != ClientHash) throw new InvalidDataException("Unsupported game client.dll SHA-256.");
        Console.WriteLine("Install into " + Path.Combine(target, "plugins", Dll));
        Console.WriteLine("             " + Path.Combine(target, "mods", Mod));
        Console.Write("Type Y to install / 输入 Y 安装: ");
        if (!String.Equals(Console.ReadLine(), "Y", StringComparison.OrdinalIgnoreCase))
            throw new InvalidOperationException("Installation cancelled.");
        string backup = Install(target, zip);
        Console.WriteLine("Installed both components / 已安装 DLL 和 Mod.");
        Console.WriteLine("Backup directory / 备份目录: " + Path.Combine(backup, "old"));
        Console.WriteLine("If previously disabled, enable AimAssistScale from the launcher Mods menu.");
        return 0;
    }

    public static int Main()
    {
        Console.OutputEncoding = new UTF8Encoding(false);
        Console.WriteLine("AimAssistScale " + ReleasePayload.Version + " Installer");
        int result;
        try { result = Run(); }
        catch (Exception error) { Console.Error.WriteLine(error.Message); result = 1; }
        if (!Console.IsInputRedirected)
        {
            Console.WriteLine("Press Enter to close / 按回车关闭.");
            Console.ReadLine();
        }
        return result;
    }
}
