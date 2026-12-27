// SPDX-License-Identifier: GPL-3.0-or-later
// This process runs unelevated in a disposable sandbox. It never invokes Setup.Main.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;

internal static class Test
{
    static void Require(bool ok, string task)
    {
        if (!ok) throw new Exception("FAILED: " + task);
    }

    static void ExpectFailure(Action action, string text)
    {
        try { action(); }
        catch (IOException error) { Require(error.Message.Contains(text), error.Message); return; }
        throw new Exception("Expected an installation error: " + text);
    }

    static void Main(string[] args)
    {
        // Load the compiled release artifact's managed assembly and call only its file transaction.
        var setup = Assembly.Load(File.ReadAllBytes(args[0]));
        var method = setup.GetType("Setup").GetMethod("Install", BindingFlags.NonPublic | BindingFlags.Static);
        var install = (Func<string[],string,IEnumerable<string>,string>)
            Delegate.CreateDelegate(typeof(Func<string[],string,IEnumerable<string>,string>), method);

        string root = Path.GetFullPath("假安裝");
        string first = Path.Combine(root, @"AE 2026\Support Files");
        string other = Path.Combine(root, @"自訂 2027\Support Files");
        string[] hosts = { first, other, first };
        string[] shared = { Path.Combine(root, "MediaCore") };
        string[] expected = { @"Plug-ins\ChronoBeat\ChronoBeat.aex", @"Scripts\ScriptUI Panels\ChronoBeat.jsx" };
        string oldPlugin = Path.Combine(first, @"Plug-ins\ChronoBeat.aex");
        string oldMidi = Path.Combine(first, @"Scripts\ChronoBeat MIDI.jsx");
        string beatgrid = Path.Combine(first, @"Scripts\Beatgrid.jsx");
        string locked = Path.Combine(other, expected[1]);
        string backup = Path.Combine(root, "backup");
        foreach (var host in hosts)
        {
            Directory.CreateDirectory(Path.Combine(host, "Plug-ins"));
            Directory.CreateDirectory(Path.Combine(host, @"Scripts\ScriptUI Panels"));
            File.WriteAllText(Path.Combine(host, "AfterFX.exe"), "empty");
        }
        File.WriteAllText(oldPlugin, "oldPlugin");
        File.WriteAllText(oldMidi, "oldMidi");
        File.WriteAllText(beatgrid, "unrelated");
        File.WriteAllText(locked, "oldPanel");

        ExpectFailure(() => install(new string[0], backup, shared), "選擇");
        string duplicate = Path.Combine(shared[0], @"custom\ChronoBeat.aex");
        Directory.CreateDirectory(Path.GetDirectoryName(duplicate));
        File.WriteAllText(duplicate, "duplicate");
        ExpectFailure(() => install(hosts, backup, shared), "共用");
        File.Delete(duplicate);
        Directory.CreateDirectory(Path.Combine(first, @"Plug-ins\custom"));
        string conflict = Path.Combine(first, @"Plug-ins\custom\ChronoBeat.aex");
        File.WriteAllText(conflict, "third copy");
        ExpectFailure(() => install(hosts, backup, shared), "其他位置");
        File.Delete(conflict);
        Require(!Directory.Exists(backup), "preflight");

        using (var handle = File.Open(locked, FileMode.Open, FileAccess.Read, FileShare.Read))
            ExpectFailure(() => install(hosts, backup + "-locked", shared), "已回復");
        Require(File.ReadAllText(oldPlugin) == "oldPlugin" && File.ReadAllText(oldMidi) == "oldMidi"
                && File.ReadAllText(locked) == "oldPanel", "rollback previous files");
        Require(!File.Exists(Path.Combine(first, expected[0])) && !File.Exists(Path.Combine(other, expected[0]))
                && !File.Exists(Path.Combine(first, expected[1])), "rollback fresh files");
        Require(Directory.GetFiles(root, "*.tmp", SearchOption.AllDirectories).Length == 0, "stage cleanup");

        install(hosts, backup, shared);
        foreach (string host in hosts)
            for (int i = 0; i < expected.Length; i++)
                Require(File.ReadAllBytes(Path.Combine(host, expected[i])).SequenceEqual(File.ReadAllBytes(args[i+1])), "payload");
        Require(File.ReadAllText(beatgrid) == "unrelated", "unrelated scripts");
        Require(!File.Exists(oldPlugin) && !File.Exists(oldMidi), "migration");
        Require(File.ReadAllText(Path.Combine(backup, @"1-AE 2026\Plug-ins\ChronoBeat.aex")) == "oldPlugin"
                && File.ReadAllText(Path.Combine(backup, @"1-AE 2026\Scripts\ChronoBeat MIDI.jsx")) == "oldMidi"
                && File.ReadAllText(Path.Combine(backup, @"2-自訂 2027", expected[1])) == "oldPanel", "backup");
        install(hosts, backup + "-same", shared);
        Require(!Directory.Exists(backup + "-same"), "identical install");
        string target = Path.Combine(first, expected[0]);
        File.WriteAllText(target, "old canonical");
        install(hosts, backup + "-upgrade", shared);
        Require(File.ReadAllText(Path.Combine(backup + "-upgrade", "1-AE 2026", expected[0])) == "old canonical"
                && File.ReadAllBytes(target).SequenceEqual(File.ReadAllBytes(args[1])), "upgrade");
        Console.WriteLine("Installer passed: 2 custom paths, backup, migration, locked-file rollback, conflicts, upgrade, identical re-install.");
    }
}
