"""Render the Ursus reference on Windows. Run from anywhere with ReportLab 4."""
from pathlib import Path
from xml.sax.saxutils import escape
import re, os, struct
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Paragraph

root = Path(__file__).resolve().parents[1]
source = root/'docs/manuals/Ursus-0.3.0.md'
fonts = Path(os.environ['WINDIR'])/'Fonts'
for name, filename in [('TNR','times.ttf'), ('TNRB','timesbd.ttf'), ('TNRI','timesi.ttf')]:
    pdfmetrics.registerFont(TTFont(name,str(fonts/filename)))
pdfmetrics.registerFontFamily('TNR',normal='TNR',bold='TNRB',italic='TNRI',boldItalic='TNRB')
pdfmetrics.registerFont(TTFont('Music',str(root/'prototype/Fonts/EB-Vivace.ttf')))
ink='#182534'
teal='#005B63'
quiet='#475C69'
rule='#C2CFCD'
w,h=A4
x=49
width=w-2*x
c=Canvas(str(source.with_suffix('.pdf')),pagesize=A4,pageCompression=1,invariant=True,initialFontName='TNR')
c.setTitle('Ursus 0.3.0 | User manual and command reference')
c.setAuthor('Ursus')
c.setSubject('Windows preview | January 2027')
musicFace=pdfmetrics.getFont('Music').face
outlines=musicFace.get_table('glyf')
def sample(code,cx,cy,size):
    gid=musicFace.charToGlyph.get(code)
    if not gid:
        text(cx-3,cy-3,'*',11,'TNRB',quiet)
        return
    l,b,r,t=struct.unpack_from('>hhhh',outlines,musicFace.glyphPos[gid]+2)
    scale=min(2*size/musicFace.unitsPerEm,1.34*size/max(t-b,1),21/max(r-l,1))
    text(cx-(l+r)*scale/2,cy-(b+t)*scale/2,chr(code),scale*musicFace.unitsPerEm,'Music',teal)
def slug(s):
    return re.sub('[^a-z0-9 -]','',s.lower()).replace(' ','-')
pages=source.read_text(encoding='utf-8').strip().split('\n## ')
titles=[p.splitlines()[0] for p in pages]
numbers={slug(s):i+1 for i,s in enumerate(titles)}
index=next(slug(s) for s in titles if s.startswith('D1 '))
def line(a,b,d,e,col=rule,thick=.55):
    c.setLineWidth(thick)
    c.setStrokeColor(HexColor(col))
    c.line(a,b,d,e)
def text(px,y,s,size,font='TNR',color=ink,right=False,link=None):
    ww=pdfmetrics.stringWidth(s,font,size)
    if right: px-=ww
    c.setFillColor(HexColor(color))
    c.setFont(font,size)
    c.drawString(px,y,s)
    if link:c.linkRect('',link,(px,y-3,px+ww,y+size),thickness=0)
def para(s,size,bold=False,color=ink,leading=1.28):
    value=escape(s)
    value=re.sub(r'\x60([^\x60]+)\x60',r'<b>\1</b>',value)
    value=re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',value)
    value=re.sub(r'\[([^\]]+)\]\(#([a-z0-9-]+)\)',lambda m:'<link color="'+teal+'" href="#'+m[2]+'">'+m[1]+'</link>',value)
    return Paragraph(value,ParagraphStyle('Body',fontName='TNRB' if bold else 'TNR',fontSize=size,leading=size*leading,textColor=HexColor(color),splitLongWords=0))
def cover():
    text(x,h-78,'E N G R A V I N G     /     W I N D O W S',11,'TNRB',teal)
    text(w-x,h-78,'0.3.0',15,'TNRB',teal,True)
    line(x,h-96,w-x,h-96,teal,1)
    text(x-3,h-253,'Ursus',93,'TNRB')
    text(x,h-305,'User manual and command reference',26,'TNRI',ink)
    for i in range(5):line(x,343+14*i,w-x,343+14*i,quiet,.9)
    text(x+14,357,chr(0xE050),56,'Music')
    for d,code in [(172,0xe860),(275,0xe863),(350,0xe861),(442,0xe863)]:
        text(x+d,421,chr(code),53,'Music',teal)
    line(x+316,343,x+316,399,ink,1.1)
    line(w-x-7,343,w-x-7,399,ink,1)
    line(w-x-2,343,w-x-2,399,ink,4)
    for u,lab,k in [(x,'Chapter index','chapter-index'),(x+163,'Reference directory','reference-directory'),(x+355,'Alphabetical index',index)]:
        text(u,172,lab,15,'TNRB',teal,link=k)
    line(x,149,w-x,149)
    text(x,112,'Windows preview',13,'TNR')
    text(w-x,112,'January 2027',13,'TNR',quiet,True)
