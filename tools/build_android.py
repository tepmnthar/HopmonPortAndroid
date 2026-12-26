"""Build the ARM64 test APK directly with the Android SDK. No Maven downloads."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile

from android_env import java_home, java_tool, repo, sdk, work

sdl_archive = next((repo/'third_party').glob('SDL3-*.tar.gz'))
sdl_id = hashlib.sha256(sdl_archive.read_bytes()).hexdigest()[:10]
ndk = sdk / "ndk/28.2.13676358"
cm = sdk / "cmake/3.22.1/bin"
bt = sdk / "build-tools/36.0.0"
platform = sdk / "platforms/android-36/android.jar"
llvm = ndk / "toolchains/llvm/prebuilt/windows-x86_64"
stage = work / "stage"
native = work / "native/arm64"
sdl = native / "deps" / f"sdl-{sdl_id}"
java = java_tool('java')
android = repo / "android/app/src/main"
out = repo / "build/android"
abi = "arm64-v8a"
app_id = "org.hopmon.port.test"
metadata = json.loads((repo/'version.json').read_text(encoding='utf-8'))
version = metadata['version']
version_code = str(metadata['androidVersionCode'])
apk_name = f"Hopmon-Android-{version}-arm64-test.apk"


def run(*args, cwd=work, **kw):
    return subprocess.run([str(a) for a in args], cwd=cwd, check=True, **kw)


def setup():
    if java_home:
        os.environ['JAVA_HOME'] = str(java.parent.parent)
    if not str(work).isascii():
        raise SystemExit("Use an ASCII HOPMON_BUILD_ROOT for CMake and Ninja")
    for name, dest in dict(TMP='tmp',TEMP='tmp',TMPDIR='tmp',HOME='home',
                           GRADLE_USER_HOME='gradle',ANDROID_USER_HOME='android-home',
                           ANDROID_EMULATOR_HOME='android-home',ANDROID_AVD_HOME='avd',
                           XDG_CACHE_HOME='cache',CCACHE_DIR='ccache').items():
        (work/dest).mkdir(parents=True, exist_ok=True)
        os.environ[name] = str(work/dest)
    os.environ.update(ANDROID_HOME=str(sdk),ANDROID_SDK_ROOT=str(sdk),
                      USERPROFILE=str(work/'home'),
                      ANDROID_SDK_HOME=str(work/'home'),
                      JAVA_TOOL_OPTIONS=f'-Djava.io.tmpdir="{work/"tmp"}" -Duser.home="{work/"home"}" -Dfile.encoding=UTF-8')
    tempfile.tempdir = str(work/'tmp')
    for dep in (java,cm/'ninja.exe',platform,bt/'aapt2.exe',ndk/'source.properties',sdl_archive):
        if not dep.is_file():
            raise SystemExit(f"Required file missing: {dep}")
    print(f"SDK {sdk}\nJava {java}\nSDL {sdl_archive.name}\nTemporary files {tempfile.tempdir}",flush=True)


def build_native():
    # Keep generated paths ASCII on Windows. No original game assets are mirrored.
    sources = [sdl_archive,repo/'android/CMakeLists.txt', repo/'CMakeLists.txt', repo/'version.json']
    sources.extend(p for p in (repo/'src').rglob('*') if p.suffix in ('.hpp','.h','.cpp','.inc'))
    sources.extend((repo/'third_party/miniz').glob('*.h'))
    sources.append(repo/'third_party/miniz/miniz.c')
    for path in sources:
        target = stage/path.relative_to(repo)
        target.parent.mkdir(parents=True,exist_ok=True)
        if not target.exists() or target.read_bytes()!=path.read_bytes():
            shutil.copyfile(path,target)
    run(cm/'cmake.exe','-G','Ninja','-S',stage/'android','-B',native,
        f'-DCMAKE_MAKE_PROGRAM={cm/"ninja.exe"}',
        f'-DCMAKE_TOOLCHAIN_FILE={ndk/"build/cmake/android.toolchain.cmake"}',
        '-DCMAKE_BUILD_TYPE=Release','-DANDROID_PLATFORM=android-26',f'-DANDROID_ABI={abi}',
        '-DANDROID_STL=c++_shared','-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON')
    target = 'SDL3-shared' if '--sdl-only' in sys.argv else 'main'
    run(cm/'cmake.exe','--build',native,'--parallel','6','--target',target)


def build_apk(tmp):
    # AGP normally injects these values from app/build.gradle.
    manifest = tmp/'AndroidManifest.xml'
    text = (android/'AndroidManifest.xml').read_text(encoding='utf-8')
    text = text.replace('${applicationId}', app_id).replace('${appLabel}', 'Hopmon Test')
    manifest.write_text(text.replace('<manifest ', f'<manifest package="{app_id}" ',1),encoding='utf-8')
    gen = tmp/'gen'
    classes = tmp/'classes'
    gen.mkdir()
    classes.mkdir()
    # AAPT2 may interpret non-ASCII Windows paths using the active code page.
    shutil.copytree(android/'res',tmp/'res')
    shutil.copytree(repo/'third_party/licenses/raw',tmp/'res/raw')
    shutil.copytree(android.parent/'debug/res',tmp/'res',dirs_exist_ok=True)
    shutil.copytree(android/'java',tmp/'java')
    run(bt/'aapt2.exe','compile','--dir',tmp/'res','-o',tmp/'resources.zip')
    unsigned = tmp/'unsigned.apk'
    run(bt/'aapt2.exe','link','-I',platform,'--manifest',manifest,
        '--java',gen,'--custom-package','org.hopmon.port','--min-sdk-version','26','--target-sdk-version','35',
        '--version-code',version_code,'--version-name',version+'-test','-o',unsigned,tmp/'resources.zip')
    roots = (gen,tmp/'java',sdl/'android-project/app/src/main/java')
    files = [p for folder in roots for p in folder.rglob('*.java')]
    listing = tmp/'javac.txt'
    listing.write_text('\n'.join('"'+p.as_posix()+'"' for p in files),encoding='utf-8')
    run(java_tool('javac'),'-encoding','UTF-8','--release','17',
        '-classpath',str(platform)+os.pathsep+str(bt/'core-lambda-stubs.jar'),
        '-d',classes,'@'+str(listing))
    with zipfile.ZipFile(tmp/'classes.jar','w') as jar:
        for item in classes.rglob('*.class'):
            jar.write(item,item.relative_to(classes).as_posix())
    run(java,'-cp',bt/'lib/d8.jar','com.android.tools.r8.D8','--min-api','26',
        '--lib',platform,'--output',tmp,tmp/'classes.jar')
    with zipfile.ZipFile(unsigned,'a') as apk:
        apk.write(tmp/'classes.dex','classes.dex',zipfile.ZIP_DEFLATED)
        for lib in (native/'libmain.so',native/'sdl/libSDL3.so',
                    llvm/'sysroot/usr/lib/aarch64-linux-android/libc++_shared.so'):
            stripped = tmp/lib.name
            run(llvm/'bin/llvm-strip.exe','--strip-unneeded','-o',stripped,lib)
            apk.write(stripped,f'lib/{abi}/{lib.name}',zipfile.ZIP_STORED)
    run(bt/'zipalign.exe','-P','16','-f','4',unsigned,tmp/'aligned.apk')
    # Local test identity only. Never package the key in the project or the APK.
    key = work/'android-home/hopmon-test.p12'
    if not key.exists():
        run(java_tool('keytool'),'-genkeypair','-alias','androiddebugkey','-keyalg','RSA',
            '-keysize','2048','-validity','10000','-keystore',key,'-storetype','PKCS12',
            '-storepass','android','-keypass','android','-dname','CN=Hopmon Android Test')
    signer = [java,'-jar',bt/'lib/apksigner.jar']
    signed = tmp/apk_name
    run(*signer,'sign','--ks',key,'--ks-pass','pass:android','--out',signed,tmp/'aligned.apk')
    run(*signer,'verify','--verbose',signed)
    run(bt/'zipalign.exe','-c','-P','16','4',signed)
    with zipfile.ZipFile(signed) as apk:
        assert apk.testzip() is None
        assert all(n.startswith(('res/','META-INF/','lib/arm64-v8a/')) or n in
                   ('AndroidManifest.xml','resources.arsc','classes.dex') for n in apk.namelist())
    out.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(signed,out/signed.name)
    print(signed.name, signed.stat().st_size,hashlib.sha256(signed.read_bytes()).hexdigest())


if __name__=='__main__':
    setup()
    if '--devices' in sys.argv:
        run(sdk/'platform-tools/adb.exe','devices','-l')
    else:
        build_native()
        if not set(sys.argv).intersection({'--sdl-only','--native'}):
            with tempfile.TemporaryDirectory(dir=work/'tmp',prefix='apk-') as temp:
                build_apk(Path(temp))
