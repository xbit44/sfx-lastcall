from check import *
assert hashlib.sha256(demo).hexdigest()=='e86b5aeb2c70990c3e53460d7b7e9ff29ac85ae7f6f13e9f00908e4848ba1312'
config()
line='New caller registration committed at 12-17-26 02:17:44.'
def registered(block):
 return block.replace('Successful logon at ',line+'\r\nSuccessful logon at ')
new=registered(call('Night Ranger',508,start+datetime.timedelta(hours=2,minutes=17,seconds=44),12,'Telnet',1,'ANSI','quick','NEWSLETTER viewed: Logon at 12-17-26 02:17:51.\nDOOR entered: X-Wall at 12-17-26 02:17:52.\nDOOR returned: X-Wall (returned, 1s) at 12-17-26 02:17:53.\nMAIN MENU entered at 12-17-26 02:17:54.\n')).replace('Graphics selected: ANSI.','ANSI Color Graphics Selected.').replace('Duration: 00:00:12','Duration: 00:00:11')
save(new)
r=text(run())[11]
assert r.startswith(' * Night Ranger      12/17/26  02:17am  02:17am') and r[50:53]==' <1' and r[56:60]=='ANSI' and r[64:67]=='TEL' and r[72:]=='1',r
print('PASS #508 registration, ANSI, TEL, Quick Logoff')
later=call('Night Ranger',910,start+datetime.timedelta(hours=5),100)
save(new+later)
assert text(run())[11].startswith('   Night') and not text(run())[12]
config(UniqueCallers='No')
assert [r[1] for r in text(run())[11:13]]==[' ','*']
config(MarkNewCallers='No',UniqueCallers='No')
assert not any(r[1]=='*' for r in text(run())[11:13])
config(ExcludeCallers='Night Ranger')
assert not any(text(run())[11:21])
config()
save(new,archive);save(blocks[0]+new[:-7])
assert [r[1] for r in text(run())[11:13]]==[' ','*']
archive.unlink()
for bad in ['MESSAGE read: '+line,line[:-1],line.replace('12-17','12-45'),line.replace('02:','28:'),line.replace('committed','cancelled')]:
 save(new.replace(line,bad))
 assert text(run())[11][1]==' '
print('PASS repeats, unique, disabled, exclusions, archives, partial and malformed records')
for width in [1,16,17,18,64,256]:
 name='A'*width
 save(registered(call(name,1,start,1,kind="drop"))+call('B'*width,2,start,1))
 rows=text(run())[11:13]
 for i,r in enumerate(rows):
  assert r[:3]==['   ',' * '][i] and r[3:20]==('BA'[i]*width)[:17].ljust(17) and r[20:29]==' 12/17/26',r
for col in [3,4,8,20]:
 config(AliasColumn=col,AliasWidth=21-col)
 r=text(run())[12]
 assert r[:col-1]==' '*(col-3)+'* ' and r[col-1:20]=='A'*(21-col) and r[20:29]==' 12/17/26'
good=out.read_bytes()
for bad in [dict(AliasColumn=2),dict(AliasWidth=18),dict(DateColumn=21),dict(MarkNewCallers='sometimes')]:
 config(**bad);run(False);assert out.read_bytes()==good
config(AliasColumn=1,MarkNewCallers='No')
assert text(run())[12].startswith('A'*17)
cfg.write_text(default.replace('MarkNewCallers=Yes','').replace('AliasColumn=4','AliasColumn=2'))
assert text(run())[12].startswith(' '+'A'*17)
print('PASS 1..256 length boundaries, mandatory spaces, custom layout validation, previous file preserved')
save(''.join(reversed(blocks[4:]))+call('ABCDEFGHIJKLMNOPQ',905,start,100)+registered(call('ABCDEFGHIJKLMNOPQRSTUV',906,start,100))+call('Orbit',907,start+datetime.timedelta(hours=2),60)+new)
cfg.write_text(default.replace('MarkNewCallers=Yes',''))
preview=run()
assert text(preview)[11].startswith(' * Night Ranger')
config()
assert preview==run()
assert preview.split(b'\r\n')[11].startswith(b' \x1b[0;33;40m* Night')
assert preview.split(b'\r\n')[12].startswith(b'   \x1b[0;36;40mOrbit')
(src/'lastcall.ans').write_bytes(preview)
print('PASS 1.0b config, alias colors and registration preview',hashlib.sha256(preview).hexdigest())
showcase = list(blocks)
showcase[0]=registered(showcase[0].replace('Mr. User 1','Radio Star'))
showcase[1]=showcase[1].replace('Mellie','Orion')
showcase[2]=showcase[2].replace('Dr. Test','Captain Midnight')
showcase[3]=showcase[3].replace('nice hax0r','The Signal')
showcase[6]=registered(showcase[6])
save(''.join(reversed(showcase)))
(src/'example.ans').write_bytes(run())
