from pathlib import Path
import os,sys,shutil,subprocess,re,hashlib,datetime,tempfile
src=Path(__file__).resolve().parent
windows=os.name=='nt'
board=Path(tempfile.mkdtemp(prefix='check-',dir=src))
home=board/'Doors'/'LastCall'
home.mkdir(parents=True)
exe='LastCall.exe' if windows else 'lastcall'
for name in (exe,'lastcall.cfg','lastcall-x.ans'):shutil.copy2(src/name,home/name)
log=board/('Logs/CALLERS.LOG' if windows else 'logs/callers.log')
log.parent.mkdir()
loghead='; SFX CALLERS.LOG v1\r\n'
cfg=home/'lastcall.cfg'
default=cfg.read_text()
out=home/'lastcall.ans'
art=(home/'lastcall-x.ans').read_bytes()
start=datetime.datetime(2026,12,17)
def call(name,num,at,sec,mode='SSH',node=1,gfx='ANSI',kind='normal',extra=''):
 off=at+datetime.timedelta(seconds=sec)
 outcome={'normal':'logged off normally','quick':'used Quick Logoff','drop':'disconnected (network connection ended)','timeout':'disconnected (timeout)'}[kind]
 return (f'CONNECT {mode}/private.example/192.0.2.10\nCALLER #{num}\n{name} called at {at:%H:%M:%S} on {at:%m-%d-%y} using Node {node} via {mode}.\nGraphics selected: {gfx}.\nSuccessful logon at {at:%m-%d-%y %H:%M:%S}.\n{extra}{name} {outcome} at {off:%H:%M:%S} on {off:%m-%d-%y}.\nDuration: {sec//3600:02d}:{sec//60%60:02d}:{sec%60:02d}\n\n---\n').replace('\n','\r\n')
def save(body,path=log):path.write_bytes((loghead+body).encode())
def run(ok=True,where=board,output=out):
 p=subprocess.run([str(home/exe)],cwd=where,capture_output=True,timeout=8)
 assert (p.returncode==0)==ok,(p.returncode,p.stdout,p.stderr)
 return output.read_bytes() if ok else p.stderr
def text(data):
 lines=re.sub(rb'\x1b\[[0-9;]*[mJH]',b'',data).decode('cp437').split('\r\n')
 assert max(map(len,lines))<=79
 return lines
def config(**changes):
 s=default
 for key,val in changes.items():
  s,c=re.subn('^;?'+key+r'=.*$',lambda m:key+'='+str(val),s,count=1,flags=re.M)
  assert c,key
 cfg.write_text(s)
samples=[
 ('Mr. User 1',1,3,10,600,'ANSI','SSH',1),
 ('Mellie',1,2,10,60,'ASCII','Telnet',2),
 ('Dr. Test',1,1,10,84,'BIG','SSH',1),
 ('nice hax0r',0,17,15,3600,'IGS','SSH',7),
 ('retro blast',0,0,1,120,'APC','SSH',3),
 ('Copper Wire',-1,21,30,25,'ANSI','Telnet',6),
 ('Blue Horizon',-1,12,0,300,'ASCII','SSH',10),
 ('Midnight Rider',-1,0,0,450,'BIG','SSH',1),
 ('Pixel Pilot',-2,17,15,3600,'IGS','Telnet',2),
 ('Night Owl',-2,0,1,120,'APC','SSH',3)]
