from array import array
from pathlib import Path
import struct
import sys
import wave


root = Path(__file__).resolve().parents[1] / "assets"
for name in ["wood", "menu", "piece", "piece-dark"]:
    data = (root / "textures" / f"{name}.png").read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", name
    width, height, depth, color = struct.unpack(">IIBB", data[16:26])
    assert width >= 1024 and height >= 1024
    if name.startswith("piece"):
        assert color == 6, "Piece texture must have alpha"
    print(f"{name}: {width}x{height}, PNG color type {color}")

for path in sorted((root / "audio").glob("*.wav")):
    with wave.open(str(path), "rb") as source:
        assert source.getsampwidth() == 2
        values = array("h", source.readframes(source.getnframes()))
        if sys.byteorder == "big":
            values.byteswap()
        peak = max(abs(value) for value in values)
        assert 0 < peak < 32767
        if path.stem == "ambient":
            assert abs(values[-1] - values[0]) < 1000, "Loop seam too large"
        print(f"{path.name}: {source.getnframes() / source.getframerate():.2f}s, peak {peak / 32767:.3f}")

for path in ["fonts/NotoSans.ttf", "fonts/NotoSerifCJK.otf", "fonts/NotoSans-LICENSE.txt",
             "fonts/NotoSerifCJK-LICENSE.txt", "licenses/raylib-LICENSE.txt", "shaders/glow.fs"]:
    assert (root / path).stat().st_size > 0, path
print("Asset checks passed.")
