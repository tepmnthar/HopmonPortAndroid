"""Test an isolated Windows build with the game replay and optional frame reference."""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory

BASE = Path(__file__).resolve().parents[1]
BUILD = BASE / 'build'
REPLAY = BASE / 'tests/fixtures/level01.txt'
FRAMES = set("""
    ascending clear curtain ending hud level16 level30 level31 level45 logo paused preview28
    resized restored select start step1160 step3000 step6000 step632 title turned
""".split())


def stage(source, folder, archive):
    """Never modify a developer's installation or the reference build."""
    folder.mkdir()
    exe = folder / source.name
    shutil.copyfile(source, exe)
    for name in ('SDL3.dll', 'libEGL.dll', 'libGLESv2.dll'):
        dll = source.parent / name
        if dll.exists():
            shutil.copyfile(dll, folder / name)
    if archive:
        command = [exe, '--data', archive, '--import-only']
        result = subprocess.run(command, cwd=folder, capture_output=True, timeout=45)
        assert result.returncode == 0, (command, result.returncode, result.stderr)
    else:
        installed = BUILD / 'HopmonData'
        if not installed.is_dir():
            raise SystemExit('Provide --data <original.zip> or import resources into build/HopmonData.')
        shutil.copytree(installed, folder / 'HopmonData')
    return exe


def capture(exe, folder, mode, width, height, baseline=False):
    folder.mkdir()
    command = [exe, '--check', '--replay', REPLAY, '--display', mode, '--size', f'{width}x{height}']
    result = subprocess.run(command, cwd=folder, capture_output=True, timeout=60)
    assert result.returncode == 0, (command, result.returncode, result.stderr)
    images = folder / 'verification'
    log = (images / 'results.txt').read_text()
    assert 'cleared=1' in log and '45 stages rendered' in log and 'resize and restore OK' in log, log
    frames = {p.stem for p in images.glob('*.bmp')}
    if baseline and frames == FRAMES - {"hud"}:
        return images  # The first port baseline predates the standalone HUD frame.
    assert frames == FRAMES, (exe, mode, 'unexpected or missing frames', frames ^ FRAMES)
    return images


def compare(exe, reference, root):
    for mode in ('auto', 'original', '4:3', '16:9', '1:1'):
        with TemporaryDirectory(dir=root) as tmp:
            actual = capture(exe, Path(tmp) / 'actual', mode, 1200, 720)
            expected = capture(reference, Path(tmp) / 'reference', mode, 1200, 720, baseline=True)
            pairs = list(expected.glob('*.bmp'))
            changes = [p.name for p in pairs if p.read_bytes() != (actual / p.name).read_bytes()]
            assert not changes, (mode, 'frame mismatches', changes)
            print(mode, f'matched all {len(pairs)} reference frames', flush=True)


def bitmap(path):
    data = path.read_bytes()
    offset = struct.unpack_from('<I', data, 10)[0]
    w, h, planes, bits = struct.unpack_from('<iiHH', data, 18)
    assert (planes, bits) == (1, 32)
    # The rows are bottom-up. Ignore backbuffer alpha when checking placement.
    pixels = bytearray(data[offset:])
    pixels[3::4] = bytes(w*h)
    return [pixels[y*4*w:(y+1)*4*w] for y in range(h)]


def bounds(path, width, height, w, h):
    img = bitmap(path)
    assert len(img) == height and len(img[0]) == width*4, path
    x, y = (width-w)//2, (height-h)//2
    for i, row in enumerate(img):
        if y <= i < y+h:
            assert not any(row[:x*4]) and not any(row[(x+w)*4:]), (path, i)
            # Background fills both edges on the title and logo screens.
            assert any(row[x*4:x*4+4]) and any(row[(x+w-1)*4:(x+w)*4]), (path, i)
        else:
            assert not any(row), (path, i)


def center(path):
    rows = bitmap(path/'start.bmp')
    x, y = len(rows[0])//8, len(rows)//2
    return b''.join(row[(x-160)*4:(x+160)*4] for row in rows[y-140:y+140])


