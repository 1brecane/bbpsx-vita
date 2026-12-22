#!/usr/bin/env python3
"""Check src/tables/lang_it.c.
  python3 tools/check_translation.py [DATA_FOLDER] [--missing]
Errors: a text listed twice, a different number or order of %d / %s, an accent the fonts cannot draw, an unknown {BUTTON}.
Also lists the entries whose English text is no longer in the game (DATA_FOLDER = the bbpsx data folder, for the texts that come from there).
--missing: texts in the code that look like they are shown and have no translation."""
import glob, os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src'); args = [a for a in sys.argv[1:] if a[0] != '-']
S = r'"((?:[^"\\]|\\.)*)"'; tab = open(os.path.join(ROOT, 'tables/lang_it.c'), encoding='utf-8').read()
pairs = re.findall(r'\{ ' + S + ', ' + S + r' \}', tab); bad = 0
def err(*a):
    global bad; bad += 1; print('ERROR', *a)
if len(pairs) != tab.count('{ "'): err('some entries could not be read:', tab.count('{ "') - len(pairs))
spec = lambda t: re.findall(r'%[ds]', t.replace('%%', '')); seen = set()
BTN = {'L1', 'R1', 'L2', 'R2', 'START', 'SELECT', 'X', 'O', 'SQUARE', 'TRIANGLE', 'D-PAD UP', 'D-PAD DOWN', 'D-PAD LEFT', 'D-PAD RIGHT'}
for en, it in pairs:
    if en in seen: err('listed twice:', en)
    seen.add(en)
    if spec(en) != spec(it): err('%d / %s differ:', en, '->', it)
    if len(it.encode()) > 430: err('too long:', en[:50])
    for c in it:
        if ord(c) > 126 and c not in 'àèéìòùÀÈÉÌÒÙ': err('no such letter in the fonts:', c, 'in', it)
    for b in re.findall(r'\{([^}]*)\}', it):
        if b not in BTN: err('unknown button', b, 'in', it)
code = {}
for p in glob.glob(os.path.join(ROOT, '**/*.c'), recursive=True):
    if p.endswith('lang_it.c'): continue
    t = re.sub(r'maplog\((?:[^"()]|' + S + r'|\([^()]*\))*\)', '', open(p, encoding='utf-8').read().replace("'\"'", ''))
    for m in re.finditer(S, t): code.setdefault(re.sub(r'%0\dd', '%d', m[1]), os.path.relpath(p, ROOT))
data = ''
if args:
    for p in glob.glob(os.path.join(args[0], 'interact_*.bin')) + glob.glob(os.path.join(args[0], 'volumes_*.txt')) + glob.glob(os.path.join(args[0], 'notes_*.txt')): data += open(p, encoding='latin-1').read()
gone = [en for en, _ in pairs if en not in code and en not in data and not en.endswith(' BROKEN') and not en.startswith('Left Stick') and not re.fullmatch(r'%s( X|, | | \+|  \+)%[ds]', en)]
for en in gone: print('not found in the game:', en)
if '--missing' in sys.argv:
    for t, p in sorted(code.items(), key=lambda x: x[1]):
        if t in seen or p.startswith(('editors', 'render', 'core', 'tables')) or not re.search(r'[A-Za-z]{2}.*[ .!?]|^[A-Z][A-Z ]{3,}$', t) or re.search(r'\.(c|h|txt|bin)\b|ux0:|%\.|=|_|^[a-z]', t): continue
        print('no translation:', p, '|', t)
print(len(pairs), 'entries,', bad, 'errors,', len(gone), 'not found'); sys.exit(bad > 0)
