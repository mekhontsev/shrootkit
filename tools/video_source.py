"""Refresh the standalone recipe's guest sources from a MagicDesk checkout."""

import argparse
import base64
import gzip
import hashlib
import io
from pathlib import Path
import tarfile


def sources(native):
    files = ["shroot/include/shroot_render.h"]
    files.extend("video/" + name for name in (
        "annex_b.h", "av1.h", "avc.h", "build-va.sh", "client.c", "driver.cpp",
        "hevc.h", "libva-loader.patch", "protocol.h",
    ))
    data = io.BytesIO()
    with tarfile.open(fileobj=data, mode="w", format=tarfile.USTAR_FORMAT) as tar:
        for name in files:
            content = (native / name).read_bytes()
            header = tarfile.TarInfo(name)
            header.size = len(content)
            tar.addfile(header, io.BytesIO(content))
    return data.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("magicdesk", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    raw = sources(args.magicdesk / "native")
    script = Path(__file__).resolve().parents[1] / "shrootkit"
    start = "# BEGIN VIDEO SOURCE\n"
    end = "# END VIDEO SOURCE\n"
    before, rest = script.read_text().split(start)
    current, after = rest.split(end)
    if current:
        digest, encoded = current.split("    cat <<'VIDEO_SOURCE'\n")
        existing = base64.b64decode(encoded.split("\nVIDEO_SOURCE\n")[0])
        if (digest == f"video_sha={hashlib.sha256(existing).hexdigest()}\nvideo_archive() {{\n"
                and gzip.decompress(existing) == raw):
            return
    if args.check:
        raise SystemExit("Guest video sources differ")
    blob = gzip.compress(raw, compresslevel=9, mtime=0)
    body = (f"video_sha={hashlib.sha256(blob).hexdigest()}\nvideo_archive() {{\n"
            "    cat <<'VIDEO_SOURCE'\n" + base64.encodebytes(blob).decode("ascii")
            + "VIDEO_SOURCE\n}\n")
    script.write_text(before + start + body + end + after)


if __name__ == "__main__":
    main()
