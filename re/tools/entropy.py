import sys,struct,math,collections
b=open(sys.argv[1],'rb').read()
base=0x38b0; off=0x28b0; size=0x4ccb0
blk=0x400
for a in range(base,base+size,blk):
    seg=b[a-0x1000:a-0x1000+blk]
    c=collections.Counter(seg); e=-sum(v/len(seg)*math.log2(v/len(seg)) for v in c.values())
    w=[struct.unpack_from('>I',seg,i)[0] for i in range(0,len(seg)-3,4)]
    code=sum(x==0x7c0802a6 or x==0x4e800020 or (x>>26) in (32,36,14,15,18,16,31,48,50,52,54) for x in w)/len(w)
    flag='ENC' if e>7.5 else ''
    print(hex(a),'%.2f'%e,'%.2f'%code,flag)
