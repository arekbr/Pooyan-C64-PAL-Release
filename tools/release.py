"""Verify the shipped files and make the player ZIP."""

from hashlib import sha256
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


def checksums(files):
    return "".join(f"{sha256(data).hexdigest()}  {name}\n" for name, data in files.items()).encode(
        "ascii"
    )


def verify():
    files = {name: (Path("release") / name).read_bytes() for name in ("pooyan.crt", "PLAY.txt")}
    if checksums(files) != Path("release/SHA256SUMS").read_bytes():
        sys.exit("The files in release/ do not match SHA256SUMS")
    print(f"Verified pooyan.crt, SHA-256 {sha256(files['pooyan.crt']).hexdigest()}")
    return files


def check(files):
    built = Path("build/pooyan.crt").read_bytes()
    if built != files["pooyan.crt"]:
        sys.exit(f"The rebuilt cartridge differs. Built SHA-256 {sha256(built).hexdigest()}")
    print("The rebuilt cartridge is identical")


def package(files):
    files["LICENSE"] = Path("LICENSE").read_bytes()
    files["GPL-3.0.txt"] = Path("licenses/GPL-3.0.txt").read_bytes()
    files["SHA256SUMS"] = checksums(files)
    output = Path("build/pooyan-c64-pal.zip")
    with ZipFile(output, "w") as archive:
        for name, data in files.items():
            entry = ZipInfo(name, (2026, 12, 30, 0, 0, 0))
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            archive.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(output) as archive:
        if archive.namelist() != list(files) or any(archive.read(k) != v for k, v in files.items()):
            sys.exit("Player ZIP failed verification")
    print(output)


if __name__ == "__main__":
    if sys.argv[1:] == ["verify"]:
        verify()
    elif sys.argv[1:] == ["check"]:
        check(verify())
    elif sys.argv[1:] == ["package"]:
        package(verify())
    else:
        sys.exit("usage: release.py verify|check|package")
