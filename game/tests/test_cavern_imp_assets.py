"""Validate packed art and exercise the actual cave renderer in isolated host storage."""
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / 'assets/woodland'


class CavernImpTests(unittest.TestCase):
    def test_export_contract(self):
        assets = json.loads((PACK / 'assets.json').read_text())['assets']
        index = json.loads((PACK / 'rgb565/index.json').read_text())['assets']
        palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / 'palette.json').read_text())['colors']]
        frames = set()
        for direction in ('north', 'east', 'south', 'west'):
            for state in ('idle', 'walk', 'attack'):
                name = f'cavern_imp_{direction}_{state}'
                meta = assets[name]
                self.assertEqual(meta['size'], [32, 32])
                self.assertEqual(meta['pivot'], [16, 30])
                data = (PACK / 'rgb565' / index[name]['file']).read_bytes()
                self.assertEqual(len(data), 1024)
                self.assertLess(max(data), 64)
                with Image.open(PACK / meta['file']) as image:
                    self.assertEqual(list(image.getdata()), [palette[i] + (255 if i else 0,) for i in data])
                    left, top, right, bottom = image.getchannel('A').getbbox()
                    self.assertGreaterEqual(left, 1)
                    self.assertGreaterEqual(top, 1)
                    self.assertLessEqual(right, 31)
                    self.assertEqual(bottom, 30)
                frames.add(data)
        self.assertEqual(len(frames), 12)

    def test_cave_runtime_and_preview(self):
        with tempfile.TemporaryDirectory(prefix='cavern-imp-') as directory:
            folder = Path(directory)
            binary = folder / 'runtime'
            subprocess.run(['g++', '-std=c++17', '-O2', str(ROOT / 'tests/test_cavern_imp_runtime.cpp'), '-o', str(binary)], check=True)
            subprocess.run([str(binary), str(folder / 'output')], check=True)
            board = Image.new('RGB', (960, 405))
            for direction in range(4):
                for pose in range(3):
                    with Image.open(folder / 'output' / f'imp_{direction}_{pose}.ppm') as view:
                        board.paste(view, (direction * 240, pose * 135))
            board.save(PACK / 'previews/cavern_imp_ingame.png')


if __name__ == '__main__':
    unittest.main()
