# Argent Stand: vypise ceske texty hry, ktere jeste nejsou ve slovniku tools/preklad/en.tsv.
#   python tools/preklad/vytah.py            vypise chybejici kousky (s nazvem souboru, kde jsou)
#   python tools/preklad/vytah.py --pridat   a pripise je na konec en.tsv s ceskym textem v obou sloupcich;
#                                            druhy sloupec pak prelozit a spustit sestav.py
# Prochazi addon, menu, zdrojaky serveru, SQL data a tools/data/spells.csv. Texty deli stejne jako
# prekladovy stroj (addon/HeroDefense/Lang.lua): na kousky mezi cisly, barvami a zastupnymi znaky.
import io, os, re, glob, sys

HERE = os.path.dirname(os.path.abspath(__file__))
M = os.path.normpath(os.path.join(HERE, '..', '..')).replace('\\', '/') + '/'

POINTS = set('TOP BOTTOM LEFT RIGHT CENTER TOPLEFT TOPRIGHT BOTTOMLEFT BOTTOMRIGHT OVERLAY ARTWORK BACKGROUND BORDER HIGHLIGHT Frame Button CheckButton EditBox Slider GameTooltip ScrollFrame PlayerModel Texture FontString HIGH LOW MEDIUM DIALOG TOOLTIP FULLSCREEN FULLSCREEN_DIALOG OUTLINE ADD HORIZONTAL VERTICAL PARTY WHISPER SAY HD player target LeftButton RightButton LeftButtonUp RightButtonUp OnClick OnUpdate OnEvent OnShow OnHide OnEnter OnLeave OnMouseWheel OnMouseDown OnMouseUp string number table function nil'.split())

def keep(s):
    if len(s) < 2 or not re.search(r'[A-Za-zÀ-ž]{2}', s):
        return False
    if s in POINTS:
        return False
    if '\\\\' in s or s.endswith(('.TTF', '.ttf', '.tga', '.blp', '.wav', '.mp3', '.lua', '.xml', '.sql', '.cpp', '.h')):
        return False
    if re.fullmatch(r'[A-Z0-9_]+', s):            # udalosti, konstanty
        return False
    if re.fullmatch(r'[A-Za-z0-9_]+', s) and re.search(r'[a-z][A-Z]|_', s):   # nazvy ramcu, funkci
        return False
    if re.fullmatch(r'(Hd|HeroDefense|GameFont|GlueFont|NumberFont|UIPanel|Chat|Character|SpellBook|Container|GameMenu|AccountLogin|Glue)[A-Za-z0-9_]*', s):
        return False
    if re.fullmatch(r'[%\^\$\(\)\.\[\]\*\+\-\?a-zA-Z0-9;:,|]*', s) and '%' in s and ' ' not in s:   # vzory
        return False
    if re.fullmatch(r'[a-z]{1,8}', s):            # prikazy a klice ("join", "start", "wow")
        return False
    if re.fullmatch(r'[A-Z]{1,3};?', s) or re.fullmatch(r'/[a-z]+', s):
        return False
    return True

LIT = re.compile(r'"((?:[^"\\\n]|\\.)*)"')

def lua(files):
    res = []
    for f in files:
        if re.fullmatch(r'(Hd)?Lang(EN)?\.lua', os.path.basename(f)):
            continue
        got = []
        for line in io.open(f, encoding='utf-8'):
            code = line
            m = re.match(r'^\s*--', line)
            if m:
                continue
            code = re.sub(r'\s--\s.*$', '', code)
            for s in LIT.findall(code):
                if keep(s):
                    got.append(s)
        res.append((os.path.basename(f), got))
    return res

