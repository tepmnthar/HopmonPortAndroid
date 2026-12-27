"""Build the Windows distribution from an explicit allowlist."""
from pathlib import Path
import hashlib
import zipfile

base = Path(__file__).resolve().parents[1]
archive = base / 'Hopmon-SDL3-Windows-x64-engine-only.zip'
licenses = base / 'third_party/licenses/raw'
components = {'SDL3': 'sdl', 'SDL components': 'sdl_components',
              'HIDAPI': 'hidapi', 'yuv2rgb': 'yuv', 'miniz': 'miniz'}
notices = '\n\n'.join(f'{title}\n{"=" * len(title)}\n\n' +
                     (licenses / f'{key}_license.txt').read_text(encoding='utf-8').rstrip()
                     for title, key in components.items())
files = {
    'Hopmon-SDL3.exe': (base / 'build/Hopmon-SDL3.exe').read_bytes(),
    'SDL3.dll': (base / 'build/SDL3.dll').read_bytes(),
    'WINDOWS.txt': (base / 'WINDOWS.txt').read_text(encoding='utf-8').encode('utf-8-sig'),
    'THIRD-PARTY-NOTICES.txt': (notices + '\n').encode('utf-8'),
}
for name in ('Hopmon-SDL3.exe', 'SDL3.dll'):
    for root in {str(base), base.as_posix()}:
        for encoding in ('utf-8', 'utf-16le'):
            if root.encode(encoding).lower() in files[name].lower():
                raise SystemExit(f"Build path leaked into {name}")
with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
    for name, data in files.items():
        z.writestr(name, data)
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None and set(z.namelist()) == set(files)
    assert all(z.read(name) == data for name, data in files.items())
print(archive.name, len(files), archive.stat().st_size, hashlib.sha256(archive.read_bytes()).hexdigest())
