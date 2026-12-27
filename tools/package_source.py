"""Check the English source tree and package only portable project files."""
from pathlib import Path
import hashlib
import json
import re
import zipfile

root = Path(__file__).resolve().parents[1]
patterns = [
    '.gitattributes', '.gitignore', 'README.md', 'ANDROID.md', 'WINDOWS.txt', 'build-windows.cmd',
    'CMakeLists.txt', 'version.json', '.clang-format', 'docs/*.md', 'docs/regression.csv',
    'src/**/*.cpp', 'src/**/*.hpp', 'src/**/*.h', 'src/**/*.rc', 'src/**/*.ico', 'src/**/*.inc',
    'tests/CMakeLists.txt', 'tests/*.cpp', 'tests/*.hpp', 'tests/*.py', 'tests/android/**/*.java',
    'tests/fixtures/level01.txt',
    'third_party/miniz/miniz.h', 'third_party/miniz/miniz.c', 'third_party/SDL3-*.tar.gz',
    'third_party/licenses/raw/*_license.txt', 'third_party/README.md',
    'tools/*.py',
    'android/.gitignore', 'android/PLAY.md', 'android/CMakeLists.txt', 'android/settings.gradle',
    'android/gradle.properties', 'android/gradlew', 'android/gradlew.bat',
    'android/gradle/wrapper/gradle-wrapper.jar', 'android/gradle/wrapper/gradle-wrapper.properties',
    'android/app/build.gradle', 'android/app/src/main/AndroidManifest.xml',
    'android/app/src/main/java/org/hopmon/port/*.java', 'android/app/src/main/res/*/*.xml',
    'android/app/src/debug/res/xml/shortcuts.xml',
]
ui = {'android/app/src/main/res/values-zh/strings.xml',
      'android/app/src/main/res/values/language_names.xml'}
han = re.compile(r'[\u3400-\u4dbf\u4e00-\u9fff\uf900-\ufaff\U00020000-\U000323af]')
files = {}
for pattern in patterns:
    matches = list(root.glob(pattern))
    if not matches:
        raise SystemExit(f'Missing source: {pattern}')
    for path in matches:
        name = path.relative_to(root).as_posix()
        if path.is_symlink() or root not in path.resolve().parents or han.search(name):
            raise SystemExit(f'Unexpected source path: {name}')
        data = path.read_bytes()
        if path.suffix not in ('.jar', '.ico', '.gz'):
            for number, line in enumerate(data.decode('utf-8-sig').splitlines(), 1):
                if name not in ui and han.search(line):
                    raise SystemExit(f'Non-English text outside localized UI: {name}:{number}')
        files[name] = data
if not ui.issubset(files):
    raise SystemExit('Missing Android language resources')
version = json.loads((root/'version.json').read_text(encoding='utf-8'))['version']
archive = root/f'build/Hopmon-{version}-source.zip'
archive.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as out:
    for name in sorted(files):
        out.writestr(name, files[name])
with zipfile.ZipFile(archive) as out:
    assert out.testzip() is None and set(out.namelist()) == files.keys()
print(archive.name, len(files), 'files', hashlib.sha256(archive.read_bytes()).hexdigest())
