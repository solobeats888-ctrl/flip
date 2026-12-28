#!/usr/bin/env python3
"""Arma Source/Core/FactoryTable.inc con los presets de fabrica (360 individuales + hibridos).
   Fuentes: base40.txt, tanda108.py, viejos.txt, nuevos_*.txt, hibridos_*.txt y calibracion.json (volumen y rasgos medidos)."""
import re, json, os, sys
D = os.path.dirname(os.path.abspath(__file__)); os.chdir(D); sys.path.insert(0, D)
from tanda108 import P as P108
EN = ['minimoog', 'prophet5', 'jupiter8', 'juno', 'cs80', 'dx7', 'm1', 'arp2600', 'vcs3']
TRIM = [5.0, 4.0, 3.8, 7.0, 2.8, 2.8, 3.0, 2.8, 3.6]   # los mismos de SynthCore.cpp: mantienen el balance de los hibridos
lines = lambda f: [l.rstrip('\n') for l in open(f, encoding='utf8') if l.strip() and l[0] != '#']
meta = {l.split('|')[0]: l.split('|')[1:] for l in lines('viejos.txt')}
hmeta = {l.split('|')[0]: l.split('|')[1:] for l in lines('hibridos_viejos.txt')}
cal = json.load(open('calibracion.json')) if os.path.exists('calibracion.json') else {}
ARREGLOS = json.load(open('arreglos.json')) if os.path.exists('arreglos.json') else {}

def expand(vals, lead):
    """a ids completos; op*_x = los seis operadores; s1x = muestra nueva del M1. Lo ultimo gana, salvo que op* nunca pisa a uno puntual."""
    stars, out = [], {}
    for t in vals.split():
        if t[0] == '~':
            m = re.match(r'~(\d+)>(\w+)=(.+)', t); out['~' + m[1] + '>' + m[2]] = m[3]; continue
        k, v = t.split('=')
        if k[0] == '@': k = k[1:]
        elif re.match(r'\d:', k): k = EN[int(k[0])] + '_' + k[2:]
        else: k = EN[lead] + '_' + k
        k = k.replace('_s1x', '_s1_extra').replace('_s2x', '_s2_extra')
        if 'op*' in k: stars.append((k, v))
        else: out[k] = v
    for k, v in stars:
        for o in range(1, 7): out.setdefault(k.replace('op*', 'op%d' % o), v)
    return out

L = []   # (nombre, motores, dict, familia, uso, funciones, descripcion)
def add(name, eng, vals, fam, use, roles, desc):
    d = expand(vals, int(eng.split(',')[0]))
    for k, v in ARREGLOS.get(name, {}).items():
        if v is None: d.pop(k, None)
        else: d[k] = str(v)
    es = [int(e) for e in eng.split(',')]
    for k in ('macro_space',): d.pop(k, None)          # crudos: los procesamientos generales van en 0
    c = cal.get(name, {})
    for e in es:
        k = EN[e] + '_level'; quiere = float(d.get(k, 0.8)) * c.get('g', 1.0) * (4.0 / TRIM[e] if len(es) > 1 else 1.0); d[k] = '%.3g' % min(1.0, quiere)
        if fam == 'B' and c.get('b', 0) > 0: d['macro_body'] = '%.2f' % (0.5 + c['b'])   # bajo que a nivel maximo queda chico: se ayuda con CUERPO
    if roles: roles = ''.join(r for _, r in sorted(zip(es, roles)))      # en el orden de los motores, no en el que se escribio
    L.append((name, eng, d, fam, use, roles, desc, c.get('r', '')))
for l in lines('base40.txt') :
    n, e, v = l.split('|'); m = hmeta.get(n) or meta[n]
    if ',' in e: add(n, e, v, m[0], m[1], m[2], m[3])
    else: add(n, e, v, m[0], m[1], '', m[2])
for n, e, pat, v in P108:
    if ',' in e: m = hmeta[n]; add(n, e, v, m[0], m[1], m[2], m[3])
    else: m = meta[n]; add(n, e, v, m[0], m[1], '', m[2])
for f in ('nuevos_a.txt', 'nuevos_b.txt', 'nuevos_c.txt'):
    for l in lines(f):
        if l.startswith('=='): cur = l.split()[1]; continue
        fam, use, n, v, desc = l.split('|'); add(n, cur, v, fam, use, '', desc)
for l in lines('hibridos_nuevos.txt'):
    fam, use, n, e, r, v, desc = l.split('|'); add(n, e, v, fam, use, r, desc)

names = [x[0] for x in L]; assert len(set(names)) == len(names), [n for n in names if names.count(n) > 1]
order = lambda x: (100, 0) if ',' in x[1] else (int(x[1]), 'BLPDKRSTFX'.index(x[3]))
L.sort(key=order)
from collections import Counter
cnt = Counter(x[1] if ',' not in x[1] else 'H' for x in L); print(dict(cnt), len(L))
with open('../../Source/Core/FactoryTable.inc', 'w', encoding='utf8') as f:
    f.write('// Generado por tools/presets/generar.py. No editar a mano.\n')
    for n, e, d, fam, use, roles, desc, r in L:
        lead = EN[int(e.split(',')[0])] + '_'
        toks = ' '.join((k if k[0] == '~' else k[len(lead):] if k.startswith(lead) else '@' + k) + '=' + v for k, v in d.items())
        assert len(desc) <= 110, (n, len(desc)); assert ',' not in e or len(roles) == len(e.split(',')), n
        f.write('{ "%s", "%s", \'%s\', \'%s\', "%s", "%s", "%s",\n  "%s" },\n' % (n, e, fam, use, roles, r, desc, toks))
