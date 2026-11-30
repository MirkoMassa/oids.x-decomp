import re,sys
src=open(sys.argv[1]).read()
F={}
for f in re.split(r'\n// ==== ',src):
    m=re.match(r'(\S+) @ (\w+) size=(\d+)',f)
    if m: F[m.group(1)]=(int(m.group(2),16),int(m.group(3)),f)
def find(pat): return [k for k,v in F.items() if re.search(pat,v[2])]
def callers(name): return [k for k,v in F.items() if k!=name and re.search(r'\b'+name+r'\(',v[2])]
if __name__=='__main__':
    cmd=sys.argv[2]
    if cmd=='find':
        for k in find(sys.argv[3]): print(k,F[k][1])
    elif cmd=='show':
        for n in sys.argv[3:]: print('// ====',F[n][2])
    elif cmd=='callers':
        for n in sys.argv[3:]: print(n,'<-',callers(n))
def owner(line):
    lines=open(sys.argv[1]).read().split('\n')
    for i in range(line,0,-1):
        if lines[i].startswith('// ==== '): return lines[i]
