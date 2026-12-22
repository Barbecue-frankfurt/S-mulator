import sys
from PIL import Image
from collections import Counter
def cls(q):
    r,g,b=q; mx=max(q); mn=min(q)
    if mx<60: return 'K'
    if b>150 and r<60 and g<90: return 'B'
    if mx-mn<45 and mx>120: return 'W'
    if r>120 and g>120 and b<110: return 'Y'
    if r<130 and g>150 and b>150: return 'C'
    if r<150 and g>170 and b<110: return 'G'
    if r>130 and g<90 and b<110: return 'R'
    if r>130 and b>130 and g<120: return 'M'
    return '?'
def grid(im,ox,oy,cw,ch):
    out={}
    for r in range(25):
        for c in range(40):
            box=im.crop((int(ox+c*cw),int(oy+r*ch),int(ox+(c+1)*cw),int(oy+(r+1)*ch)))
            cnt=Counter(cls(q) for q in box.getdata())
            n=sum(cnt.values()); 
            fg={k:v for k,v in cnt.items() if k not in 'BK?'}
            out[(r,c)]=(max(fg,key=fg.get) if fg and max(fg.values())>n*0.04 else '.', cnt.most_common(1)[0][0])
    return out
cap=Image.open(sys.argv[1]).convert('RGB'); emu=Image.open(sys.argv[2]).convert('RGB')
W=cap.size[0]; ox,oy=(373,164) if W==1966 else (406,186)
g1=grid(cap,ox,oy,30.075 if W==1966 else 30.09,30.0 if W==1966 else 30.0)
g2=grid(emu,0,0,16,8)
bad={}
for k in g1:
    if g1[k][0]!=g2[k][0] and not (g1[k][0]=='.' or g2[k][0]=='.'):
        bad[k]=(g1[k][0],g2[k][0])
rows={}
for (r,c),v in sorted(bad.items()): rows.setdefault(r,[]).append((c,v))
for r,l in rows.items(): print('row',r,[(c,)+v for c,v in l][:12])
