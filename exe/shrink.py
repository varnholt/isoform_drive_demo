"""Shortens the shader text without changing what it calculates: no comments or spaces, short names, short numbers."""
import re,collections
KEEP=set('''layout location binding uniform sampler2D in out inout const void bool int uint float vec2 vec3 vec4 ivec2 if else for while return break continue true false
abs acos all any atan clamp cos cross dot exp floor fract length lessThan greaterThan max min mix mod normalize pow reflect round sin smoothstep sqrt step
texelFetch textureLod textureSize gl_FragCoord main PASS'''.split())
TOKEN=re.compile(r'\d+\.\d*(?:e[-+]?\d+)?|\.\d+(?:e[-+]?\d+)?|\d+e[-+]?\d+|\d+u?|[A-Za-z_]\w*|<<|>>|[-+*/<>=!]=|&&|\|\||\+\+|--|\S')
def number(s):
    if not re.search(r'[.e]',s):return s
    m,e,x=s.partition('e')
    if '.' in m:
        a,b=m.split('.');a=a.lstrip('0');b=b.rstrip('0');m=a+'.'+b if a or b else '0.'
        if e and m.endswith('.'):m=m[:-1]
    return m+e+x
def lines(src):
    """The program as a list of (is it a # line, its words)."""
    src=re.sub(r'//[^\n]*|/\*.*?\*/','',src,flags=re.S)
    for l in src.split('\n'):
        l=l.strip()
        if l:yield l[0]=='#',TOKEN.findall(l)
def shrink(src):
    ls=list(lines(src));count=collections.Counter()
    for hash_,ws in ls:
        for i,w in enumerate(ws):
            if re.match(r'[A-Za-z_]',w) and not(i and ws[i-1]=='.') and not(hash_ and i==1):count[w]+=1
    own=[w for w in count if w not in KEEP]
    taken={w for w in own if len(w)==1}
    letters='abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'
    free=[c for c in letters if c not in taken]+[a+b for a in letters for b in letters if a+b not in KEEP and a+b not in('do',)]
    names=dict(zip(sorted((w for w in own if len(w)>1),key=lambda w:-count[w]),free))
    out='';word=lambda c:c.isalnum() or c in '_.'
    for hash_,ws in ls:
        if hash_ and out and out[-1]!='\n':out+='\n'
        for i,w in enumerate(ws):
            if re.match(r'[A-Za-z_]',w):
                if not(i and ws[i-1]=='.') and not(hash_ and i==1):w=names.get(w,w)
            elif re.match(r'[.\d]',w) and len(w)>1:w=number(w)
            if out:
                p=out[-1]
                if (word(p) and word(w[0]) and not(p!='.' and w=='.') and not(p=='.' and i and ws[i-1]=='.')) or (p in '+-' and w[0]==p) or (hash_ and (i==2 or i>2 and ws[1]=='define' and needs_gap(ws,i))):out+=' '
            out+=w
        if hash_:out+='\n'
    return out.strip()+'\n',names
def needs_gap(ws,i): # after "#define NAME(args)" or "#define NAME"
    return i==(ws.index(')')+1 if ws[3]=='(' else 3)
if __name__=='__main__':
    import sys;s=open(sys.argv[1]).read();t,n=shrink(s);print(t);print(n,file=sys.stderr);print(len(s),len(t),file=sys.stderr)
