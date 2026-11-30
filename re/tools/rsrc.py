import sys,struct
b=open(sys.argv[1],'rb').read()
do,mo,dl,ml=struct.unpack_from('>IIII',b,0)
m=b[mo:mo+ml]; tlo,nlo=struct.unpack_from('>HH',m,24); n=struct.unpack_from('>H',m,tlo)[0]+1
for i in range(n):
    t,c,ro=struct.unpack_from('>4sHH',m,tlo+2+8*i); ids=[]
    for j in range(c+1):
        rid,no,a=struct.unpack_from('>hhI',m,tlo+ro+12*j); off=a&0xffffff
        ln=struct.unpack_from('>I',b,do+off)[0]
        nm='' if no==-1 else m[nlo+no+1:nlo+no+1+m[nlo+no]].decode('mac_roman')
        ids.append((rid,ln,nm))
    print(t.decode('mac_roman'),c+1,ids[:6])
