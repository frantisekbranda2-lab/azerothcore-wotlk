# Argent Stand: sestavi slovnik jazyka pro klienta z tools/preklad/en.tsv (cesky kousek <TAB> anglicky)
# a zkopiruje prekladovy stroj addonu do menu. Spoustet po kazde zmene en.tsv nebo addon/HeroDefense/Lang.lua:
#   python tools/preklad/sestav.py
# Vystup: addon/HeroDefense/LangEN.lua, glue/HeroDefenseGlue/HdLangEN.lua, glue/HeroDefenseGlue/HdLang.lua.
import io, os

HERE = os.path.dirname(os.path.abspath(__file__))
M = os.path.normpath(os.path.join(HERE, '..', '..'))

def q(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'

rows = {}
for n, line in enumerate(io.open(os.path.join(HERE, 'en.tsv'), encoding='utf-8'), 1):
    line = line.rstrip('\r\n')
    if not line or line.startswith('#'):
        continue
    parts = line.split('\t')
    if len(parts) != 2:
        raise SystemExit('en.tsv radek %d: cekam dva sloupce oddelene tabulatorem' % n)
    k, v = parts
    if k in rows and rows[k] != v:
        raise SystemExit('en.tsv radek %d: klic podruhe s jinym prekladem: %s' % (n, k))
    if k != v:
        rows[k] = v

body = ['-- Vygenerovano z tools/preklad/en.tsv (python tools/preklad/sestav.py). Neupravovat rucne.',
        'HeroDefense_LangEN = {']
for k in sorted(rows):
    body.append('[%s]=%s,' % (q(k), q(rows[k])))
body.append('};')
text = '\n'.join(body) + '\n'
for rel in ('addon/HeroDefense/LangEN.lua', 'glue/HeroDefenseGlue/HdLangEN.lua'):
    io.open(os.path.join(M, rel), 'w', encoding='utf-8', newline='\n').write(text)

engine = io.open(os.path.join(M, 'addon/HeroDefense/Lang.lua'), encoding='utf-8').read()
io.open(os.path.join(M, 'glue/HeroDefenseGlue/HdLang.lua'), 'w', encoding='utf-8', newline='\n').write(
    '-- KOPIE addon/HeroDefense/Lang.lua (python tools/preklad/sestav.py). Upravovat tam.\n' + engine)
print('slovnik: %d polozek' % len(rows))
