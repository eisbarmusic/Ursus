/* GDI uses 40 pixels per em for a 10-pixel staff space. */
static HFONT music;
static char face[LF_FACESIZE];
static int glyphErrors;
typedef DWORD (WINAPI *GlyphIndices)(HDC,LPCWSTR,int,LPWORD,DWORD);

static int alternateBraces;
/* Distances above and below the glyph origin in 1/20 sp. */
static int staffInkDX;
static int meterAdvance[11],digitBottom[10],headRight[GLYPH_METRICS_COUNT],headLeft[GLYPH_METRICS_COUNT],measureHead,headInk;
/* Measure descents in thousandths of an em. A screen-size measurement
   would round away the fractions that matter in vector output. */
static void measureDigits(HDC screen){
    HFONT f=CreateFontA(-1000,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    if(!f)return;
    HGDIOBJ old=SelectObject(screen,f);
    MAT2 identity={{0,1},{0,0},{0,0},{0,1}};
    for(int j=0;j<10;j++){
        GLYPHMETRICS gm;
        if(GetGlyphOutlineW(screen,0xe080+j,GGO_METRICS,&gm,0,NULL,&identity)!=GDI_ERROR){
            int depth=(int)gm.gmBlackBoxY-gm.gmptGlyphOrigin.y;
            if(depth>180&&depth<320)digitBottom[j]=depth;
        }
    }
    for(int j=0;j<GLYPH_METRICS_COUNT;j++){
        if(!((j>=0x50&&j<=0x69)||(j>=0x80&&j<=0x8a)||j>=REST_INDEX||(j>=0x260&&j<=0x264)))continue;
        GLYPHMETRICS gm;
        if(GetGlyphOutlineW(screen,0xe000+j,GGO_METRICS,&gm,0,NULL,&identity)!=GDI_ERROR){
            headRight[j]=MulDiv(gm.gmptGlyphOrigin.x+(int)gm.gmBlackBoxX,160,1000);
            headLeft[j]=MulDiv(gm.gmptGlyphOrigin.x,160,1000);
            inkAbove[j]=MulDiv(gm.gmptGlyphOrigin.y,80,1000);
            inkBelow[j]=MulDiv((int)gm.gmBlackBoxY-gm.gmptGlyphOrigin.y,80,1000);
        }
    }
    SelectObject(screen,old);DeleteObject(f);
}
/* A private face takes precedence over an older system copy for this process.
   Resolve dynamically to keep the installed-font fallback on NT4. */
static int loadBundledMusic(void){
    typedef HANDLE (WINAPI *AddPrivate)(PVOID,DWORD,PVOID,DWORD *);
    AddPrivate add=(AddPrivate)GetProcAddress(GetModuleHandleA("gdi32.dll"),"AddFontMemResourceEx");
    WCHAR path[MAX_PATH];DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!add||!len||len>=MAX_PATH)return 0;
    while(len&&path[len-1]!=L'\\')len--;
    if(!len||len+22>=MAX_PATH)return 0;
    lstrcpyW(path+len,L"Fonts\\EB-Vivace.ttf");
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    DWORD size=GetFileSize(file,NULL),got=0,count=0;
    void *data=size&&size<=8*1024*1024?GlobalAlloc(GMEM_FIXED,size):NULL;
    int ok=data&&ReadFile(file,data,size,&got,NULL)&&got==size&&add(data,size,NULL,&count)&&count;
    CloseHandle(file);
    if(data)GlobalFree(data);
    return ok;
}
static int loadMusic(void){
    loadBundledMusic();
    static const char *names[]={"EB-Vivace Ursus","EB-Vivace","Finale Maestro","Bravura","Leland"};
    static const WCHAR required[]={
        0xe1e7,0xe080,0xe081,0xe082,0xe083,0xe085,0xe086,0xe087,0xe088,0xe089,0xe08a,0xe260,0xe261,0xe262,0xe263,0xe264,
        0xe003,0xe004,0xe000,0xe050,0xe062,0xe05c,0xe069,0xe084,0xe0a2,0xe0a3,0xe0a4,
        0xe240,0xe241,0xe242,0xe243,0xe244,0xe245,0xe246,0xe247,0xe248,0xe249,
        0xe4e3,0xe4e4,0xe4e5,0xe4e6,0xe4e7,0xe4e8,0xe4e9,0xe4ea
    };
    enum { count=sizeof required/sizeof required[0] };
    GlyphIndices indices=(GlyphIndices)GetProcAddress(GetModuleHandleA("gdi32.dll"),"GetGlyphIndicesW");
    HDC screen=GetDC(NULL);
    for(int i=0;i<5;i++){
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
        if(ok&&indices&&i<2){
            WCHAR codes[]={0xf400,0xf401,0xf402,0xf403};
            WORD ids[4];
            alternateBraces=indices(screen,codes,4,ids,1)==4;
            for(int j=0;alternateBraces&&j<4;j++)
                if(!ids[j]||ids[j]==0xffff)alternateBraces=0;
        }
        if(ok){
            SIZE size;
            for(int j=0;j<=10;j++){
                WCHAR code=0xe080+j;
                if(GetTextExtentPoint32W(screen,&code,1,&size))meterAdvance[j]=size.cx;
            }
            for(int j=0;j<3;j++){
                WCHAR code=0xe0a2+j;
                if(GetTextExtentPoint32W(screen,&code,1,&size)&&size.cx>0)chordHeadAdvance[j]=size.cx;
            }
            for(int j=0;j<5+C_COUNT;j++){
                WCHAR code=j<5?0xe260+j:clefs[j-5].glyph;
                if(GetTextExtentPoint32W(screen,&code,1,&size)&&size.cx>0){
                    if(j<5)signAdvance[j]=size.cx;else clefAdvance[j-5]=size.cx;
                }
            }
        }
        SelectObject(screen,old);
        if(ok){measureDigits(screen);music=f;break;}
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
    if(measureHead&&c>=0xe000&&c<=0xe262){
        int edge=headRight[c-0xe000];
        if(!edge)edge=advance(c)*4;
        headInk=max(headInk,x*4+edge+staffInkDX);
    }
    SetTextColor(dc,color);
    UINT align=SetTextAlign(dc,TA_BASELINE|TA_LEFT);
    if(!TextOutW(dc,x,baseline,&c,1))glyphErrors++;
    SetTextAlign(dc,align);
}
static void centered(int x,int y,WCHAR c,COLORREF color){
    glyph(x-advance(c)/2,y,c,color);
}
static int beamStart,beamUp,beamLast;
static int staffX(int a,int t){return local(a,xpos[a][t]);}
static int staffCenters[STAVES];
static int staffBase(int a,int b){return local(a,staffCenters[b]-staffCenters[a]);}
static int staffPitchY(int a,int b,int t,int pitch){
    return staffBase(a,b)+MulDiv(5*(pitchCenter(b,t)-pitch),staffSpace(b),staffSpace(a));
}
static int memberY(int a,int t,const Event *e,int i){
    return staffPitchY(a,memberStaff(a,e,i),t,e->p[i]);
}
static int pitchY(int a,int t,int pitch){
    Event *e=&s.notes[a][t];
    for(int j=0;j<e->n;j++)if(e->p[j]==pitch)return memberY(a,t,e,j);
    return 5*(pitchCenter(a,t)-pitch);
}
static int outerY(int a,int t,int upper){
    Event *e=&s.notes[a][t];int y=0;
    for(int j=0;j<e->n;j++){
        int v=memberY(a,t,e,j);
        if(!j||(upper?v<y:v>y))y=v;
    }
    return y;
}
#include "beam.h"
#include "beam_edit.h"
static void drawDots(int a,int t,int g,int x,int y,int n){
    if(!n)return;
    int screen=s.preview&&!setup&&!assembly&&!printingScore&&!vectorMode;
    int active=screen&&dotActive(a,t,g);
    int dx=active&&dotDragging?dotPreview:s.notes[a][t].dotX[g];
    int state=0;
    if(dx){state=SaveDC(dc);OffsetViewportOrgEx(dc,deviceScale(dx,4),0,NULL);}
    for(int i=0;i<n;i++){
        centered(x+6*i,y,0xe1e7,active?TEAL:INK);
        if(screen&&dotCount<8192){
            POINT p={x+6*i,y};LPtoDP(dc,&p,1);
            dotHits[dotCount++]=(DotHit){a,t,g,p,max(3,deviceScale(3,1))};
        }
    }
    if(state)RestoreDC(dc,state);
}

static void startBeam(int a,int t,int y){
    Event *e=&s.notes[a][t];
    beamStart=t;beamLast=e->beamEnd;joinCount=0;
    beamUp=groupStemsUp(a,t);
    int save=style.beam;if(e->weightOverride)style.beam=e->weightOverride;
    int reach=e->beamReach;
    if(dragging&&editA==a&&editT==t&&virtualHandle())e->beamReach=beamDragX;
    positionBeam(a,t,y);style.beam=save;e->beamReach=reach;
    int upper,lower;
    if(betweenStaves(a,t,&upper,&lower)){
        beamUp=displayStaff(a,0)==lower;
        base=staffBase(a,upper)+staffBase(a,lower);rise=0;
    }
    int left=e->adjustL,right=e->adjustR;
    if(s.preview&&editA==a&&editT==t&&!editGrace){left=editL;right=editR;}
    rememberBeam(a,t,base,base+rise);
    base+=left;rise+=right-left;
    recordBeam(a,t,bx,midY+MulDiv(base,1,2),bx+run,midY+MulDiv(base+rise,1,2));
}
static void measuredJoin(int a,int t,StemJoin q){
    Event *owner=&s.notes[a][beamStart];
    if(!joinCount&&owner->beamEdge<0){
        POINT p={bx,0};LPtoDP(dc,&p,1);
        StemJoin edge=q;edge.x=min(q.x-1,p.x);edge.w=1;edge.rest=1;
        joins[joinCount++]=edge;
    }
    joins[joinCount++]=q;
    if(t!=beamLast)return;
    if(owner->beamEdge>0){
        POINT p={bx+run,0};LPtoDP(dc,&p,1);
        q.x=max(q.x+q.w,p.x-1);q.w=1;q.rest=1;q.cut=0;joins[joinCount++]=q;
    }
    beamKey=objectKey(MASK_BEAM,a,beamStart,0);muteBeam=owner->beamHidden;freeBeam=owner->beamExempt;
    int save=style.beam;if(owner->weightOverride)style.beam=owner->weightOverride;
    finishBeams();style.beam=save;muteBeam=freeBeam=0;
}
static HFONT sizedFont(int percent100){
    return CreateFontA(-max(1,MulDiv(40,percent100,10000)),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
}
/* Coordinates in tenths of a space, except for the accidental edge
   which retains the manual offset's 1/40-sp precision. */
typedef struct {int x,dy,hasSign,signRight40;} LedgerHead;
static int ledgerSpan(const LedgerHead *heads,int n,int level,int width,int pad,int *l,int *r){
    int found=0,cut=0,trim=0;
    for(int i=0;i<n;i++){
        const LedgerHead *h=heads+i;
        /* A second on the staff side of this line needs no extension. */
        if(level<0?h->dy>level:h->dy<level)continue;
        if(!found){*l=h->x;*r=h->x+width;found=1;}
        else{*l=min(*l,h->x);*r=max(*r,h->x+width);}
        if(h->dy==level&&h->hasSign){
            if(!trim||h->signRight40>cut)cut=h->signRight40;
            trim=1;
        }
    }
    if(!found)return 0;
    /* Aim for 0.1 sp of clear space. Never cut into a notehead. */
    int extra=trim?min(pad,max(0,(*l*4-cut-4)/4)):pad;
    *l-=extra;*r+=pad;
    return 1;
}
static int ledgerPad(int scale){
    return ledgerExtension?max(1,MulDiv(ledgerExtension,scale,10000)):0;
}
static void drawLedgers(const LedgerHead *heads,int n,int y,int width,int pad,COLORREF color){
    /* One local drawing unit is the nominal staff-line thickness. */
    int thick=max(1,deviceScale(ledgerPercent,100));
    for(int side=-1;side<=1;side+=2){
        int l,r;
        for(int k=30;ledgerSpan(heads,n,side*k,width,pad,&l,&r);k+=10){
            /* Center on the same band as a one-unit staff line. */
            POINT p[]={{l,y+side*k},{r,y+side*k+1}};
            LPtoDP(dc,p,2);
            int state=deviceSpace();
            int top=p[0].y+(p[1].y-p[0].y-thick)/2;
            box(p[0].x,top,max(1,p[1].x-p[0].x),thick,color);
            RestoreDC(dc,state);
        }
    }
}
static int shadowPitch(Event *e,int chord,int pitch){
    if(!e->dur)return 1;
    if(!chord||!e->n||e->n>=MAXNOTES)return 0;
    for(int i=0;i<e->n;i++)if(e->p[i]==pitch)return 0;
    return 1;
}
static void shadowNote(int a,int px,int y){
    Event *e=&s.notes[a][s.t];
    if(s.rest||!shadowPitch(e,s.chord,s.pitch))return;
    int w=advance(0xe0a4),dy=5*(center(a)-s.pitch);
    if(e->n){
        Event trial=*e;trial.p[trial.n++]=s.pitch;
        px+=chordShift(a,&trial,e->n,stemPointsUp(a,s.t))*(w-1);
    }
    COLORREF dim=RGB(150,165,185);
    LedgerHead h={px-w/2,dy,0,0};
    drawLedgers(&h,1,y,w,ledgerPad(10000),dim);
    centered(px,y+dy,0xe0a4,dim);
}
/* Resolve thickness in local staff spaces before switching to device units.
   A cosmetic GDI pen would export as just one vector unit at every size. */
static void slashStroke(POINT start,POINT end){
    POINT p[]={start,end};
    LPtoDP(dc,p,2);
    int thick=max(1,deviceScale(12,10)); /* 0.12 local staff spaces */
    if(vectorMode){geometry(p,NULL,2,thick);return;}
    int saved=deviceSpace();
    HPEN pen=CreatePen(PS_SOLID,thick,INK);
    SelectObject(dc,pen?pen:GetStockObject(BLACK_PEN));
    Polyline(dc,p,2);
    RestoreDC(dc,saved);
    if(pen)DeleteObject(pen);
}
static void graceSlash(int stem,int mid,int w){
    slashStroke((POINT){stem-w,mid+w/2},(POINT){stem+w+1,mid-w/2-1});
}
static int graceX(int a,int t,int g){
    int x=staffX(a,t);
    Event *e=&s.notes[a][t];
    if(!g||g>e->countGrace)return x;
    int cols[MAXNOTES];
    x-=signColumns(a,e,cols)*(10+signGap[a]);
    for(int i=e->countGrace-1;i>=g-1;i--){
        x-=graceAdvance(e,i);
        if(i!=g-1)x-=graceSignSpace(e,i);
    }
    return x+MulDiv(e->small[g-1].x,1,4);
}
static int graceBaseline(int a,int t,int g){
    Event *e=&s.notes[a][t];
    if(g<1||g>e->countGrace)return 0;
    int b=displayStaff(a,e->small[g-1].cross),p=e->grace[g-1].pitch;
    return staffPitchY(a,b,t,p)-5*(pitchCenter(a,t)-p);
}
static void graceBeam(int a,int t,Event *e,int first,int last,int *pos,StemJoin *group){
    /* An ornament can interrupt the drawing of a longer measured beam. */
    int oldUp=beamUp,oldLast=beamLast,oldCount=joinCount,oldPercent=beamPercent;
    int oldBase=base,oldRise=rise,oldX=bx,oldRun=run,oldY=midY;
    StemJoin *prior=joins;
    Event row[MAX_GRACE]={0};
    int slashed=0,percent=0,oldWeight=beamWeight;
    beamWeight=0;
    for(int i=first;i<=last;i++){
        Grace g=e->grace[i];
        row[i].n=row[i].dur=1;row[i].written=WHOLE>>g.level;row[i].p[0]=g.pitch;
        slashed|=g.slash;
        beamWeight=max(beamWeight,beamWeightFor(1,g.cue));
        percent=max(percent,graceScale(&g)/100);
    }
    beamUp=group[first].up;beamLast=last;
    joins=group+first;joinCount=1+last-first;
    fitBeam(a,first,0,row,pos,t,percent);
    int cross=graceCross(a,e,first);
    if(cross){base=local(a,staffCenters[a+cross]-staffCenters[a]);rise=0;}
    int l=e->small[first].tip,r=e->small[last].tip;
    if(s.preview&&editA==a&&editT==t&&editGrace==first+1){
        l=editL;r=editR;autoL=base;autoR=base+rise;
    }
    if(s.preview&&!setup&&!assembly&&!vectorMode&&!printingScore&&hitCount<512){
        int k=hitCount,oldL=baseL,oldR=baseR;
        baseL=base;baseR=base+rise;
        recordBeam(a,t,bx,MulDiv(base+l,1,2),bx+run,MulDiv(base+rise+r,1,2));
        hits[k].g=first+1;baseL=oldL;baseR=oldR;
    }
    base+=l;rise+=r-l;
    beamKey=objectKey(MASK_BEAM,a,t,first+1);muteBeam=(e->graceBeamHidden>>first)&1;freeBeam=e->beamExempt;
    finishBeams();
    if(slashed&&(!muteBeam||shadows()))WITH_INK(beamKey,freeBeam){
        ghost=muteBeam;
        int dir=beamUp?1:-1;
        int stem=pos[first]+dir*MulDiv(5,graceScale(e->grace+first),10000);
        int reach=max(4,MulDiv(17,percent,100));
        int interval=style.beam*beamWeight+penStyle.gap*percent*100;
        int stack=MulDiv(group[first].levels-1,interval,10000);
        /* Meet the first stem on the head side and exit beyond the primary. */
        slashStroke((POINT){stem-reach/3,MulDiv(base,1,2)+dir*(stack+reach/3)},
                    (POINT){stem+reach,MulDiv(base+slopeAt(stem+reach),1,2)-dir*(reach/2)});
    }
    muteBeam=freeBeam=ghost=0;
    beamWeight=oldWeight;joins=prior;beamUp=oldUp;beamLast=oldLast;joinCount=oldCount;beamPercent=oldPercent;
    base=oldBase;rise=oldRise;bx=oldX;run=oldRun;midY=oldY;
}
static void tremLines(int left,int right,int y,int count,int scale,int tilt);
static void graceRun(int a,int t,Event *e){
    if(!e->countGrace)return;
    HFONT full=music;
    POINT prior={0};int pos[MAX_GRACE];StemJoin group[MAX_GRACE]={0};
    for(int i=0;i<e->countGrace;i++){
        Grace *g=e->grace+i;GraceEdit q=e->small[i];
        int cross=graceCross(a,e,i),target=displayStaff(a,q.cross);
        int staffY=local(a,staffCenters[target]-staffCenters[a]);
        int scale=graceScale(g),z=staffPitchY(a,target,t,g->pitch);
        int x=pos[i]=graceX(a,t,i+1),up=cross?(target!=displayStaff(a,0)?cross>0:cross<0):graceUp(e,i),dir=up?1:-1;
        music=sizedFont(scale);
        WCHAR ch=g->level==0?0xe0a2:g->level==1?0xe0a3:0xe0a4;
        int w=advance(ch),left=x-w/2,stem=up?left+w-1:left,top=z-dir*MulDiv(style.stem,scale,10000);
        if(!q.stem&&!cross)top=up?min(top,staffY):max(top,staffY);
        if(signDragging&&signSelected(a,t,MAXNOTES+i))q.signX=max(-120,min(120,signPreview));
        LedgerHead h={left,z-staffY,g->sign,4*(left-2)+q.signX};
        int visible=!q.hidden||shadows();
        ghost=q.hidden;
        if(visible)WITH_INK(objectKey(MASK_NOTE,a,t,i+1),e->graceExempt&(1<<i)){
            drawLedgers(&h,1,staffY,w,ledgerPad(scale),INK);
            glyph(left,z,ch,INK);
        }
        int sh=signHidden(e,MAXNOTES+i,q.hidden);
        if(g->sign&&(!sh||shadows()))WITH_INK(objectKey(MASK_SIGN,a,t,MAXNOTES+i),(e->graceExempt&(1<<i))||(e->signExempt&(1<<(MAXNOTES+i)))){
                ghost=sh;
                WCHAR sign=0xe25f+g->sign;int sw=advance(sign),sx=left-sw-2+MulDiv(q.signX,1,4);
                glyph(sx,z,sign,INK);recordSign(a,t,MAXNOTES+i,sx,z,sw);
            }
        ghost=q.hidden;
        if(visible&&q.dots)WITH_INK(objectKey(MASK_NOTE,a,t,i+1),e->graceExempt&(1<<i))drawDots(a,t,i+1,left+w+2,z%10?z:z-5,q.dots);
        int owner=graceOwner(e,i);
        POINT pt={stem,z+(top-z)*2/3};
        LPtoDP(dc,&pt,1);pt.y+=deviceScale(q.tip,4);
        if(visible&&q.trem>0){
            int half=max(1,deviceScale(7*scale,10000));
            tremLines(pt.x-half,pt.x+half,pt.y,q.trem,scale/100,-half/2);
        }else if(visible&&i&&e->small[i-1].trem<0&&!e->small[i-1].hidden){
            int gap=max(1,(pt.x-prior.x)/3);
            tremLines(prior.x+gap,pt.x-gap,(pt.y+prior.y)/2,-e->small[i-1].trem,scale/100,(pt.y-prior.y)/3);
        }
        prior=pt;
        if(g->level&&(visible||owner>=0)){
            group[i]=headJoin(left,z,w,up,scale,ch);
            if(owner>=0){
                group[i].levels=g->level-2;group[i].cut=q.cut;group[i].inkKey=objectKey(MASK_NOTE,a,t,i+1);group[i].hidden=q.hidden;group[i].exempt=e->graceExempt&(1<<i);
                if(e->small[owner].end==i)graceBeam(a,t,e,owner,i,pos,group);
            }else WITH_INK(objectKey(MASK_NOTE,a,t,i+1),e->graceExempt&(1<<i)){
                singleStem(group[i],top,stem,g->level>=3?0xe240+2*(g->level-3)+!up:0,q.tip);
                int mid=top+(z-top)*2/5+MulDiv(q.tip,1,4);
                if(g->slash&&up)graceSlash(stem,mid,w);
                if(g->slash&&!up)slashStroke((POINT){stem-w,mid-w/2},(POINT){stem+w+1,mid+w/2+1});
            }
        }
        ghost=0;SelectObject(dc,full);DeleteObject(music);music=full;
    }
}
static int stemLength(const Event *e){
    int length=e->stemOverride?e->stemOverride:style.stem;
    return e->cue?MulDiv(length,cuePercent,100):length;
}
/* Compute the automatic tip before applying any user nudge. For a
   routed chord, measure to the staff of the head nearest the tip. */
static int naturalLength(int a,int t,Event *e,int up,int edge){
    int length=stemLength(e);
    if(e->stem||e->stemOverride||voice(a))return length;
    for(int j=0;j<e->n;j++)if(memberY(a,t,e,j)==edge){
        int distance=edge-staffBase(a,memberStaff(a,e,j));
        return max(length,up?distance:-distance);
    }
    return length;
}
static int freeStem(int a,int t){
    Event *e=&s.notes[a][t];
    return e->n&&written(e)<WHOLE&&beamOwner(a,t)<0;
}
/* Keep the free tip on the correct side of the outermost head. */
static int stemOffset(int length,int up,int value){
    int room=max(0,4*(length-SP(1)));
    return up?min(value,room):max(value,-room);
}
static int nudgeStem(int key){
    int a=s.staff,t=s.t;
    if(!s.preview||!freeStem(a,t)){
        notice="Select an unbeamed stem. Use F6 to adjust beams.";return 0;
    }
    Event *e=&s.notes[a][t];
    int next=gridArrow(e->stemY,key==VK_UP?-1:1,4);
    int v=key==VK_HOME?0:stemOffset(stemLength(e),stemPointsUp(a,t),next);
    if(v==e->stemY||magnitude(v)>320||!saveBatch(a))return 0;
    draft.notes[a][t].stemY=e->stemY=v;
    notice="Stem tip   Ctrl+Home to reset";return 1;
}
/* Tremolos use the same perpendicular thickness and clear gap as beams. */
static void tremHandle(int a,int t,int part,int x,int y,int limit);
static void tremLines(int left,int right,int y,int count,int scale,int tilt){
    int w=right-left;if(w<1)return;
    int thick=max(1,projected(deviceScale(style.beam*scale,100),w,tilt));
    int step=max(thick+1,projected(deviceScale((style.beam+penStyle.gap)*scale,100),w,tilt));
    int state=deviceSpace();
    y-=(step*(count-1)+thick+tilt)/2;
    if(ghost)SelectObject(dc,GetStockObject(LTGRAY_BRUSH));
    if(vectorMode)beginGeometry(-1);
    for(int i=0;i<count;i++,y+=step)strip(left,right,y,y+tilt,thick);
    if(vectorMode)endGeometry(-1);
    RestoreDC(dc,state);
}
typedef struct {int a,t,j;POINT centre;int size;} NoteHit;
static NoteHit noteHits[16384];
static int noteCount;
/* Marks are painted immediately after the current staff. Keep the
   actual tips for that pass, including slope and manual stem edits. */
static int lineTip[LIMIT+1];
static void event(int a,int t,int x,int y,Event *e){
    static int tx,ty,tu,tt;
    int prev=e->n&&t?previous(a,t):-1;
    int first=e->trem<0&&tremPair(a,t);
    int second=prev>=0&&s.notes[a][prev].trem<0&&prev+s.notes[a][prev].dur==t&&tremPair(a,prev);
    int lo=1000000,hi=-1000000 /* include distant staves */,level=0;
    for(int d=written(e);d<WHOLE;d*=2)level++;
    level=min(level,11)-(first||second);
    lineTip[t]=t<=beamLast?MulDiv(base+slopeAt(x),1,2):0;
    if(!e->n){
        if(t<=beamLast){
            int scale=e->cue?cuePercent:100;
            int start=t==beamStart&&s.notes[a][beamStart].beamEdge>=0;
            int end=t==beamLast&&s.notes[a][beamStart].beamEdge<=0;
            POINT p={start||end?restEdge(x,level,end,scale):x,0};LPtoDP(dc,&p,1);
            measuredJoin(a,t,(StemJoin){p.x-end,0,1,level-2,e->cut,beamUp,0,1});
        }
        y+=restY(a,e);
        if(!e->hidden||shadows())WITH_INK(objectKey(MASK_REST,a,t,0),e->exempt){
            ghost=e->hidden;centered(x,y-(level==0?10:0),REST_GLYPH+level,INK);
            drawDots(a,t,0,x+advance(REST_GLYPH+level)/2+5,y-5,e->dots);ghost=0;
        }
        return;
    }
    WCHAR head=level==0?0xe0a2:level==1?0xe0a3:0xe0a4;
    int width=advance(head),left=x-width/2;
    int columns[MAXNOTES]={0};signColumns(a,e,columns);
    if(shadows())for(int j=0;j<e->n;j++)if(e->accidental[j]&&neglectedSign(e,j))columns[j]=1;
    int depths[MAXNOTES+1]={0},signWidth[MAXNOTES]={0};
    LedgerHead heads[MAXNOTES]={0};
    for(int i=0;i<e->n;i++){
        heads[i].dy=memberY(a,t,e,i);
        int z=y+heads[i].dy;lo=min(lo,z);hi=max(hi,z);
        if(columns[i]){
            int w=signWidth[i]=advance(e->accidental[i]);
            if(!neglectedSign(e,i))depths[columns[i]]=max(depths[columns[i]],max(9,w+onsetGap[a][t]));
        }
    }
    for(int i=1;i<=MAXNOTES;i++)depths[i]+=depths[i-1];
    int dotRows[MAXNOTES],joined=t<=beamLast;
    int up=joined||movedEvent(e)?stemPointsUp(a,t):stemUp(a,e,lo+hi>2*y);
    if(second&&!e->stem)up=tu;
    int leftmost=left,rightmost=left;
    for(int i=0;i<e->n;i++){
        int v=heads[i].x=left+chordShift(a,e,i,up)*(width-1);
        leftmost=min(leftmost,v);rightmost=max(rightmost,v);
    }
    for(int i=0;i<e->n;i++)if(columns[i]){
        int moving=signSelected(a,t,i)&&s.preview&&!setup&&signDragging;
        int edge=leftmost-onsetGap[a][t]-depths[columns[i]-1]-voiceShift(a,t)-extraSignSpace(a,t,onsetGap[a][t]);
        heads[i].hasSign=!neglectedSign(e,i);
        heads[i].signRight40=4*edge+(moving?signPreview:e->signX[i]);
    }
    ghost=e->hidden;
    if(visiblePart(e,INK_LEDGER))WITH_INK(objectKey(MASK_NOTE,a,t,0),e->exempt){
        for(int i=0;i<e->n;i++){
            int b=memberStaff(a,e,i),n=0,seen=0;
            for(int j=0;j<i;j++)if(memberStaff(a,e,j)==b)seen=1;
            if(seen)continue;
            LedgerHead group[MAXNOTES];
            for(int j=i;j<e->n;j++)if(memberStaff(a,e,j)==b){
                group[n]=heads[j];group[n++].dy=5*(pitchCenter(b,t)-e->p[j]);
            }
            int st=SaveDC(dc);OffsetViewportOrgEx(dc,0,deviceScale(y+staffBase(a,b),1),NULL);
            ScaleViewportExtEx(dc,1,1,staffSpace(b),staffSpace(a),NULL);
            drawLedgers(group,n,0,width,ledgerPad(e->cue?cuePercent*100:10000),INK);
            RestoreDC(dc,st);
        }
    }
    for(int i=0;i<e->n;i++){
        int z=y+heads[i].dy;
        if(s.preview&&!setup&&!assembly&&!printingScore&&!vectorMode&&noteCount<16384&&
           (!partHidden(e,INK_HEAD)||shadows())){
            POINT centre={heads[i].x+width/2,z};LPtoDP(dc,&centre,1);
            noteHits[noteCount++]=(NoteHit){a,t,i,centre,max(3,deviceScale(width,2))};
        }
        if(visiblePart(e,INK_HEAD))WITH_INK(objectKey(MASK_NOTE,a,t,0),e->exempt)glyph(heads[i].x,z,head,!assembly&&!printingScore&&!vectorMode&&!setup&&(selectedMembers(a,t)&(1u<<i))?TEAL:INK);
        int sh=signHidden(e,i,e->hidden);
        if(columns[i]&&(!sh||shadows()))WITH_INK(objectKey(MASK_SIGN,a,t,i),e->exempt||(e->signExempt&(1<<i))){
            ghost=sh;
            WCHAR sign=e->accidental[i];
            int active=signSelected(a,t,i)&&s.preview&&!setup;
            int w=signWidth[i];
            POINT start={heads[i].signRight40-4*w,0};
            int state=SaveDC(dc);
            ScaleWindowExtEx(dc,4,1,4,1,NULL);LPtoDP(dc,&start,1);
            RestoreDC(dc,state);state=SaveDC(dc);
            SetViewportOrgEx(dc,start.x,start.y,NULL);
            glyph(0,z,sign,active?TEAL:INK);
            recordSign(a,t,i,0,z,w);RestoreDC(dc,state);
        }
        ghost=e->hidden;
        if(e->dots&&visiblePart(e,INK_DOTS))WITH_INK(objectKey(MASK_NOTE,a,t,0),e->exempt){
            int b=memberStaff(a,e,i);
            int row=z-((pitchCenter(b,t)-e->p[i])%2?0:MulDiv(5,staffSpace(b),staffSpace(a)));
            for(int j=0;j<i;j++)if(dotRows[j]==row){row+=10;j=-1;}
            dotRows[i]=row;
            drawDots(a,t,0,rightmost+width+5,row,e->dots);
        }
    }
    int length=naturalLength(a,t,e,up,(up?lo:hi)-y);
    if(first||second||e->trem>0)WITH_INK(objectKey(MASK_NOTE,a,t,0),e->exempt){
        int scale=e->cue?cuePercent:100,dir=up?-1:1;
        int edge=up?lo:hi;
        POINT pt={level?left+(up?width-1:0):x,edge+dir*(level?length-stemLength(e)/3:23)};
        LPtoDP(dc,&pt,1);
        /* A pair follows two independent stem tips, including manual edits.
           Keep its centre one third of a normal stem back from each tip. */
        if(level&&(first||second))
            pt.y+=deviceScale(stemOffset(length,up,e->stemY),4);
        int half=max(1,deviceScale(7*scale,100));
        if(first){tt=t;tx=pt.x;ty=pt.y;tu=up;}
        else if(second){
            Event *owner=s.notes[a]+tt;
            int gap=max(1,deviceScale(20,1)),shaft=max(1,deviceScale(scale,100));
            int l=tx+gap+(level?shaft:0),r=pt.x-gap;
            int room=r-l-max(1,deviceScale(5,1));
            if(room<0){/* Overfull system: keep the symbol visible until RSP. */
                l=tx+(pt.x-tx)/3;r=pt.x-(pt.x-tx)/3;room=0;
            }
            int dx=min(room,max(0,deviceScale(owner->tremDelta[0],4)));
            int dr=min(room-dx,max(0,-deviceScale(owner->tremDelta[2],4)));
            /* Sample the same slope at the inset endpoints. Shortening the
               strokes must not steepen the tremolo. */
            int span=max(1,pt.x-tx);
            int yl=ty+MulDiv(l+dx-tx,pt.y-ty,span)+deviceScale(owner->tremDelta[1],4);
            int yr=ty+MulDiv(r-dr-tx,pt.y-ty,span)+deviceScale(owner->tremDelta[3],4);
            if(visiblePart(owner,INK_TREM))tremLines(l+dx,r-dr,(yl+yr)/2,-owner->trem,scale,yr-yl);
            tremHandle(a,tt,0,l+dx,yl,MulDiv(room,40,max(1,deviceScale(10,1))));
            tremHandle(a,tt,1,r-dr,yr,MulDiv(room,40,max(1,deviceScale(10,1))));
        }else if(visiblePart(e,INK_TREM))tremLines(pt.x-half,pt.x+half,pt.y,e->trem,scale,-half/2);
    }
    if(level){
        int stem=left+(up?width-1:0);
        int outer=up?lo-length:hi+length;
        if(joined)lineTip[t]=MulDiv(base+slopeAt(stem),1,2);
        else if(!partHidden(e,INK_STEM)||(level>=3&&!partHidden(e,INK_FLAG)))
            lineTip[t]=outer-y+MulDiv(stemOffset(length,up,e->stemY),1,4);
        StemJoin q=headJoin(left,up?hi:lo,width,up,e->cue?cuePercent*100:10000,head);
        if(joined){
            q.inkKey=objectKey(MASK_NOTE,a,t,0);q.hidden=partHidden(e,INK_STEM);q.exempt=e->exempt;q.cut=e->cut;q.levels=level-2;measuredJoin(a,t,q);
         }else WITH_INK(objectKey(MASK_NOTE,a,t,0),e->exempt){
            int off=stemOffset(length,up,e->stemY);
            if(visiblePart(e,INK_STEM))singleStem(q,outer,stem,0,off);
            if(level>=3&&visiblePart(e,INK_FLAG)){
                POINT p={stem,outer};LPtoDP(dc,&p,1);
                int st=SaveDC(dc);OffsetViewportOrgEx(dc,q.x-p.x,deviceScale(off,4),NULL);
                glyph(stem,outer,0xe240+2*(level-3)+!up,INK);RestoreDC(dc,st);
            }
        }
    }
    ghost=0;
}

/* Automatic braces share one outline and the house-style width.
   Changing the span then stretches only the vertical coordinates.
   BRC 1-4 remain explicit optical variants. */
static WCHAR braceCode(int kind){
    return alternateBraces?0xf400+(kind>=3?kind-3:2):0xe000;
}
static void drawBrace(int right,int bottom,int height,int kind){
    /* Normalize the actual outline rather than the em or advance box. */
    HFONT brace=CreateFontA(-1000,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    if(!brace){glyphErrors++;return;}
    HFONT normal=music;music=brace;
    WCHAR code=braceCode(kind);
    static POINT pts[4096];static BYTE types[4096];
    /* Capture the raw outline locally. Only export the fitted brace. */
    int output=vectorMode;vectorMode=0;
    BeginPath(dc);glyph(0,0,code,INK);EndPath(dc);
    vectorMode=output;
    int n=GetPath(dc,pts,types,4096);AbortPath(dc);
    music=normal;SelectObject(dc,normal);DeleteObject(brace);
    if(n<2){glyphErrors++;return;}
    int l=pts[0].x,r=l,t=pts[0].y,b=t;
    for(int i=1;i<n;i++){
        l=min(l,pts[i].x);r=max(r,pts[i].x);
        t=min(t,pts[i].y);b=max(b,pts[i].y);
    }
    if(l==r||t==b){glyphErrors++;return;}
    /* Fit endpoints and handles in the same high-precision transform. */
    int scale=vectorMode?1000:zoom;
    for(int i=0;i<n;i++){
        pts[i].x=right*scale-MulDiv(r-pts[i].x,style.brace*scale,r-l);
        pts[i].y=bottom*scale-MulDiv(b-pts[i].y,height*scale,b-t);
        int factor=vectorMode?100:1;
        pts[i].x=pageOriginX*factor+MulDiv(pts[i].x,sliceSpace(),10*deviceRef()/(vectorMode?10:1));
        pts[i].y=pageOriginY*factor+MulDiv(pts[i].y,sliceSpace(),10*deviceRef()/(vectorMode?10:1));
    }
    if(vectorMode){fineGeometry(pts,types,n);return;}
    int fitState=deviceSpace();
    HGDIOBJ brush=SelectObject(dc,GetStockObject(ghost?LTGRAY_BRUSH:BLACK_BRUSH));
    BeginPath(dc);PolyDraw(dc,pts,types,n);EndPath(dc);FillPath(dc);
    SelectObject(dc,brush);RestoreDC(dc,fitState);
}










