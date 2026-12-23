#!/usr/bin/env python3
import argparse
import os
import re
import struct
import subprocess

MODVERSION_STRUCT = struct.Struct("<Q56s")
EXPORT_GPL_RE = r"EXPORT_SYMBOL(_NS)?_GPL(_FUTURE)?\s*\(\s*[A-Za-z_][A-Za-z0-9_]*"


def read_ko_versions(path):
    with open(path, "rb") as f:
        data = f.read()

    if data[:6] != b"\x7fELF\x02\x01":
        return

    section_offset = struct.unpack_from("<Q", data, 40)[0]
    entry_size, section_count, string_index = struct.unpack_from(
        "<HHH", data, 58
    )

    def section_header(index):
        offset = section_offset + index * entry_size
        return struct.unpack_from("<IIQQQQIIQQ", data, offset)

    strings_header = section_header(string_index)
    strings = data[
        strings_header[4] : strings_header[4] + strings_header[5]
    ]

    for i in range(section_count):
        header = section_header(i)
        name_start = header[0]
        name_end = strings.find(b"\x00", name_start)
       
        if strings[name_start:name_end] != b"__versions":
            continue

        payload = data[header[4] : header[4] + header[5]]
     
        for pos in range(0, len(payload) - MODVERSION_STRUCT.size + 1, 64):
            crc, raw_name = MODVERSION_STRUCT.unpack_from(payload, pos)
            name = raw_name.split(b"\x00", 1)[0].decode("ascii", "ignore")
            if crc and name:
                yield name, crc


def collect_crcs(modules_dir):
    crcs = {}
    kernel_dir = os.path.join(modules_dir, "kernel")
  
    for root, _, files in os.walk(kernel_dir):
        for filename in files:
            if filename.endswith(".ko"):
                path = os.path.join(root, filename)
                for name, crc in read_ko_versions(path):
                    crcs.setdefault(name, crc)
   
    return crcs


def collect_gpl_symbols(kernel_src):
    result = subprocess.run(
        [
            "grep",
            "-rhoE",
            "--include=*.c",
            "--include=*.h",
            EXPORT_GPL_RE,
            kernel_src,
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    symbols = set()
   
    for line in result.stdout.splitlines():
        if "(" in line:
            symbols.add(line.split("(", 1)[1].strip())
   
    return symbols


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--modules-dir", required=True)
    parser.add_argument("--kernel-src", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()

    crcs = collect_crcs(args.modules_dir)
   
    if not crcs:
        raise SystemExit(f"No symbol CRCs found in {args.modules_dir}")

    gpl_symbols = collect_gpl_symbols(args.kernel_src)
   
    with open(args.output, "w", encoding="utf-8") as out:
        for name in sorted(crcs):
            export = (
                "EXPORT_SYMBOL_GPL" if name in gpl_symbols else "EXPORT_SYMBOL"
            )
            out.write(f"0x{crcs[name]:08x}\t{name}\tvmlinux\t{export}\t\n")


if __name__ == "__main__":
    main()
