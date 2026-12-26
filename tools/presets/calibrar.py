#!/usr/bin/env python3
"""Lee la medicion (FlipperAudit fichas) y escribe calibracion.json: ganancia para emparejar volumen y rasgos."""
import json, sys, os
D=os.path.dirname(os.path.abspath(__file__)); f=os.path.join(D,'calibracion.json')
c=json.load(open(f)) if os.path.exists(f) else {}; T=float(sys.argv[2]) if len(sys.argv)>2 else -20.5
import re
bajos={x[0] for x in re.findall(r'^\{ "([^"]+)", "\d", \'(B)\'',open(os.path.join(D,'../../Source/Core/FactoryTable.inc')).read(),re.M)}
for l in open(sys.argv[1]):
    m=json.loads(l); k=c.setdefault(m['n'],{}); L=max(m['m1'],m['m2']-2.5); g=10**((T-L)/20)
    k['g']=round(max(0.02,min(1.6,k.get('g',1)*g)),3)
    if m['e']!=9 and m['n'] in bajos: k['b']=round(max(0,min(.45,k.get('b',0)+(T-L)*.05*(k['g']>1.0 or k.get('b',0)>0))),2)
    b,cu,mv,tx,sp=m['dna']; r=''
    if b>.62: r+='b'
    elif b<.36: r+='o'
    if cu>.72: r+='g'
    if m['on']>.3: r+='l'
    if m['end']<-24: r+='c'
    elif m['half']>-6 and m['end']>-8: r+='s'
    if mv>.5: r+='m'
    if tx>.6 and b>.45 and m['e']!=9 and m['n'][:3]!='Arp' and 'Pluck Arp' not in m['n']: r+='r'
    if m['tail']>-20: r+='q'
    k['r']=r
json.dump(c,open(f,'w'),ensure_ascii=False,indent=0,sort_keys=True)
