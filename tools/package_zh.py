"""Build a Windows update from a verified upstream archive, never from an installed game."""
import argparse
from hashlib import sha256
from pathlib import Path, PurePosixPath
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
version = (root / "launcher/VERSION").read_text().strip()
parser = argparse.ArgumentParser()
parser.add_argument("archive", type=Path)
parser.add_argument("digest", help="SHA-256 from the upstream GitHub release")
parser.add_argument("launcher", type=Path)
parser.add_argument("out", type=Path)
args = parser.parse_args()
if args.archive.name != "GunRun-v1.0.5-Windows-x64.zip":
    parser.error("Wrong version or platform")
expected = "e4505112582e9c8a33804ca23ec54e3849e0239f0afc8b73be4b494f9c9c92c3"
if args.digest.lower().removeprefix("sha256:") != expected or sha256(args.archive.read_bytes()).hexdigest() != expected:
    parser.error("Upstream checksum mismatch")
args.out.mkdir(parents=True, exist_ok=True)
target = args.out / f"GunRun-ZH-v{version}-Windows-x64.zip"
files = {}
out = args.launcher.parent
wrappers = {f"mslug{suffix}.exe" for suffix in ("", "2", "x", "3", "4", "5", "6", "xx")}
titles = ("mslug", "mslug2", "mslug2t", "mslugx", "mslug3", "mslug4", "mslug5", "ms6play", "metalslugxx")
extra = {f"engine/{title}-zh.exe": out / "engine" / f"{title}-zh.exe" for title in titles}
extra["licenses/GunRun-CJK.txt"] = root / "licenses" / "GunRun-CJK.txt"


def store(rel, data):
    if rel in files:
        raise ValueError(rel)
    dest.writestr("GunRun/" + rel, data)
    mode = "x" if rel.lower().endswith(".exe") else "-"
    files[rel] = f"file {sha256(data).hexdigest()} {len(data)} {mode} {rel}"


with ZipFile(args.archive) as source, ZipFile(target, "w", ZIP_DEFLATED, compresslevel=5) as dest:
    for entry in source.infolist():
        path = PurePosixPath(entry.filename)
        if entry.is_dir():
            continue
        if path.parts[0] != "GunRun" or ".." in path.parts or "\\" in entry.filename or ":" in entry.filename:
            raise ValueError(entry.filename)
        rel = path.relative_to("GunRun").as_posix()
        if rel in files or rel.lower().startswith("user/"):
            raise ValueError(rel)
        if rel.lower().startswith("roms/") and rel != "roms/Put your ROMs here.txt":
            raise ValueError(rel)
        if rel == "GunRun.exe":
            store(rel, args.launcher.read_bytes())
        elif rel in wrappers:
            store(rel, (out / "slug-go.exe").read_bytes())
        else:
            store(rel, source.read(entry))
    if not wrappers.issubset(files) or any(f"engine/{name}.exe" not in files for name in titles):
        raise ValueError("Missing game program")
    for rel, path in extra.items():
        store(rel, path.read_bytes())
if "GunRun.exe" not in files or "SDL3.dll" not in files:
    raise ValueError("Missing launcher or SDL")
with ZipFile(target) as check:
    for rel, line in files.items():
        data = check.read("GunRun/" + rel)
        if sha256(data).hexdigest() != line.split()[1]:
            raise ValueError(rel)
digest = sha256(target.read_bytes()).hexdigest()
lines = ["recomp-update 2", f"version {version}", f"archive {digest} {target.stat().st_size} {target.name}",
         "top GunRun", *files.values()]
(args.out / "update-windows-x64.txt").write_text("\n".join(lines) + "\n", encoding="utf8", newline="\n")
print(target, digest, len(files), "verified files")
