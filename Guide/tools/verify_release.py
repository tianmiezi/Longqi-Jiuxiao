"""Check tracked build inputs in a clean checkout plus an independently signed APK."""
from __future__ import annotations
import argparse, hashlib, json, re, subprocess, sys
from pathlib import Path
ROOTS={"Build","Config","Content","Plugins","Source","WildCape.uproject"}


def stream_hash(path, git_blob=False):
    sha=hashlib.sha256()
    git=hashlib.sha1() if git_blob else None
    size=path.stat().st_size
    if git:
        git.update(b"blob "+str(size).encode()+b"\0")
    with path.open('rb') as file:
        for x in iter(lambda:file.read(1048576),b""):
            sha.update(x)
            if git:git.update(x)
    return sha.digest(),git.hexdigest() if git else None


def check(root,ref,apk):
    def git(*cmd):
        return subprocess.check_output(['git','--no-optional-locks','-C',str(root),*cmd])
    tree=git("rev-parse","--verify",ref+"^{tree}").decode().strip()
    raw=git("ls-tree","-rz",tree)
    agg=hashlib.sha256()
    far=0
    count=0
    for row in raw.split(b'\0'):
        if not row:continue
        metadata,name=row.split(b'\t',1)
        path=name.decode('utf-8')
        if path.split('/')[0] not in ROOTS:continue
        mode,t,obj=metadata.decode().split()
        if mode not in ("100644","100755") or t!="blob":
            raise ValueError("Unexpected build entry "+path)
        f=root/path
        if f.is_symlink() or not f.resolve().is_relative_to(root):
            raise ValueError("Unexpected path "+path)
        hashed,blob=stream_hash(f,True)
        if blob!=obj:
            raise ValueError("Working copy differs from Git: "+path)
        agg.update(name+b'\0'+hashed)
        far+=path.startswith("Content/XRFar/")
        count+=1
    ini=(root/'Config/DefaultEngine.ini').read_text(encoding='utf-8-sig')
    def setting(label):
        v=re.findall('^'+label+'=(.+)$',ini,re.M)
        if len(v)!=1:raise ValueError("Ambiguous "+label)
        return v[0].strip()
    if not count or far!=17482:
        raise ValueError("Unexpected file count. Check release and content.")
    return dict(package=setting('PackageName'),version=setting('VersionDisplayName'),
                code=int(setting('StoreVersion')),input_files=count,far_files=far,
                input_sha256=agg.hexdigest(),apk_bytes=apk.stat().st_size,
                apk_sha256=stream_hash(apk)[0].hex())


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout",type=Path)
    p.add_argument("apk",type=Path)
    p.add_argument("--ref",default="HEAD")
    p.add_argument("--expect",type=Path,help="JSON report shipped alongside the guide")
    args=p.parse_args()
    if args.ref.startswith('-'):p.error('Invalid git ref')
    data=check(args.checkout.resolve(),args.ref,args.apk.resolve())
    print(json.dumps(data,indent=2))
    if args.expect and json.loads(args.expect.read_text(encoding='utf-8-sig'))!=data:
        sys.exit("Release mismatch")


if __name__=='__main__':
    main()
