from pathlib import Path
import json
base=Path(__file__).parent
src=(base.parent/'analysis/research/atlas.js').read_text()
imgs=json.loads(src.split('const images=')[1].split(',sounds=')[0]);film=json.loads(src.split(',movies=')[1][:-1])['Amiga/OPEN/!OPN']
lookup={k.lower():v for k,v in imgs.items()}
sprites=[lookup['open/'+s.lower()] for s in film['assets']]
bank=json.loads(src.split(',sounds=')[1].split(',movies=')[0])
fx=[bank['Desert1/sfx/'+k]['data'] for k in ('met','exp')]
js='const fx='+json.dumps(fx)+';const sprites='+json.dumps(sprites)+',film='+json.dumps(film)+';'
(base/'opening.js').write_text(js)
s=(base/'cinema.html').read_text().replace(' src="opening.js">','>'+js).replace(' src="move.js">','>'+(base/'move.js').read_text())
(base/'MovE.html').write_text(s)
