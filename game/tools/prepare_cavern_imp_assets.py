#!/usr/bin/env python3
"""Export the source-backed cavern imp atlas into the shared woodland palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / 'assets/woodland'
DIRECTIONS = ('north', 'east', 'south', 'west')
STATES = ('idle', 'walk', 'attack')


def main():
    source = Image.open(PACK / 'source/cavern_imp_source.png').convert('RGBA')
    manifest = json.loads((PACK / 'assets.json').read_text())
    index = json.loads((PACK / 'rgb565/index.json').read_text())
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / 'palette.json').read_text())['colors']]
    cells = []
    for row in range(3):
        for col in range(4):
            cell = source.crop((col*source.width//4, row*source.height//3,
                                (col+1)*source.width//4, (row+1)*source.height//3))
            cell.putalpha(cell.getchannel('A').point(lambda a: 255 if a >= 128 else 0))
            bounds = cell.getbbox()
            if bounds is None:
                raise ValueError(f'Empty imp cell {col}, {row}')
            cells.append(cell.crop(bounds))
    # One scale for the entire animation prevents a wider attack shrinking its body.
    scale = min(28 / max(c.width for c in cells), 26 / max(c.height for c in cells))
    board = Image.new('RGBA', (128, 96), palette[36] + (255,))
    nearest = {}
    for n, cell in enumerate(cells):
        cell = cell.resize((round(cell.width*scale), round(cell.height*scale)), Image.Resampling.NEAREST)
        native = Image.new('RGBA', (32, 32))
        native.alpha_composite(cell, ((32-cell.width)//2, 30-cell.height))
        ids = []
        for r, g, b, a in native.getdata():
            key = (r, g, b)
            if not a:
                ids.append(0)
                continue
            if key not in nearest:
                nearest[key] = min(range(1, 64), key=lambda i: sum((v-c)**2 for v, c in zip(key, palette[i])))
            ids.append(nearest[key])
        native.putdata([palette[i] + (255 if i else 0,) for i in ids])
        direction, state = DIRECTIONS[n % 4], STATES[n // 4]
        name = f'cavern_imp_{direction}_{state}'
        native.save(PACK / 'sprites' / f'{name}.png')
        (PACK / 'rgb565' / f'{name}.idx8').write_bytes(bytes(ids))
        manifest['assets'][name] = dict(file=f'sprites/{name}.png', size=[32, 32],
            pivot=[16, 30], sort_mode='foot_y', kind='enemy', enemy='cavern_imp',
            direction=direction, state=state, source='source/cavern_imp_source.png')
        index['assets'][name] = dict(file=f'{name}.idx8', width=32, height=32, bytes=1024)
        board.alpha_composite(native, (n % 4 * 32, n // 4 * 32))
    (PACK / 'assets.json').write_text(json.dumps(manifest, indent=2) + '\n')
    (PACK / 'rgb565/index.json').write_text(json.dumps(index, indent=2) + '\n')
    board.save(PACK / 'previews/cavern_imp_native.png')
    board.resize((640, 480), Image.Resampling.NEAREST).save(PACK / 'previews/cavern_imp_5x.png')
    print('Exported 12 cavern imp frames at 32x32, pivot 16,30.')


if __name__ == '__main__':
    main()
