"""Reproduce the two English MultiNet resources from a pinned ESP-SR tree."""
from pathlib import Path
from urllib.request import urlopen
import hashlib
import struct

REV = "3fb90c36cb4b6931b0059e4a9bee9a779ca468d2"
URL = f"https://raw.githubusercontent.com/espressif/esp-sr/{REV}/model/multinet_model"
FILES = {
    "fst": ("commands_cn.txt", "commands_en.txt"),
    "mn7_en": ("mn7_data", "mn7_index", "vocab", "_MODEL_INFO_"),
}
EXPECTED = "4a8e06f7c10fd74c8be083e6b53d6d80a5ddc0c2c583e3837b514246a1d25592"


def main():
    header = bytearray(struct.pack("<I", len(FILES)))
    size = 4 + sum(36 + 40 * len(names) for names in FILES.values())
    body = bytearray()
    for group, names in FILES.items():
        header.extend(struct.pack("<32sI", group.encode(), len(names)))
        for name in names:
            with urlopen(f"{URL}/{group}/{name}", timeout=60) as response:
                data = response.read()
            # Preserve the text line endings of the tested model image.
            if name not in ("mn7_data", "mn7_index"):
                data = data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
            header.extend(struct.pack("<32sII", name.encode(), size + len(body), len(data)))
            body.extend(data)
    packed = header + body
    if hashlib.sha256(packed).hexdigest() != EXPECTED:
        raise SystemExit("Unexpected ESP-SR files. No model written.")
    dest = Path(__file__).resolve().parents[1] / "model.bin"
    dest.write_bytes(packed)
    print(f"Verified {len(packed)} bytes in {dest.name}")


if __name__ == "__main__":
    main()


