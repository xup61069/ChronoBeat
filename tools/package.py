"""Bundle the panel, then build and test the Windows installer and the simple drop-in ZIP.

The win64 ZIP only holds what is needed to install without the installer:
Install.bat, Plug-ins/ChronoBeat/ChronoBeat.aex, Scripts/ScriptUI Panels/ChronoBeat.jsx,
README.md and LICENSE. The layout mirrors After Effects' Support Files folder, so it can
either be copied over that folder by hand or installed by running Install.bat.
"""
from pathlib import Path
import argparse
import hashlib
import os
import subprocess
import sys
import tempfile
import zipfile

VERSION = "2.4.2"
root = Path(__file__).resolve().parents[1]
out = root / "dist"


def installer(directory, plugin, panel):
    """Compile a self-contained setup and test its actual embedded resources offline."""
    src = root / "tools/installer"
    csc = Path(os.environ["SystemRoot"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    flags = [csc, "/nologo", "/optimize+", "/platform:x64", "/codepage:65001"]
    target = directory / f"ChronoBeat-{VERSION}-Setup.exe"
    with tempfile.TemporaryDirectory() as scratch:
        sandbox = Path(scratch)
        build = sandbox / target.name
        (sandbox / "Version.cs").write_text(
            f'[assembly: System.Reflection.AssemblyVersion("{VERSION}.0")]\n'
            '[assembly: System.Reflection.AssemblyProduct("ChronoBeat")]\n'
            '[assembly: System.Reflection.AssemblyTitle("ChronoBeat Setup")]\n',
            encoding="ascii",
        )
        subprocess.run([
            *flags, "/target:winexe", f"/out:{build.name}", f"/win32manifest:{src / 'Setup.manifest'}",
            f"/resource:{plugin},ChronoBeat.aex", f"/resource:{panel},ChronoBeat.jsx",
            "Version.cs", src / "Setup.cs",
        ], check=True, cwd=sandbox)
        subprocess.run([*flags, "/out:Test.exe", src / "Test.cs"], check=True, cwd=sandbox)
        subprocess.run([sandbox / "Test.exe", build, plugin, panel], check=True, cwd=sandbox)
        target.write_bytes(build.read_bytes())
    return target


def checksum(file):
    digest = hashlib.sha256(file.read_bytes()).hexdigest()
    file.with_suffix(file.suffix + ".sha256").write_bytes(f"{digest}  {file.name}\n".encode())
    print(digest, file.name)


parser = argparse.ArgumentParser()
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--jsx-only", action="store_true")
mode.add_argument("--test-installer", action="store_true", help="Run in a temporary folder with dummy payloads")
args = parser.parse_args()

if args.test_installer:
    with tempfile.TemporaryDirectory() as scratch:
        temp = Path(scratch)
        plugin, panel = temp / "ChronoBeat.aex", temp / "ChronoBeat.jsx"
        plugin.write_bytes(b"test plugin\x00")
        panel.write_bytes(b"test panel")
        installer(temp, plugin, panel)
    sys.exit(0)

out.mkdir(exist_ok=True)
jsx = out / "ChronoBeat.jsx"
body = (root / "scripts" / jsx.name).read_text(encoding="utf-8-sig")
for name in ("midi.jsxinc", "clicktrack.jsxinc", "chronobeat_core.jsxinc"):
    include = f'#include "{name}"'
    if body.count(include) != 1:
        raise ValueError(f"Missing include: {name}")
    body = body.replace(include, (root / "scripts" / name).read_text(encoding="utf-8-sig"))
jsx.write_text(body, encoding="utf-8-sig")
print(jsx)
if args.jsx_only:
    sys.exit(0)

subprocess.run([sys.executable, "tools/build_hotfx.py"], cwd=root, check=True)
checksum(installer(out, out / "ChronoBeat.aex", jsx))

# Simple drop-in package: mirrors After Effects' Support Files layout, plus Install.bat.
# Normalize Install.bat to CRLF ASCII here so the ZIP works even if Git stored it with LF.
bat = (root / "tools/install.bat").read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
if any(byte > 127 for byte in bat):
    raise ValueError("tools/install.bat must stay ASCII for cmd.exe")
bundle = [
    ("Install.bat", bat),
    ("Plug-ins/ChronoBeat/ChronoBeat.aex", (out / "ChronoBeat.aex").read_bytes()),
    ("Scripts/ScriptUI Panels/ChronoBeat.jsx", jsx.read_bytes()),
    ("README.md", (root / "README.md").read_bytes()),
    ("LICENSE", (root / "LICENSE").read_bytes()),
]
for arcname, data in bundle:
    if not data:
        raise ValueError(f"Empty file: {arcname}")
archive = out / f"ChronoBeat-{VERSION}-win64.zip"
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for arcname, data in bundle:
        z.writestr(arcname, data)
with zipfile.ZipFile(archive) as z:
    if z.testzip() is not None or z.namelist() != [arc for arc, _ in bundle]:
        raise RuntimeError("Archive verification failed")
    for arcname, data in bundle:
        if z.read(arcname) != data:
            raise RuntimeError(f"Mismatch in {arcname}")
print(len(bundle), "files verified")
checksum(archive)
