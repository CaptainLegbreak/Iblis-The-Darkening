# an engine patch's edits: exec(open("ed.py").read()), then ed("D2Game/SKILLS/Skills.cpp", [(old, new)]), each old text found exactly once (mkpatch.sh runs it)
B='/tmp/g/b/Source/'
def ed(f,rs):
    p=B+f; raw=open(p,'rb').read(); crlf=b'\r\n' in raw; s=raw.decode('latin1').replace('\r\n','\n')
    for a,b in rs:
        assert s.count(a)==1,(f,a[:70],s.count(a)); s=s.replace(a,b)
    if crlf: s=s.replace('\n','\r\n')
    open(p,'wb').write(s.encode('latin1'))
