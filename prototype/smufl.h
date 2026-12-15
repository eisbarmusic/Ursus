/* GDI uses 40 pixels per em for a 10-pixel staff space. */
static HFONT music;
static char face[LF_FACESIZE];
static int glyphErrors;
typedef DWORD (WINAPI *GlyphIndices)(HDC,LPCWSTR,int,LPWORD,DWORD);

static int alternateBraces;
static int loadMusic(void){
    static const char *names[]={"EB-Vivace","Finale Maestro","Bravura","Leland"};
    static const WCHAR required[]={
        0xe1e7,0xe080,0xe081,0xe082,0xe083,0xe085,0xe086,0xe087,0xe088,0xe089,0xe08a,0xe260,0xe261,0xe262,0xe263,0xe264,
        0xe003,0xe004,0xe000,0xe050,0xe062,0xe084,0xe0a2,0xe0a3,0xe0a4,
        0xe240,0xe241,0xe242,0xe243,0xe244,0xe245,0xe246,0xe247,0xe248,0xe249,
        0xe4e3,0xe4e4,0xe4e5,0xe4e6,0xe4e7,0xe4e8,0xe4e9,0xe4ea
    };
    enum { count=sizeof required/sizeof required[0] };
    GlyphIndices indices=(GlyphIndices)GetProcAddress(GetModuleHandleA("gdi32.dll"),"GetGlyphIndicesW");
    HDC screen=GetDC(NULL);
    for(int i=0;i<4;i++){
        HFONT f=CreateFontA(-40,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
            OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,names[i]);
        if(!f)continue;
        HGDIOBJ old=SelectObject(screen,f);
        int ok=GetTextFaceA(screen,sizeof face,face)&&!lstrcmpiA(face,names[i]);
        if(ok&&indices){
            WORD ids[count];
            ok=indices(screen,required,count,ids,1)==count;
            for(int j=0;ok&&j<count;j++)if(!ids[j]||ids[j]==0xffff)ok=0;
        }else if(ok){
            MAT2 transform={ {0,1},{0,0},{0,0},{0,1} };
            GLYPHMETRICS gm;
            for(int j=0;ok&&j<count;j++)
                ok=GetGlyphOutlineW(screen,required[j],GGO_METRICS,&gm,0,NULL,&transform)!=GDI_ERROR;
        }
        if(ok&&indices&&!lstrcmpiA(face,"EB-Vivace")){
            WCHAR codes[]={0xf400,0xf401,0xf402,0xf403};
            WORD ids[4];
            alternateBraces=indices(screen,codes,4,ids,1)==4;
            for(int j=0;alternateBraces&&j<4;j++)
                if(!ids[j]||ids[j]==0xffff)alternateBraces=0;
        }
        SelectObject(screen,old);
        if(ok){music=f;break;}
        DeleteObject(f);
    }
    ReleaseDC(NULL,screen);
    return music!=NULL;
}
static int advance(WCHAR c){
    SIZE size;
    SelectObject(dc,music);
    if(GetTextExtentPoint32W(dc,&c,1,&size))return size.cx;
    glyphErrors++;
    return 12;
}
static void glyph(int x,int baseline,WCHAR c,COLORREF color){
    SelectObject(dc,music);
    SetTextColor(dc,color);
    UINT align=SetTextAlign(dc,TA_BASELINE|TA_LEFT);
    if(!TextOutW(dc,x,baseline,&c,1))glyphErrors++;
    SetTextAlign(dc,align);
}
static void centered(int x,int y,WCHAR c,COLORREF color){
    glyph(x-advance(c)/2,y,c,color);
}
static void drawDots(int x,int y,int n){
    for(int i=0;i<n;i++)centered(x+6*i,y,0xe1e7,INK);
}
static int beamStart,beamUp,beamLast,beamPrevX,beamPrevLevel;
static int staffX(int a,int t){return local(a,xpos[a][t]);}
#include "beam.h"
#include "beam_edit.h"
static void startBeam(int a,int t,int y){
    Event *e=&s.notes[a][t];
    beamStart=t;beamLast=e->beamEnd;beamPrevLevel=0;
    int high=-100,low=100;
    for(int i=t;i<=beamLast;i+=s.notes[a][i].dur){
        Event *q=&s.notes[a][i];
        for(int n=0;n<q->n;n++){high=max(high,q->p[n]);low=min(low,q->p[n]);}
    }
    int mid=pitchCenter(a,t);
    beamUp=e->stem?e->stem>0:high+low<2*mid;
    positionBeam(a,t,y,mid);
    int left=e->adjustL,right=e->adjustR;
    if(s.preview&&editA==a&&editT==t){left=editL;right=editR;}
    rememberBeam(a,t,base,base+rise);
    base+=left;rise+=right-left;
    recordBeam(a,t,bx,midY+MulDiv(base,1,2),bx+run,midY+MulDiv(base+rise,1,2));
}
static HFONT sizedFont(int percent100){
    return CreateFontA(-max(1,MulDiv(40,percent100,10000)),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
}
static void graceRun(int a,int t,int px,Event *e){
    if(!e->countGrace)return;
    HFONT full=music;
    int cols[MAXNOTES],x=px-graceWidth(e)-signColumns(e,cols)*(10+signGap[a]);
    for(int i=0;i<e->countGrace;i++){
        Grace *g=e->grace+i;
        int scale=graceScale(g),z=5*(pitchCenter(a,t)-g->pitch);
        x+=graceSign(g);
        music=sizedFont(scale);
        WCHAR ch=g->level==0?0xe0a2:g->level==1?0xe0a3:0xe0a4;
        int w=advance(ch),left=x-w/2,stem=left+w-1,top=z-MulDiv(style.stem,scale,10000);
        for(int k=30;k<=magnitude(z);k+=10)box(left-2,z>0?k:-k,w+4,1,INK);
        glyph(left,z,ch,INK);
        if(g->sign){WCHAR sign=0xe25f+g->sign;glyph(left-advance(sign)-2,z,sign,INK);}
        if(g->level){
            box(stem,top,1,z-top,INK);
            if(g->level>=3)glyph(stem,top,0xe240+2*(g->level-3),INK);
            if(g->slash){
                int mid=top+(z-top)*2/5;
                HGDIOBJ pen=SelectObject(dc,GetStockObject(BLACK_PEN));
                MoveToEx(dc,stem-w,mid+w/2,NULL);LineTo(dc,stem+w+1,mid-w/2-1);
                SelectObject(dc,pen);
            }
        }
        SelectObject(dc,full);DeleteObject(music);music=full;
        x+=graceAdvance(e,i);
    }
}
static void event(int a,int t,int x,int y,Event *e,int staffLeft){
    int lo=10000,hi=-10000,level=0;
    for(int d=written(e);d<WHOLE;d*=2)level++;
    level=min(level,11);
    if(!e->n){
        centered(x,y-(level==0?10:0),0xe4e3+level,INK);
        drawDots(x+advance(0xe4e3+level)/2+5,y-5,e->dots);
        return;
    }
    WCHAR head=level==0?0xe0a2:level==1?0xe0a3:0xe0a4;
    int width=advance(head),left=x-width/2;
    int columns[MAXNOTES]={0};signColumns(e,columns);
    int depths[MAXNOTES+1]={0};
    for(int i=0;i<e->n;i++)if(columns[i]){
        int w=advance(e->accidental[i]);
        depths[columns[i]]=max(depths[columns[i]],max(13,w+signGap[a]));
    }
    for(int i=1;i<=MAXNOTES;i++)depths[i]+=depths[i-1];
    int dotRows[MAXNOTES],joined=t<=beamLast;
    for(int i=0;i<e->n;i++){
        int z=y+(pitchCenter(a,t)-e->p[i])*5;lo=min(lo,z);hi=max(hi,z);
    }
    int up=joined?beamUp:e->stem?e->stem>0:lo+hi>2*y;
    int leftmost=left,rightmost=left;
    for(int i=0;i<e->n;i++){
        int v=left+chordShift(e,i,up)*(width-1);
        leftmost=min(leftmost,v);rightmost=max(rightmost,v);
    }
    for(int i=0;i<e->n;i++){
        int z=y+(pitchCenter(a,t)-e->p[i])*5;
        lo=min(lo,z);hi=max(hi,z);
        for(int k=30;k<=max(z-y,y-z);k+=10)
            box(leftmost-4,y+(z>y?k:-k),width+8+rightmost-leftmost,1,INK);
        glyph(left+chordShift(e,i,up)*(width-1),z,head,INK);
        if(columns[i]){
            WCHAR sign=e->accidental[i];
            int active=signSelected(a,t,i)&&s.preview&&!setup;
            int shift=active&&signDragging?signPreview:e->signX[i];
            int w=advance(sign),sx=leftmost-signGap[a]-w-depths[columns[i]-1];
            /* Round left to preserve minimum clearance. Keep glyph metrics. */
            int rel=4*(sx-staffLeft);
            POINT start={staffLeft*4+rel-(rel%10+10)%10+shift,0};
            int state=SaveDC(dc);
            ScaleWindowExtEx(dc,4,1,4,1,NULL);LPtoDP(dc,&start,1);
            RestoreDC(dc,state);state=SaveDC(dc);
            SetViewportOrgEx(dc,start.x,start.y,NULL);
            glyph(0,z,sign,active?TEAL:INK);
            recordSign(a,t,i,0,z,w);RestoreDC(dc,state);
        }
        if(e->dots){
            int row=z-((z-y)%10?0:5);
            for(int j=0;j<i;j++)if(dotRows[j]==row){row+=10;j=-1;}
            dotRows[i]=row;
            drawDots(rightmost+width+5,row,e->dots);
        }
    }
    if(level){
        int stem=left+(up?width-1:0);
        int length=e->cue?MulDiv(style.stem,cuePercent,100):style.stem;
        int outer=up?lo-length:hi+length;
        int inner=style.french&&t!=beamStart&&t!=beamLast;
        int levels=level-2,next=0;
        if(joined&&t<beamLast)for(int d=written(&s.notes[a][t+e->dur]);d<WHOLE/4;d*=2)next++;
        /* French inner stems join the innermost continuous strip. */
        int shared=min(levels,min(beamPrevLevel,next));
        int end=joined?midY+MulDiv(base+slopeAt(stem),1,2)+
            (inner?(up?1:-1)*max(0,shared-1)*beamStep():0):outer;
        box(stem,up?end:lo,1,max(1,up?hi-end+1:end-lo+1),INK);
        if(joined){
            for(int j=0;j<levels;j++){
                if(j<beamPrevLevel)beamStrip(beamPrevX,stem+1,j);
                else if(j>=next)beamStrip(stem-(t==beamLast?11:0),stem+(t==beamLast?1:12),j);
            }
            beamPrevX=stem;beamPrevLevel=levels;
        }else if(level>=3)glyph(stem,end,0xe240+2*(level-3)+!up,INK);
    }
}

/* The brace origin is at its foot. Its design height is one em. */
/* Staff space = 10 pixels. EB-Vivace private glyph order inferred from ink area. */
static int braceSize(int height){
    return height<80?0:height<160?1:height<240?2:3;
}
static void drawBrace(int right,int bottom,int height){
    /* Normalize the actual outline rather than the em or advance box. */
    HFONT brace=CreateFontA(-1000,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    if(!brace){glyphErrors++;return;}
    HFONT normal=music;music=brace;
    WCHAR code=alternateBraces?0xf400+braceSize(height):0xe000;
    static POINT pts[4096];static BYTE types[4096];
    BeginPath(dc);glyph(0,0,code,INK);EndPath(dc);
    int n=GetPath(dc,pts,types,4096);AbortPath(dc);
    music=normal;SelectObject(dc,normal);DeleteObject(brace);
    if(n<2){glyphErrors++;return;}
    int l=pts[0].x,r=l,t=pts[0].y,b=t;
    for(int i=1;i<n;i++){
        l=min(l,pts[i].x);r=max(r,pts[i].x);
        t=min(t,pts[i].y);b=max(b,pts[i].y);
    }
    if(l==r||t==b){glyphErrors++;return;}
    for(int i=0;i<n;i++){
        pts[i].x=right-MulDiv(r-pts[i].x,style.brace,r-l);
        pts[i].y=bottom-MulDiv(b-pts[i].y,height,b-t);
    }
    HGDIOBJ brush=SelectObject(dc,GetStockObject(BLACK_BRUSH));
    BeginPath(dc);PolyDraw(dc,pts,types,n);EndPath(dc);FillPath(dc);
    SelectObject(dc,brush);
}
