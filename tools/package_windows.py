import os
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile


ROOT = Path(__file__).resolve().parents[1]
RELEASE_DIR = ROOT / "build" / "vs" / "x64" / "Release"
PACKAGE = ROOT / "out" / "25310003_25310054.zip"
RELEASE_FILES = [
    "cotuong.exe", "sfml-graphics-3.dll", "sfml-window-3.dll", "sfml-audio-3.dll", "sfml-system-3.dll",
]
REQUIRED_CRT = ["msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll"]
PLAYER_GUIDE = """CỜ TƯỚNG — Windows 10/11 64-bit

1. Giải nén toàn bộ tệp ZIP vào một thư mục.
2. Mở cotuong.exe trong thư mục đã giải nén.

Giữ các tệp DLL và thư mục assets cạnh cotuong.exe.
Các ván lưu nằm trong %LOCALAPPDATA%\\CoTuong.
"""


def find_crt():
    relative_dir = Path("x64") / "Microsoft.VC143.CRT"
    redist_dir = os.environ.get("VCToolsRedistDir")
    if redist_dir and (Path(redist_dir) / relative_dir).is_dir():
        return Path(redist_dir) / relative_dir

    program_files = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
    vswhere = program_files / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
    if not vswhere.is_file():
        raise FileNotFoundError("Visual Studio 2022 was not found. Package the Release build on Windows.")

    install = subprocess.run(
        [str(vswhere), "-latest", "-products", "*", "-version", "[17.0,18.0)",
         "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath", "-utf8"],
        check=True, capture_output=True, encoding="utf-8-sig",
    ).stdout.strip()
    if install:
        redist_root = Path(install) / "VC" / "Redist" / "MSVC"
        candidates = [path.parent for path in redist_root.glob(f"*/{relative_dir.as_posix()}/msvcp140.dll")]
        if candidates:
            return max(candidates, key=lambda path: tuple(int(part) for part in path.parents[1].name.split(".")))
    raise FileNotFoundError("Microsoft.VC143.CRT x64 was not found in the Visual Studio 2022 installation.")


def build_zip(release_dir, crt_dir, source_assets, destination):
    release_files = [release_dir / name for name in RELEASE_FILES]
    crt_files = sorted(crt_dir.glob("*.dll"))
    assets = []
    for path in sorted(source_assets.rglob("*")):
        relative_path = path.relative_to(source_assets)
        if path.is_file() and not any(part.startswith(".") for part in relative_path.parts):
            assets.append(release_dir / "assets" / relative_path)
    if not assets:
        raise FileNotFoundError(f"No source assets in {source_assets}")

    for path in release_files + [crt_dir / name for name in REQUIRED_CRT] + assets:
        if not path.is_file() or not path.stat().st_size:
            raise FileNotFoundError(f"Missing or empty package file: {path}")

    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as working_dir:
        temporary_zip = Path(working_dir) / destination.name
        with ZipFile(temporary_zip, "w", compression=ZIP_DEFLATED) as archive:
            for path in release_files + crt_files:
                archive.write(path, path.name)
            for path in assets:
                archive.write(path, path.relative_to(release_dir).as_posix())
            archive.writestr("HUONG_DAN_CHOI.txt", PLAYER_GUIDE.encode("utf-8-sig"))
        with ZipFile(temporary_zip) as archive:
            damaged = archive.testzip()
            if damaged is not None:
                raise OSError(f"ZIP verification failed: {damaged}")
        temporary_zip.replace(destination)


if __name__ == "__main__":
    try:
        build_zip(RELEASE_DIR, find_crt(), ROOT / "assets", PACKAGE)
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error)) from error
    print(f"Created {PACKAGE}")
