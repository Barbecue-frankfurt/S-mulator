import json, re, collections, sys
os_recs=[r for r in json.load(open('/home/claude/w/S5Sampler/Docs/S760_Seiten.json')) if not r['bad']]
# emulator dumps
pages={}; cur=None
for line in open('/home/claude/cmp/emu_pages.txt',encoding='latin-1'):
    if line.startswith('PAGE '):
        _,pid,st=line.split(); cur=(pid,int(st)); pages[cur]=[]
    else:
        r=int(line[:2]); txt=line[3:43]; col=line[44:84]; pages[cur].append((txt,col))
ATTR={0xb0:'Y',0xe0:'C',0xf0:'W',0xb1:'B',0xe1:'B',0xf1:'B'}
def norm(t): return re.sub(r'\s+',' ',t.strip()).lower()
# title of each emulator page (row 3, before the title buttons)
etitle={}
for (pid,st),rows in pages.items():
    t=rows[3][0][:19]; etitle.setdefault(pid,set()).add(norm(t))
report=[]; unmatched=[]
for rec in os_recs:
    ot=norm(rec['title'])
    cands=[pid for pid,ts in etitle.items() if any(t==ot or t.startswith(ot) for t in ts)]
    if not cands: unmatched.append(rec); continue
    for pid in sorted(set(cands)):
        best=None
        for st in (0,1):
            rows=pages[(pid,st)]; res=[]
            for col,row,attr,text in rec['items']:
                R=row+3; want=ATTR.get(attr,'?')
                if R>24: res.append(('FEHLT',col,row,attr,text,'')); continue
                et,ec=rows[R]; ok=colerr=miss=0
                for i,ch in enumerate(text):
                    c=col+i
                    if ch==' ' or c>=40: continue
                    if et[c]==ch: (ok:=ok+1) if ec[c]==want or want=='?' else (colerr:=colerr+1)
                    else: miss+=1
                tot=ok+colerr+miss
                if tot==0: res.append(('LEER',col,row,attr,text,'')); continue
                if ok==tot: res.append(('OK',col,row,attr,text,''))
                elif ok+colerr==tot: res.append(('FARBE',col,row,attr,text,'Emulator: '+''.join(sorted(set(ec[col+i] for i,ch in enumerate(text) if ch!=' ' and col+i<40)))))
                else:
                    # elsewhere?
                    s=text.strip(); where=''
                    for rr in range(max(0,R-2),min(25,R+3)):
                        k=rows[rr][0].find(s)
                        if s and k>=0: where='Zeile %d Spalte %d (statt %d/%d)'%(rr,k+len(text)-len(text.lstrip()) if False else k,R,col+len(text)-len(text.lstrip())); break
                    res.append(('VERSCHOBEN' if where else 'FEHLT',col,row,attr,text,where or 'Emulator zeigt: %r'%et[col:col+len(text)]))
            score=sum(1 for r in res if r[0]=='OK')
            if best is None or score>best[0]: best=(score,st,res)
        # keys
        ek=pages[(pid,best[1])][24][0]
        keys=[k.strip() for k in rec['keys'][:5]]
        ekeys=[ek[i*8:i*8+7].strip() for i in range(5)]
        kd=[(i+1,k,e) for i,(k,e) in enumerate(zip(keys,ekeys)) if k and k!=e and not (k=='---' and e=='---')]
        report.append((rec,pid,best,kd))
with open('/home/claude/cmp/report.json','w') as f:
    json.dump({'report':[{'os':r['title'],'off':hex(r['off']),'page':pid,'state':b[1],'items':b[2],'keys':kd,'boxes':len(r['boxes'])} for r,pid,b,kd in report],'unmatched':[{'os':r['title'],'off':hex(r['off']),'n':len(r['items']),'keys':r['keys']} for r in unmatched]},f,ensure_ascii=False,indent=1)
cnt=collections.Counter(); 
for r,pid,b,kd in report:
    for it in b[2]: cnt[it[0]]+=1
print('OS records ok-format:',len(os_recs),' matched:',len(report),' unmatched:',len(unmatched)); print(cnt)
for r,pid,b,kd in report:
    bad=[it for it in b[2] if it[0] not in ('OK','LEER')]
    print('%-22s %-7s -> %-14s state %d: %d ok, %d abw., keys %d'%(r['title'],hex(r['off']),pid,b[1],sum(1 for it in b[2] if it[0]=='OK'),len(bad),len(kd)))
print('--- nicht im Emulator:'); print(sorted(set(r['title'].strip() for r in unmatched)))
