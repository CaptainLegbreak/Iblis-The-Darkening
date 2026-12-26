import os
for p in os.listdir('/proc'):
    if p.isdigit():
        try: a=open('/proc/%s/cmdline'%p,'rb').read().split(b'\0')[0].lower()
        except OSError: continue
        if a.endswith(b'game.exe'): os.kill(int(p),9)
