"""Local paths for the offline SDK build and the optional host-side Java tests."""
from pathlib import Path
import os
import shutil

repo = Path(__file__).resolve().parents[1]
local = repo / 'android/local.properties'
properties = {}
if local.is_file():
    for line in local.read_text(encoding='utf-8-sig').splitlines():
        key, sep, value = line.partition('=')
        if sep and key.strip() in ('sdk.dir', 'hopmon.buildRoot', 'hopmon.jdk'):
            properties[key.strip()] = value.strip().replace(r'\:', ':').replace('\\\\', '\\')


def directory(value):
    return (repo / 'android' / Path(value).expanduser()).resolve()


work = directory(os.environ.get('HOPMON_BUILD_ROOT') or properties.get('hopmon.buildRoot')
                 or repo / 'build/android-work')
sdk = directory(os.environ.get('ANDROID_HOME') or os.environ.get('ANDROID_SDK_ROOT')
                or properties.get('sdk.dir') or work / 'sdk')
java_home = os.environ.get('HOPMON_JDK') or properties.get('hopmon.jdk') or os.environ.get('JAVA_HOME')


def java_tool(name):
    exe = name + ('.exe' if os.name == 'nt' else '')
    path = directory(java_home) / 'bin' / exe if java_home else shutil.which(exe)
    if not path or not Path(path).is_file():
        raise SystemExit(f"Missing {exe}. Set JAVA_HOME or HOPMON_JDK to a JDK with Java 17 support.")
    return Path(path)
