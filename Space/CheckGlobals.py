"""Check two OpenXR shader registrations inside the APK, not just in staging.

The outer APK and OBB are stored without compression by this project. Read
only the embedded PAK into a private temporary directory, naming it locally.
UE's own UnrealPak reads the inner (Oodle) compression. No game is launched.
"""
from pathlib import Path
from Report import sha
import hashlib, io, os, struct, subprocess, argparse, tempfile, zipfile, json
from Compare import root

class Region(io.RawIOBase):
    def __init__(self,p,base,size):
        self.src=p
        self.base=base
        self.length=size
        self.pos=0
    def readable(self):return True
    def seekable(self):return True
    def tell(self):return self.pos
    def seek(self,pos,whence=io.SEEK_SET):
        new=[0,self.pos,self.length][whence]+pos
        if new<0:raise OSError('Invalid region')
        self.pos=new
        return new
    def read(self,n=-1):
        self.src.seek(self.base+self.pos)
        remain=max(0,self.length-self.pos)
        block=self.src.read(remain if n<0 else min(n,remain))
        self.pos+=len(block)
        return block

def main():
    p=argparse.ArgumentParser()
    p.add_argument('apk',type=Path)
    p.add_argument('tag')
    p.add_argument('--inspect',action='store_true',help='Report missing names instead of treating them as a pass')
    p.add_argument('--ue',type=Path,default=Path('E:/DVR/UE57/Engine/Binaries/Win64/UnrealPak.exe'))
    a=p.parse_args()
    assert a.apk.is_file() and a.apk.suffix.lower()=='.apk' and a.tag.isalnum()
    out=root/'Analysis'/a.tag
    out.mkdir(exist_ok=True,parents=True)
    outlog=root/'Trace'/('GlobalCheck-'+a.tag+'.log')
    file='GlobalShaderCache-VULKAN_ES3_1_ANDROID.bin'
    with tempfile.TemporaryDirectory(dir=root/'Cache/Temp',prefix='GlobalCheck-') as tmp:
        stage=Path(tmp)
        local=stage/'App.pak'
        pakhash=hashlib.sha256()
        with a.apk.open('rb') as raw,zipfile.ZipFile(raw) as apk:
            o=apk.getinfo('assets/main.obb.png')
            assert o.compress_type==zipfile.ZIP_STORED
            raw.seek(o.header_offset)
            header=raw.read(30)
            assert header[:4]==b'PK\x03\x04'
            base=raw.tell()+sum(struct.unpack_from('<HH',header,26))
            with zipfile.ZipFile(Region(raw,base,o.file_size)) as arc:
                entry=arc.getinfo('WildCape/Content/Paks/WildCape-Android_ASTC.pak')
                assert 0<entry.file_size<3_000_000_000
                with arc.open(entry) as f, local.open('xb') as dest:
                    while chunk:=f.read(4*1024*1024):
                        pakhash.update(chunk)
                        dest.write(chunk)
                assert entry.file_size==local.stat().st_size
        dest=stage/'Out'
        dest.mkdir()
        cmd=[str(a.ue),str(local),'-Extract',str(dest),'-Filter=*'+file,'-abslog='+str(outlog),'-Unattended','-NoCrashDialog']
        check=subprocess.run(cmd,cwd=stage,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=90,creationflags=subprocess.CREATE_NO_WINDOW)
        (out/'Unpack.txt').write_bytes(check.stdout)
        assert check.returncode==0,check.stdout[-320:]
        results=list(dest.rglob(file))
        assert len(results)==1,check.stdout[-480:]
        shaders=results[0].read_bytes()
        assert len(shaders)>65536
        answer=dict(apk=a.apk.name,pak_sha256=pakhash.hexdigest(),shader_map_bytes=len(shaders),
                    shader_map_sha256=hashlib.sha256(shaders).hexdigest())
        names=['FPICOCubemapPS','FDisplayMappingPixelShader']
        for n in names:answer[n]=n.encode('ascii') in shaders
        answer['registered']=all(answer[n] for n in names)
        answer['apk_sha256']=sha(a.apk).lower()
        (out/'GlobalShaders.json').write_text(json.dumps(answer,indent=2)+'\n',encoding='utf-8')
        print(a.tag,answer['apk'],answer['shader_map_bytes'],'PICO shaders declared',answer['registered'],flush=True)
        if not a.inspect and not answer['registered']:raise RuntimeError('Required shader registrations are absent from the package')
if __name__=='__main__':main()
