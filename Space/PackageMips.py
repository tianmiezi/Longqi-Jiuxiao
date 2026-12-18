"""Check every measured top mip against Android IoStore bytes inside the delivered APK."""
from pathlib import Path
import argparse, hashlib, json, shutil, struct, subprocess, tempfile, zipfile
from CheckGlobals import Region
from Compare import root, save
from Report import sha
from Headroom import load


def extract(source, folder, ue, output, tag):
    wanted = 'WildCape/Content/Paks/WildCape-Android_ASTC'
    with source.open('rb') as stream, zipfile.ZipFile(stream) as apk:
        obb = apk.getinfo('assets/main.obb.png')
        assert obb.compress_type == zipfile.ZIP_STORED
        stream.seek(obb.header_offset)
        header = stream.read(30)
        assert header[:4] == b'PK\x03\x04'
        start = stream.tell() + sum(struct.unpack_from('<HH', header, 26))
        with zipfile.ZipFile(Region(stream, start, obb.file_size)) as files:
            for ext in ('.utoc', '.ucas'):
                with files.open(wanted+ext) as src, (folder/('App'+ext)).open('wb') as dest:
                    shutil.copyfileobj(src, dest, length=4*1024*1024)
    target = folder/'Unpacked'
    target.mkdir()
    check = subprocess.run([str(ue), str(folder/'App.utoc'), '-Extract', str(target),
        '-Filter=*/T_*.uasset', '-abslog='+str(root/'Trace'/('MipCheck-'+tag+'.log')),
        '-Unattended','-NoCrashDialog'], cwd=folder, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, timeout=180, creationflags=subprocess.CREATE_NO_WINDOW)
    (output/'MipExtract.txt').write_bytes(check.stdout)
    assert check.returncode == 0, check.stdout[-480:]
    return target


def first_mip(path):
    with path.open('rb') as stream:
        h = stream.read(512)
        at = h.index(b'PF_')
        w, height, depth, num = struct.unpack_from('<4I', h, at-16)
        fmt = h[at:at+num-1].decode('ascii')
        assert 0 < w <= 8192 and 0 < height <= 8192 and depth==1
        assert fmt in ('PF_ASTC_4x4','PF_B8G8R8A8')
        size = (w*height*4 if fmt=='PF_B8G8R8A8' else ((w+3)//4)*((height+3)//4)*16)
        stream.seek(at+num+12)
        payload = stream.read(size)
        assert len(payload)==size and struct.unpack('<3I', stream.read(12)) == (w,height,1)
        return w,height,fmt,size,hashlib.sha256(payload).hexdigest()


def main():
    p=argparse.ArgumentParser()
    p.add_argument('tag')
    p.add_argument('--ue',type=Path,default=Path('E:/DVR/UE57/Engine/Binaries/Win64/UnrealPak.exe'))
    a=p.parse_args()
    release=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    assert a.tag.isalnum() and a.tag==release['tag']
    proofs=root/'Analysis'/a.tag
    installed=json.loads((root/'Proof'/a.tag/'Installed.json').read_text('utf-8-sig'))
    package=root/'Delivery'/release['apk']
    stamp=sha(package).lower()
    assert stamp==release['sha256'].lower()==installed['sha256'].lower()
    expected={r['texture']:r['Android_mip0_sha256'] for r in load(proofs/'TextureAudit.csv')}
    expected.update({r['atlas']:r['android_mip0_sha256'] for r in load(proofs/'AtlasQuality.csv')})
    active=load(proofs/'RuntimeTextures.csv')
    assert len(active)==len(expected)==48
    audit=[]
    with tempfile.TemporaryDirectory(dir=root/'Cache/Temp',prefix='MipCheck-') as temp:
        folder=extract(package,Path(temp),a.ue,proofs,a.tag)
        for r in active:
            rel=r['asset'].split('.',1)[0].removeprefix('/Game/')
            key=Path(rel).name
            candidates=list(folder.rglob(key+'.uexp'))
            assert len(candidates)==1 and candidates[0].as_posix().endswith('/'+rel+'.uexp'), (key,candidates)
            w,h,fmt,size,digest=first_mip(candidates[0])
            assert (w,h,fmt)==(int(r['width']),int(r['height']),'PF_'+r['format']),key
            assert r['bias']=='0' and r['mips']==r['resident'] and int(r['mips'])>=1,key
            assert digest==expected.pop(key),key
            audit.append([key,w,h,r['mips'],fmt,size,digest,stamp])
    assert not expected
    save(proofs,'PackageMips.csv','texture width height resident_mips format mip0_bytes mip0_sha256 apk_sha256'.split(),audit)
    print('Matched in the installed release:', len(audit),'textures,',sum(r[5] for r in audit),'bytes in top mips')


if __name__=='__main__':
    main()