def frame(i,title,kind):
    c.bookmarkPage(slug(title))
    c.addOutlineEntry(title,slug(title),level=0)
    text(x,h-38,'U R S U S    /    0.3.0',10,'TNRB',teal)
    text(w-x,h-38,kind,10,'TNRB',quiet,True)
    line(x,h-48,w-x,h-48)
    line(x,51,w-x,51)
    for xx,lab,k in [(x,'Chapters','chapter-index'),(x+83,'Reference','reference-directory'),(x+168,'A to Z',index)]:
        text(xx,31,lab,10.7,'TNRB',teal,link=k)
    text(w-x,30,str(i+1),13,'TNRB',ink,True)
    titleparts=title.split(' ',1)
    if kind=='DIRECTORY':
        text(x,h-95,title,30,'TNRB')
    else:
        n,t=titleparts
        text(x,h-94,n,21,'TNRI',teal)
        size=min(26.5,(width-51)/pdfmetrics.stringWidth(t,'TNRB',1))
        text(x+50,h-94,t,size,'TNRB')
def fractions(head):
    if len(head)==10:return [.18]+[.82/9]*9
    if head[0]=='Chapter' or head[0]=='Table':return [.16,.74,.10]
    if head[0]=='Entry':return [1/3]*3
    if head[0]=='Code':return [.15,.49,.23,.13]
    if head[0]=='Command and arguments':return [.421,.105,.393,.081]
    if head[0]=='Key or gesture':return [.251,.096,.653]
    if len(head)==2:return [.33,.67]
    if len(head)==3:return [.24,.28,.48]
    if len(head)==4:return [.2,.27,.31,.22]
    return [1/len(head)]*len(head)
def drawBody(content,size,paint):
    y=h-112
    def paragraph(s,z,bold=False,col=ink,after=8,pad=0):
        nonlocal y
        p=para(s,z,bold,col)
        _,height=p.wrap(width-pad,h)
        y-=height
        if paint:p.drawOn(c,x+pad,y)
        y-=after
    for block in content.split('\n\n'):
        if block.startswith('### '):
            y-=5
            paragraph(block[4:],size*1.22,True,teal,4)
        elif block.startswith('|'):
            rows=[[v.strip() for v in row.strip('|').split('|')] for row in block.splitlines()]
            head=rows[0]
            widths=[n*width for n in fractions(head)]
            directory=head[0] in ('Table','Chapter')
            catalogue=head[0]=='Code'
            alpha=head[0]=='Entry'
            y-=3
            for j,row in enumerate(rows):
                if j==1:continue
                if directory:
                    row.append('Page' if not j else '['+str(numbers[row[1].split('#')[1][:-1]])+'](#'+row[1].split('#')[1])
                if len(row)!=len(widths):raise ValueError(row)
                ps=[]
                space=3.95*size/12
                for k,cell in enumerate(row):
                    fontSize=size*(.88 if not j else .93)
                    p=para(cell,fontSize,not j,'#FFFFFF' if not j else ink,1.15)
                    _,height=p.wrap(widths[k]-12-(24 if catalogue and j and k==2 else 0),h)
                    ps.append((p,height))
                rh=max(a[1] for a in ps)+2*space
                if paint:
                    if not j or j%2==0:
                        c.setFillColor(HexColor(ink if not j else '#EFF4F3'))
                        c.rect(x,y-rh,width,rh,fill=1,stroke=0)
                    xx=x
                    for k,(p,ph) in enumerate(ps):
                        music=catalogue and j and k==2
                        if music:
                            code=int(row[k][2:],16)
                            sample(code,xx+16,y-rh/2,size)
                        p.drawOn(c,xx+6+(24 if music else 0),y-(rh+ph)/2)
                        xx+=widths[k]
                    line(x,y-rh,w-x,y-rh,rule,.28)
                y-=rh
            y-=10
        elif re.match(r'1\. ',block):
            for step in block.splitlines():
                n,s=step.split('. ',1)
                if paint:text(x+3,y-size,n,size,'TNRB',teal)
                paragraph(s,size,after=6,pad=22)
        else:
            paragraph(block,size)
    return y
c.bookmarkPage('cover')
c.addOutlineEntry('Ursus 0.3.0','cover',level=0)
cover()
c.showPage()
for i,raw in enumerate(pages[1:],1):
    title,body=raw.strip().split('\n\n',1)
    kind='DIRECTORY' if title in ('Chapter index','Reference directory') else {'A':'COMMAND MATRIX','B':'MARK CATALOGUE','C':'KEYBOARD AND MOUSE','D':'ALPHABETICAL INDEX'}.get(title[0],'USER MANUAL')
    frame(i,title,kind)
    size=12.6 if kind=='USER MANUAL' else 12.4
    while drawBody(body,size,False)<58:
        size=round(size-.1,1)
        if size<8.8:raise ValueError('Page too full '+title)
    bottom=drawBody(body,size,True)
    print(i+1,round(size,1),int(bottom),title)
    c.showPage()
c.save()
