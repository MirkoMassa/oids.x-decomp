import sys,struct,collections
def entries(b):
    o=0
    while o<len(b) and b[o]:
        hs=b[o]; m=b[o+2:o+7].decode('latin1'); ps,osz=struct.unpack_from('<II',b,o+7)
        lvl=b[o+20]; nl=b[o+21]; name=b[o+22:o+22+nl].decode('latin1')
        d=o+2+hs; yield name,m,ps,osz,d; o=d+ps
for f in sys.argv[1:]:
    b=open(f,'rb').read(); c=collections.Counter(); ex=[]
    es=list(entries(b))
    for n,m,ps,osz,d in es: c[(n[:4],m)]+=1
    print(f.split('/')[-1],len(es),'entries; end',sum(1 for _ in [0]),dict(c))
    for e in es[:3]: print('  ',e[:4], b[e[4]:e[4]+24].hex())
