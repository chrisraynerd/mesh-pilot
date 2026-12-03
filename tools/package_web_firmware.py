"""Package clean CI images for ESP Web Tools; never reads a connected device.

Use the three .bin files from each successful GitHub Actions board artifact.
Requires esptool 5.x. Publish the entire immutable version directory together.
"""
import argparse, hashlib, json, shutil, struct, subprocess, sys, tempfile, zipfile
from pathlib import Path

BOARDS = ('e32r28t', 'esp32_035')
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def package(inputs, boot_app, output, version):
    if not version or any(c not in '0123456789.' for c in version):
        raise ValueError('Use a numeric release version')
    root = output / ('v' + version)
    if root.exists(): raise ValueError('Immutable release directory already exists')
    root.mkdir(parents=True)
    repo = Path(__file__).resolve().parents[1]
    try:
        for board in BOARDS:
            source, dest = inputs / board, root / board
            dest.mkdir()
            parts = [('bootloader.bin', 0x1000), ('partitions.bin', 0x8000), ('boot_app0.bin', 0xe000), ('firmware.bin', 0x10000)]
            for name, offset in parts:
                shutil.copyfile(boot_app if name == 'boot_app0.bin' else source / name, dest / name)
            assert 0 < (dest/'bootloader.bin').stat().st_size <= 0x7000
            assert (dest/'partitions.bin').stat().st_size <= 0x1000
            assert (dest/'boot_app0.bin').stat().st_size <= 0x2000
            assert 0 < (dest/'firmware.bin').stat().st_size <= 0x300000
            raw = (dest/'partitions.bin').read_bytes()
            entries = {}
            for i in range(0, len(raw), 32):
                if raw[i:i+2] != b'\xaa\x50': break
                magic, kind, subtype, offset, size, label, flags = struct.unpack('<HBBII16sI', raw[i:i+32])
                entries[label.rstrip(b'\0').decode()] = (offset, size)
            assert entries['nvs'] == (0x9000,0x5000) and entries['app0'] == (0x10000,0x300000)
            assert entries['spiffs'] == (0x310000,0xe0000)
            # esptool patches the bootloader flash header and digest. Split the
            # result again: a merged image would overwrite NVS with padding.
            with tempfile.TemporaryDirectory() as td:
                merged = Path(td)/'temporary.bin'
                command = [sys.executable,'-m','esptool','--chip','esp32','merge-bin','-o',str(merged),'--flash-mode','dio','--flash-freq','80m','--flash-size','4MB']
                for name, offset in parts: command += [hex(offset), str(dest/name)]
                subprocess.run(command,check=True,stdout=subprocess.DEVNULL)
                data = merged.read_bytes()
                for name, offset in parts:
                    image = dest/name
                    patched = data[offset:offset+image.stat().st_size]
                    if name != 'bootloader.bin': assert patched == image.read_bytes()
                    image.write_bytes(patched)
            header=(dest/'bootloader.bin').read_bytes()[:4]
            assert header[0] == 0xe9 and header[2] == 2 and header[3] == 0x2f
            assert sha(dest/'firmware.bin') == sha(source/'firmware.bin')
            for mode, selected in [('install',parts),('update',[parts[-1]])]:
                manifest = dict(name='Mesh Pilot',version=version,new_install_prompt_erase=True,new_install_improv_wait_time=0,
                    builds=[dict(chipFamily='ESP32',parts=[dict(path=name,offset=offset) for name,offset in selected])])
                (dest/(mode+'.json')).write_text(json.dumps(manifest,indent=2)+'\n')
            for name in ('LICENSE','THIRD_PARTY.md','QUICK-START.md'): shutil.copyfile(repo/name,dest/name)
            (dest/'INSTALL.txt').write_text(f'Mesh Pilot {version} / {board}\nSource: https://github.com/chrisraynerd/mesh-pilot/tree/v{version}\n\nUpdate an existing Mesh Pilot install (same board/partition layout):\npython -m esptool --chip esp32 --port YOUR_PORT write-flash 0x10000 firmware.bin\n\nFirst installation (replaces other display software):\npython -m esptool --chip esp32 --port YOUR_PORT write-flash 0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin\n\nNo whole-device image or saved data is included. Normal updates keep NVS and\nmessage storage. Do not erase flash when updating. Replacing other software\nmay require a deliberate full erase first; that deletes its settings and data.\nKeep your Heltec on MeshCore companion firmware: these images are for the\ndisplay only. Close serial terminals before opening the browser installer.\n')
            files=sorted(p for p in dest.iterdir() if p.is_file())
            (dest/'SHA256SUMS.txt').write_text(''.join(f'{sha(p)}  {p.name}\n' for p in files))
            with zipfile.ZipFile(root/(f'mesh-pilot-{version}-{board}.zip'),'w',zipfile.ZIP_DEFLATED) as z:
                for p in sorted(dest.iterdir()): z.write(p,p.name)
        (root/'SHA256SUMS.txt').write_text(''.join(f'{sha(p)}  {p.name}\n' for p in sorted(root.glob('*.zip'))))
    except BaseException:
        # Leave an incomplete directory for inspection; never publish it.
        raise
    print('Packaged verified split images:',root)

if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--inputs',type=Path,required=True);p.add_argument('--boot-app',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);p.add_argument('--version',required=True)
    a=p.parse_args();package(a.inputs,a.boot_app,a.output,a.version)
