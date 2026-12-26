"""Exercise data import on an empty unpack of the exact delivery artifact."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, shutil, subprocess, sys, zipfile

base = Path(__file__).resolve().parent.parent
source = Path(sys.argv[1]).resolve()
release = base/'Hopmon-SDL3-Windows-x64-engine-only.zip'
raw = source.read_bytes()
assert hashlib.sha1(raw).hexdigest() == 'be9d5f02c37ff0b245b00041e3f8818902794b2f'
with TemporaryDirectory(dir=base/'build',prefix='import-') as tmp:
    folder=Path(tmp)
    install=folder/'Portable Caf\u00e9'
    with zipfile.ZipFile(release) as z:
        assert set(z.namelist())=={'Hopmon-SDL3.exe','SDL3.dll','THIRD-PARTY-NOTICES.txt','WINDOWS.txt'}
        notices = z.read('THIRD-PARTY-NOTICES.txt').decode('utf-8')
        for component in ('sdl', 'sdl_components', 'hidapi', 'yuv', 'miniz'):
            license_file = base / 'third_party/licenses/raw' / f'{component}_license.txt'
            assert license_file.read_text(encoding='utf-8').rstrip() in notices
        z.extractall(install)
    root=install/'HopmonData'
    def run(*args,success=True):
        exe='HopmonCheck.exe' if '--check' in args else 'Hopmon-SDL3.exe'
        p=subprocess.run([install/exe,*args],cwd=folder,capture_output=True,timeout=40)
        assert (p.returncode==0)==success,(args,p.returncode,p.stderr)
        return p.stderr
    run('--import-only',success=False)
    sample=folder/'Test \u03a9.zip'
    altered=bytearray(raw)
    altered[len(raw)//2]^=1
    sample.write_bytes(altered)
    assert b'SHA-1' in run('--data',sample,'--import-only',success=False)
    assert not root.exists() and not list(install.glob('HopmonData*'))
    sample.write_bytes(raw)
    run('--data',sample,'--import-only')
    assert len(list(root.iterdir()))==136
    assert {f.suffix for f in root.iterdir()}=={'.dib','.x','.map','.wav','.mid'}
    stamp=(root/'148.x').stat().st_mtime_ns
    run(sample,'--import-only')
    assert (root/'148.x').stat().st_mtime_ns==stamp
    sample.write_bytes(altered)
    run('--data',sample,'--import-only',success=False)
    assert (root/'148.x').stat().st_mtime_ns==stamp
    # No original ZIP in the install directory, no fallback to the source tree.
    run('--import-only')
    shutil.copyfile(base/'build/HopmonCheck.exe',install/'HopmonCheck.exe')
    run('--check','--replay',base/'tests/fixtures/level01.txt')
    print((folder/'verification/results.txt').read_text())
    assert 'cleared=1' in (folder/'verification/results.txt').read_text()
    def frames():
        return {p.name: hashlib.sha256(p.read_bytes()).digest()
                for p in (folder/'verification').glob('*.bmp')}
    before = frames()
    assert len(before) == 22, before.keys()
    (folder/'verification').rename(folder/'before-repair')
    target=root/'284.map'
    damaged=bytearray(target.read_bytes())
    damaged[3]^=1
    target.write_bytes(damaged)
    run('--import-only',success=False)
    run('-d',source,'--import-only')
    assert target.read_bytes()!=damaged
    assert next(install.glob('HopmonData.damaged-*')).joinpath('284.map').read_bytes()==damaged
    run('--import-only')
    run('--check', '--replay', base/'tests/fixtures/level01.txt')
    assert before == frames(), "Repair changed the rendered replay"
    print('Identical pre/post-repair captures:', len(before))
    print('Missing data, modified archive, valid import, re-import, offline reuse, corrupt data and repair OK')
assert source.read_bytes()==raw
