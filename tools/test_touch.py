"""Compile the unmodified Android touch sources against host-only framework stubs."""
import os
import subprocess
import tempfile

from android_env import java_tool, repo

src = repo / 'android/app/src/main/java/org/hopmon/port'
tests = repo / 'tests/android'
build = repo / 'build'
build.mkdir(exist_ok=True)

classes = (
    'Options', 'PadLayout', 'PadEditorView', 'PadInput', 'PadArt',
    'VirtualPadItem', 'VirtualPadButton', 'PadCross', 'VirtualPadView',
)
sources = [src / f'{name}.java' for name in classes]
sources.extend(sorted((tests / 'stubs').rglob('*.java')))
sources.append(tests / 'PadCheck.java')

with tempfile.TemporaryDirectory(dir=build) as folder:
    env = dict(os.environ, TEMP=folder, TMP=folder,
               JAVA_TOOL_OPTIONS=f'-Duser.home="{folder}" -Djava.io.tmpdir="{folder}"')
    subprocess.run([java_tool('javac'), '-encoding', 'UTF-8', '--release', '17',
                    '-d', folder, *sources], cwd=folder, env=env, check=True)
    subprocess.run([java_tool('java'), '-cp', folder, 'org.hopmon.port.PadCheck'],
                   cwd=folder, env=env, check=True)
