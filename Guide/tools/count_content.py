"""Audit the two release menus and read the packaged tree bank with UnrealPak.

The menu parser expects the Cabin27 layout used by these two releases. It is
not a generic C++ interpreter. A new layout needs a new audit.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'Space'))
from CheckGlobals import Region


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_locations(root):
    folder = root/'Source/WildCape'
    menu = (folder/'Cabin27.inl').read_text(encoding="utf-8-sig")
    cpp = (folder/'Cabin.cpp').read_text(encoding="utf-8-sig")
    header = (folder/'CabinLabels.h').read_text(encoding="utf-8-sig")
    enum = header.split("enum ERow",1)[1].split("{",1)[1].split("}",1)[0]
    labels = {}
    previous = -1
    for raw in re.sub(r'//[^\n]*','',enum).split(','):
        if not raw.strip():
            continue
        key,sep,num = raw.strip().partition('=')
        previous = int(num) if sep else previous+1
        labels[key.strip()] = previous

    def interval(begin, end):
        group = [key for key,ix in labels.items() if labels[begin]<=ix<=labels[end]]
        group.sort(key=labels.get)
        require(len(group)==labels[end]-labels[begin]+1, "Non-contiguous label range")
        return group

    def page(number):
        hit=re.findall(r"case\s+"+str(number)+r":\s*(title=Row::.*?)break;", menu, re.S)
        require(len(hit)==1,"Expected a single menu page")
        return hit[0]

    def buttons(number):
        raw = page(number)
        ids = re.findall(r"add\(Row::(\w+)\)",raw)
        for lo,hi in re.findall(r"for\(int k=Row::(\w+);k<=Row::(\w+);\+\+k\)add\(k\)",raw):
            ids.extend(interval(lo,hi))
        # The River fallback is compiled for non-Atlas variants.
        return [name for name in ids if name not in {
            "Journey","Return","Next27","WildSites27","Moon33","River"
        }]

    special = {name:int(index) for name,index in re.findall(
        r'case Row::(\w+):\s*LoadRoute\(TEXT\("World"\),(\d+)\)',cpp)}
    for start,lo,hi in [(0,'Peak','Space'),(7,'Reeds','Coral')]:
        require('id-Row::'+lo in cpp,'Missing base mapping')
        special.update({name:start+j for j,name in enumerate(interval(lo,hi))})
    base = int(re.search(r'LoadRoute\(TEXT\("World"\),(\d+)\+\(id-Row::MoonHome33\)\)',cpp)[1])
    special.update({name:base+j for j,name in enumerate(interval('MoonHome33','MoonClaw33'))})
    groups = {'surface':buttons(1)+buttons(5),'animals':buttons(10),'lunar':buttons(12)}
    routes = {name:{key:special[key] for key in keys} for name,keys in groups.items()}
    values = [v for group in routes.values() for v in group.values()]
    require(len(groups['animals'])==6 and len(groups['lunar'])==9,'Unexpected groups')
    require(len(set(values))==len(values)==sum(map(len,groups.values())), 'Duplicate destinations')
    require(set(values)==set(range(max(values)+1))-{6},"Unmapped stop or guided route")
    return dict(count=len(values),by_menu=routes)


def read_bank(raw):
    magic, n, crc = struct.unpack_from('<III',raw)
    require(magic==0x31514C42 and zlib.crc32(raw[12:])==crc and n==56,"Invalid header or CRC")
    offset = 12
    triangles = []
    for _ in range(n):
        nv,ni = struct.unpack_from("<II",raw,offset)
        require(3<=nv<=512 and 3<=ni<=1800 and ni%3==0,"Invalid counts")
        offset += 8 + 24*nv
        require(max(struct.unpack_from("<%dH"%ni,raw,offset))<nv,"Invalid vertex index")
        triangles.append(ni//3)
        offset += 2*ni
    require(len(raw)==offset,"Trailing bytes")
    return dict(sha256=hashlib.sha256(raw).hexdigest(),bytes=len(raw),
                meshes=n,triangles=[min(triangles),max(triangles)])

def extract(apk,ue,tmp):
    pak = tmp/'game.pak'
    with apk.open("rb") as stream, zipfile.ZipFile(stream) as z:
        outer = z.getinfo('assets/main.obb.png')
        require(outer.compress_type==zipfile.ZIP_STORED,"Expected uncompressed OBB")
        stream.seek(outer.header_offset)
        header=stream.read(30)
        require(header[:4]==b"PK\x03\x04","Invalid header")
        start=stream.tell()+sum(struct.unpack_from("<HH",header,26))
        with zipfile.ZipFile(Region(stream,start,outer.file_size)) as arc:
            entry=arc.getinfo("WildCape/Content/Paks/WildCape-Android_ASTC.pak")
            require(0<entry.file_size<3_000_000_000,"Unexpected Pak size")
            with arc.open(entry) as src, pak.open("xb") as out:
                shutil.copyfileobj(src,out,4*1024*1024)
    dest=tmp/'out'
    dest.mkdir()
    log=tmp/'extract.log'
    result=subprocess.run([str(ue),str(pak),'-Extract',str(dest),'-Filter=*Branches21.lqh',
                           '-abslog='+str(log),'-Unattended','-NoCrashDialog'],
                           cwd=tmp,timeout=110,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    require(result.returncode==0, "UnrealPak failed")
    hits=list(dest.rglob('Branches21.lqh'))
    require(len(hits)==1,"Expected exactly one tree bank in the packaged data")
    return hits[0].read_bytes()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout",type=Path)
    parser.add_argument("apk",type=Path)
    parser.add_argument("--unrealpak",type=Path,required=True)
    parser.add_argument("--temp",type=Path,required=True)
    args=parser.parse_args()
    root=args.checkout.resolve()
    output=read_locations(root)
    args.temp.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.temp.resolve(),prefix='bank-') as d:
        bank=extract(args.apk,args.unrealpak.resolve(),Path(d))
    require(bank==(root/'Content/XRAtlas/Branches21.lqh').read_bytes(),'Bank bytes differ')
    output['packaged_tree_bank']=read_bank(bank)
    output['file']=args.apk.name
    print(json.dumps(output,indent=2))


if __name__=="__main__":
    main()
