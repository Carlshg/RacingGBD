"""Cross-build the native Windows x64 game with Zig and an SDL2 runtime wheel."""
from pathlib import Path
import hashlib, os, re, shutil, struct, subprocess, zipfile, zlib

root = Path(__file__).resolve().parents[1]
os.chdir(root)
build = root / "build" / "win64"
out = build / "KazeDrive"
assets = out / "assets"
assets.mkdir(parents=True, exist_ok=True)
zig = os.environ.get("ZIG", "zig")
wheel = Path(os.environ.get("SDL_WHEEL", "build/pysdl2_dll-2.32.10-py2.py3-none-win_amd64.whl"))
if hashlib.sha256(wheel.read_bytes()).hexdigest() != "65eba83d68c33b22aa5eca6c9a8521cff5044435ecd5b49521068df82674de6a":
    raise SystemExit("Expected the pinned PySDL2 DLL 2.32.10 win_amd64 wheel")
with zipfile.ZipFile(wheel) as runtime:
    (out / "SDL2.dll").write_bytes(runtime.read("sdl2dll/dll/SDL2.dll"))
    notice = next(n for n in runtime.namelist() if n.endswith("/SDL2/README-SDL.txt"))
    (out / "README-SDL.txt").write_bytes(runtime.read(notice))

# Only link the SDL functions in our small ABI. The OpenGL driver is loaded
# through SDL after context creation, including post-1.1 functions on Windows.
sdl = sorted(set(re.findall(r"\b(SDL_\w+)\(", Path("src/platform.hpp").read_text())))
definition = build / "SDL2.def"
definition.write_text("LIBRARY SDL2.dll\nEXPORTS\n" + "\n".join(sdl) + "\n")
lib = build / "SDL2.lib"
subprocess.run([zig, "dlltool", "-m", "i386:x86-64", "-d", definition, "-l", lib], check=True)
# Embed the icon so Windows and Steam can extract it from the executable.
rc = build / "icon.rc"
res = build / "icon.res"
rc.write_text('1 ICON "Steam-Art/KazeDrive.ico"\n')
subprocess.run([zig, "rc", "/fo", res, "--", rc], check=True)
exe = out / "KazeDrive.exe"
subprocess.run([zig, "c++", "-target", "x86_64-windows-gnu", "-std=c++17",
                "-O2", "-UNDEBUG", "-fno-exceptions", "-fno-rtti", "-s", "-Wl,--subsystem,windows",
                "-Wl,--stack,16777216", "src/main.cpp", lib, res, "-o", exe], check=True)
packed = Path("assets/type.bin").read_bytes()
offset = 4 + 22 * struct.unpack_from("<I", packed)[0]
raw = zlib.decompress(packed[offset:])
assert len(raw) == 1536**2
(assets / "type.bin").write_bytes(packed[:offset] + raw)
shutil.copyfile("assets/Fonts.txt", assets / "Fonts.txt")
shutil.copyfile("assets/icon.bmp", assets / "icon.bmp")
artwork = sorted(p for p in Path("Steam-Art").iterdir() if p.is_file())
(out / "Steam-Art").mkdir(exist_ok=True)
for path in artwork:
    shutil.copyfile(path, out / path)
radio = sorted(Path("assets/radio").glob("*.mp3"))
assert len(radio) == 3
(assets / "radio").mkdir(exist_ok=True)
for path in radio:
    shutil.copyfile(path, out / path)
shutil.copyfile("PLAY.md", out / "PLAY.md")
archive = root / "build/KazeDrive-Windows-x64.zip"
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as package:
    for name in ("KazeDrive.exe","assets/type.bin","assets/Fonts.txt","assets/icon.bmp","SDL2.dll","README-SDL.txt","PLAY.md",*(p.as_posix() for p in radio + artwork)):
        package.write(out / name, "KazeDrive/" + name)
print(archive)
