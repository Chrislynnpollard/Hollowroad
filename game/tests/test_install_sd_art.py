import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from install_sd_art import PACK, validate, install

with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    (root/'hollowroad').mkdir()
    save = root/'hollowroad/chunk_0.bin'
    save.write_bytes(b'keep saved world')
    dest, count = install(root)
    assert count > 0 and dest.read_bytes() == PACK.read_bytes()
    bad = root/'bad.pak'
    data = bytearray(PACK.read_bytes()); data[-1] ^= 1; bad.write_bytes(data)
    try:
        install(root, bad)
        raise AssertionError('corruption accepted')
    except ValueError:
        pass
    assert dest.read_bytes() == PACK.read_bytes() and save.read_bytes() == b'keep saved world'
    data = bytearray(PACK.read_bytes()); data[8] ^= 1; bad.write_bytes(data)
    try:
        validate(bad)
        raise AssertionError('wrong pack accepted')
    except ValueError:
        pass
    dest.unlink(); dest.symlink_to(save)
    try:
        install(root)
        raise AssertionError('symlink accepted')
    except ValueError:
        pass
    assert save.read_bytes() == b'keep saved world'
print('PASS: checked install, corrupt/mismatched rejection, original pack and saves preserved, symlink guard')
