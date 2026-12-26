#!/usr/bin/env python3
"""Validate generated artwork or install it on an explicitly selected mounted SD."""
import argparse
import os
from pathlib import Path
import re
import struct
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / 'sdcard/hollowroad/equipment.pak'
HEADER = ROOT / 'src/woodland_assets.h'


def validate(path, header=HEADER):
    source = header.read_text()
    expected = [int(re.search(r'EQUIPMENT_PACK_' + key + r' = (\d+)u;', source)[1])
                for key in ('SIGNATURE', 'BYTES')]
    data = path.read_bytes()
    if len(data) != expected[1] or len(data) < 16:
        raise ValueError(f'{path}: wrong pack size (expected {expected[1]}, got {len(data)})')
    if struct.unpack('<4sIII', data[:16]) != (b'HRAR', 1, expected[0], len(data)-16):
        raise ValueError(f'{path}: header/signature does not match generated firmware assets')
    table = source.split('static const SpriteInfo spriteInfo[ASSET_COUNT] = {', 1)[1].split('};', 1)[0]
    rows = re.findall(r'\{\w+, (\d+), (\d+), \d+, \d+, (\d+)u, (\d+)u\}, // (\S+)', table)
    count = 0
    for w, h, offset, checksum, name in rows:
        offset, checksum = int(offset), int(checksum)
        if not offset:
            continue
        size = int(w)*int(h)
        if offset < 16 or offset+size > len(data):
            raise ValueError(f'{name}: invalid payload bounds')
        value = 2166136261
        for byte in data[offset:offset+size]:
            if byte >= 64:
                raise ValueError(f'{name}: invalid palette index')
            value = ((value ^ byte)*16777619) & 0xffffffff
        if value != checksum:
            raise ValueError(f'{name}: corrupt sprite payload')
        count += 1
    if not count:
        raise ValueError('No streamed sprites found in generated header')
    return data, count


def install(card_root, pack=PACK, header=HEADER):
    data, count = validate(pack, header)  # Validate before changing the destination.
    card_root = card_root.resolve(strict=True)
    if not card_root.is_dir() or card_root == Path('/'):
        raise ValueError('Select the SD card root directory')
    directory = card_root/'hollowroad'
    if directory.is_symlink():
        raise ValueError('Refusing a linked hollowroad directory')
    directory.mkdir(exist_ok=True)
    destination = directory/'equipment.pak'
    if destination.is_symlink():
        raise ValueError('Refusing a linked artwork pack')
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=directory, prefix='.equipment-', suffix='.tmp', delete=False) as file:
            temporary = Path(file.name)
            file.write(data)
            file.flush()
            os.fsync(file.fileno())
        validate(temporary, header)
        os.replace(temporary, destination)
        temporary = None
        fd = os.open(directory, os.O_RDONLY)
        try:
            os.fsync(fd)
        finally:
            os.close(fd)
        validate(destination, header)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
    return destination, count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('check', 'install'))
    parser.add_argument('--card-root', type=Path, help='Mounted SD root, not its hollowroad directory')
    args = parser.parse_args()
    try:
        if args.action == 'install':
            if args.card_root is None or not args.card_root.is_mount():
                parser.error('install requires --card-root pointing to a mounted SD card')
            path, count = install(args.card_root)
            print(f'Installed and verified {count} sprites: {path}; saves untouched. Safely eject the card.')
        else:
            path = args.card_root/'hollowroad/equipment.pak' if args.card_root else PACK
            data, count = validate(path)
            print(f'PASS: {path}: {len(data)} bytes, {count} checked sprites, matches generated firmware assets')
    except (OSError, ValueError) as error:
        parser.exit(1, f'SD artwork: {error}\n')


if __name__ == '__main__':
    main()
