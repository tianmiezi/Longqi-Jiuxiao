"""Read the current Windows processor group. This does not change any process."""
import ctypes as c,struct
def choices():
    query=c.windll.kernel32.GetSystemCpuSetInformation
    size=c.c_ulong()
    query(None,0,c.byref(size),None,0)
    if not size.value:raise c.WinError()
    data=c.create_string_buffer(size.value)
    if not query(data,size,c.byref(size),None,0):raise c.WinError()
    start=0;records={}
    while start<size.value:
        n,t=struct.unpack_from('<II',data,start)
        if not 8<=n<=size.value-start:raise ValueError('Bad CPU set information size')
        if t==0 and n>=20:
            group,number,core,cache,numa,tier,flags=struct.unpack_from('<H6B',data,start+12)
            if not group and number<63 and not flags&2:records[number]=tier
        start+=n
    if not records:raise ValueError('No CPU sets')
    # In a heterogeneous group a higher EfficiencyClass denotes a faster core.
    top=max(records.values())
    return sum(1<<i for i,v in records.items() if v==top)
if __name__=='__main__':print(choices())
