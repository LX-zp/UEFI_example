#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
MakeFlash_Mario.py - assemble a 1MB flash image for the CH366 option ROM card:

    0x00000 - 0x07FFF  32KB   option ROM stage-1 loader (BigOprom_Mario.rom)
    0x08000 - 0x0800F   16B   payload header: "MRM1" + UINT32 size + 8 bytes 0
    0x08010 - ...             payload: SmbUefi.efi (Mario game, ~416KB)

Usage:
    python MakeFlash_Mario.py
    python MakeFlash_Mario.py --rom <BigOprom_Mario.rom> --payload <SmbUefi.efi> --out OPmario.bin

Without --rom / --payload the newest BigOprom_Mario.rom and SmbUefi.efi under
E:\\UEFI\\UEFIWorkspace\\Build are used.
"""
import argparse
import os
import struct
import sys

FLASH_SIZE = 1024 * 1024
ROM_OFFSET = 0x0000
ROM_MAX = 0x8000
HEADER_OFFSET = 0x8000
PAYLOAD_OFFSET = HEADER_OFFSET + 16
MAGIC = b"MRM1"


def find_latest(build_root, filename):
    found = []
    for root, _dirs, files in os.walk(build_root):
        for name in files:
            if name.lower() == filename.lower():
                p = os.path.join(root, name)
                found.append((os.path.getmtime(p), p))
    if not found:
        return None
    found.sort()
    return found[-1][1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", help="BigOprom_Mario.rom path (auto-find if omitted)")
    ap.add_argument("--payload", help="SmbUefi.efi path (auto-find if omitted)")
    ap.add_argument("--out", default="OPmario.bin", help="output image path")
    ap.add_argument("--build-root", default=r"E:\UEFI\UEFIWorkspace\Build",
                    help="root used for auto-finding rom/payload")
    args = ap.parse_args()

    rom_path = args.rom or find_latest(args.build_root, "BigOprom_Mario.rom")
    if not rom_path or not os.path.isfile(rom_path):
        print("ERROR: BigOprom_Mario.rom not found, build first or pass --rom.")
        return 1

    payload_path = args.payload or find_latest(args.build_root, "SmbUefi.efi")
    if not payload_path or not os.path.isfile(payload_path):
        print("ERROR: SmbUefi.efi not found, build it or pass --payload.")
        return 1

    rom = open(rom_path, "rb").read()
    payload = open(payload_path, "rb").read()

    if len(rom) > ROM_MAX:
        print("ERROR: rom %d bytes > 32KB option ROM window (0x8000)." % len(rom))
        return 1
    if len(payload) == 0:
        print("ERROR: payload is empty.")
        return 1
    if payload[:2] != b"MZ":
        print("WARN: payload does not start with 'MZ' (not a PE image?).")
    if PAYLOAD_OFFSET + len(payload) > FLASH_SIZE:
        print("ERROR: payload %d bytes does not fit after 0x%05X (room %d)."
              % (len(payload), PAYLOAD_OFFSET, FLASH_SIZE - PAYLOAD_OFFSET))
        return 1

    header = MAGIC + struct.pack("<I", len(payload)) + b"\x00" * 8

    flash = bytearray(b"\xFF" * FLASH_SIZE)
    flash[ROM_OFFSET:ROM_OFFSET + len(rom)] = rom
    flash[HEADER_OFFSET:HEADER_OFFSET + 16] = header
    flash[PAYLOAD_OFFSET:PAYLOAD_OFFSET + len(payload)] = payload

    with open(args.out, "wb") as f:
        f.write(flash)

    print("rom     : %s (%d bytes, %.1fKB)" % (rom_path, len(rom), len(rom) / 1024.0))
    print("payload : %s (%d bytes, %.1fKB)" % (payload_path, len(payload), len(payload) / 1024.0))
    print("out     : %s (%d bytes = %dKB)" % (args.out, len(flash), len(flash) // 1024))
    print("layout  : [0x00000-0x%05X] rom  [0x08000-0x0800F] header  [0x08010-0x%05X] payload"
          % (ROM_OFFSET + len(rom) - 1, PAYLOAD_OFFSET + len(payload) - 1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
