using System;
using System.IO;

internal static class InstallerTests
{
    static void Check(bool value, string message)
    {
        if (!value) throw new Exception(message);
    }

    public static int Main(string[] args)
    {
        string root = args[0];
        Directory.CreateDirectory(Path.Combine(root, "R2Vanilla"));
        Directory.CreateDirectory(Path.Combine(root, "R2Titanfall"));

        string vdf = "\"UserLocalConfigStore\" { \"Software\" { \"Valve\" { \"Steam\" { \"apps\" { \"10\" { \"LaunchOptions\" \"-northstar -profile=Wrong\" } \"1237970\" { \"LaunchOptions\" \"-northstar -profile=\\\"R2Vanilla\\\" +exec abc.cfg\" } } } } } }";
        string launch = Installer.ReadLaunchOptions(vdf);
        Check(launch == "-northstar -profile=\"R2Vanilla\" +exec abc.cfg", "Steam app and escaped quotes");
        Check(Installer.SelectProfile(launch) == "R2Vanilla", "explicit profile");
        Check(Installer.SelectProfile("-northstar -vanilla -profile R2Titanfall") == null, "require manual selection for separate profile token");
        Check(Installer.SelectProfile("-northstar") == "R2Northstar", "default Northstar profile");
        Check(Installer.SelectProfile("-vanilla") == null, "no Northstar flag");
        Check(Installer.SelectProfile("-northstar -profile=..\\outside") == null, "reject traversal");
        Check(Installer.SelectProfile("-northstar -profile=CON") == null, "reject reserved Windows name");
        Check(Installer.SelectProfile("-northstar -profile=R2Vanilla -profile=R2Titanfall") == null, "reject conflicting profile arguments");
        Check(Installer.HasPluginAbi(System.Text.Encoding.ASCII.GetBytes("PluginId001\0PluginCallbacks001\0")), "v3 core");
        Check(!Installer.HasPluginAbi(System.Text.Encoding.ASCII.GetBytes("initializePlugin\0")), "legacy core");

        File.WriteAllText(Path.Combine(root, "Northstar.dll"), "fallback");
        File.WriteAllText(Path.Combine(root, "R2Titanfall", "Northstar.dll"), "profile");
        Check(Installer.CorePath(root, "R2Titanfall") == Path.Combine(root, "R2Titanfall", "Northstar.dll"), "profile core precedence");
        Check(Installer.CorePath(root, "R2Vanilla") == Path.Combine(root, "Northstar.dll"), "root core fallback");
        Installer.VerifyZip(args[1]);
        string bogus = Path.Combine(root, "bogus.zip");
        File.WriteAllText(bogus, "unexpected package");
        try { Installer.VerifyZip(bogus); throw new Exception("wrong archive accepted"); }
        catch (InvalidDataException) { }

        string target = Path.Combine(root, "R2Vanilla");
        string backup = Installer.Install(target, args[1]);
        string dll = Path.Combine(target, "plugins", "AimAssistScale.dll");
        string mod = Path.Combine(target, "mods", "AimAssistScale", "mod.json");
        Check(File.Exists(dll) && File.Exists(mod), "install both components");
        File.WriteAllText(dll, "previous DLL");
        File.WriteAllText(mod, "previous mod");
        backup = Installer.Install(target, args[1]);
        Check(File.ReadAllText(Path.Combine(backup, "old", "AimAssistScale.dll")) == "previous DLL", "backup existing DLL");
        Check(File.ReadAllText(Path.Combine(backup, "old", "AimAssistScale", "mod.json")) == "previous mod", "backup existing mod");
        string duplicate = Path.Combine(target, "packages", "installed-copy", "plugins");
        Directory.CreateDirectory(duplicate);
        File.Copy(dll, Path.Combine(duplicate, "AimAssistScale.dll"));
        try { Installer.Install(target, args[1]); throw new Exception("duplicate accepted"); }
        catch (InvalidDataException) { }
        Console.WriteLine("PASS: VDF/profile selection, loader selection, package trust, install, upgrade backup and duplicate detection");
        return 0;
    }
}