blocks=[call(name,100-i,start+datetime.timedelta(days=day-1,hours=h,minutes=m),sec,mode,node,gfx,['normal','quick','drop','timeout'][i%4]) for i,(name,day,h,m,sec,gfx,mode,node) in enumerate(samples)]
body=''.join(reversed(blocks))
save(body)
demo=run(where=home)
lines=text(demo)
assert len(lines)==23 and lines[10]==lines[21] and 'Alias' in lines[9]
for i,(name,day,h,m,sec,gfx,mode,node) in enumerate(samples):
 r=lines[11+i]
 assert r[3:20].strip()==name and r[21:29]==(start+datetime.timedelta(days=day-1)).strftime('%m/%d/%y') and r[56:61].strip()==gfx and r[64:67]==('TEL' if mode=='Telnet' else 'SSH') and r[72:]==str(node),repr(r)
 assert r[50:53].strip()==(str(sec//60) if sec>=60 else '<1')
 assert r[31:38]==f'{(h-1)%12+1:02}:{m:02}'+('am' if h<12 else 'pm')
 assert r[40:47]==(start+datetime.timedelta(hours=h,minutes=m,seconds=sec)).strftime('%I:%M%p').lower()
assert b'private.example' not in demo and b'192.0.2' not in demo
assert demo.count(b'\x1b[0;37;40m')==10
(src/'lastcall.ans').write_bytes(demo)
print('PASS preview',hashlib.sha256(demo).hexdigest())
archive=log.parent/'callers-20261216t122500000z-0123456789abcdef0123456789abcdef.log'
save(''.join(reversed(blocks[2:])),archive)
save(blocks[1]+blocks[0]+call('Partial',200,start,1)[:-7])
assert run()==demo
archive.unlink()
save(body+call('mELLIE',110,start+datetime.timedelta(hours=12),80,'SSH',128,'ANSI','quick','Graphics changed: ANSI to BIG at 12-17-26 12:00:08.\nGraphics changed: BIG to APC at 12-17-26 12:00:20.\n'))
lines=text(run())
assert 'mELLIE' in lines[11] and 'Mellie' not in ''.join(lines) and 'ANSI' in lines[11] and lines[11].endswith('128')
config(UniqueCallers='No',TimeFormat=24,DateFormat='DD/MM/YY',GraphicsMode='Final',MaxCallers=3,AliasColors='1,2',DateColor=14)
data=run()
lines=text(data)
assert 'APC' in lines[11] and 'Mellie' in lines[13] and '17/12/26' in lines[11] and lines[11][31:36]=='12:00' and not lines[14]
assert data.count(b'\x1b[0;34;40m')==2 and data.count(b'\x1b[0;1;33;40m')==3
config(ExcludeCallers='Mellie, Mr. User 1',IncludeDisconnects='No',MinimumDuration=60,DateFormat='YY/MM/DD')
lines=text(run())
assert 'retro blast' in lines[11] and '26/12/16' in lines[11] and 'Copper Wire' not in ''.join(lines)
print('PASS rotation, incomplete append, repeat callers, filters, modes, date, time, graphics and colors')
save(call('Long Alias 1234567890',1,start,24*3600,'SSH',1,'BIG',extra='MAIN MENU entered at 12-17-26 11:20:00.\n'*1024))
config(AliasWidth=6,NodeColumn=75)
r=text(run())[11]
assert r[3:9]=='Long A' and r[50:54]=='1440' and r[74:]=='1'
config()
save(call('Test\\x7CName',2,start,60).replace('Graphics selected: ANSI.', 'ANSI Color Graphics Selected.').replace('\r\n\r\n---','\r\nSESSION 0123456789abcdef0123456789abcdef\r\n\r\n---'))
assert 'Test|Name' in text(run())[11]
save(call('Safe',1,start,30)+call('Evil\x1b[2J',2,start,40))
good=run()
assert 'Safe' in text(good)[11] and b'Evil' not in good
save('bad record\r\n---\r\n')
run(False)
assert out.read_bytes()==good
save(body)
for kw in [dict(AliasWidth=19),dict(AliasColors=18),dict(Output='lastcall-x.ans'),dict(Output='bad/sub.ans'),dict(Template='missing.ans'),dict(StartRow=10),dict(MaxCallers=11),dict(SFXPath='missing')]:
 config(**kw);run(False)
 assert out.read_bytes()==good and (home/'lastcall-x.ans').read_bytes()==art
other=board/'Display Files'
other.mkdir()
otherout=other/'my file.ans'
config(SFXPath=board,Output=otherout)
assert run(output=otherout)==demo
config(ExcludeCallers=', '.join(s[0] for s in samples))
assert not any(text(run())[11:21])
print('PASS long calls, legacy records, terminal controls, invalid settings, atomic preservation, custom output and empty results')

# SFX flags a bulletin as new based on its modification time. Pin it well
# in the past so even a fast rewrite on a coarse filesystem is detectable.
bulletin=other/'bullet3.ans'
def stamp():
    st=bulletin.stat()
    return st.st_mtime_ns,st.st_ino

def pin():
    os.utime(bulletin,(946684800,946684800))
    return stamp()

def unchanged(expected):
    before=pin()
    assert run(output=bulletin)==expected
    assert stamp()==before,'unchanged bulletin was rewritten'

config(Output=bulletin,UniqueCallers='No',ExcludeCallers='Sysop')
save(blocks[0])
first=run(output=bulletin)
hidden=call('SYSOP',201,start,70)
save(blocks[0]+hidden)
unchanged(first)
unchanged(first)
save(blocks[0]+hidden+call('Sysop',202,start,50,kind='quick'))
unchanged(first)
before=pin()
save(blocks[0]+hidden+blocks[1])
second=run(output=bulletin)
assert first!=second and stamp()[0]!=before[0] and 'Mellie' in text(second)[11]
unchanged(second)

# Same length, different bytes. Detect a color-only edit and a replacement
# with the wrong last byte, then repair truncated or missing output.
config(Output=bulletin,UniqueCallers='No',ExcludeCallers='Sysop',AliasColors='5,1')
before=pin()
recolored=run(output=bulletin)
assert len(recolored)==len(second) and recolored!=second and stamp()[0]!=before[0]
unchanged(recolored)
for damaged in [recolored[:-1]+b'!',recolored[:-1],recolored+b'!',b'']:
    bulletin.write_bytes(damaged)
    before=pin()
    assert run(output=bulletin)==recolored and stamp()[0]!=before[0]
bulletin.unlink()
assert run(output=bulletin)==recolored
save(hidden)
empty=run(output=bulletin)
assert not any(text(empty)[11:21])
unchanged(empty)
print('PASS excluded logoffs, repeat runs, timestamp and file identity, visible changes, recovery and empty bulletin')
