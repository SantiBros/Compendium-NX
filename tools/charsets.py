# Makes source/core/atlus_charsets.inc: where P5's English charset and P5R's EFIGS one (French, Italian, German,
# Spanish) put different characters, from Atlus Script Tools' Charsets/P5.tsv and P5R_EFIGS.tsv.
#   python3 tools/charsets.py <Atlus-Script-Tools>/Source/AtlusScriptLibrary/Charsets > source/core/atlus_charsets.inc
import sys, unicodedata
def load(f):
    rows=[l.rstrip('\n').split('\t') for l in open(f,encoding='utf-8-sig')]
    return [c for r in rows for c in r]
base=sys.argv[1]
p5=load(base+'/P5.tsv'); ef=load(base+'/P5R_EFIGS.tsv')
n=min(len(p5),len(ef))
special={'¿':'','¡':'','«':'"','»':'"','—':'-','–':'-','‚':',','„':'"','‹':'<','›':'>','•':'*','™':'TM','©':'(C)','®':'(R)',
 'œ':'oe','Œ':'OE','æ':'ae','Æ':'AE','ß':'ss','ƒ':'f','†':'+','‡':'+','‰':'%','˜':'~','\xa0':' ','\xad':'-','¢':'c','£':'L',
 '¤':'','¥':'Y','¦':'|','§':'S','ª':'a','¬':'-','¯':'-','²':'2','³':'3','µ':'u','¶':'P','·':'.','¸':',','¹':'1','º':'o',
 '¼':'1/4','½':'1/2','¾':'3/4','×':'x','÷':'/','Ø':'O','ø':'o','Þ':'Th','þ':'th','Ð':'D','ð':'d','°':'o','±':'+-'}
def ascii_of(c):
    if c in special: return special[c]
    d=unicodedata.normalize('NFD',c)
    s=''.join(x for x in d if ord(x)<128)
    return s
def idx(table, c):
    # the index the encoder would use: the first one, ASCII range first
    for i,x in enumerate(table):
        if x==c and (i<0x80 or i>=0x80): return i
    return None
out=[]
miss=[]
for i in range(0x80,n):
    if p5[i]==ef[i]: continue
    # EFIGS -> P5 (into the English game)
    c=ef[i]
    if c=='' or ord(c[0])>=0x2E80: continue  # CJK: never in French, Italian, German or Spanish text
    j=idx(p5,c)
    if j is not None: out.append(('efigs_to_p5',i,j,None))
    else:
        a=ascii_of(c)
        if a=='' and c not in special: miss.append((i,c))
        out.append(('efigs_to_p5',i,None,a))
sys.stderr.write('unmapped: %r\n'%miss)
def emit(name):
    rows=[r for r in out if r[0]==name]
    s='const CharMap %s[] = {\n'%('kEfigsToP5' if name=='efigs_to_p5' else 'kP5ToEfigs')
    for _,i,j,a in rows:
        if j is not None: s+='    {%d, %d, nullptr},\n'%(i,j)
        elif a is not None: s+='    {%d, -1, "%s"},\n'%(i,a.replace('\\','\\\\').replace('"','\\"'))
    s+='};\n'
    return s
hdr=("// Made by tools/charsets.py from Atlus Script Tools' Charsets/P5.tsv and P5R_EFIGS.tsv (TGE and contributors,\n"
     "// GPL-3.0): where the English game's charset and the EFIGS one (French, Italian, German, Spanish) differ.\n"
     "// English text only uses characters both keep in the same place; text written for the EFIGS languages uses\n"
     "// others (á, é, ñ…) the English game's font doesn't have. {index in EFIGS, index in the English charset, or -1\n"
     "// and the plain letters to write instead}.\n")
print(hdr+emit('efigs_to_p5'))