def check_geometry(exe, root):
    def run(label, mode, width, height, w, h, resized):
        result = capture(exe, root / label, mode, width, height)
        assert (result/'hud.bmp').read_bytes() != (result/'start.bmp').read_bytes()
        bounds(result/'logo.bmp', width, height, w, h)
        bounds(result/'resized.bmp', 560, 560, *resized)
        assert (result/'restored.bmp').read_bytes() == (result/'title.bmp').read_bytes()
        print(mode, f'{width}x{height} -> {w}x{h}', 'OK', flush=True)
        return result

    classic = run('classic', '4:3', 640,480,640,480,(560,420))
    square = run('square', '1:1', 640,640,640,640,(560,560))
    wide = run('wide', '16:9', 960,540,960,540,(560,315))
    auto = run('auto', 'auto', 960,480,960,480,(560,560))

    # The original scene must survive inside the wider/taller view at the same scale.
    reference = center(classic)
    for target in (square, auto):
        diff = sum(a != b for a,b in zip(reference, center(target)))
        assert diff < len(reference)*.001, (target, diff)

    # Compare two sizes of the same render target. Drivers may round texture samples
    # slightly differently on a window backbuffer and on a texture-backed framebuffer.
    native = run('native', 'original', 640,480,640,480,(560,420))
    original = run('original', 'original', 1440,960,1280,960,(560,420))
    for name in ('title', 'select', 'start', 'step3000', 'ending'):
        raw = bitmap(native/(name+'.bmp'))
        baseline = bitmap(classic/(name+'.bmp'))
        assert sum(a!=b for a,b in zip(b''.join(raw),b''.join(baseline))) < 640*480*.001, name
        enlarged = bitmap(original/(name+'.bmp'))
        for y, row in enumerate(raw):
            expected = b''.join(row[i:i+4]*2 for i in range(0,len(row),4))
            assert expected == enlarged[2*y][320:-320] == enlarged[2*y+1][320:-320], (name, y)
    adaptive = run('adaptive', 'auto', 960,540,960,540,(560,560))
    for name in ('title','start','preview28','paused','turned','curtain','ending'):
        assert (adaptive/(name+'.bmp')).read_bytes() == (wide/(name+'.bmp')).read_bytes(), name

    for mode, width, height, w, h, resized in (
        ('1:1', 960,540,540,540,(560,560)),
        ('4:3', 960,540,720,540,(560,420)),
        ('16:9', 720,720,720,405,(560,315)),
        ('original', 400,300,400,300,(560,420)),
        ('auto', 540,960,540,960,(560,560)),
    ):
        with TemporaryDirectory(dir=root) as tmp:
            run(Path(tmp)/'out', mode, width, height, w, h, resized)
    for opts in (['--display','2:1'], ['--size','640x0'], ['--size','640x480oops']):
        proc = subprocess.run([exe,'--check',*opts], cwd=root, capture_output=True, timeout=10)
        assert proc.returncode == 1 and opts[0].encode() in proc.stderr


def main():
    if not __debug__:
        raise SystemExit('Run without Python optimization so all assertions are enabled.')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, default=BUILD/'HopmonCheck.exe')
    parser.add_argument('--reference-exe', type=Path, help='Earlier port build supporting --check')
    parser.add_argument('--data', type=Path, help='Original game ZIP for a clean import')
    parser.add_argument('--gles', action='store_true', help='Use ANGLE with a Windows GLES build')
    args = parser.parse_args()
    if args.gles:
        os.environ['SDL_OPENGL_ES_DRIVER'] = '1'
    BUILD.mkdir(exist_ok=True)
    archive = args.data.resolve(strict=True) if args.data else None
    with TemporaryDirectory(dir=BUILD, prefix='display-') as tmp:
        root = Path(tmp)
        exe = stage(args.exe.resolve(strict=True), root/'current', archive)
        if args.reference_exe:
            ref = stage(args.reference_exe.resolve(strict=True), root/'baseline', archive)
            compare(exe, ref, root)
        check_geometry(exe, root)
    print('Display checks passed')


if __name__ == '__main__':
    main()
