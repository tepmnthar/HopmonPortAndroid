"""Check the packaged binary without installing it or needing original game data."""
import hashlib
from xml.etree import ElementTree as ET
import struct
import subprocess
import zipfile
from build_android import repo, version, version_code, android, setup, out, apk_name, bt, java, llvm, work, tempfile, Path

setup()
apk = out/apk_name
with tempfile.TemporaryDirectory(dir=work/'tmp',prefix='inspect-') as folder:
    def command(*args):
        return subprocess.check_output(args,cwd=folder,encoding='utf-8',errors='replace')

    # Avoid passing a non-ASCII directory to aapt.
    binary = Path(folder)/'hopmon.apk'
    binary.write_bytes(apk.read_bytes())
    print('SHA-256',hashlib.sha256(binary.read_bytes()).hexdigest())
    signature = command(java,'-jar',bt/'lib/apksigner.jar','verify','--verbose',binary)
    assert 'v2 scheme (APK Signature Scheme v2): true' in signature
    assert 'v3 scheme (APK Signature Scheme v3): true' in signature
    command(bt/'zipalign.exe','-c','-P','16','4',binary)
    desc = command(bt/'aapt.exe','dump','badging',binary.name)
    for field in (f"package: name='org.hopmon.port.test' versionCode='{version_code}' versionName='{version}-test'", "sdkVersion:'26'","targetSdkVersion:'35'",
                  "native-code: 'arm64-v8a'", "uses-gl-es: '0x30000'",
                  "launchable-activity: name='org.hopmon.port.LauncherActivity'"):
        assert field in desc,field
    assert 'uses-permission:' not in desc
    manifest=command(bt/'aapt.exe','dump','xmltree',binary.name,'AndroidManifest.xml')
    for key in ('android.app.shortcuts','GameActivity','PadEditorActivity','SettingsActivity',':game','org.hopmon.port.test.settings','Hopmon Test'):
        assert key in manifest,key
    shortcut=command(bt/'aapt.exe','dump','xmltree',binary.name,'res/xml/shortcuts.xml')
    assert 'org.hopmon.port.test' in shortcut and 'org.hopmon.port.SettingsActivity' in shortcut
    print('APK signature v2/v3, ZIP alignment, app identity, SDK and launcher OK')
    with zipfile.ZipFile(binary) as z:
        assert z.testzip() is None
        libs={'lib/arm64-v8a/'+name for name in ('libmain.so','libSDL3.so','libc++_shared.so')}
        assert {n for n in z.namelist() if n.startswith('lib/')}==libs
        licenses = {'res/raw/'+n+'_license.txt' for n in ('play','miniz','sdl','sdl_components','yuv','hidapi','llvm')}
        assert licenses.issubset(z.namelist())
        for name in z.namelist():
            assert name in libs or name in licenses or name in ('classes.dex','AndroidManifest.xml','resources.arsc',
                'res/drawable/icon.xml','res/mipmap-anydpi-v26/ic_launcher.xml','res/xml/shortcuts.xml','META-INF/MANIFEST.MF',
                'META-INF/ANDROIDD.SF','META-INF/ANDROIDD.RSA'), name
        for name in sorted(libs):
            elf=z.read(name)
            assert elf[:6]==b'\x7fELF\x02\x01' and struct.unpack_from('<H',elf,18)[0]==183
            offset=struct.unpack_from('<Q',elf,32)[0]
            size,count=struct.unpack_from('<HH',elf,54)
            align=[struct.unpack_from('<Q',elf,i+48)[0] for i in range(offset,offset+count*size,size)
                   if struct.unpack_from('<I',elf,i)[0]==1]
            assert align and min(align)>=16384,(name,align)
            print(name,'ARM64 load segment alignment',min(align))
        main=Path(folder)/'libmain.so'
        main.write_bytes(z.read('lib/arm64-v8a/libmain.so'))
        exported=command(llvm/'bin/llvm-readelf.exe','--dyn-syms','--wide',main)
        assert ' SDL_main' in exported and ' Java_org_hopmon_port_SettingsActivity_importZip' in exported
        dex=z.read('classes.dex')
        for cls in ('VirtualPadView','VirtualPadItem','VirtualPadButton','PadInput','PadArt','PadCross','PadLayout','PadEditorActivity','PadEditorView'):
            assert ('Lorg/hopmon/port/'+cls+';').encode() in dex,cls
        for entry in ('touch.size','zh-CN','https://oldgamesdownload.com/game/hopmon-t1z/',
                      'https://saitogames.com/hopmon/main.htm'):
            assert entry.encode() in dex,entry
        for name in licenses:
            assert z.read(name)==(repo/'third_party/licenses/raw'/Path(name).name).read_bytes()
        assert b'touchState\0' in main.read_bytes()
        keys = [{s.get('name') for s in ET.parse(android/'res'/lang/'strings.xml').getroot()}
                for lang in ('values','values-zh')]
        assert keys[0] == keys[1] and {'credits','language','touch','touch_enabled','touch_size','editor_title','editor_save','files','pause'} <= keys[0]
        assert not {'touch_square','touch_wide'} & keys[0]
        print(len(keys[0]),'paired English / Chinese strings, controls, links and notices OK')
        for method in ('importZip','displayMode','fireB','soundEnabled','playMusic',
                       'touchState','touchEnabled','showFps','showPause','pollAction','dataError'):
            assert method.encode()+b'\0' in dex,method
        print('SDL and JNI exports, Java method names and packaged file list OK')
