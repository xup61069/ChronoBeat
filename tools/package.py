"""Build the standalone JSX, or a release ZIP after building the native plug-in."""
from pathlib import Path
import argparse
import hashlib
import subprocess
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
out = root / "dist"
out.mkdir(exist_ok=True)
parser = argparse.ArgumentParser()
parser.add_argument("--jsx-only", action="store_true")
args = parser.parse_args()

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
git_files = subprocess.check_output(
    ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=root
).decode("utf-8")
files = [root / f for f in git_files.split("\0") if f and (root / f).exists()]
files += [jsx, out / "ChronoBeat.aex", out / "chronobeat_v2.cpp"]
archive = out / "ChronoBeat-2.3.0-win64.zip"
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for file in files:
        z.write(file, file.relative_to(root))
with zipfile.ZipFile(archive) as z:
    if z.testzip() is not None or len(z.namelist()) != len(files):
        raise RuntimeError("Archive verification failed")
    for file in files:
        if z.read(file.relative_to(root).as_posix()) != file.read_bytes():
            raise RuntimeError(f"Mismatch in {file}")
print(len(files), "files verified")
digest = hashlib.sha256(archive.read_bytes()).hexdigest()
archive.with_suffix(".zip.sha256").write_bytes(f"{digest}  {archive.name}\n".encode())
print(digest, archive.name)
