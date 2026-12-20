"""Cross-check decoded MovE cues and recover paths from their 16.16 operands."""
from codec import out,root
import json
films=json.loads((out/'movies.json').read_text())
story=json.loads((out/'story.json').read_text())
def scene(platform):
    return next(s['branches'] for s in story[platform] if s['id']=='15-24A')
keys='G GDE GMU GMD GSU GSD GLF GST'.split()
rows=[]
for key in keys:
    a,b=(films[p+'/PEOPLE/!'+key] for p in ('Amiga','DOS'))
    assert a==b, key
    tracks={name:ops for name,_,ops in a['tracks']}
    rows.append([key,len(tracks),sum(map(len,tracks.values())),sum(op[2] for op in tracks[key] if op[1]&255==8)])
for j in (1,3,4,8,9,11):
    assert scene('Amiga')[j]['lines']==scene('DOS')[j]['lines'],j
a,b=(scene(p)[10]['lines'][0] for p in ('Amiga','DOS'))
assert a!=b and a.replace("Funk n'","Funk 'n")==b
raw=(root/'dshell.bin').read_bytes()
sound={hex(i):raw[i:raw.index(b'\0',i)].decode('ascii') for i in [0x9f68,0x9f6c,0x9f78,0x9f7f]}
assert sound['0x9f68']=='GLF' and sound['0x9f7f']==sound['0x9f6c']+'/'+sound['0x9f78']=='desert2:sfx/donkey'
paths={}
for key in ('GMU','GMD'):
    film=films['Amiga/PEOPLE/!'+key]
    sprite=film['assets'].index('GHaMap.win')
    ops=next(t[2] for t in film['tracks'] if t[0]==key+'main')
    t=0
    for i,w,x,u,y,v,n,_ in ops:
        if w==8:t+=x
        if i!=sprite:continue
        point=[((a+32768)%65536-32768)+b/65536 for a,b in ((x,u),(y,v))]
        if w==1:start=point
        if w==5:
            paths[key]=dict(at=t,ticks=n,start=start,end=point)
            break
print(rows,paths)
(out/'geez.json').write_text(json.dumps(dict(scene='15-24A',platforms=['Amiga','DOS'],
    columns=['cue','tracks','instructions','root_wait'],sound=sound,nomap=[a,b],matching=rows,paths=paths),indent=2)+'\n')