def cpp(files):
    res = []
    for f in files:
        got = []
        txt = io.open(f, encoding='utf-8', errors='replace').read()
        txt = re.sub(r'//[^\n]*', '', txt)
        txt = re.sub(r'/\*.*?\*/', '', txt, flags=re.S)
        # sousedni literaly ("a" "b") spojit
        txt = re.sub(r'"\s*\n\s*"', '', txt)
        for line in txt.split('\n'):
            if re.search(r'LOG_|#include|HdLog|sLog|LoginDatabase|CharacterDatabase|WorldDatabase|Query\(|Execute\(|PExecute|TC_LOG|ASSERT', line):
                continue
            for s in LIT.findall(line):
                if keep(s) and (' ' in s or re.match(r'[A-ZÁ-Ž][a-zá-ž]{2,}', s)):
                    got.append(s)
        res.append((os.path.basename(f), got))
    return res

SQLLIT = re.compile(r"'((?:[^'\\\n]|\\.|'')*)'")
def sql(files):
    res = []
    for f in files:
        got = []
        for line in io.open(f, encoding='utf-8', errors='replace'):
            if line.lstrip().startswith('--'):
                continue
            line = re.sub(r"COMMENT\s*=?\s*'(?:[^'\\]|\\.|'')*'", '', line)
            for s in SQLLIT.findall(line):
                s = s.replace("''", "'")
                if keep(s) and not re.fullmatch(r'[a-z_0-9]+', s) and not re.fullmatch(r'[A-Za-z]+Script|npc_[a-z_]+|[A-Za-z]+AI', s):
                    got.append(s)
        res.append((os.path.basename(f), got))
    return res

# ---- rozdeleni na kousky bez cisel, zastupnych znaku a barev: klic slovniku = kousek -------------
HARD = re.compile(r'\|c[0-9a-fA-F]{8}|\|r|\|T.*?\|t|\|H.*?\|h|\|h|\{[^{}]*\}|%[-0-9.]*[sdifu]|%%|\\n|\\t|\\"|\^|>>|\$[A-Za-z]|[0-9]+(?:[.,][0-9]+)*')
def pieces(s):
    out = []
    for p in HARD.split(s):
        p = p.strip()
        if len(p) >= 1 and re.search(r'[A-Za-zÀ-ž]', p):
            out.append(p)
    return out

def allp():
    groups = [('addon', lua(sorted(glob.glob(M + 'addon/HeroDefense/*.lua')))),
              ('glue', lua(sorted(glob.glob(M + 'glue/HeroDefenseGlue/*.lua')))),
              ('server', cpp(sorted(glob.glob(M + 'src/*.cpp')) + sorted(glob.glob(M + 'src/*.h')))),
              ('sql', sql(sorted(glob.glob(M + 'data/sql/db-world/*.sql')))),
              ('data', spells())]
    seen = set()
    lines = []
    for g, res in groups:
        for f, got in res:
            block = []
            for s in got:
                for p in pieces(s):
                    if p not in seen:
                        seen.add(p)
                        block.append(p)
            if block:
                lines.append('### ' + g + '/' + f)
                lines.extend(block)
    return lines


def spells():
    got, hdr = [], None
    for line in io.open(M + 'tools/data/spells.csv', encoding='utf-8'):
        line = line.rstrip('\r\n')
        if not line or line.startswith('#'):
            continue
        f = line.split(';')
        if hdr is None:
            hdr = f
            continue
        got.append(';'.join(f[hdr.index('description'):]))
    return [('spells.csv', got)]

have = set()
for line in io.open(os.path.join(HERE, 'en.tsv'), encoding='utf-8'):
    if line.strip() and not line.startswith('#'):
        have.add(line.split('\t')[0].rstrip('\r\n'))

missing, head = [], None
for l in allp():
    if l.startswith('###'):
        head = l
        continue
    l = l.replace("\\'", "'")
    if l not in have:
        have.add(l)
        if head:
            print(head)
            head = None
        print(l)
        missing.append(l)
print('chybi: %d' % len(missing))
if '--pridat' in sys.argv and missing:
    with io.open(os.path.join(HERE, 'en.tsv'), 'a', encoding='utf-8', newline='\n') as f:
        for l in missing:
            f.write(l + '\t' + l + '\n')
