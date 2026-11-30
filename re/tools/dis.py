import sys,subprocess,struct
f,start,end=sys.argv[1],int(sys.argv[2],16),int(sys.argv[3],16)
base=int(sys.argv[4],16) if len(sys.argv)>4 else 0x1000
b=open(f,'rb').read()
ws=[b[a-base:a-base+4] for a in range(start,end,4)]
inp='\n'.join(' '.join('0x%02x'%c for c in w) for w in ws)
out=subprocess.run(['/opt/homebrew/opt/llvm@19/bin/llvm-mc','--disassemble','-triple=powerpc'],input=inp,capture_output=True,text=True)
lines=[l.strip() for l in out.stdout.splitlines() if l.strip() and not l.strip().startswith('.text')]
for a,w,l in zip(range(start,end,4),ws,lines):
    t=l.split()[-1] if ' ' in l or '\t' in l else ''
    if l.startswith('b') and t.startswith('.') and t[1:].lstrip('+-').isdigit():
        l+='   ; ->'+hex(a+int(t[1:]))
    print(hex(a),w.hex(),l)
