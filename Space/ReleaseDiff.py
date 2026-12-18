"""Verify what changed after the frozen Neo 0.28 reference."""
from pathlib import Path
from Compare import root,save
from Lineage import digest
import argparse, difflib

def main():
    arg=argparse.ArgumentParser()
    arg.add_argument('--old',type=Path,default=root/'Reference028')
    arg.add_argument('--next',type=Path,default=Path('E:/DVR/Delivery/0.29/Source'))
    arg.add_argument('--tag',default='S21')
    a=arg.parse_args()
    assert a.tag.isalnum()
    out=root/'Analysis'/a.tag
    results=[]
    for section in ('Source/WildCape','Content/XRKit','Content/XRFlight'):
        old=a.old/section
        new=a.next/section
        both=[{p.relative_to(b) for p in b.rglob('*') if p.is_file()} for b in (old,new)]
        assert both[0] and both[0]==both[1],(section,both[1]-both[0],both[0]-both[1])
        for rel in sorted(both[0]):
            left=digest(old/rel)
            right=digest(new/rel)
            kind='identical'
            if left!=right:
                assert section=='Source/WildCape' and str(rel)=='LongqiXR.cpp',(section,str(rel))
                prev=(old/rel).read_text('utf-8-sig').splitlines()
                after=(new/rel).read_text('utf-8-sig').splitlines()
                delta=[x for x in difflib.SequenceMatcher(None,prev,after,autojunk=False).get_opcodes() if x[0]!='equal']
                assert len(delta)==2 and all(x[0]=='insert' for x in delta),delta
                added=['\n'.join(after[p:q]) for _,_,_,p,q in delta]
                assert all(v.startswith('#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING') and v.endswith('#endif') for v in added)
                assert 'XR_POOL29' in added[1] and 'GetMemoryOverBudget' in added[1] and 'CheckFrame%240==87' in added[1]
                assert right=='af8bb6c0135bd94196e2b5589adca13df29cc29db44c5e197b835ebf6ec9a48a','Unexpected Neo 0.29 diagnostic'
                kind='android_pool_telemetry'
            results.append([section,rel.as_posix(),left,right,kind])
        print(section,len(both[0]),'checked')
    save(out,'Neo29Compared.csv','section relative_file neo028_sha256 neo029_sha256 change'.split(),results)
    mine=root/'Branch/Config/DefaultDeviceProfiles.ini'
    data=mine.read_text('utf-8-sig')
    src=(a.next/'Config/DefaultDeviceProfiles.ini').read_text('utf-8-sig')
    # Neo 3 Adreno6xx fallback is not a Space Pro device profile.
    for profile in ('Android','Android_Default'):
        c='['+profile+' DeviceProfile]'
        for cfg in [src,data]:
            part=cfg.split(c)[1].split('[')[0]
            assert all(key in part for key in ('+CVars=r.Android.DisableVulkanSupport=0','+CVars=r.Mobile.AntiAliasing=3','+CVars=r.MSAACount=2'))
    print('Default and unknown GPUs use Vulkan ES3.1 with MSAA2.')
if __name__=='__main__':main()
