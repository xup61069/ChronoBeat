// SPDX-License-Identifier: GPL-3.0-or-later
// Build with .NET Framework 4.x csc. Never launch, close or automate AE.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Windows.Forms;
using Microsoft.Win32;

internal static class Setup
{
    internal const string Plugin = @"Plug-ins\ChronoBeat\ChronoBeat.aex";
    internal const string Panel = @"Scripts\ScriptUI Panels\ChronoBeat.jsx";
    private static readonly StringComparer Paths = StringComparer.OrdinalIgnoreCase;

    private static byte[] Payload(string name)
    {
        using (Stream input = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
        using (var output = new MemoryStream())
        {
            if (input == null) throw new IOException("安裝檔缺少 " + name);
            input.CopyTo(output);
            if (output.Length == 0) throw new IOException("安裝檔損毀：" + name);
            return output.ToArray();
        }
    }

    private static void CheckPath(string file)
    {
        for (string p = file; p != null; p = Path.GetDirectoryName(p))
        {
            if ((Directory.Exists(p) || File.Exists(p)) &&
                (File.GetAttributes(p) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("無法安全更新連結路徑，請改用手動安裝：\n" + p);
        }
    }

    // Do not traverse junctions to external plug-in libraries.
    private static IEnumerable<string> ExistingPlugins(string folder)
    {
        if (!Directory.Exists(folder)) yield break;
        foreach (string file in Directory.GetFiles(folder, "ChronoBeat.aex"))
            if (Paths.Equals(Path.GetFileName(file), "ChronoBeat.aex")) yield return file;
        foreach (string child in Directory.GetDirectories(folder))
            if ((File.GetAttributes(child) & FileAttributes.ReparsePoint) == 0)
                foreach (string file in ExistingPlugins(child)) yield return file;
    }

    private class Change
    {
        public string Target, Backup;
        public byte[] Before, After;
    }

    private static void Plan(List<Change> changes, string root, string backup, string relative, byte[] data)
    {
        string target = Path.Combine(root, relative);
        CheckPath(target);
        byte[] old = File.Exists(target) ? File.ReadAllBytes(target) : null;
        if (old == null ? data == null : data != null && old.SequenceEqual(data)) return;
        changes.Add(new Change {Target = target, Backup = Path.Combine(backup, relative), Before = old, After = data});
    }

    private static void Replace(string path, byte[] data, bool existed)
    {
        if (data == null) { File.Delete(path); return; }
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        string stage = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            using (var f = new FileStream(stage, FileMode.CreateNew, FileAccess.Write))
                f.Write(data, 0, data.Length);
            if (existed) File.Replace(stage, path, null);
            else File.Move(stage, path);
        }
        finally { if (File.Exists(stage)) File.Delete(stage); }
    }

    private static void Verify(string path, byte[] expected)
    {
        if (expected == null ? File.Exists(path) : !File.ReadAllBytes(path).SequenceEqual(expected))
            throw new IOException("檔案驗證失敗：" + path);
    }

    // Prepare every backup before changing any AE version, then commit as a group.
    internal static string Install(string[] roots, string backup, IEnumerable<string> shared)
    {
        if (roots.Length == 0) throw new IOException("請先選擇要安裝的 AE 版本。");
        var changes = new List<Change>();
        byte[] plugin = Payload("ChronoBeat.aex"), panel = Payload("ChronoBeat.jsx");
        foreach (string duplicate in shared.SelectMany(ExistingPlugins))
            throw new IOException("請先備份並移出共用外掛，避免重複載入：\n" + duplicate);

        int n = 0;
        foreach (string root in roots.Distinct(Paths))
        {
            if (!File.Exists(Path.Combine(root, "AfterFX.exe")) ||
                !Directory.Exists(Path.Combine(root, "Plug-ins")) ||
                !Directory.Exists(Path.Combine(root, "Scripts")))
                throw new IOException("找不到完整的 AE 安裝目錄：\n" + root);
            string copy = Path.Combine(backup, (++n) + "-" + Directory.GetParent(root).Name);
            foreach (string other in ExistingPlugins(Path.Combine(root, "Plug-ins")))
                if (!Paths.Equals(other, Path.Combine(root, Plugin)) &&
                    !Paths.Equals(other, Path.Combine(root, @"Plug-ins\ChronoBeat.aex")))
                    throw new IOException("請先備份並移出其他位置的 ChronoBeat，避免重複載入：\n" + other);

            Plan(changes, root, copy, Plugin, plugin);
            Plan(changes, root, copy, Panel, panel);
            // Migrate only our own historical filenames. Leave Beatgrid and KBar alone.
            Plan(changes, root, copy, @"Plug-ins\ChronoBeat.aex", null);
            Plan(changes, root, copy, @"Scripts\ChronoBeat.jsx", null);
            Plan(changes, root, copy, @"Scripts\ChronoBeat MIDI.jsx", null);
            Plan(changes, root, copy, @"Scripts\ScriptUI Panels\ChronoBeat MIDI.jsx", null);
        }
        if (changes.Count == 0) return "已是相同版本，無須變更。";
        CheckPath(backup);
        bool backedUp = false;
        foreach (Change change in changes.Where(c => c.Before != null))
        {
            Replace(change.Backup, change.Before, false);
            Verify(change.Backup, change.Before);
            backedUp = true;
        }

        var done = new Stack<Change>();
        try
        {
            foreach (Change change in changes)
            {
                Verify(change.Target, change.Before);
                Replace(change.Target, change.After, change.Before != null);
                done.Push(change);
                Verify(change.Target, change.After);
            }
        }
        catch (Exception error)
        {
            var failures = new List<string>();
            foreach (Change change in done)
            {
                try
                {
                    Replace(change.Target, change.Before, change.After != null);
                    Verify(change.Target, change.Before);
                }
                catch (Exception) { failures.Add(change.Target); }
            }
            string detail = failures.Count == 0 ? "已回復本次變更。" :
                "下列檔案未能回復，請手動檢查：\n" + String.Join("\n", failures);
            throw new IOException(error.Message + "\n\n" + detail + (backedUp ? "\n備份：" + backup : ""), error);
        }
        return "已安裝 ChronoBeat 外掛與面板。\n\n效果 → 產生 → ChronoBeat\n視窗 → ChronoBeat"
            + (backedUp ? "\n\n舊版備份：\n" + backup : "");
    }

    private static void Add(CheckedListBox list, string path, bool manual)
    {
        if (!String.IsNullOrEmpty(path))
        {
            string root = Path.GetFullPath(path).TrimEnd('\\');
            if (!File.Exists(Path.Combine(root, "AfterFX.exe"))) root = Path.Combine(root, "Support Files");
            string app = Path.Combine(root, "AfterFX.exe");
            if (File.Exists(app))
            {
                int major = FileVersionInfo.GetVersionInfo(app).FileMajorPart;
                if (major == 26 || major == 27)
                {
                    if (!list.Items.Cast<string>().Contains(root, Paths)) list.Items.Add(root, true);
                    return;
                }
            }
        }
        if (manual) MessageBox.Show("請選擇 AE 2026 或 2027 的安裝資料夾或 Support Files。");
    }

    [STAThread]
    private static void Main()
    {
        Application.EnableVisualStyles();
        string title = "ChronoBeat " + Assembly.GetExecutingAssembly().GetName().Version.ToString(3) + " 安裝程式";
        try
        {
            using (var dialog = new Form {
                Text = title, Font = new Font("Microsoft JhengHei UI", 10),
                AutoScaleMode = AutoScaleMode.Dpi, AutoScaleDimensions = new SizeF(96, 96),
                ClientSize = new Size(640, 266), FormBorderStyle = FormBorderStyle.FixedDialog,
                StartPosition = FormStartPosition.CenterScreen, MaximizeBox = false })
            {
                var list = new CheckedListBox {Left = 20, Top = 74, Width = 600, Height = 110,
                    CheckOnClick = true, HorizontalScrollbar = true, IntegralHeight = false};
                var browse = new Button {Text = "選擇其他資料夾…", Left = 20, Top = 208, Width = 158, Height = 36};
                var install = new Button {Text = "安裝", Left = 490, Top = 208, Width = 130, Height = 36};
                dialog.Controls.AddRange(new Control[] {
                    new Label {Left = 20, Top = 14, AutoSize = true, Text =
                        "請先關閉 After Effects，再安裝外掛與面板。舊版 ChronoBeat 會自動備份。\n" +
                        "勾選要更新的 AE 2026／2027。清單空白時，請手動選擇安裝資料夾。"},
                    list, browse, install
                });
                string adobe = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "Adobe");
                var shared = new HashSet<string>(Paths) {Path.Combine(adobe, @"Common\Plug-ins\7.0\MediaCore")};
                using (var ae = Registry.LocalMachine.OpenSubKey(@"SOFTWARE\Adobe\After Effects"))
                {
                    if (ae != null)
                        foreach (var name in ae.GetSubKeyNames().Where(x => x.StartsWith("26.") || x.StartsWith("27.")))
                            using (var key = ae.OpenSubKey(name))
                            {
                                if (key == null) continue;
                                Add(list, key.GetValue("InstallPath") as string, false);
                                string path = key.GetValue("CommonPluginInstallPath") as string;
                                if (!String.IsNullOrEmpty(path)) shared.Add(path.TrimEnd('\\'));
                            }
                }
                foreach (string year in new[] {"2026", "2027"})
                    Add(list, Path.Combine(adobe, "Adobe After Effects " + year), false);
                browse.Click += delegate {
                    using (var picker = new FolderBrowserDialog {ShowNewFolderButton = false})
                        if (picker.ShowDialog(dialog) == DialogResult.OK) Add(list, picker.SelectedPath, true);
                };
                install.Click += delegate {
                    try
                    {
                        if (Process.GetProcessesByName("AfterFX").Length != 0)
                            throw new IOException("請儲存專案並關閉所有 After Effects，再按「安裝」。");
                        string backup = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),
                            "ChronoBeat-Backups", DateTime.Now.ToString("yyyyMMdd-HHmmss") + "-" +
                            Guid.NewGuid().ToString("N").Substring(0, 8));
                        string result = Install(list.CheckedItems.Cast<string>().ToArray(), backup, shared);
                        MessageBox.Show(dialog, result, title, MessageBoxButtons.OK, MessageBoxIcon.Information);
                        dialog.Close();
                    }
                    catch (Exception ex) { MessageBox.Show(dialog, ex.Message, title, MessageBoxButtons.OK, MessageBoxIcon.Error); }
                };
                dialog.AcceptButton = install;
                Application.Run(dialog);
            }
        }
        catch (Exception ex) { MessageBox.Show(ex.Message, title, MessageBoxButtons.OK, MessageBoxIcon.Error); }
    }
}
