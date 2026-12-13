import struct
def wstr(b,i):
    n,=struct.unpack_from("<H",b,i); return b[i+2:i+2+n].decode("latin1"), i+2+n
def prop(b,i,fmt):
    name,i=wstr(b,i); t=b[i]; i+=2   # type, status
    if t==1: i+=8
    elif t==2: _,i=wstr(b,i)
    elif t in (3,4): i+=4
    elif t==5: i+=1
    elif t==11:
        n,=struct.unpack_from("<I",b,i); i+=4+8*n
    elif t==12:
        n,=struct.unpack_from("<I",b,i); i+=4
        for _ in range(n): _,i=wstr(b,i)
    elif t in (13,14): n,=struct.unpack_from("<I",b,i); i+=4+4*n
    elif t==15: n,=struct.unpack_from("<I",b,i); i+=4+n
    else: raise ValueError("ptype %d"%t)
    return name,i
def scripts(b,i,fmt):
    n,=struct.unpack_from("<H",b,i); i+=2; out=[]
    for _ in range(n):
        name,i=wstr(b,i); i+=1
        pc,=struct.unpack_from("<H",b,i); i+=2
        for _ in range(pc): _,i=prop(b,i,fmt)
        out.append(name)
    return out,i
def quest_vmad(b):
    """returns (quest_scripts, {aliasID: [scripts]})"""
    ver,fmt=struct.unpack_from("<hh",b,0); i=4
    qs,i=scripts(b,i,fmt)
    if i>=len(b): return qs,{}
    i+=1                       # fragment unknown byte
    fc,=struct.unpack_from("<H",b,i); i+=2
    _,i=wstr(b,i)
    for _ in range(fc):
        i+=2+2+4+1; _,i=wstr(b,i); _,i=wstr(b,i)
    ac,=struct.unpack_from("<H",b,i); i+=2
    al={}
    for _ in range(ac):
        i+=2; aid,=struct.unpack_from("<H",b,i); i+=2; i+=4   # object: unused, alias id, formid
        i+=4                    # version, objformat
        sc,i=scripts(b,i,fmt)
        al[aid]=sc
    return qs,al
def npc_vmad(b):
    ver,fmt=struct.unpack_from("<hh",b,0)
    return scripts(b,4,fmt)[0]
