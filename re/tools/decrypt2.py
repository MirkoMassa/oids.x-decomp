import sys,struct,hashlib,subprocess
src,dst=sys.argv[1],sys.argv[2]
b=bytearray(open(src,'rb').read()); BASE=0x1000
def rd(a): return struct.unpack_from('>I',b,a-BASE)[0]
def rc4(key,data):
    S=list(range(256)); j=0
    for i in range(256):
        j=(j+S[i]+key[i%len(key)])&255; S[i],S[j]=S[j],S[i]
    i=j=0; out=bytearray(data)
    for k in range(len(out)):
        i=(i+1)&255; j=(j+S[i])&255; S[i],S[j]=S[j],S[i]; out[k]^=S[(S[i]+S[j])&255]
    return out
def valid(data):
    inp='\n'.join(' '.join('0x%02x'%c for c in data[i:i+4]) for i in range(0,len(data),4))
    r=subprocess.run(['/opt/homebrew/opt/llvm@19/bin/llvm-mc','--disassemble','-triple=powerpc'],input=inp,capture_output=True,text=True)
    bad=r.stderr.count('invalid instruction'); n=len(data)//4
    return 1-bad/n
def region(id_):
    s=e=0
    for a in range(0x5018,0x41db0,4):
        if rd(a)==(0x38000000|id_):
            if not s: s=a+4
            else: e=a
    return s,e
ids=[0x1211,0x1212,0x1213,0x1214,0x1215]
orig={i:region(i) for i in ids}
snap=bytes(b)
for i in ids:
    s,e=orig[i]; s2,e2=region(i-1)
    print(hex(i),hex(s),hex(e),'cipher valid %.2f'%valid(b[s-BASE:e-BASE]))
    for label,k in [('md5(prev region now)',hashlib.md5(snap[s2-BASE:e2-BASE]).digest())]:
        t=rc4(k,b[s-BASE:e-BASE]); v=valid(t); print('   ',label,hex(s2),hex(e2),'valid %.2f'%v)
        if v>0.97: b[s-BASE:e-BASE]=t
open(dst,'wb').write(b)
