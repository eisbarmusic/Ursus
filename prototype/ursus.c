#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifndef WM_MOUSEHWHEEL
#define WM_MOUSEHWHEEL 0x020E
#endif
/* No CRT startup or runtime dependency. */
void *memcpy(void *dst,const void *src,unsigned n){
    volatile char *d=dst;const char *b=src;while(n--)*d++=*b++;return dst;
}
void *memset(void *dst,int v,unsigned n){
    volatile char *d=dst;while(n--)*d++=(char)v;return dst;
}
/* In unattended tests a modal prompt has no operator. Report the
   call site as the failing source line instead of blocking the runner. */
static int unattended;
/* Background walkthroughs should not inherit physical modifier keys. */
#define GetKeyState(key) (unattended?0:GetKeyState(key))
static void testStep(int line){
    if(!unattended)return;
    char buf[48];DWORD written;
    int n=wsprintfA(buf,"Last check: %d\r\n",line);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),buf,n,&written,NULL);
}
#define MessageBoxA(w,t,c,f) (unattended?(ExitProcess(__LINE__),0):MessageBoxA(w,t,c,f))
#define MessageBoxW(w,t,c,f) (unattended?(ExitProcess(__LINE__),0):MessageBoxW(w,t,c,f))
#include "model.h"
#include "layout.h"
#include "marks.h"
#include "setup.h"
#include "project.h"
static HDC dc;
static int pageOriginX,pageOriginY;
static int zoom=10;
static int scorePixels(int d){return MulDiv(d,zoom*sliceSpace(),10*deviceRef());}
static int scoreX(int x){return pageOriginX+scorePixels(x);}
static int scoreY(int y){return pageOriginY+scorePixels(y);}
static int paintOK,systemX,panX,panMax;
static int probeStaffId;
static POINT staffPixel;
static COLORREF staffBackdrop;
static HFONT ui;
static int showHidden=1,ghost;
#define INK (ghost?RGB(175,185,198):RGB(0,0,0))
#define GUIDE_INK RGB(218,232,250)
#define TEAL RGB(0,65,160)
#define DIM RGB(90,90,90)
#define RED RGB(199,55,40)
#define PAPER RGB(255,255,255)
#include "vector.h"
#include "ink.h"
static void box(int x,int y,int w,int h,COLORREF color){
    if(w<=0||h<=0)return;
    if(vectorMode){
        POINT q[]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};
        vectorPoints(dc,q,4,0);return;
    }
    RECT r={x,y,x+w,y+h};
    int savedDC=0;
    if(w<=3||h<=3){
        LPtoDP(dc,(POINT *)&r,2);savedDC=SaveDC(dc);
        SetMapMode(dc,MM_TEXT);SetViewportOrgEx(dc,0,0,NULL);
        r.right=max(r.left+1,r.right);r.bottom=max(r.top+1,r.bottom);
    }
    HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);if(savedDC)RestoreDC(dc,savedDC);
}
static void label(int x,int y,HFONT font,COLORREF c,const char *str){
    SelectObject(dc,font);SetTextColor(dc,c);TextOutA(dc,x,y,str,lstrlenA(str));
}
#include "accidental_edit.h"
#include "smufl.h"
#include "rich.h"
#include "mark_draw.h"
#include "tuplet_edit.h"
#include "house_dialog.h"
#include "staff_edit.h"
static void timeDigit(int x,int y,int digit){
    /* Aim half a line thickness into the staff line. Offset in device
       space so the correction survives sub-tenth-sp vector resolution. */
    int shift=digitBottom[digit]?deviceScale(1050-4*digitBottom[digit],100):0;
    if(shift)OffsetViewportOrgEx(dc,0,shift,NULL);
    glyph(x,y,0xe080+digit,INK);
    if(shift)OffsetViewportOrgEx(dc,0,-shift,NULL);
}
static void digits(int x,int y,int n){
    int width=advance(0xe080+n%10);
    if(n<10){timeDigit(x-width/2,y,n);return;}
    int first=advance(0xe081);
    x-=(first+width)/2;
    timeDigit(x,y,1);timeDigit(x+first,y,n%10);
}
static void staffMeter(int a,int b,int tick,int x,int y,int common,int num,int den){
    StaffRef ref={b,a,SC_TIME,0};
    if(common){staffGlyph(ref,tick,x,y,0xe08a,1,100);return;}
    for(int j=0;j<2;j++){
        ref.part=j+1;
        int n=j?den:num,cy=y+(j?10:-10);
        int width=advance(0xe080+n%10)+(n>=10?advance(0xe081):0);
        int state=staffBegin(ref,tick,x-width/2,cy,width,10,10);
        if(state){digits(x,cy,n);staffEnd(state);}
    }
}
static int keyOffset(int key,int n){return key<0?(102*n+5)/10:12*n;}
static int headClefX,headKeyX,headMeterX;
static int inkLeft(WCHAR c){return MulDiv(headLeft[c-0xe000],1,4);}
static int inkWidth(WCHAR c,int fallback){
    int v=headRight[c-0xe000]-headLeft[c-0xe000];return v>0?(v+3)/4:fallback;
}
static int digitsWidth(int n){return inkWidth(0xe080+n%10,14)+(n>=10?inkWidth(0xe081,14):0);}
/* Measure the ink either side of the centre used by staffMeter.
   Include the advance between digits, but not the outer side bearings. */
static void meterExtent(int n,int *left,int *right){
    int last=n<0?10:n%10,first=n>=10?1:last;
    int w=meterAdvance[last],prefix=n>=10?meterAdvance[1]:0;
    int start=-(w+prefix)/2;
    int l=start+inkLeft(0xe080+first);
    int r=start+prefix+inkLeft(0xe080+last)+inkWidth(0xe080+last,w?w:14);
    *left=min(*left,l);*right=max(*right,r);
}
static CourtesyPlan courtesyPlan(int a,Signature q){
    CourtesyPlan p={0};
    KeyPlan k=keyPlan(a,cfg.bars,q);
    int x=COURTESY_GAP;
    int key=(k.naturals||k.signs)&&reserves(q,2)&&!staffNeglected(a,SC_KEY,SC_NEXT);
    int meter=q.num&&reserves(q,1)&&!staffNeglected(a,SC_TIME,SC_NEXT);
    p.natural=x-inkLeft(0xe261);
    if(k.naturals)x+=(k.naturals-1)*KEY_STEP+inkWidth(0xe261,6);
    if(k.signs&&k.naturals)x+=COURTESY_GAP;
    WCHAR code=k.value>0?0xe262:0xe260;
    p.key=x-inkLeft(code);
    if(k.signs)x+=(k.signs-1)*KEY_STEP+inkWidth(code,9);
    if(key)x+=staffExtra(a,SC_KEY,SC_NEXT,1)+COURTESY_GAP;
    else x=COURTESY_GAP;
    if(q.num){
        int l=0,r=0;
        if(q.common)meterExtent(-1,&l,&r);
        else{meterExtent(q.num,&l,&r);meterExtent(q.den,&l,&r);}
        p.meter=x-l;
        if(meter)x+=r-l+staffExtra(a,SC_TIME,SC_NEXT,1)+COURTESY_GAP;
    }
    p.width=key||meter?x:0;
    return p;
}
static int measureHeadColumns(void){
    int clef=0,key=0,meter=0,pad=0,extra=0;
    for(int a=0;a<cfg.count;a++)if(!merged(a)){
        Signature q=cfg.change[a][0];int k=initialKey(a);
        pad=max(pad,scaled(a,10));
        int w=inkWidth(clefs[cfg.bass[a]].glyph,35);
        if(!staffNeglected(a,SC_HEAD,0))clef=max(clef,scaled(a,w+staffExtra(a,SC_HEAD,0,1)));
        if(k&&reserves(q,2)&&!staffNeglected(a,SC_KEY,0)){
            w=keyOffset(k,magnitude(k)-1)+inkWidth(k>0?0xe262:0xe260,12);
            key=max(key,scaled(a,w+staffExtra(a,SC_KEY,0,1)));
        }
        if(reserves(q,1)&&!staffNeglected(a,SC_TIME,0)){
            w=(q.num?q.common:cfg.common)?inkWidth(0xe08a,24):max(digitsWidth(q.num?q.num:cfg.num),digitsWidth(q.num?q.den:cfg.den));
            meter=max(meter,scaled(a,w+2*staffExtra(a,SC_TIME,0,1)));
        }
        extra=max(extra,scaled(a,16));
    }
    headClefX=pad;headKeyX=headClefX+clef+(clef?pad:0);
    headMeterX=headKeyX+(key?key+pad:0)+meter/2;
    return headMeterX+meter/2+extra;
}
static int hitY[STAVES];
static void smallClef(int a,int t,int px,int y,Event *e){
    HFONT old=music;
    music=CreateFontA(-MulDiv(40,style.small,100),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    int b=t==endOf(a)?cfg.bars:clefBar(a,t),id=e->clef-1,state=SaveDC(dc);
    WCHAR code=clefs[id].glyph;
    int x=b?0:px-graceWidth(e)-signReach(a,t,onsetGap[a][t])-6-changeClefWidth(id);
    if(b){
        /* Align the actual outline with the rule, independent of the
           following accidental, note offset, or time/key change. */
        static POINT pts[2048];static BYTE types[2048];
        int mode=vectorMode;vectorMode=0;
        BeginPath(dc);glyph(0,0,code,INK);EndPath(dc);vectorMode=mode;
        int temp=deviceSpace(),n=GetPath(dc,pts,types,2048);
        RestoreDC(dc,temp);AbortPath(dc);
        int edge=n>0?pts[0].x:deviceScale(advance(code),1);
        for(int j=1;j<n;j++)edge=max(edge,pts[j].x);
        OffsetViewportOrgEx(dc,scoreX(lines[a][b])-deviceScale(clefGap40(1),4)-edge,0,NULL);
        if(b==cfg.bars){
            /* Keep the continuation clear of the outgoing clef. */
            int width=MulDiv(clefAdvance[id],style.small*4,100);
            if(n>0){
                int left=pts[0].x;
                for(int j=1;j<n;j++)left=min(left,pts[j].x);
                width=dragUnits(a,edge-left);
            }
            StaffOffset move=staffLive((StaffRef){0,a,SC_LAST,0});
            if(!move.hidden)outgoingX[a]-=clefGap40(1)+width-move.x;
            if(voice(a)>0&&merged(a+1))outgoingX[a+1]=outgoingX[a];
        }
        x=0;
    }else OffsetViewportOrgEx(dc,-deviceScale(clefGap40(0),4),0,NULL);
    staffGlyph((StaffRef){b==cfg.bars?0:t,a,b==cfg.bars?SC_LAST:SC_CLEF,0},t,x,y+clefs[id].offset,code,0,style.small);
    RestoreDC(dc,state);SelectObject(dc,old);DeleteObject(music);music=old;
}
/* Use the same reference-space x coordinates for staves and connectors. */
static void ruleStroke(int x,int y,int width,int height){
    POINT p[2]={{x,y},{x+width,y+height}};
    LPtoDP(dc,p,2);
    /* LPtoDP already included the Layout system's page origin. */
    int state=deviceSpace();
    int w=max(1,p[1].x-p[0].x);
    box(p[1].x-w,p[0].y,w,max(1,p[1].y-p[0].y),INK);RestoreDC(dc,state);
}
static void drawRule(int kind,int x,int top,int height,int staff){
    const Rule *r=rules+kind;
    ruleStroke(x+r->thin,top,rules[BL_SINGLE].width,height);
    if(r->second>=0)ruleStroke(x+r->second,top,rules[BL_SINGLE].width,height);
    if(r->thick>=0)ruleStroke(x+r->thick,top,5,height);
    if(staff<0)return;
    for(int i=0;i<2;i++){
        int d=i?r->dotR:r->dotL;
        if(d<0)continue;
        HGDIOBJ brush=SelectObject(dc,GetStockObject(BLACK_BRUSH)),pen=SelectObject(dc,GetStockObject(NULL_PEN));
        for(int j=0;j<2;j++){
            int y=top+scaled(staff,15+10*j);
            Ellipse(dc,x+d-3,y-3,x+d+3,y+3);
        }
        SelectObject(dc,brush);SelectObject(dc,pen);
    }
}
static void drawStaff(int a,int x,int y,int right){
    hitY[a]=scoreY(y);
    int state=SaveDC(dc);
    SetWindowExtEx(dc,10*deviceRef(),10*deviceRef(),NULL);
    SetViewportExtEx(dc,zoom*staffSpace(a),zoom*staffSpace(a),NULL);
    SetViewportOrgEx(dc,pageOriginX,hitY[a],NULL);
    y=0;x=local(a,x);right=local(a,right);
    beamLast=-1;
    if(!setup&&!s.preview){
        int last=tail(a);
        for(int i=0;i<last;){
            if(s.notes[a][i].dur){i+=s.notes[a][i].dur;continue;}
            int next=i+capacity(a,i);
            box(staffX(a,i)-7,-20,max(1,staffX(a,next)-staffX(a,i)-2),41,RGB(255,214,215));i=next;
        }
    }
    if(!merged(a)){
    if(extensions&&!setup&&!assembly)for(int i=3;i<=7;i++){
        box(x,y-i*10,right-x,1,GUIDE_INK);
        box(x,y+i*10,right-x,1,GUIDE_INK);
    }
    if(!vectorMode){
        StaffOffset linesEdit=staffLive((StaffRef){0,a,SC_LINES,0});
        if(!linesEdit.hidden||shadows())WITH_INK(componentKey(((StaffRef){0,a,SC_LINES,0})),linesEdit.exempt){
            ghost=linesEdit.hidden;
            for(int i=-staffHalfSpan(a);i<=staffHalfSpan(a);i+=10)box(x,y+i,right-x,1,INK);
            ghost=0;
        }
    }

    measureHead=1;headInk=x*4;
    int id=cfg.bass[a];
    WCHAR cg=clefs[id].glyph;
    staffGlyph((StaffRef){0,a,SC_HEAD,0},0,x+local(a,headClefX)-inkLeft(cg),y+clefs[id].offset,cg,0,100);
    int k=initialKey(a);WCHAR kg=k>0?0xe262:0xe260;
    if(!(cfg.change[a][0].hidden&2))for(int i=0;i<magnitude(k);i++){
        int step=keyStep(id,k,i);
        staffGlyph((StaffRef){0,a,SC_KEY,i+1},0,x+local(a,headKeyX)+keyOffset(k,i)-inkLeft(kg)+advance(kg)/2,y-5*step,kg,1,100);
    }
    Signature first=cfg.change[a][0];
    int meter=x+local(a,headMeterX);
    if(!(first.hidden&1))staffMeter(a,0,0,meter,y,first.num?first.common:cfg.common,first.num?first.num:cfg.num,first.num?first.den:cfg.den);
    measureHead=0;
    incomingX[a]=headInk+MulDiv(incomingGap,40,100);
    if(voice(a)>0&&merged(a+1))incomingX[a+1]=incomingX[a];
    for(int b=1;b<=cfg.bars;b++){
        int final=b==cfg.bars,t=barStart(&cfg,a,b),slot=final?SC_NEXT:signatureSlot(b);
        Signature q=final?cfg.next[a].sig:cfg.change[a][b];
        int clef=clefAt(a,final?t-1:t);
        if(final&&cfg.next[a].clef){
            Event change={0};change.clef=cfg.next[a].clef;
            smallClef(a,t,0,y,&change);clef=change.clef-1;
        }
        int edge=local(a,lines[a][b]+rules[cfg.rule[a][b]].width);
        CourtesyPlan plan={0};
        if(final)plan=courtesyPlan(a,q);
        int left=edge+(final?plan.natural:11);
        if(q.key&&reserves(q,2)){
            KeyPlan k=keyPlan(a,b,q);
            for(int j=0;j<k.naturals;j++,left+=KEY_STEP)
                if(!(q.hidden&2))staffGlyph((StaffRef){slot,a,SC_KEY,j+1},t,left,y-5*keyStep(clef,k.oldKey,k.first+j),0xe261,!final,100);
            if(final)left=edge+plan.key;
            else if(k.naturals&&k.signs)left+=CANCEL_STEP-KEY_STEP;
            for(int j=0;j<k.signs;j++,left+=KEY_STEP)
                if(!(q.hidden&2))staffGlyph((StaffRef){slot,a,SC_KEY,k.naturals+j+1},t,left,y-5*keyStep(clef,k.value,j),k.value>0?0xe262:0xe260,!final,100);
            if(k.signs||k.naturals)left+=8;
        }
        if(q.num&&!(q.hidden&1)){
            staffMeter(a,slot,t,final?edge+plan.meter:left+9,y,q.common,q.num,q.den);
        }
    }
    }
    /* Underpaint the candidate so committed notes and lines stay black. */
    if(!setup&&!s.preview&&a==s.staff)shadowNote(a,staffX(a,s.t),y);
    int last=tail(a);
    for(int t=0;t<last;){
        Event *e=&s.notes[a][t];
        int px=staffX(a,t);
        graceRun(a,t,e);
        if(e->clef&&!merged(a))smallClef(a,t,px,y,e);
        if(e->dur){
            HFONT original=music;if(e->cue)music=sizedFont(cuePercent*100);
            if((e->beamEnd||e->beamEdge)&&beamable(a,t,e->beamEnd))startBeam(a,t,y);
            for(int inner=0;e->actual&&inner<=!!e->slot.n;inner++){
                if(e->slot.unit?(inner?e->slot.inside:slotStart(t,e)!=t):e->index)continue;
                int lastTime=e->slot.unit?previous(a,inner?innerStop(t,e):slotStop(t,e)):
                    t+tupletTime(e->actual-1,e->written,e->actual,e->normal);
                if(lastTime<t)continue;
                if(lastTime<endOf(a)){
                    int l=px-6,r=staffX(a,lastTime)+6,m=(l+r)/2;
                    int top=-67,bottom=67;
                    int nested=0;
                    for(int u=t;u<=lastTime;){
                        Event *v=&s.notes[a][u];if(!v->dur)break;
                        if(v->slot.n)nested=1;
                        for(int h=0;h<v->n;h++){
                            int z=memberY(a,u,v,h);
                            top=min(top,z-52);bottom=max(bottom,z+52);
                        }
                        u+=v->dur;
                    }
                    if(lastTime==t){l=px-16;r=px+16;}
                    int follows=(inner||!nested)&&e->beamEnd==lastTime&&beamLast==lastTime;
                    int below=follows&&!beamUp;
                    if((inner?e->innerMode:e->bracketMode)&TUP_FLIP){below=!below;follows=0;}
                    if(follows)top=midY+MulDiv(base+slopeAt(m),1,2)+(below?14:-14);
                    else top=(below?bottom:top)+(!inner&&nested?(below?24:-24):0);
                    int tupletDC=SaveDC(dc);
                    POINT point={4*x+snapUnit(4*(m-x),10),snapUnit(4*top,10)};
                    ScaleWindowExtEx(dc,4,1,4,1,NULL);LPtoDP(dc,&point,1);
                    RestoreDC(dc,tupletDC);tupletDC=SaveDC(dc);
                    SetViewportOrgEx(dc,point.x,point.y,NULL);
                    int hidden=(e->tupletHidden>>inner)&1;
                    if(!hidden||shadows()){
                        ghost=hidden;WITH_INK(objectKey(MASK_TUPLET,a,t,inner),e->tupleExempt&(1<<inner))tuplePaint(a,t,inner,lastTime,l-m,r-m,e,below);ghost=0;
                    }
                    RestoreDC(dc,tupletDC);
                }
            }
            event(a,t,px,y,e);
            if(e->cue){SelectObject(dc,original);DeleteObject(music);music=original;}
            t+=e->dur;}
        else{
            t+=capacity(a,t);
        }
    }
    if(!setup&&last<endOf(a))graceRun(a,last,&s.notes[a][last]);
    if(!setup)renderMarks(a,x);
    if(!assembly&&!setup&&s.preview&&noteFocus&&a==s.staff){
        int focusBase=0;
        Event *focus=&s.notes[a][s.t];
        int at=focus->dur&&!focus->n?restY(a,focus):graceAt()?(center(a)-s.pitch)*5:pitchY(a,s.t,s.pitch);
        if(graceAt())focusBase=staffBase(a,displayStaff(a,focus->small[graceAt()-1].cross));
        else for(int j=0;j<focus->n;j++)if(focus->p[j]==s.pitch)focusBase=staffBase(a,memberStaff(a,focus,j));
        box(graceX(a,s.t,graceAt())-9,focusBase-20,2,41,TEAL);
        at+=graceBaseline(a,s.t,graceAt());
        box(graceX(a,s.t,graceAt())-12,at-1,5,2,TEAL);
        if(focus->hidden)label(staffX(a,s.t)-5,at-7,ui,TEAL,"H");
    }
    if(!setup&&!s.preview&&a==s.staff){
        int px=graceX(a,s.t,graceAt()),z=y+5*(center(a)-s.pitch);
        if(s.t==last&&s.notes[a][s.t].clef)smallClef(a,s.t,px,y,&s.notes[a][s.t]);
        box(px-11,y-66,2,132,TEAL);
        for(int i=0;i<7;i++)box(px-10+i,z-6+i,1,13-2*i,TEAL);
        if(s.pendingSign)centered(px-21,z,s.pendingSign,TEAL);
        if(s.rest)label(px-4,z-10,ui,TEAL,s.rest==2?"H":"R");
    }
    RestoreDC(dc,state);
}
#undef TextOutA
#undef TextOutW
#undef Ellipse
#undef Polygon
#undef Polyline
#undef LineTo
#include "workspace.h"
#include "splash.h"
#include "console.h"
#include "properties.h"
#include "inspector.h"
#include "point_marks.h"
/* Staff IDs are screen furniture. Only the staff centres follow the score. */
static int staffGutter;
/* The ID width is initial scroll space, never a clip or scrollbar inset. */
#define PLATE_LEFT (LEFT_PANEL+(assembly?0:staffGutter))
#define DESK_GREY RGB(182,184,186)
static void staffId(int a,char *name){
    lstrcpyA(name,staffName(a));
    if(voice(a)){
        if(s.preview&&setup!=NEW_SYSTEM)wsprintfA(name,"%s/%s",staffName(a),staffName(a+1));
        else lstrcatA(name,voice(a)>0?"+":"-");
    }
}
static int staffIdWidth(void){
    int width=24;
    HGDIOBJ old=SelectObject(dc,ui);
    for(int a=0;a<cfg.count;a++)if(!merged(a)){
        char name[12];SIZE sz;staffId(a,name);
        if(GetTextExtentPoint32A(dc,name,lstrlenA(name),&sz))width=max(width,sz.cx+12);
    }
    SelectObject(dc,old);return width;
}
static void drawStaffIds(int bottom){
    int st=SaveDC(dc);
    IntersectClipRect(dc,LEFT_PANEL,TOPBAR,PLATE_LEFT,bottom);
    SelectObject(dc,ui);SetBkMode(dc,TRANSPARENT);
    for(int a=0;a<cfg.count;a++)if(!merged(a)){
        char name[12];SIZE sz;staffId(a,name);
        if(!GetTextExtentPoint32A(dc,name,lstrlenA(name),&sz))continue;
        int active=!setup&&(s.staff==a||(s.staff==a+1&&merged(s.staff)));
        label(LEFT_PANEL+(staffGutter-sz.cx)/2,hitY[a]-sz.cy/2,ui,active?TEAL:DIM,name);
    }
    RestoreDC(dc,st);
}
static int panning,startPan,startScroll;
static POINT panOrigin;
static void zoomAt(HWND win,int target,int x,int y){
    RECT r;GetClientRect(win,&r);
    x-=PLATE_LEFT;y-=TOPBAR;
    int next=max(1,min(48,target));
    panX+=MulDiv(x,10,zoom)-MulDiv(x,10,next);
    scrollY+=MulDiv(y,10,zoom)-MulDiv(y,10,next);
    follow=0;zoom=next;InvalidateRect(win,NULL,FALSE);
}
static int systemRows(const SystemSpec *spec,int merge,int *pos){
    int bottom=0,last=0;
    for(int a=0;a<spec->count;a++){
        if(merge&&a&&spec->pair[a-1]){
            if(pos)pos[a]=pos[a-1];
            continue;
        }
        int half=MulDiv(20,spec->ras[a]?spec->ras[a]:style.reference,specSpace(spec));
        if(a){
            int gap=spec->gaps[last]?spec->gaps[last]:spec->gap;
            bottom+=gap?gap:172;
        }
        if(pos)pos[a]=bottom+half;
        bottom+=2*half;last=a;
    }
    return bottom;
}
/* Use the staff's own transform for both line edges. Emit overlapping
   rectangles in one nonzero fill so antialiasing covers each corner once. */
static int staffEdge(int a,int y,int line){
    return scoreY(y)+MulDiv(line,zoom*staffSpace(a),10*deviceRef());
}
static void addInkRect(POINT *p,BYTE *types,int *n,int x,int y,int right,int bottom){
    int i=*n;
    p[i]=(POINT){x,y};p[i+1]=(POINT){right,y};p[i+2]=(POINT){right,bottom};p[i+3]=(POINT){x,bottom};
    types[i]=PT_MOVETO;types[i+1]=types[i+2]=PT_LINETO;types[i+3]=PT_LINETO|PT_CLOSEFIGURE;*n+=4;
}
static void staffFrame(int x,int right,int *posY,int systemic){
    static POINT p[4*(5*STAVES+1)];static BYTE types[4*(5*STAVES+1)];
    int n=0,last=-1,first=-1;
    for(int a=0;a<cfg.count;a++)if(!merged(a)&&!cfg.leftInset[a]&&!cfg.rightInset[a]){if(first<0)first=a;last=a;}
    if(systemic&&first>=0&&first!=last){
        int top=staffEdge(first,posY[first],-20),bottom=staffEdge(last,posY[last],21);
        int l=scoreX(x),r=scoreX(x+rules[BL_SINGLE].width);
        StaffRef ref={0,first,SC_SYSTEM,0};StaffOffset q=staffLive(ref);
        if(!assembly&&s.preview&&!setup&&staffCount<8192)
            staffHits[staffCount++]=(StaffHit){ref,0,q.hidden,{l-2,top,r+2,bottom}};
        if(!q.hidden||shadows())WITH_INK(componentKey(ref),q.exempt){
        ghost=q.hidden;
        if(vectorMode){addInkRect(p,types,&n,l,top,r,bottom);
            if(tapeCount){geometry(p,types,n,-1);n=0;}
        }
        else{
            int state=deviceSpace();
            box(l,top,max(1,r-l),bottom-top,INK);RestoreDC(dc,state);
        }
        ghost=0;
        }
    }
    if(!vectorMode)return;
    for(int a=0;a<cfg.count;a++)if(!merged(a)){
        StaffOffset q=staffLive((StaffRef){0,a,SC_LINES,0});if(q.hidden)continue;
        int l=scoreX(x+cfg.leftInset[a]),r=scoreX(right-cfg.rightInset[a]);
        for(int k=-staffHalfSpan(a);k<=staffHalfSpan(a);k+=10)
            addInkRect(p,types,&n,l,staffEdge(a,posY[a],k),r,staffEdge(a,posY[a],k+1));
        if(tapeCount){WITH_INK(componentKey(((StaffRef){0,a,SC_LINES,0})),q.exempt)geometry(p,types,n,-1);n=0;}
    }
    if(n)geometry(p,types,n,-1);
}
static int systemHeadWidth(void){return measureHeadColumns();}
static void paintSystem(int origin,int topLine,int h,const Positions *positions){
    dotCount=noteCount=tupleCount=staffCount=signCount=hitCount=0;ZeroMemory(markVisible,sizeof markVisible);
    int state=SaveDC(dc);
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,10*deviceRef(),10*deviceRef(),NULL);
    SetViewportExtEx(dc,zoom*sliceSpace(),zoom*sliceSpace(),NULL);
    SetViewportOrgEx(dc,pageOriginX,pageOriginY,NULL);
    int posY[STAVES],depth[STAVES]={0},offset[GROUPS];
    systemRows(&cfg,s.preview&&setup!=NEW_SYSTEM,posY);
    int span=posY[cfg.count-1]-posY[0];
    for(int a=0;a<cfg.count;a++)staffCenters[a]=(posY[a]+=topLine);
    for(int i=0;i<cfg.group;i++){
        Group g=cfg.layers[i];int inset=0;
        if(g.kind==SUBBRACKET){
            int parent=bracketParent(&cfg,i,g.top,g.bottom);
            offset[i]=parent<0?0:offset[parent];
            continue;
        }
        for(int a=g.top;a<=g.bottom;a++)inset=max(inset,depth[a]);
        offset[i]=inset;
        int thickness=g.kind!=2?style.brace+braceGap:18-style.hook+bracketGap+layerGap;
        if(g.kind==2)for(int k=i+1;k<cfg.group;k++){
            Group child=cfg.layers[k];
            if(child.kind==SUBBRACKET&&bracketParent(&cfg,k,child.top,child.bottom)==i){
                thickness+=subGap+rules[BL_SINGLE].width;break;
            }
        }
        for(int a=g.top;a<=g.bottom;a++)depth[a]=inset+thickness;
    }
    int x=origin+cfg.left,right=origin+plateWidth()-cfg.right;
    systemX=scoreX(x);
    int headWidth=systemHeadWidth();
    if(!restorePositions(positions,origin))layoutAfterHead(x+headWidth,right);
    if(topLine==-100000){RestoreDC(dc,state);return;}
    /* Paint all selection backgrounds before connectors, staves and music. */
    if(!setup&&!assembly){
        int a=s.staff,first=s.t,last=s.t;
        if(anchor>=0){first=min(anchor,s.t);last=max(anchor,s.t);}
        else if(selected>=0){a=marks[selected].a;first=marks[selected].t;last=marks[selected].end;}
        else if(editA>=0){a=editA;first=editT;last=editGrace?first:s.notes[a][first].beamEnd;}
        int part=s.preview?voice(a):0;
        if(anchor>=0||part){
            int x1=xpos[a][first],x2=xpos[a][last],pad=scaled(a,9);
            if(anchor>=0&&graceRange()){
                x1=scaled(a,graceX(a,anchor,anchorGrace));x2=scaled(a,graceX(a,s.t,graceAt()));
            }
            if(anchor>=0&&spanEdge){
                int owner=merged(a)?a-1:a;
                if(spanEdge<0)x1=min(x1,lines[owner][0]+pad);
                else x2=max(x2,lines[owner][cfg.bars]-pad);
            }
            int top=posY[a]-(part<0?0:scaled(a,20));
            int bottom=posY[a]+(part>0?0:scaled(a,20));
            box(min(x1,x2)-pad,top,magnitude(x2-x1)+2*pad,bottom-top+1,RGB(195,220,255));
        }
    }

    prepareTapes(x,posY);
    staffFrame(x,right,posY,cfg.line&&span);
    for(int i=0;i<cfg.group;i++){
        Group g=cfg.layers[i];
        int top=posY[g.top]-scaled(g.top,20),bottom=posY[g.bottom]+scaled(g.bottom,20),edge=x-offset[i];
        if(posY[g.top]==posY[g.bottom])continue;
        if(!assembly&&(bottom<0||top>h+100))continue;
        if(g.kind==SUBBRACKET&&bracketParent(&cfg,i,g.top,g.bottom)<0)continue;
        int groupDC=staffBegin((StaffRef){i,g.top,SC_BRACE,0},0,edge-18,top,18,0,bottom-top);
        if(!groupDC)continue;
        if(g.kind==SUBBRACKET){
            int shaft=edge+style.hook-18-bracketGap,thin=rules[BL_SINGLE].width;
            int left=scoreX(shaft-subGap-thin),right=scoreX(shaft);
            int width=max(1,scoreX(shaft-subGap)-left);
            int y1=staffEdge(g.top,posY[g.top],-20),y2=staffEdge(g.bottom,posY[g.bottom],21);
            int upper=max(1,staffEdge(g.top,posY[g.top],-19)-y1);
            int lower=max(1,y2-staffEdge(g.bottom,posY[g.bottom],20));
            int st=deviceSpace();
            box(left,y1,width,y2-y1,INK);
            box(left,y1,right-left,upper,INK);
            box(left,y2-lower,right-left,lower,INK);
            RestoreDC(dc,st);
        }else if(g.kind!=2)drawBrace(edge-braceGap,bottom,bottom-top,g.kind);
        else{
            edge+=style.hook-bracketGap;
            box(edge-18,top-2,5,bottom-top+5,INK);
            glyph(edge-18,top-2,0xe003,INK);
            glyph(edge-18,bottom+2,0xe004,INK);
        }
        staffEnd(groupDC);
    }
    for(int i=0;i<(setup?setupCount:nmarks);i++){

        Mark *m=setup?setupMarks+i:marks+i;if(m->kind!=STAFFLABEL||(m->hidden&&!shadows())||!m->rich.count||m->code>=cfg.count)continue;
        int a=m->a,b=m->code,edge=x+cfg.leftInset[a]-depth[a]-labelGap;
        for(int j=a+1;j<=b;j++)edge=min(edge,x+cfg.leftInset[j]-depth[j]-labelGap);
        int y=(posY[a]-scaled(a,20)+posY[b]+scaled(b,20))/2;
        if(!assembly&&(y< -100||y>h+100))continue;
        bases[i][0]=(POINT){local(a,4*(edge-x)),local(a,4*(y-posY[a]))};
        POINT pt={edge,y};LPtoDP(dc,&pt,1);
        pt.x+=MulDiv(m->delta[0].x,zoom*staffSpace(a),40*deviceRef());
        pt.y+=MulDiv(m->delta[0].y,zoom*staffSpace(a),40*deviceRef());grips[i][0]=pt;
        int st=SaveDC(dc);
        SetWindowExtEx(dc,10*deviceRef(),10*deviceRef(),NULL);SetViewportExtEx(dc,zoom*staffSpace(a),zoom*staffSpace(a),NULL);
        SetViewportOrgEx(dc,pt.x,pt.y,NULL);
        if(m->cue)ScaleViewportExtEx(dc,cuePercent,100,cuePercent,100,NULL);
        measureMark=i;ghost=m->hidden;WITH_INK(markKeyId(m),m->exempt)drawRichCentered(&m->rich,a,0,0,bounds+i,1);ghost=0;RestoreDC(dc,st);
        markVisible[i]=1;
    }

    for(int a=0;a<cfg.count;a++)hitY[a]=scoreY(posY[a]);
    for(int a=0;a<cfg.count;a++)if(assembly||routedStaff[a]||(posY[a]>-400&&posY[a]<h+400))
        drawStaff(a,x+cfg.leftInset[a],posY[a],right-cfg.rightInset[a]);
    for(int a=0;a<cfg.count;a++)for(int b=0;b<=cfg.bars;b++){
        if(merged(a))continue;
        int kind=cfg.rule[a][b];
        if(!b&&!kind)continue;
        int xx=lines[a][b];
        int y=posY[a],half=scaled(a,20);
        int st=staffBegin((StaffRef){b,a,SC_BAR,0},barStart(&cfg,a,b),xx,y,max(2,rules[kind].width),half,half+1);
        if(!st)continue;
        drawRule(kind,xx,y-half,2*half+1,a);
        int next=a+1;
        if(next<cfg.count&&merged(next))next++;
        if(next<cfg.count&&(cfg.join[a]||cfg.join[next-1])&&kind==cfg.rule[next][b]&&xx==lines[next][b]){
            int len=posY[next]-scaled(next,20)-y-half;
            if(len>0)drawRule(kind,xx,y+half,len,-1);
        }
        staffEnd(st);
    }

    if(s.preview&&!setup&&!assembly&&!printingScore&&!vectorMode){
        int dev=deviceSpace();
        for(int k=0;k<tapeCount;k++){
            int i=tapes[k].id;RECT r=tapes[k].rect;
            if(marks[i].hidden&&!shadows())continue;
            bounds[i]=r;grips[i][0]=(POINT){r.left,r.top};bases[i][0]=(POINT){0,0};markVisible[i]=1;
            if(selected!=i)FrameRect(dc,&r,GetStockObject(LTGRAY_BRUSH));
        }
        RestoreDC(dc,dev);
    }
    tapeCount=0;
    RestoreDC(dc,state);
}
#include "assembly.h"
#include "output.h"
#include "command_guide.h"
#include "box_edit.h"
#include "column_edit.h"
/* Horizontal wheel deltas are positive to the right. Shifted vertical
   wheels are positive to the left. Preserve small trackpad deltas. */
static void wheelPan(HWND win,int horizontal,int delta){
    static int partial[2];
    int axis=!!horizontal;
    int *pos=axis?&panX:&scrollY,limit=axis?panMax:scrollMax;
    int movement=partial[axis]+delta*SP(8);
    int step=movement/WHEEL_DELTA;
    partial[axis]=movement%WHEEL_DELTA;
    *pos=max(0,min(limit,*pos+step));
    if((*pos==0&&movement<0)||(*pos==limit&&movement>0))partial[axis]=0;
    follow=0;InvalidateRect(win,NULL,FALSE);
}
static void scoreView(int w,int h){
    if(!assembly)staffGutter=staffIdWidth();
    int pw=physical(paper.width),ph=physical(paper.height),top=physical(paper.top);
    int rows[STAVES];int height=systemRows(&cfg,s.preview&&setup!=NEW_SYSTEM,rows);
    int inset=cfg.pageTop?cfg.pageTop-1:0;
    int extra=0;
    if(!assembly){paintSystem(physical(paper.left),-100000,0,NULL);extra=overflow;}
    int high=0,low=0;
    if(!assembly&&!setup){
        int a=s.staff,dy=scaled(a,5*(pitchCenter(a,s.t)-s.pitch));
        high=max(0,-(top+inset+rows[a]+dy-40));
        low=max(0,top+inset+rows[a]+dy+40-(top+inset+height+65));
    }
    int contentW=pw+32+extra,contentH=max(ph,top+inset+height+65+low)+32+high;
    zoomFit=max(1,min(48,min((w-PLATE_LEFT-RIGHT_PANEL-32-(assembly?DIMENSION_GUTTER:0))*10/pw,(h-TOPBAR-STRIP-logHeight-32)*10/ph)));
    if(assembly){
        preparePages();
        zoom=max(1,min(48,zoomFit+assemblyZoom));contentW=pw+32+MulDiv(DIMENSION_GUTTER,10,zoom);contentH=ph+32;
    }
    for(int pass=0;pass<3;pass++){
        panMax=max(0,contentW-MulDiv(w-PLATE_LEFT-RIGHT_PANEL-barW,10,zoom));
        scrollMax=max(0,contentH-MulDiv(h-STRIP-logHeight-barH-TOPBAR,10,zoom));
        if(scrollMax)barW=GetSystemMetrics(SM_CXVSCROLL);
        if(panMax)barH=GetSystemMetrics(SM_CYHSCROLL);
    }
    int room=MulDiv(h-STRIP-logHeight-barH-TOPBAR,10,zoom);
    int wide=MulDiv(w-PLATE_LEFT-RIGHT_PANEL-barW,10,zoom);
    if(follow&&!setup&&!assembly){
        int at=16+high+top+inset+rows[s.staff]+(!s.preview?scaled(s.staff,5*(pitchCenter(s.staff,s.t)-s.pitch)):0);
        if(at-78<scrollY)scrollY=at-78;
        if(at+78>room+scrollY)scrollY=at+78-room;
    }
    follow=0;scrollY=max(0,min(scrollY,scrollMax));panX=max(0,min(panX,panMax));
    int ox=MulDiv(PLATE_LEFT,10,zoom)+max(16,(wide-pw)/2)-panX,oy=MulDiv(TOPBAR,10,zoom)+max(16,(room-ph)/2)-scrollY+high;
    if(assembly){
        int gutter=MulDiv(DIMENSION_GUTTER,10,zoom);
        ox=MulDiv(PLATE_LEFT,10,zoom)+gutter+max(16,(wide-gutter-pw)/2)-panX;
    }
    int left=ox+physical(paper.left),start=oy+top;
    int state=SaveDC(dc);
    /* During the tape measurement redraw, let GDI see ink beneath the
       side panels. Staff IDs are a transparent overlay. */
    IntersectClipRect(dc,measuringInk?0:LEFT_PANEL,TOPBAR,measuringInk?w:w-RIGHT_PANEL-barW,h-STRIP-barH-logHeight);
    box(0,TOPBAR,w,h,DESK_GREY);
    SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,10,10,NULL);SetViewportExtEx(dc,zoom,zoom,NULL);
    box(ox+4,oy+4,pw,ph,RGB(110,110,110));box(ox,oy,pw,ph,PAPER);
    int uw=usableWidth(),uh=usableHeight();
    COLORREF guide=RGB(214,220,227);
    box(left,start,uw,1,guide);box(left,start,1,uh,guide);
    box(left+uw,start,1,uh,guide);box(left,start+uh,uw,1,!assembly&&height+inset>uh?RED:guide);
    if(assembly)drawLayout(left,start);
    else {if(measuringInk)SetRectEmpty(&measuredInk);paintSystem(left,start+inset,MulDiv(h,10,zoom),NULL);}
    RestoreDC(dc,state);
    if(!assembly){
        int st=SaveDC(dc);IntersectClipRect(dc,LEFT_PANEL,TOPBAR,w-RIGHT_PANEL-barW,h-STRIP-logHeight-barH);
        drawGuides(w,h-STRIP-logHeight-barH);RestoreDC(dc,st);handles();markHandles();signHandles(w-RIGHT_PANEL,h-STRIP-logHeight-barH);staffHandles(w-RIGHT_PANEL,h-STRIP-logHeight-barH);}
    if(!assembly)drawStaffIds(h-STRIP-logHeight-barH);
    if(columnMode&&!setup&&!assembly&&s.preview&&!measuringInk)drawColumns(w-RIGHT_PANEL-barW,h-STRIP-logHeight-barH);
    RECT corner={w-RIGHT_PANEL-barW,h-STRIP-logHeight-barH,w-RIGHT_PANEL,h-STRIP-logHeight};
    FillRect(dc,&corner,GetSysColorBrush(COLOR_BTNFACE));
    int cw=max(1,corner.left-LEFT_PANEL),ch=max(1,corner.top-TOPBAR);
    placeScroll(hbar,LEFT_PANEL,corner.top,cw,barH,max(1,MulDiv(cw,10,zoom)),panMax,panX);
    placeScroll(vbar,corner.left,TOPBAR,barW,ch,max(1,MulDiv(ch,10,zoom)),scrollMax,scrollY);
    drawConsole(w,h);
}
static const char *actions[]={"BEM","UNB","SU","SD","SO","CLF TR","CLF BA","CLF NONE"};
static int rangeDrag,rangeX;
static int headAt(int x,int y,int restrictStaff){
    int best=-1,cost=1000000;
    for(int i=0;i<noteCount;i++){
        NoteHit *q=noteHits+i;
        if((restrictStaff&&q->a!=s.staff)||q->a>=cfg.count||q->j>=s.notes[q->a][q->t].n)continue;
        int dx=magnitude(x-q->centre.x),dy=magnitude(y-q->centre.y);
        if(dx<=q->size&&dy<=q->size&&dx+dy<cost){best=i;cost=dx+dy;}
    }
    return best;
}
static int pickMembers(int x,int y,int toggle,int extend){
    int index=headAt(x,y,0);
    if(index<0)return 0;
    NoteHit q=noteHits[index];Event *e=&s.notes[q.a][q.t];
    unsigned bit=1u<<q.j;
    if(chordStaff>=0&&(toggle||extend)){
        if(q.a!=chordStaff){notice="Choose heads in one source voice.";return 1;}
        if(extend&&q.t==chordTick){
            int l=min(s.pitch,e->p[q.j]),r=max(s.pitch,e->p[q.j]);
            for(int j=0;j<e->n;j++)if(e->p[j]>=l&&e->p[j]<=r)chordMask[q.t]|=1u<<j;
        }else chordMask[q.t]^=bit;
        if(!chordMask[q.t]){
            for(int i=0;i<endOf(q.a);i++)if(chordMask[i]){
                chordTick=s.t=i;
                for(int j=0;j<s.notes[q.a][i].n;j++)if(chordMask[i]&(1u<<j)){s.pitch=s.notes[q.a][i].p[j];break;}
                return 1;
            }
            clearMembers();notice="Whole chord selected";return 1;
        }
        chordTick=s.t=q.t;s.pitch=e->p[q.j];
        if(!(chordMask[q.t]&bit))for(int j=0;j<e->n;j++)if(chordMask[q.t]&(1u<<j)){s.pitch=e->p[j];break;}
    }else selectMembers(q.a,q.t,bit);
    return 1;
}
static int pickNote(int x,int y,int extend,int confirm){
    int staff=-1,distance=100000;
    for(int a=0;a<cfg.count;a++)if(magnitude(hitY[a]-y)<distance){
        staff=a;distance=magnitude(hitY[a]-y);
    }
    if(s.preview){
        int best=headAt(x,y,extend||selecting);
        if(best>=0){
            NoteHit q=noteHits[best];
            if(!extend&&!selecting)cancelSpan();else if(extend&&anchor<0)anchorHere();
            s.staff=q.a;s.t=q.t;s.pitch=s.notes[q.a][q.t].p[q.j];
            focusGrace=spanEdge=s.chord=s.rest=s.pendingSign=s.dots=0;
            if(confirm&&selecting)finishRange();
            return 1;
        }
    }
    if(staff<0||distance>zoom*8)return 0;
    /* Small heads precede the first measured onset and must win over
       the continuation gesture when the pointer is on the head. */
    int gs=-1,gt=0,gg=0,cost=100000;
    for(int a=0;a<cfg.count;a++){
        if((selecting||extend)&&a!=s.staff)continue;
        if(!s.preview&&magnitude(y-hitY[a])>zoom*15)continue;
        for(int t=0;t<endOf(a);t++){
            Event *ev=&s.notes[a][t];
            for(int j=0;j<ev->countGrace;j++){
                int dx=magnitude(x-MulDiv(scaled(a,graceX(a,t,j+1)),zoom,10));
                int dy=magnitude(y-hitY[a]-MulDiv(scaled(a,graceBaseline(a,t,j+1)+5*(pitchCenter(a,t)-ev->grace[j].pitch)),zoom,10));
                if(dx>max(3,zoom*3/4)||(!(extend&&y==hitY[a])&&dy>zoom))continue;
                if(2*dx+dy<cost){cost=2*dx+dy;gs=a;gt=t;gg=j+1;}
            }
        }
    }
    if(gs>=0){
        if(!extend&&!selecting)cancelSpan();
        else if(extend&&anchor<0)anchorHere();
        s.staff=gs;s.t=gt;focusAt(gg);spanEdge=graceMode=0;
        s.chord=s.rest=s.pendingSign=s.dots=0;
        if(confirm&&selecting)finishRange();
        return 1;
    }
    if((extend||selecting)&&
       (staff==s.staff||(merged(s.staff)&&staff==s.staff-1))){
        int a=s.staff,owner=merged(a)?a-1:a;
        int first=outerOnset(a,-1),last=outerOnset(a,1);
        int pad=max(2,MulDiv(scaled(a,7),zoom,10));
        int left=systemX+MulDiv(cfg.leftInset[owner],zoom,10);
        int right=MulDiv(lines[owner][cfg.bars],zoom,10);
        if(first>=0&&x>=left-zoom&&x<=right+zoom){
            int edge=x<MulDiv(xpos[a][first],zoom,10)-pad?-1:
                     x>MulDiv(xpos[a][last],zoom,10)+pad?1:0;
            if(edge&&spanToEdge(edge)){
                if(confirm&&selecting)finishRange();
                return 1;
            }
        }
    }
    int best=-1;distance=zoom*3;
    if(s.preview&&cfg.pair[staff]){
        int upper=staff,bestCost=100000;
        for(int a=upper;a<=upper+1;a++){
            if((selecting||extend)&&s.staff>=upper&&s.staff<=upper+1&&s.staff!=a)continue;
            for(int t=0;t<endOf(a);t++){
                Event *ev=&s.notes[a][t];if(!ev->dur||(ev->hidden&&!shadows()))continue;
                int dx=magnitude(x-MulDiv(xpos[a][t],zoom,10));
                if(dx>=zoom*3)continue;
                for(int j=0;j<max(1,ev->n);j++){
                    int z=ev->n?memberY(a,t,ev,j):restY(a,ev);
                    int dy=magnitude(y-hitY[a]-MulDiv(scaled(a,z),zoom,10));
                    int cost=dx*2+dy;
                    if(cost<bestCost){staff=a;best=t;bestCost=cost;}
                }
            }
        }
        distance=0;
    }
    for(int i=0;i<endOf(staff);i++)if(s.notes[staff][i].dur){
        int d=magnitude(x-MulDiv(xpos[staff][i],zoom,10));
        if(d<distance){best=i;distance=d;}
    }
    if(best<0)return 0;
    if(staff!=s.staff&&selecting){notice="Choose an endpoint on the same staff.";return 0;}
    if(staff!=s.staff||(!extend&&!selecting))cancelSpan();
    else if(extend&&anchor<0)anchorHere();
    focusGrace=spanEdge=0;s.staff=staff;s.t=best;
    Event *e=&s.notes[staff][best];
    if(e->n){
        int bestDistance=100000;
        for(int j=0;j<e->n;j++){
            int d=magnitude(y-hitY[staff]-MulDiv(scaled(staff,memberY(staff,best,e,j)),zoom,10));
            if(d<bestDistance){bestDistance=d;s.pitch=e->p[j];}
        }
    }
    s.chord=s.rest=s.pendingSign=s.dots=0;
    if(confirm&&selecting)finishRange();
    return 1;
}
static HMENU gridMenu,dyn,edit,range,curves;
static const int grids[]={40,20,10,5,0};
static const char *markActions[]={"CRE","DIM","ACC","STA","TEN","STI","MAR","FER","TR","TURN","MOR","INV",
    "DYN ppp","DYN pp","DYN p","DYN mp","DYN mf","DYN f","DYN ff","DYN fff","DYN sfz","DYN fp"};
static void resetView(void){
    dropStaffChoice();panX=scrollY=0;follow=1;signStaff=-1;noteFocus=1;ready();
}
static void restEdit(int step,int mode){
    if(selected>=0){
        if(!step&&saveBatch(marks[selected].a))marks[selected].hidden=toggleInk(marks[selected].hidden,mode);
        return;
    }
    Event *e=&s.notes[s.staff][s.t];
    if(!e->dur||(e->n&&step)||editA>=0||signStaff>=0){notice="Select an event or mark.";return;}
    if(step&&grid==40)step=gridArrow(e->restSteps*20,step,20)/20-e->restSteps;
    if(step&&(!s.preview||magnitude(e->restSteps+step)>64))return;
    if(!saveBatch(s.staff))return;
    if(step)e->restSteps+=step;
    else e->hidden=toggleInk(e->hidden,mode);
    if(s.preview)draft.notes[s.staff][s.t]=*e;
    notice=e->hidden==NEGLECT?"Hidden and neglected   H to show":e->hidden?"Hidden   H to show":"Visible   H to hide";
}
enum {CONTINUE_FIRST=880,CENTER_CURVE=886};
static int projectCommand(HWND win,const char *v){
    if(spacingCommand(win,v))return 1;
    if(!lstrcmpA(v,"TAPE")&&s.preview&&!setup&&!assembly){createTape(win);return 1;}
    if(!lstrcmpA(v,"SYM")){centerShoulders();return 1;}
    int mode=!lstrcmpA(v,"HNG")?NEGLECT:!lstrcmpA(v,"HID")?HIDDEN_KEEP:0;
    if(mode&&s.preview&&chordStaff==s.staff){
        notice="Hide acts on the whole chord. Press Esc to leave head selection first.";return 1;
    }
    if(staffActive()&&mode){
        StaffOffset q=staffLive(staffChoice);storeStaff(q.x,q.y,toggleInk(q.hidden,mode));
    }else if(staffActive()&&!lstrcmpA(v,"DEL"))staffKey(VK_DELETE,0);
    else if(mode){
        if(s.preview&&(markedCount()>1||ranged())&&!graceRange()&&!spanEdge){
            collectRows();
            for(int i=0;i<cellCount;i++)if(cells[i].id==P_GROUP_HIDE){
                int old=cells[i].value;
                setCell(P_GROUP_HIDE,old==3?mode:toggleInk(old,mode));break;
            }
        }else if(signStaff>=0){
            Event *e=&s.notes[signStaff][signTimeIndex];
            int i=signMember,hidden=i<MAXNOTES?e->hidden:e->small[i-MAXNOTES].hidden;
            if(saveBatch(signStaff)){
                unsigned prior=(e->signVisibility>>(2*i))&3;
                unsigned next=mode==NEGLECT?(prior==3?2:3):signHidden(e,i,hidden)?2:1;
                e->signVisibility=(e->signVisibility&~(3u<<(2*i)))|(next<<(2*i));
                if(s.preview)draft.notes[signStaff][signTimeIndex]=*e;
            }
        }else if(editA>=0){
            Event *e=&s.notes[editA][editT];
            if(saveBatch(editA)){
                if(editGrace)e->graceBeamHidden^=1<<(editGrace-1);else e->beamHidden^=1;
                if(s.preview)draft.notes[editA][editT]=*e;
            }
        }else if(tupleStaff>=0&&tupleInner==2){
            Event *e=&s.notes[tupleStaff][tupleTick];
            if(saveBatch(tupleStaff)){e->partVisibility=(e->partVisibility&~(3u<<(2*INK_TREM)))|((partHidden(e,INK_TREM)?2u:1u)<<(2*INK_TREM));draft.notes[tupleStaff][tupleTick]=*e;}
        }else if(tupleStaff>=0&&tupleInner<2){
            Event *e=&s.notes[tupleStaff][tupleTick];
            if(saveBatch(tupleStaff)){e->tupletHidden^=1<<tupleInner;draft.notes[tupleStaff][tupleTick]=*e;}
        }else if(graceAt()&&selected<0)markCommand(v,v);else restEdit(0,mode);
    }
    else if(!lstrcmpA(v,"HR")&&!s.preview){
        s.rest=2;s.pendingSign=graceMode=0;s.pitch=center(s.staff);
        notice="Hidden rest   Enter duration";
    }else if(!lstrcmpA(v,"EXT"))SendMessageA(win,WM_COMMAND,766,0);
    else if(v[0]=='S'&&v[1]=='L'&&v[2]=='C'&&v[3]==' '){
        if(!goSlice(decimal(v+4)-1))notice="Choose an existing slice number.";
    }else return 0;
    return 1;
}
static HMENU menus(void){
    HMENU menu=CreateMenu(),file=CreatePopupMenu();edit=CreatePopupMenu();
    HMENU slicesMenu=CreatePopupMenu(),pageMenu=CreatePopupMenu(),inputMenu=CreatePopupMenu(),lineMenu=CreatePopupMenu();
    AppendMenuA(file,MF_STRING,510,"&Open project...\tCtrl+O");
    AppendMenuA(file,MF_STRING,511,"&Save\tCtrl+S");
    AppendMenuA(file,MF_STRING,SAVE_AS,"Save &As...\tCtrl+Shift+S");
    AppendMenuA(file,MF_SEPARATOR,0,NULL);
    AppendMenuA(file,MF_STRING,870,"Export current page...");
    AppendMenuA(file,MF_STRING,871,"Export selected slice...");
    AppendMenuA(file,MF_STRING,872,"Print current page...\tCtrl+P");
    AppendMenuA(file,MF_STRING,873,"Print selected slice...");
    AppendMenuA(file,MF_SEPARATOR,0,NULL);
    AppendMenuA(file,MF_POPUP,(UINT_PTR)slicesMenu,"Slices");
    AppendMenuA(file,MF_POPUP,(UINT_PTR)pageMenu,"Page text");
    AppendMenuA(slicesMenu,MF_STRING,860,"Slice list...\tSLC");
    AppendMenuA(file,MF_STRING,619,"Page setup...\tPAG");
    AppendMenuA(slicesMenu,MF_STRING,514,"Append slice from previous\tNXT");
    AppendMenuA(slicesMenu,MF_STRING,515,"Previous slice\tCtrl+PgUp");
    AppendMenuA(slicesMenu,MF_STRING,516,"Next slice\tCtrl+PgDn");
    AppendMenuA(slicesMenu,MF_STRING,912,"Remove slice (Layout)\tSLD");
    AppendMenuA(slicesMenu,MF_STRING,913,"Move slice earlier (Layout)\tSLU");
    AppendMenuA(slicesMenu,MF_STRING,914,"Move slice later (Layout)\tSLN");
    AppendMenuA(pageMenu,MF_STRING,916,"Page text / edit... (Layout)\tPTX");
    AppendMenuA(pageMenu,MF_STRING,917,"Center page text (Layout)\tPXC");
    AppendMenuA(inputMenu,MF_STRING,517,"Hidden rest entry\tHR");
    AppendMenuA(edit,MF_STRING,518,"Hide / show\tH");
    AppendMenuA(edit,MF_STRING,519,"Hide and Neglect\tShift+H");
    AppendMenuA(file,MF_STRING,512,"&New draft\tCtrl+N");
    AppendMenuA(file,MF_STRING,MARY_SAMPLE,"&Mary Had a Little Lamb");
    AppendMenuA(file,MF_SEPARATOR,0,NULL);
    AppendMenuA(file,MF_STRING,513,"&House Style...\tHST");
    AppendMenuA(file,MF_SEPARATOR,0,NULL);
    AppendMenuA(file,MF_STRING,500,"E&xit");
    AppendMenuA(edit,MF_STRING,UNDO_EDIT,"&Undo\tCtrl+Z");
    AppendMenuA(edit,MF_STRING,REDO_EDIT,"&Redo\tCtrl+Shift+Z");
    AppendMenuA(edit,MF_STRING,910,"&Copy selection\tCtrl+C");
    AppendMenuA(edit,MF_STRING,911,"&Paste selection\tCtrl+V");
    AppendMenuA(edit,MF_STRING,PROP,"&Properties...\tAlt+Enter");
    AppendMenuA(edit,MF_STRING,LOCAL_MARK,"Cycle marks at onset\tCtrl+F7");
    AppendMenuA(inputMenu,MF_STRING,END_TUPLET,"End tuplet entry\tTUP OFF");
    AppendMenuA(edit,MF_STRING,VK_BACK,"Delete &previous\tBackspace");
    AppendMenuA(edit,MF_STRING,VK_DELETE,"&Delete event\tDel");
    AppendMenuA(inputMenu,MF_STRING,VK_TAB,"Toggle &chord mode\tTab");
    AppendMenuA(inputMenu,MF_STRING,501,"&Repeat\tShift+R");
    AppendMenuA(inputMenu,MF_STRING,850,"Centered bar rest\tMBR");
    AppendMenuA(edit,MF_STRING,851,"Respace with offsets\tRSP");
    AppendMenuA(edit,MF_STRING,VK_SPACE,"&Space (Lineup and Justify)\tSpace");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)file,"&File");
    HMENU nav=CreatePopupMenu();
    AppendMenuA(nav,MF_STRING,VK_F2,"&Setup\tF2");
    AppendMenuA(nav,MF_STRING,VK_F3,"&Input\tF3");
    AppendMenuA(nav,MF_STRING,VK_F4,"&Engrave\tF4");
    AppendMenuA(nav,MF_STRING,VK_F5,"&Layout\tF5");
    AppendMenuA(nav,MF_SEPARATOR,0,NULL);
    AppendMenuA(nav,MF_STRING,VK_F12,"Command &history\tF12");
    AppendMenuA(nav,MF_STRING|MF_CHECKED,981,"Show hidden ink");
    AppendMenuA(nav,MF_STRING|MF_CHECKED,VK_F8,"Tool &palette\tF8");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)nav,"&Workspace");
    HMENU tools=CreatePopupMenu();
    AppendMenuA(tools,MF_STRING,LAYOUT_EDIT,"&Edit current system / layout\tShift+F5");
    HMENU heads=CreatePopupMenu(),geometry=CreatePopupMenu(),changes=CreatePopupMenu();
    AppendMenuA(tools,MF_POPUP,(UINT_PTR)geometry,"Staff layout");
    AppendMenuA(tools,MF_POPUP,(UINT_PTR)heads,"Staff heads and groups");
    AppendMenuA(tools,MF_POPUP,(UINT_PTR)changes,"Changes and barlines");
    for(int i=0;i<16;i++)if(i!=7&&i!=10){
        HMENU target=i==0||i==6?tools:i<=5?heads:i>=14||i==11?changes:geometry;
        char label[96];wsprintfA(label,"%s\t%s",findButton(600+i)->caption,commands[i]);
        AppendMenuA(target,MF_STRING,600+i,label);
    }
    AppendMenuA(changes,MF_STRING,616,"Barline type...\tBLN");
    AppendMenuA(tools,MF_STRING,618,"Pair voices...\tVOI");
    AppendMenuA(geometry,MF_STRING,620,"Top staff inset...\tTOP");
    AppendMenuA(tools,MF_STRING,619,"Page dimensions...\tPAG");
    AppendMenuA(changes,MF_STRING,617,"Signature visibility...\tVIS");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)tools,"&System");
    AppendMenuA(edit,MF_SEPARATOR,0,NULL);
    const char *names[]={"Beam (BEM)\tShift+B","Remove beam (UNB)","Stem up (SU)","Stem down (SD)",
        "Default stem (SO)","Treble change","Bass change","Remove clef change"};
    HMENU stems=CreatePopupMenu(),clefsMenu=CreatePopupMenu();
    AppendMenuA(edit,MF_POPUP,(UINT_PTR)inputMenu,"Note entry");
    AppendMenuA(edit,MF_POPUP,(UINT_PTR)stems,"Beams and stems");
    AppendMenuA(inputMenu,MF_POPUP,(UINT_PTR)clefsMenu,"Clef changes");
    for(int i=0;i<8;i++)AppendMenuA(i<5?stems:clefsMenu,MF_STRING,700+i,names[i]);
    AppendMenuA(stems,MF_SEPARATOR,0,NULL);
    AppendMenuA(stems,MF_STRING,940,"Break secondary beams\tBSB");
    AppendMenuA(stems,MF_STRING,941,"Reconnect beams\tBSB 0");
    for(int i=951;i<=953;i++){
        char label[80];ToolButton *b=findButton(i);wsprintfA(label,"%s\t%s",b->caption,b->shortcut);
        AppendMenuA(stems,MF_STRING,i,label);
    }
    HMENU tremMenu=CreatePopupMenu();
    AppendMenuA(stems,MF_POPUP,(UINT_PTR)tremMenu,"Tremolo");
    for(int i=0;i<9;i++){
        char caption[64];
        if(!i)lstrcpyA(caption,"Remove tremolo\tTRM 0");
        else wsprintfA(caption,"%s, %d stroke%s\t%s %d",i>4?"Two notes":"Single note",(i-1)%4+1,i%4==1?"":"s",i>4?"TR2":"TRM",(i-1)%4+1);
        AppendMenuA(tremMenu,MF_STRING,942+i,caption);
    }
    HMENU sizeMenu=CreatePopupMenu();
    AppendMenuA(sizeMenu,MF_STRING,520,"Unslashed grace entry\tGRA");
    AppendMenuA(sizeMenu,MF_STRING,521,"Slashed grace entry\tGRS");
    AppendMenuA(sizeMenu,MF_STRING,522,"End grace entry\tGRA OFF");
    AppendMenuA(sizeMenu,MF_STRING,523,"Remove last grace\tGRA DEL");
    AppendMenuA(sizeMenu,MF_SEPARATOR,0,NULL);
    AppendMenuA(sizeMenu,MF_STRING,524,"Toggle cue size\tCUE");
    AppendMenuA(sizeMenu,MF_STRING,525,"Begin cue entry\tCUE ON");
    AppendMenuA(sizeMenu,MF_STRING,526,"End cue entry\tCUE OFF");
    AppendMenuA(edit,MF_POPUP,(UINT_PTR)sizeMenu,"Grace notes and cues");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)edit,"&Edit");
    range=CreatePopupMenu();
    const char *bulk[]={"Delete events (Input)","Delete enclosed marks","Flip stems and marks","Flip marks only",
        "Force stems up","Force stems down","Automatic stems","Unbeam","Flip stems only"};
    for(int j=0;j<9;j++)AppendMenuA(range,MF_STRING,770+j,bulk[j]);
    AppendMenuA(range,MF_STRING,ALIGN_TEXT,"Align text to first label\tALN");
    AppendMenuA(range,MF_STRING,REPEAT_PASSAGE,"Repeat passage...\tRPT");
    AppendMenuA(range,MF_STRING,GROUP_BEAMS,"Beam in groups...\tGRP");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)range,"&Range");
    curves=CreatePopupMenu();
    AppendMenuA(curves,MF_STRING,930,"Add point mark...\tMRK");
    for(int j=1;j<=4;j++)AppendMenuA(curves,MF_STRING,930+j,pointGroups[j]);
    AppendMenuA(curves,MF_SEPARATOR,0,NULL);
    AppendMenuA(curves,MF_STRING,984,"Hauptstimme\tHPT");
    AppendMenuA(curves,MF_STRING,985,"Nebenstimme\tNBN");
    AppendMenuA(curves,MF_STRING,986,"End of Stimme\tSTE");
    AppendMenuA(curves,MF_STRING,720,"&Slur (SLR)\tShift+S");
    AppendMenuA(curves,MF_STRING,721,"&Flat slur (FSL)");
    AppendMenuA(curves,MF_STRING,722,"&Tie (TIE)\tShift+T");
    HMENU edges=CreatePopupMenu();
    const char *edgeNames[]={"Slur from previous","Slur to next","Flat slur from previous","Flat slur to next","Tie from previous","Tie to next"};
    for(int j=0;j<6;j++){
        char label[80];wsprintfA(label,"%s\t%s",edgeNames[j],continuations[j]);
        AppendMenuA(edges,MF_STRING,CONTINUE_FIRST+j,label);
    }
    AppendMenuA(curves,MF_POPUP,(UINT_PTR)edges,"System continuations");
    AppendMenuA(curves,MF_STRING,CENTER_CURVE,"Center shoulders horizontally\tSYM");
    AppendMenuA(curves,MF_SEPARATOR,0,NULL);
    AppendMenuA(curves,MF_STRING,730,"Crescendo (CRE)");
    AppendMenuA(lineMenu,MF_STRING,852,"Arpeggio\tARP");
    AppendMenuA(lineMenu,MF_STRING,853,"Glissando\tGLI");
    AppendMenuA(lineMenu,MF_STRING,854,"Portamento\tPOR");
    AppendMenuA(lineMenu,MF_STRING,855,"Line with hooks...\tLIN");
    HMENU octaves=CreatePopupMenu();
    for(int i=0;i<COUNT_OF(octaveLabels)+3;i++){
        char label[80];const char *v=octaveLabels[i<COUNT_OF(octaveLabels)?i:i-3];
        wsprintfA(label,"%s%s\tOTT %s%s",v,i<9?"":i<12?" above":" below",v,i<12?"":" BELOW");
        AppendMenuA(octaves,MF_STRING,960+i,label);
    }
    AppendMenuA(lineMenu,MF_POPUP,(UINT_PTR)octaves,"Ottava");
    AppendMenuA(curves,MF_STRING,731,"Diminuendo (DIM)");
    dyn=CreatePopupMenu();
    for(int i=12;i<22;i++)AppendMenuA(dyn,MF_STRING,730+i,markActions[i]+4);
    AppendMenuA(curves,MF_POPUP,(UINT_PTR)lineMenu,"Lines and arpeggios");
    AppendMenuA(curves,MF_POPUP,(UINT_PTR)dyn,"Dynamics");
    AppendMenuA(curves,MF_STRING,724,"Text / edit text... (TXT)");
    AppendMenuA(heads,MF_STRING,915,"Staff or group label... (LBL)");
    AppendMenuA(curves,MF_STRING,725,"Delete selected mark (DEL)");
    AppendMenuA(curves,MF_SEPARATOR,0,NULL);
    AppendMenuA(curves,MF_STRING,723,"F&lip object (FLP)\tX");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)curves,"&Marks");
    gridMenu=CreatePopupMenu();
    const char *sizes[]={"1 sp","0.5 sp","0.25 sp","0.125 sp","Off"};
    for(int i=0;i<5;i++)AppendMenuA(gridMenu,MF_STRING,760+i,sizes[i]);
    CheckMenuRadioItem(gridMenu,760,764,762,MF_BYCOMMAND);
    AppendMenuA(gridMenu,MF_SEPARATOR,0,NULL);
    AppendMenuA(gridMenu,MF_STRING,983,"Spacing columns\tCtrl+J");
    AppendMenuA(gridMenu,MF_STRING,766,"Staff extensions\tEXT");
    AppendMenuA(gridMenu,MF_STRING|MF_CHECKED,765,"Red crosshairs");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)gridMenu,"&Grid");

    HMENU help=CreatePopupMenu();
    AppendMenuA(help,MF_STRING,VK_F1,"&Command index...\tF1");
    AppendMenuA(help,MF_STRING,ABOUT_URSUS,"&About Ursus...");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)help,"&Help");
    return menu;
}
static void toolbarZoom(HWND win,int id){
    RECT r;GetClientRect(win,&r);
    int target=zoom+(id==2100?-1:1)*max(1,zoom/6);
    if(id==2101){
        HMENU pop=CreatePopupMenu();RECT b;GetWindowRect(zoomTools[1],&b);
        AppendMenuA(pop,MF_STRING,100,"Fit page");
        int z[]={3,5,7,8,10,12,15,20,25,30,40,48};
        for(int i=0;i<COUNT_OF(z);i++){
            char txt[16];wsprintfA(txt,"%d%%",10*z[i]);
            AppendMenuA(pop,MF_STRING|(z[i]==zoom?MF_CHECKED:0),z[i],txt);
        }
        target=TrackPopupMenu(pop,TPM_RIGHTALIGN|TPM_RETURNCMD,b.right,b.bottom,0,win,NULL);
        DestroyMenu(pop);if(!target)return;
    }
    if(target==100){target=zoomFit;panX=scrollY=follow=0;}
    else zoomAt(win,target,(r.right+PLATE_LEFT-RIGHT_PANEL)/2,(r.bottom-STRIP-logHeight+TOPBAR)/2);
    zoom=max(1,min(48,target));if(assembly)assemblyZoom=zoom-zoomFit;
    InvalidateRect(win,NULL,FALSE);
}
static void invokeTool(HWND win,int id){
    if(setup&&stage!=COMMAND&&id>=918&&id<=925){
        rejectLine(win,"Finish the current prompt or press Esc first.");return;
    }
    if(id>=918&&id<=925){
        const char *cmd[]={"PTD","SLM ","PBK","RST","PTX CENTER 10mm","SPR ","BRC ","KBD"};
        SetWindowTextA(entry,cmd[id-918]);
        if(id==919||id==923||id==924){SetFocus(entry);SendMessageA(entry,EM_SETSEL,-1,-1);}
        else submit(win);
        return;
    }
    if(id==982&&!setup&&s.preview){createTape(win);SetFocus(win);InvalidateRect(win,NULL,FALSE);return;}
    if(id<0)return;
    if(setup&&id>=800&&id<=801){SetFocus(entry);if(id==800)SendMessageA(entry,EM_UNDO,0,0);return;}
    if(setup==ENGRAVE_LAYOUT&&(id<500||id>=700)){
        finishSetup(win,1);if(setup)return;
    }
    if(id==811){
        POINT pt;GetCursorPos(&pt);
        int choice=TrackPopupMenu(dyn,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,NULL);
        if(choice)SendMessageA(win,WM_COMMAND,choice,0);
    }else if(id==810){
        insertSyntax("TUP <duration key> <notes> <in time of>");
    }else{
        if(!setup)SetFocus(win);
        SendMessageA(win,WM_COMMAND,id,0);
    }
}
static LRESULT processWindow(HWND win,UINT msg,WPARAM wp,LPARAM lp);
static LRESULT CALLBACK proc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    static int lastKey,lastHead;
    if(msg==WM_KEYUP||msg==WM_KILLFOCUS||msg==WM_LBUTTONDOWN||msg==WM_COMMAND)lastKey=0;
    if(msg!=WM_KEYDOWN)return processWindow(win,msg,wp,lp);
    int arrow=wp>=VK_LEFT&&wp<=VK_DOWN;
    int merge=arrow&&(lp&(1L<<30))&&wp==lastKey&&head==lastHead;
    lastKey=0;mergeNudge=merge;
    int old=head;
    LRESULT result=processWindow(win,msg,wp,lp);
    mergeNudge=0;
    if(arrow&&(head!=old||merge)){lastKey=wp;lastHead=head;}
    return result;
}
static LRESULT processWindow(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_DRAWITEM&&drawCommandRow((const DRAWITEMSTRUCT *)lp))return TRUE;
    if((msg==WM_KEYDOWN&&wp==VK_F1)||(msg==WM_COMMAND&&!lp&&wp==VK_F1)){
        if(msg==WM_COMMAND||!(lp&(1L<<30)))commandGuide(win);
        return 0;
    }
    if(!assembly&&!panX&&!boxDragging&&(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK)&&
        (short)LOWORD(lp)>=LEFT_PANEL&&(short)LOWORD(lp)<PLATE_LEFT&&
        (short)HIWORD(lp)>=TOPBAR){
        RECT r;GetClientRect(win,&r);
        if((short)HIWORD(lp)<r.bottom-STRIP-logHeight)return 0;
    }
    if(boxDragging&&boxMessage(win,msg,wp,lp))return 0;
    if(columnDrag&&columnInput(win,msg,wp,lp))return 0;
    if(inspectorMessage(win,msg,wp,lp))return 0;
    if(!columnDrag&&columnInput(win,msg,wp,lp))return 0;
    if(!boxDragging&&boxMessage(win,msg,wp,lp))return 0;
    if(msg==WM_COMMAND&&LOWORD(wp)==981){
        showHidden=!showHidden;CheckMenuItem(GetSubMenu(GetMenu(win),1),981,showHidden?MF_CHECKED:MF_UNCHECKED);
        InvalidateRect(win,NULL,FALSE);return 0;
    }
    if(msg==WM_KEYDOWN&&wp=='H'&&!setup&&!assembly&&!tupleDrag&&GetKeyState(VK_CONTROL)>=0&&!dragging&&!staffDrag&&!markDrag&&!signDragging){
        if(!(lp&(1L<<30)))projectCommand(win,GetKeyState(VK_SHIFT)<0?"HNG":"HID");
        InvalidateRect(win,NULL,FALSE);return 0;
    }
    if(tupleInput(win,msg,wp,lp))return 0;
    RECT client;GetClientRect(win,&client);
    if(msg==WM_KEYDOWN&&wp=='P'&&GetKeyState(VK_CONTROL)<0&&!setup){
        if(!(lp&(1L<<30)))printScore(win,!assembly);
        return 0;
    }
    if(msg==WM_LBUTTONDOWN&&showPalette&&LOWORD(lp)<DOCK&&HIWORD(lp)>=TOPBAR&&HIWORD(lp)<client.bottom-STRIP){
        for(int i=1;i<COUNT_OF(groups);i++)if((groups[i].modes&workspace())&&groupY[i]>=0&&
            HIWORD(lp)>=groupY[i]-3&&HIWORD(lp)<groupY[i]+ROW-3){
            folded[i]=!folded[i];shownWidth=-1;InvalidateRect(win,NULL,FALSE);return 0;
        }
    }
    if(assembly&&assemblyEvent(win,msg,wp,lp))return 0;
    switch(msg){
    case WM_INITMENU:
        CheckMenuItem(gridMenu,983,columnMode?MF_CHECKED:MF_UNCHECKED);
        EnableMenuItem(gridMenu,983,workspace()==4?MF_ENABLED:MF_GRAYED);
        for(int i=912;i<=917;i++)if(i!=915)EnableMenuItem(GetSubMenu((HMENU)wp,0),i,assembly?MF_ENABLED:MF_GRAYED);
        for(int i=870;i<=873;i++)EnableMenuItem(GetSubMenu((HMENU)wp,0),i,setup||(!(i&1)&&!assembly)?MF_GRAYED:MF_ENABLED);
        EnableMenuItem((HMENU)wp,2,MF_BYPOSITION|(assembly?MF_GRAYED:MF_ENABLED));
        EnableMenuItem((HMENU)wp,3,MF_BYPOSITION|(setup?MF_GRAYED:MF_ENABLED));
        for(int i=0;i<GetMenuItemCount(edit);i++){
            UINT id=GetMenuItemID(edit,i);
            if(id==UNDO_EDIT||id==REDO_EDIT)continue;
            EnableMenuItem(edit,i,MF_BYPOSITION|(assembly?MF_GRAYED:MF_ENABLED));
        }
        EnableMenuItem(edit,UNDO_EDIT,(assembly?pagePast:past)?MF_ENABLED:MF_GRAYED);
        EnableMenuItem(edit,REDO_EDIT,(assembly?pageFuture:future)?MF_ENABLED:MF_GRAYED);
        for(int id=520;id<=526;id++)EnableMenuItem(edit,id,s.preview&&id!=524?MF_GRAYED:MF_ENABLED);
        CheckMenuItem(edit,520,graceMode==1?MF_CHECKED:MF_UNCHECKED);
        CheckMenuItem(edit,521,graceMode==2?MF_CHECKED:MF_UNCHECKED);
        CheckMenuItem(edit,525,cueMode?MF_CHECKED:MF_UNCHECKED);
        EnableMenuItem(curves,725,selected>=0?MF_ENABLED:MF_GRAYED);
        EnableMenuItem((HMENU)wp,4,MF_BYPOSITION|(setup||assembly?MF_GRAYED:MF_ENABLED));
        EnableMenuItem((HMENU)wp,5,MF_BYPOSITION|(setup||assembly?MF_GRAYED:MF_ENABLED));
        EnableMenuItem((HMENU)wp,6,MF_BYPOSITION|(workspace()==4?MF_ENABLED:MF_GRAYED));
        EnableMenuItem(edit,850,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(edit,517,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(edit,VK_TAB,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(edit,501,s.preview?MF_GRAYED:MF_ENABLED);
        for(int i=705;i<=707;i++)EnableMenuItem(edit,i,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(curves,CENTER_CURVE,s.preview&&selected>=0&&marks[selected].kind<=TIE?MF_ENABLED:MF_GRAYED);
        EnableMenuItem(range,ALIGN_TEXT,s.preview?MF_ENABLED:MF_GRAYED);
        EnableMenuItem(range,REPEAT_PASSAGE,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(edit,END_TUPLET,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(range,770,s.preview?MF_GRAYED:MF_ENABLED);
        return 0;
    case WM_SYSCOLORCHANGE:
        InvalidateRect(win,NULL,FALSE);return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize.x=690;
        ((MINMAXINFO*)lp)->ptMinTrackSize.y=440;return 0;
    case WM_RBUTTONUP:{
        if(setup||dragging||markDrag||signDragging||dotDragging)return 0;
        POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
        if(pt.y<TOPBAR||pt.y>=client.bottom-STRIP-logHeight-barH||pt.x<(panX?LEFT_PANEL:PLATE_LEFT)||pt.x>=client.right-RIGHT_PANEL-barW)return 0;
        if(!ranged()){
            dotA=signStaff=-1;
            dropStaffChoice();
            if(staffHit(pt.x,pt.y,0,0)){}
            else if(hitSign(pt.x,pt.y))signDragging=0;
            else if(!hitMark(pt.x,pt.y)){
                selected=-1;
                if(!s.preview||!hitBeam(pt.x,pt.y)){editA=-1;pickNote(pt.x,pt.y,0,0);}
            }
        }
        HMENU pop=CreatePopupMenu();
        AppendMenuA(pop,MF_STRING,PROP,"Properties...\tAlt+Enter");
        if(ranged()&&s.preview)AppendMenuA(pop,MF_STRING,ALIGN_TEXT,"Align text");
        if(staffActive())AppendMenuA(pop,MF_STRING,518,"Hide symbol");
        else if(signStaff<0)AppendMenuA(pop,MF_STRING,723,"Flip\tX");
        if(s.preview&&!ranged()&&(selected>=0||signStaff>=0||editA>=0||staffActive()))AppendMenuA(pop,MF_STRING,RESET_OFFSET,"Reset\tHome");
        if(selected>=0&&(marks[selected].kind==WORDS||marks[selected].kind==STAFFLABEL))AppendMenuA(pop,MF_STRING,724,"Edit text...");
        if(selected>=0)AppendMenuA(pop,MF_STRING,725,"Delete mark");
        ClientToScreen(win,&pt);InvalidateRect(win,NULL,FALSE);
        int id=TrackPopupMenu(pop,TPM_RIGHTBUTTON|TPM_RETURNCMD,pt.x,pt.y,0,win,NULL);
        DestroyMenu(pop);if(id)SendMessageA(win,WM_COMMAND,id,0);return 0;
    }
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:{
        int mx=(short)LOWORD(lp),my=(short)HIWORD(lp);
        if(my>=client.bottom-STRIP&&my<client.bottom-19){SetFocus(entry);return 0;}
        if(mx<(panX?LEFT_PANEL:PLATE_LEFT)||mx>=client.right-RIGHT_PANEL-barW||my<TOPBAR||my>=client.bottom-STRIP-logHeight-barH)return 0;
        if(!setup){
            SetFocus(win);
            cycleHit=GetKeyState(VK_CONTROL)<0;
            int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
            dotA=signStaff=-1;
            dropStaffChoice();
            if(s.preview&&!selecting&&(msg==WM_LBUTTONDBLCLK||
               (chordStaff>=0&&(wp&(MK_SHIFT|MK_CONTROL))))&&
               pickMembers(x,y,wp&MK_CONTROL,wp&MK_SHIFT)){
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(!selecting)clearMembers();
            if(s.preview&&!selecting&&cycleHit&&(wp&MK_SHIFT)){
                int a=0;for(int j=1;j<cfg.count;j++)if(magnitude(y-hitY[j])<magnitude(y-hitY[a]))a=j;
                chooseStaff((StaffRef){0,a,SC_LINES,0},0);InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(s.preview&&!selecting&&!(wp&MK_SHIFT)&&!cycleHit&&tuplePick(win,x,y,msg==WM_LBUTTONDBLCLK))return 0;
            if(!selecting&&(wp&MK_SHIFT)&&toggleMarkHit(x,y)){}
            else if(!selecting&&!(wp&MK_SHIFT)&&!cycleHit&&staffHit(x,y,msg==WM_LBUTTONDBLCLK,1)){if(staffDrag)SetCapture(win);}
            else if(!selecting&&!(wp&MK_SHIFT)&&!cycleHit&&hitDots(x,y)){SetCapture(win);}
            else if(!selecting&&!(wp&MK_SHIFT)&&!cycleHit&&hitSign(x,y)){SetCapture(win);}
            else if(!selecting&&!(wp&MK_SHIFT)&&hitMark(x,y)){
                if(markedCount()>1)selectMark(selected);
                if(ottava(marks+selected)&&!cycleHit){
                    if(msg==WM_LBUTTONDOWN)handle=0;
                    else if(PtInRect(&bounds[selected],(POINT){x,y}))handle=3;
                    else if(!handle)handle=4;
                }
                if(!cycleHit&&msg==WM_LBUTTONDBLCLK&&(marks[selected].kind==WORDS||marks[selected].kind==STAFFLABEL))textDialog(win);
                else if(s.preview&&!cycleHit){markDrag=1;SetCapture(win);}
            }
            else if(!selecting&&!(wp&MK_SHIFT)&&s.preview&&hitBeam(x,y)){
                selected=-1;noteFocus=0;dragging=1;SetCapture(win);
            }else{
                selected=editA=-1;noteFocus=s.preview;
                if(pickNote(x,y,wp&MK_SHIFT,msg==WM_LBUTTONDBLCLK)&&msg==WM_LBUTTONDOWN){
                    rangeDrag=1;rangeX=x;SetCapture(win);
                }
            }
            cycleHit=0;InvalidateRect(win,NULL,FALSE);
        }
        return 0;
    }
    case WM_MBUTTONDOWN:
        if(!setup&&s.preview&&!dragging&&!markDrag&&!signDragging&&!dotDragging){
            SetFocus(win);SetCapture(win);panning=1;follow=0;
            panOrigin=(POINT){(short)LOWORD(lp),(short)HIWORD(lp)};
            startPan=panX;startScroll=scrollY;
        }
        return 0;
    case WM_MBUTTONUP:
        if(panning){panning=0;ReleaseCapture();}
        return 0;
    case WM_MOUSEMOVE:
        if(dotDragging){
            dotPreview=limitSign(gridMove(dotOrigin,dragUnits(dotA,(short)LOWORD(lp)-dotStart)));
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(staffDrag){staffMotion((short)LOWORD(lp),(short)HIWORD(lp),0);InvalidateRect(win,NULL,FALSE);return 0;}
        if(signDragging&&signStaff>=0){
            signPreview=limitSign(gridMove(signOrigin,dragUnits(signStaff,(short)LOWORD(lp)-signStart)));
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(panning){
            panX=startPan+MulDiv(panOrigin.x-(short)LOWORD(lp),10,zoom);
            scrollY=startScroll+MulDiv(panOrigin.y-(short)HIWORD(lp),10,zoom);
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(rangeDrag&&(wp&MK_LBUTTON)&&magnitude((short)LOWORD(lp)-rangeX)>=3){
            pickNote((short)LOWORD(lp),hitY[s.staff],1,0);
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(markDrag&&selected>=0){
            marks[selected]=mouseMark;
            moveOnGrid(dragUnits(mouseMark.a,(short)LOWORD(lp)-mouseStart.x),
                dragUnits(mouseMark.a,(short)HIWORD(lp)-mouseStart.y),wp&MK_SHIFT);
            InvalidateRect(win,NULL,FALSE);
        }else if(dragging&&s.preview&&editA>=0){
            if(virtualHandle())beamDragX=max(-120,min(120,gridMove(s.notes[editA][editT].beamReach,dragUnits(editA,(short)LOWORD(lp)-beamMouseX))));
            adjustBeam(originL,originR,MulDiv(dragDelta(editA,(short)HIWORD(lp)-originY),1,2));
            InvalidateRect(win,NULL,FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if(dotDragging){
            dotDragging=0;
            setDotOffset(dotA,dotT,dotG,limitSign(gridMove(dotOrigin,dragUnits(dotA,(short)LOWORD(lp)-dotStart))));
            ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(staffDrag){staffMotion((short)LOWORD(lp),(short)HIWORD(lp),1);ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;}
        if(signDragging&&signStaff>=0){
            signDragging=0;
            storeSign(gridMove(signOrigin,dragUnits(signStaff,(short)LOWORD(lp)-signStart)));
            ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(dragging&&s.preview&&editA>=0){
            if(virtualHandle())beamDragX=max(-120,min(120,gridMove(s.notes[editA][editT].beamReach,dragUnits(editA,(short)LOWORD(lp)-beamMouseX))));
            adjustBeam(originL,originR,MulDiv(dragDelta(editA,(short)HIWORD(lp)-originY),1,2));
            commitBeamPosition();dragging=0;ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(markDrag&&selected>=0){
            marks[selected]=mouseMark;
            moveOnGrid(dragUnits(mouseMark.a,(short)LOWORD(lp)-mouseStart.x),
                dragUnits(mouseMark.a,(short)HIWORD(lp)-mouseStart.y),wp&MK_SHIFT);
            commitOffsets(&mouseMark);markDrag=0;InvalidateRect(win,NULL,FALSE);
        }
        /* End the gesture before WM_CAPTURECHANGED, including click-only marks. */
        markDrag=dragging=rangeDrag=0;
        if(!panning&&GetCapture()==win)ReleaseCapture();
        return 0;
    case WM_CANCELMODE:
        if(GetCapture()==win)ReleaseCapture();
        return DefWindowProcA(win,msg,wp,lp);
    case WM_CAPTURECHANGED:
        if(dotDragging){dotDragging=0;InvalidateRect(win,NULL,FALSE);}
        if(staffDrag){staffDrag=0;InvalidateRect(win,NULL,FALSE);}
        if(markDrag&&selected>=0){marks[selected]=mouseMark;InvalidateRect(win,NULL,FALSE);}
        if(signDragging){signDragging=0;InvalidateRect(win,NULL,FALSE);}
        if(dragging){editL=originL;editR=originR;InvalidateRect(win,NULL,FALSE);}
        rangeDrag=panning=markDrag=dragging=0;return 0;
    case WM_MOUSEHWHEEL:
        wheelPan(win,1,GET_WHEEL_DELTA_WPARAM(wp));return 0;
    case WM_MOUSEWHEEL:
        if(showPalette&&scrollWidth&&!LOWORD(wp)&&GetKeyState(VK_SHIFT)>=0){
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            RECT r;GetClientRect(win,&r);ScreenToClient(win,&pt);
            if(pt.x>=0&&pt.x<DOCK&&pt.y>=TOPBAR&&pt.y<r.bottom-STRIP){
                static int delta;
                delta+=GET_WHEEL_DELTA_WPARAM(wp);
                while(delta>=WHEEL_DELTA||delta<=-WHEEL_DELTA){
                    scrollPalette(win,delta>0?SB_LINEUP:SB_LINEDOWN);
                    delta+=delta>0?-WHEEL_DELTA:WHEEL_DELTA;
                }
                return 0;
            }
        }
        if(s.preview&&!setup&&(LOWORD(wp)&MK_CONTROL)){
            static int remainder;
            remainder+=GET_WHEEL_DELTA_WPARAM(wp);
            int steps=remainder/WHEEL_DELTA;remainder%=WHEEL_DELTA;
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            ScreenToClient(win,&pt);
            if(steps)zoomAt(win,zoom+steps*max(1,zoom/6),pt.x,pt.y);
            return 0;
        }
        if(LOWORD(wp)&MK_CONTROL){
            zoom=max(1,min(32,zoom+GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA));
            follow=1;InvalidateRect(win,NULL,FALSE);return 0;
        }
        wheelPan(win,(LOWORD(wp)&MK_SHIFT)||GetKeyState(VK_SHIFT)<0,-GET_WHEEL_DELTA_WPARAM(wp));
        return 0;
    case WM_SIZE:
        follow=1;
        arrangeConsole(win,LOWORD(lp),HIWORD(lp));
        return 0;
    case WM_HSCROLL:case WM_VSCROLL:
        if((HWND)lp==paletteScroll){scrollPalette(win,wp);return 0;}
        if((HWND)lp==hbar||(HWND)lp==vbar)scrollScore(win,(HWND)lp,wp);
        return 0;
    case WM_COMMAND:
        if((HWND)lp==entry&&HIWORD(wp)==EN_CHANGE&&*commandError){
            commandError[0]=0;InvalidateRect(win,NULL,FALSE);
        }
        if(lp&&LOWORD(wp)>=2100&&LOWORD(wp)<=2102&&HIWORD(wp)==BN_CLICKED){
            toolbarZoom(win,LOWORD(wp));SetFocus(setup?entry:win);return 0;
        }
        if(lp&&(HWND)lp==sliceList){
            if(assembly&&HIWORD(wp)==LBN_SELCHANGE)pickSystem(win,SendMessageA(sliceList,LB_GETCURSEL,0,0),GetKeyState(VK_SHIFT)<0);
            if(assembly&&HIWORD(wp)==LBN_DBLCLK)switchWorkspace(win,VK_F4);
            return 0;
        }
        if(!lp&&assembly&&(wp==DISTRIBUTE||wp==UNDO_EDIT||wp==REDO_EDIT)){
            if(wp==DISTRIBUTE)distributeSystems();else restorePage(win,wp==REDO_EDIT);
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(!lp&&wp>=870&&wp<=873){
            if(!setup&&(assembly||(wp&1))){
                if(wp<872)exportDialog(win,wp&1);else printScore(win,wp&1);
            }
            return 0;
        }
        if(!lp&&(wp==514||wp==515||wp==516||wp==860)){navigateSlice(win,wp);return 0;}
        if(!lp&&wp==619){pageDialog(win);return 0;}
        if(!lp&&wp>=912&&wp<=914){if(assembly)arrangeSlice(sliceIndex+(wp==913?-1:wp==914?1:0),wp==912);InvalidateRect(win,NULL,FALSE);return 0;}
        if(!lp&&(wp==916||wp==917)){if(assembly){if(wp==916)editPageText(win,pageTextIndex,paper.width/2,paper.top/2,1);else if(pageTextIndex>=0){rememberPage();pageTexts.item[pageTextIndex].center|=1;InvalidateRect(win,NULL,FALSE);}}return 0;}
        if(!lp&&wp==915){if(!assembly){if(!setup)editSetup(win);ready();ask(COMMAND,"LBL A or LBL A B for a group");SetWindowTextA(entry,"LBL ");SetFocus(entry);SendMessageA(entry,EM_SETSEL,4,4);}return 0;}
        if(!lp&&(wp==910||wp==911)){if(!setup&&!assembly){if(wp==910)copySelection();else pasteSelection();}InvalidateRect(win,NULL,FALSE);return 0;}
        if(!lp&&assembly&&(wp==512||wp==MARY_SAMPLE))assemblyMode(win,0);
        if(!lp&&assembly&&wp!=510&&wp!=511&&wp!=SAVE_AS&&wp!=500&&wp!=ABOUT_URSUS&&wp!=513&&wp!=VK_F8&&wp!=VK_F1&&wp!=VK_F12&&
            wp!=VK_F11&&(wp<VK_F2||wp>VK_F5))return 0;
        if(!lp&&wp==ABOUT_URSUS){showSplash(win,0);return 0;}
        if(!lp&&wp==VK_F12){toggleLog(win);return 0;}
        if((HWND)lp==cmdLog){
            if(HIWORD(wp)==LBN_DBLCLK&&stage==COMMAND){recallAt(SendMessageA(cmdLog,LB_GETCURSEL,0,0));SetFocus(entry);}
            return 0;
        }
        if(!lp&&wp>=PROP&&wp<=LOCAL_MARK){
            if(setup)return 0;
            SetFocus(win);
            if(wp==PROP)properties(win);
            if(wp==ALIGN_TEXT)moveLabels(1,0,0);
            if(wp==RESET_OFFSET)SendMessageA(win,WM_KEYDOWN,VK_HOME,0);
            if(wp==LOCAL_MARK){signStaff=-1;localMark(0);}
            if(wp==END_TUPLET&&!s.preview)inputCommand("TUP OFF");
            if(wp==GROUP_BEAMS||wp==REPEAT_PASSAGE){
                insertSyntax(wp==GROUP_BEAMS?"GRP <notes per group>":"RPT <repetitions>");
            }
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(!lp&&!dotDragging&&wp!=VK_SPACE)dotA=-1;
        if(!lp&&wp!=518&&wp!=519&&wp!=UNDO_EDIT&&wp!=REDO_EDIT&&wp!=VK_SPACE&&wp!=VK_F8)signStaff=-1;
        if(lp){
            int id=LOWORD(wp);
            if((HWND)lp==entry&&HIWORD(wp)==EN_CHANGE&&setup)EnableWindow(findButton(800)->control,!!SendMessageA(entry,EM_CANUNDO,0,0));
            if(HIWORD(wp)==BN_CLICKED){
                if(id>=MODE_BASE&&id<MODE_BASE+4)switchWorkspace(win,id==MODE_BASE+3?VK_F11:VK_F2+id-MODE_BASE);
                else if(findButton(id-TOOL_BASE)){
                    SetFocus(setup?entry:win);
                    invokeTool(win,id-TOOL_BASE);
                }
                InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(wp==766){
            extensions=!extensions;CheckMenuItem(gridMenu,766,MF_BYCOMMAND|(extensions?MF_CHECKED:MF_UNCHECKED));
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(wp==517||wp==518||wp==519){
            if(setup)lstrcpyA(feedback,"Finish Setup first.");
            else projectCommand(win,wp==517?"HR":wp==519?"HNG":"HID");
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(wp==LAYOUT_EDIT){
            if(!setup)editSetup(win);
            else if(stage==COMMAND&&!GetWindowTextLengthA(entry))finishSetup(win,1);
            else submit(win);
            return 0;
        }

        if(wp==MARY_SAMPLE){
            if((sliceCount>1||hasMusic()||(setup==NEW_SYSTEM&&s.notes[0][0].dur))&&MessageBoxA(win,"Replace the current draft?","Ursus",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
            if(setup)finishSetup(win,0);
            clearSlices();example();
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(wp==512){if(setup)finishSetup(win,0);beginSetup(win);return 0;}
        if(wp>=770&&wp<=778){
            if(!setup){applyRange(wp-770);SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp>=760&&wp<=765){
            if(wp==765){guides=!guides;CheckMenuItem(gridMenu,765,guides?MF_CHECKED:MF_UNCHECKED);}
            else{grid=grids[wp-760];CheckMenuRadioItem(gridMenu,760,764,wp,MF_BYCOMMAND);}
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(wp==856||(wp>=960&&wp<960+COUNT_OF(octaveLabels)+3)){
            if(!setup&&!assembly){
                if(wp==856)insertSyntax("OTT <label>");
                else{
                    int i=wp-960;char v[40];
                    wsprintfA(v,"OTT %s%s",octaveLabels[i<12?i:i-3],i<12?"":" BELOW");
                    CharUpperBuffA(v,lstrlenA(v));markCommand(v,v);SetFocus(win);InvalidateRect(win,NULL,FALSE);
                }
            }
            return 0;
        }
        if(wp>=850&&wp<=855){
            static const char *verbs[]={"ARP","GLI","POR","LIN"};
            if(!setup){
                if(wp==850){if(!s.preview)barRest();}
                else if(wp==851)key(VK_SPACE,0);
                else markCommand(verbs[wp-852],NULL);
                SetFocus(win);InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(wp>=984&&wp<=986){
            if(!setup&&!assembly){
                const char *cmd=findButton(wp)->shortcut;
                markCommand(cmd,cmd);SetFocus(win);InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(wp>=930&&wp<=934){
            if(!setup&&!assembly)pointDialog(win,wp-930);
            return 0;
        }
        if(wp==724||wp==725||(wp>=730&&wp<752)){
            if(!setup){
                if(wp==724)textDialog(win);
                else if(wp==725)removeMark();
                else markCommand(markActions[wp-730],markActions[wp-730]);
                SetFocus(win);InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(wp>=520&&wp<=526){
            if(!setup){markCommand(findButton(wp)->shortcut,NULL);SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp==513){openStyle(win);return 0;}
        if(wp==510||wp==511||wp==SAVE_AS){projectDialog(win,wp==SAVE_AS?2:wp==511);return 0;}
        if(wp>=CONTINUE_FIRST&&wp<=CENTER_CURVE){
            if(!setup&&!assembly){
                if(wp==CENTER_CURVE)centerShoulders();
                else boundaryMark(continuations[wp-CONTINUE_FIRST]);
                SetFocus(win);InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(wp>=720&&wp<=723){
            if(!setup){if(wp==723)flipObject();else beginRange(wp-719);
                SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp>=700&&wp<708){
            if(!setup&&(!s.preview||wp<705)){if(!markCommand(actions[wp-700],actions[wp-700]))inputCommand(actions[wp-700]);SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp==UNDO_EDIT||wp==REDO_EDIT){
            if(!setup){
                int slot=wp==UNDO_EDIT?(head+63)%64:head;
                if(s.preview&&batchHistory[slot]){signStaff=-1;restore(wp==REDO_EDIT);}
                else key(wp,0);
            }
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(wp>=600&&wp<621){
            if(setup&&stage!=COMMAND){rejectLine(win,"Finish the current prompt or press Esc first.");return 0;}
            if(!setup&&s.preview&&structuralCommand(commands[wp-600]))switchWorkspace(win,VK_F2);
            if(!setup&&(wp==607||wp==610))return 0;
            editSetup(win);
            SetWindowTextA(entry,commands[wp-600]);submit(win);return 0;
        }
        if(setup&&(wp==501||wp==VK_BACK||wp==VK_TAB||wp==VK_DELETE||wp==VK_SPACE))return 0;
        if(wp>=951&&wp<=953){
            const char *v=findButton(wp)->shortcut;
            if(!setup&&!assembly){markCommand(v,v);SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp>=940&&wp<=950){
            static const char *ops[]={"BSB","BSB 0","TRM 0","TRM 1","TRM 2","TRM 3","TRM 4","TR2 1","TR2 2","TR2 3","TR2 4"};
            if(!setup&&!assembly){strokeCommand(ops[wp-940]);SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp==500)return SendMessageA(win,WM_CLOSE,0,0);
        if(wp==501){key('R',1);InvalidateRect(win,NULL,FALSE);return 0;}
        return SendMessageA(win,WM_KEYDOWN,wp,0);
    case WM_SYSKEYDOWN:
        if(!assembly&&!setup&&s.preview&&(wp==VK_UP||wp==VK_DOWN||wp==VK_HOME)&&
           !selecting&&!markDrag&&!dragging&&!staffDrag&&!signDragging){
            if(!(lp&(1L<<30))){
                if(graceAt())displayCommand(wp==VK_HOME?"HOME":wp==VK_UP?"UP":"DOWN");
                else routeSelection(s.staff,wp==VK_HOME?0:wp==VK_UP?-1:1);
                InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(assembly&&wp==VK_RETURN){
            if(pageTextIndex>=0&&!(lp&(1L<<30)))editPageText(win,pageTextIndex,0,0,0);
            return 0;
        }
        if(wp==VK_RETURN&&!setup&&!markDrag&&!dragging&&!signDragging&&!staffDrag){if(!(lp&(1L<<30)))properties(win);return 0;}
        break;
    case WM_KEYDOWN:
        if(!setup&&(wp=='C'||wp=='V')&&GetKeyState(VK_CONTROL)<0){if(!(lp&(1L<<30))){if(wp=='C')copySelection();else pasteSelection();}InvalidateRect(win,NULL,FALSE);return 0;}
        if(wp==VK_F12){if(!(lp&(1L<<30)))toggleLog(win);return 0;}
        if(staffDrag||markDrag||dragging){if(wp==VK_ESCAPE)ReleaseCapture();return 0;}
        if(signDragging||dotDragging){if(wp==VK_ESCAPE)ReleaseCapture();return 0;}
        if(chordStaff>=0&&!selecting&&wp==VK_ESCAPE){
            clearMembers();notice="Whole chord selected";InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(chordStaff>=0&&!selecting&&wp>=VK_LEFT&&wp<=VK_DOWN)clearMembers();
        if(staffKey(wp,GetKeyState(VK_SHIFT)<0)){InvalidateRect(win,NULL,FALSE);return 0;}
        if(wp==VK_F5&&GetKeyState(VK_SHIFT)<0){
            if(!(lp&(1L<<30)))SendMessageA(win,WM_COMMAND,LAYOUT_EDIT,0);
            return 0;
        }
        if(wp==VK_F9||(wp>=VK_F2&&wp<=VK_F5)||wp==VK_F11)dropStaffChoice();
        if(!setup&&!assembly&&s.preview&&!selecting&&!ranged()&&
           ((wp==VK_TAB&&GetKeyState(VK_CONTROL)<0)||(wp==VK_F9&&GetKeyState(VK_SHIFT)<0))){
            if(wp==VK_TAB)cycleNoteParts(GetKeyState(VK_SHIFT)<0);
            else selectDots(s.staff,s.t,graceAt());
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(dotKey(wp)||signKey(wp,GetKeyState(VK_SHIFT)<0)){InvalidateRect(win,NULL,FALSE);return 0;}
        if(wp!=VK_SHIFT&&wp!=VK_CONTROL&&wp!=VK_SPACE&&wp!=VK_F8&&wp!=VK_MENU&&wp!=VK_OEM_2&&wp!=VK_DIVIDE&&wp!='Z')signStaff=-1;
        if(wp==VK_F8){
            if(!(lp&(1L<<30))){
                showPalette=!showPalette;
                CheckMenuItem(GetSubMenu(GetMenu(win),1),VK_F8,showPalette?MF_CHECKED:MF_UNCHECKED);
                InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if((wp==VK_PRIOR||wp==VK_NEXT)&&GetKeyState(VK_CONTROL)<0){navigateSlice(win,wp==VK_PRIOR?515:516);return 0;}
        if(wp==VK_F11||(wp>=VK_F2&&wp<=VK_F5)){if(!(lp&(1L<<30)))switchWorkspace(win,wp);return 0;}
        if(wp=='N'&&GetKeyState(VK_CONTROL)<0)return SendMessageA(win,WM_COMMAND,512,0);        if(s.preview&&!setup&&GetKeyState(VK_CONTROL)<0&&
           (wp==VK_ADD||wp==VK_SUBTRACT||wp==VK_OEM_PLUS||wp==VK_OEM_MINUS||wp=='0')){
            RECT r;GetClientRect(win,&r);
            int step=(wp==VK_ADD||wp==VK_OEM_PLUS)?1:-1;
            zoomAt(win,wp=='0'?style.zoom:zoom+step*max(1,zoom/6),(r.right+PLATE_LEFT-RIGHT_PANEL)/2,(r.bottom-STRIP-logHeight-barH+TOPBAR)/2);
            return 0;
        }
        if((wp=='S'||wp=='O')&&GetKeyState(VK_CONTROL)<0){
            if(!(lp&(1L<<30)))projectDialog(win,wp=='S'?(GetKeyState(VK_SHIFT)<0?2:1):0);
            return 0;
        }
        if(!setup){
            int shift=GetKeyState(VK_SHIFT)<0;
            if(s.preview&&shift&&(wp==VK_LEFT||wp==VK_RIGHT)&&selected<0&&editA<0)noteFocus=1;
            if((wp==VK_PRIOR||wp==VK_NEXT)&&GetKeyState(VK_CONTROL)<0)
                return SendMessageA(win,WM_COMMAND,wp==VK_PRIOR?515:516,0);
            if(shift&&(wp==VK_HOME||wp==VK_END)&&selected<0&&editA<0&&!selecting){
                noteFocus=1;spanToEdge(wp==VK_HOME?-1:1);InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp==VK_ESCAPE&&anchor>=0&&spanEdge){cancelSpan();InvalidateRect(win,NULL,FALSE);return 0;}
            if(selecting==1&&(wp==VK_HOME||wp==VK_END)){
                if(spanToEdge(wp==VK_HOME?-1:1))commitBeam();
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(selecting==2&&rangeKind>=SLUR&&rangeKind<=TIE&&(wp==VK_HOME||wp==VK_END)){
                boundaryMark(continuations[2*(rangeKind-SLUR)+(wp==VK_END)]);
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(graceAt()&&selected<0&&editA<0&&!selecting&&signStaff<0){
                if(wp==VK_DELETE||wp==VK_BACK){
                    deleteGrace(graceAt()-1);InvalidateRect(win,NULL,FALSE);return 0;
                }
                if(s.preview&&((GetKeyState(VK_CONTROL)<0&&(wp==VK_UP||wp==VK_DOWN||wp==VK_LEFT||wp==VK_RIGHT))||wp==VK_HOME)){
                    Event *e=&s.notes[s.staff][s.t];int j=graceAt()-1;
                    int stem=wp==VK_UP||wp==VK_DOWN||(wp==VK_HOME&&GetKeyState(VK_CONTROL)<0);
                    signed char *v=stem?&e->small[j].tip:&e->small[j].x;
                    int d=wp==VK_HOME?0:gridArrow(*v,wp==VK_UP||wp==VK_LEFT?-1:1,4);
                    int owner=graceOwner(e,j);
                    if(stem&&owner>=0&&j!=owner&&j!=e->small[owner].end)notice="Move the beam at either end.";
                    else if(d>=-120&&d<=120&&saveBatch(s.staff)){*v=d;syncGrace();}
                    InvalidateRect(win,NULL,FALSE);return 0;
                }
            }
            if(s.preview&&noteFocus&&selected<0&&editA<0&&!selecting&&!ranged()&&
               GetKeyState(VK_CONTROL)<0&&(wp==VK_UP||wp==VK_DOWN||wp==VK_HOME)){
                nudgeStem(wp);InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(s.preview&&noteFocus&&selected<0&&editA<0&&!selecting&&
               (wp==VK_HOME||((wp==VK_LEFT||wp==VK_RIGHT)&&GetKeyState(VK_CONTROL)<0))){
                Event *e=&s.notes[s.staff][s.t];
                if(e->dur&&draft.notes[s.staff][s.t].dur){
                    int x=wp==VK_HOME?0:gridArrow(e->xOffset,wp==VK_LEFT?-1:1,4);
                    if(x!=e->xOffset&&magnitude(x)<=3200&&savePositionBatch(s.staff)){
                        e->xOffset=x;draft.notes[s.staff][s.t].xOffset=x;
                        notice="Onset shifted   RSP to respace   Home to reset";
                    }
                }
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp==VK_DELETE&&ranged()){
                applyRange(s.preview?DROP_MARKS:DROP_EVENTS);InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp==VK_ESCAPE&&ranged()){cancelSpan();InvalidateRect(win,NULL,FALSE);return 0;}
            if(wp==VK_F7){
                if(GetKeyState(VK_CONTROL)<0){localMark(shift);InvalidateRect(win,NULL,FALSE);return 0;}
                int start=selected<0?(shift?0:nmarks-1):selected;
                for(int i=1;i<=nmarks;i++){
                    int j=(start+nmarks+(shift?-i:i))%nmarks;
                    if(markVisible[j]||marks[j].hidden){selectMark(j);break;}
                }
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp=='X'){if(!(lp&(1L<<30)))flipObject();InvalidateRect(win,NULL,FALSE);return 0;}
            if(wp==VK_BACK&&GetKeyState(VK_CONTROL)<0){
                if(!s.preview&&s.notes[s.staff][s.t].n>1)key(VK_DELETE,1);
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if((wp=='S'||wp=='T')&&shift&&GetKeyState(VK_CONTROL)>=0){
                if(!(lp&(1L<<30)))beginRange(wp=='S'?SLUR:TIE);
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(s.preview&&selected<0&&editA<0&&noteFocus&&!shift&&(wp==VK_UP||wp==VK_DOWN)){
                Event *ev=&s.notes[s.staff][s.t];
                if(!graceAt()&&ev->dur&&!ev->n)restEdit(wp==VK_UP?-1:1,0);
                else s.pitch=max(0,min(MAXPITCH,s.pitch+(wp==VK_UP?1:-1)));
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(markKey(wp,shift)){InvalidateRect(win,NULL,FALSE);return 0;}
            if(wp==VK_F6&&s.preview){noteFocus=!noteFocus;selected=editA=-1;cancelSpan();InvalidateRect(win,NULL,FALSE);return 0;}
            if(s.preview&&(selecting||noteFocus)&&(wp==VK_LEFT||wp==VK_RIGHT)){
                spanKey(wp,shift);InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(s.preview&&noteFocus&&(wp==VK_UP||wp==VK_DOWN)&&shift){
                cancelSpan();s.staff=max(0,min(cfg.count-1,s.staff+(wp==VK_UP?-1:1)));
                s.t=min(s.t,endOf(s.staff));follow=1;InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(selecting&&wp==VK_ESCAPE){cancelSpan();InvalidateRect(win,NULL,FALSE);return 0;}
        }
        if(editBeamKey(wp,GetKeyState(VK_SHIFT)<0)){InvalidateRect(win,NULL,FALSE);return 0;}
        if(!setup&&wp=='B'&&GetKeyState(VK_SHIFT)<0){
            if(!(lp&(1L<<30)))inputCommand("BEM");
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(!setup&&!s.preview&&GetKeyState(VK_CONTROL)<0&&(wp==VK_UP||wp==VK_DOWN)){
            moveMember(wp==VK_UP?1:-1);InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(!setup&&(wp=='Z'||wp=='Y')&&GetKeyState(VK_CONTROL)<0)
            return SendMessageA(win,WM_COMMAND,wp=='Y'||GetKeyState(VK_SHIFT)<0?REDO_EDIT:UNDO_EDIT,0);
        if(!setup&&selecting&&wp==VK_RETURN){
            finishRange();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(!setup&&(wp==VK_OEM_2||wp==VK_DIVIDE||wp=='S'||wp=='I')){
            recall=-1;SetFocus(entry);
            SetWindowTextA(entry,wp=='S'?"S":wp=='I'?"I":"");
            SendMessageA(entry,EM_SETSEL,-1,-1);return 0;
        }
        if(wp==VK_NUMPAD0)wp='0';
        if(wp==VK_SUBTRACT)wp=VK_OEM_MINUS;
        if(wp==VK_ADD)wp=VK_OEM_PLUS;
        if((wp==VK_OEM_MINUS||wp==VK_OEM_PLUS||wp=='0'||wp==VK_OEM_PERIOD||wp==VK_DECIMAL)&&(lp&(1L<<30)))return 0;
        if(wp==VK_PRIOR||wp==VK_NEXT){
            if(GetKeyState(VK_SHIFT)<0)panX+=wp==VK_NEXT?240:-240;
            else scrollY+=wp==VK_NEXT?260:-260;follow=0;
            InvalidateRect(win,NULL,FALSE);return 0;
        }

        key(wp>=VK_NUMPAD1&&wp<=VK_NUMPAD8?wp-VK_NUMPAD0+'0':wp,GetKeyState(VK_SHIFT)<0);
        InvalidateRect(win,NULL,FALSE);return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps;RECT r;
        syncControls(win,client.right);arrangeConsole(win,client.right,client.bottom);
        HDC out=BeginPaint(win,&ps);
        GetClientRect(win,&r);
        dc=CreateCompatibleDC(out);
        HBITMAP b=CreateCompatibleBitmap(out,r.right,r.bottom);
        HGDIOBJ old=SelectObject(dc,b);
        barW=barH=0;SetBkMode(dc,TRANSPARENT);scoreView(r.right,r.bottom);
        paintOK=!glyphErrors && GetPixel(dc,systemX+scaled(0,zoom*2),hitY[0])==INK;
        chrome(r.right,r.bottom);paintInspector(win,r.right,r.bottom);
        if(unattended&&probeStaffId){
            staffBackdrop=GetPixel(dc,LEFT_PANEL+2,hitY[0]);
            staffPixel=(POINT){-1,-1};
            for(int y=max(TOPBAR,hitY[0]-12);y<=hitY[0]+12&&staffPixel.x<0;y++)
                for(int x=LEFT_PANEL;x<PLATE_LEFT;x++){
                    COLORREF pixel=GetPixel(dc,x,y);
                    if(pixel!=(panX?PAPER:DESK_GREY)&&pixel!=CLR_INVALID){staffPixel=(POINT){x,y};break;}
                }
        }
        BitBlt(out,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
        SelectObject(dc,old);DeleteObject(b);DeleteDC(dc);EndPaint(win,&ps);return 0;
    }
    case WM_CLOSE:
        if(setup)finishSetup(win,0);
        if((assembly||sliceCount>1||hasMusic())&&MessageBoxA(win,"Close this draft? Unsaved changes will be lost.","Ursus",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
        DestroyWindow(win);return 0;
    case WM_DESTROY:
        DeleteObject(paletteFont);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcA(win,msg,wp,lp);
}
#define CHECK(c) do { testStep(__LINE__);if(!(c))return __LINE__; } while(0)
static void line(HWND win,const char *cmd){
    SetWindowTextA(entry,cmd);submit(win);
}
/* Inspect actual staff ink, including the interior system, at fit zoom. */
static int assemblyInk(HWND win){
    HDC screen=GetDC(win),oldDC=dc;
    dc=CreateCompatibleDC(screen);
    HBITMAP bitmap=CreateCompatibleBitmap(screen,640,800);
    HGDIOBJ old=SelectObject(dc,bitmap);
    int savedZoom=zoom,ok=1;
    zoom=4;
    PatBlt(dc,0,0,640,800,WHITENESS);
    SetBkMode(dc,TRANSPARENT);
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,10,10,NULL);SetViewportExtEx(dc,zoom,zoom,NULL);
    /* Isolate a translated barline on blank paper at reduced zoom. */
    int saved=SaveDC(dc);
    SetViewportOrgEx(dc,80,120,NULL);
    ruleStroke(50,50,1,40);
    ruleStroke(75,50,5,40);
    SetMapMode(dc,MM_TEXT);SetViewportOrgEx(dc,0,0,NULL);
    if(GetPixel(dc,99,148)!=INK||GetPixel(dc,110,148)!=INK||
       GetPixel(dc,179,268)!=RGB(255,255,255)||GetPixel(dc,190,268)!=RGB(255,255,255))ok=0;
    PatBlt(dc,0,0,640,800,WHITENESS);
    RestoreDC(dc,saved);
    drawLayout(300,100);
    SetMapMode(dc,MM_TEXT);
    for(int i=0;i<3;i++){
        int mid=MulDiv(120,zoom,10)+MulDiv(selectedY(i),zoom,PAGE_SCALE);
        for(int line=-2;line<=2;line++)
            if(GetPixel(dc,300,mid+line*zoom)!=INK)ok=0;
    }
    SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(win,screen);
    dc=oldDC;zoom=savedZoom;return ok;
}
/* Exercise the actual PDF path writer at 100 output units per space.
   Keep the short sample in the output buffer without opening a file. */
static int testSmallStrokes(void){
    HDC prior=dc;
    dc=CreateCompatibleDC(NULL);
    if(!dc){dc=prior;return 0;}
    int pad=ledgerExtension,thick=ledgerPercent;
    int oldBytes=byteCount;
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,10,10,NULL);SetViewportExtEx(dc,100,100,NULL);
    SetViewportOrgEx(dc,5,7,NULL);
    vectorMode=OUT_PDF;buffered=0;
    graceSlash(20,20,8);
    outputBuffer[buffered]=0;
    int ok=!lstrcmpA(outputBuffer,"12 w\n125 247 m 295 157 l S\n");
    buffered=0;ledgerExtension=3;ledgerPercent=120;
    LedgerHead h={20,30,0,0};
    drawLedgers(&h,1,0,12,ledgerPad(10000),INK);
    outputBuffer[buffered]=0;
    ok=ok&&ledgerPad(6500)==2&&!lstrcmpA(outputBuffer,
        "175 306 m 355 306 l 355 318 l 175 318 l h f*\n");
    buffered=0;ledgerExtension=4;ledgerPercent=100;
    drawLedgers(&h,1,0,12,ledgerPad(10000),INK);
    outputBuffer[buffered]=0;
    ok=ok&&!lstrcmpA(outputBuffer,"165 307 m 365 307 l 365 317 l 165 317 l h f*\n");
    int oldWeight=beamWeight,oldGrace=graceBeamPercent,oldCue=cueBeamPercent,oldBeam=style.beam;
    style.beam=5;graceBeamPercent=65;cueBeamPercent=75;
    beamWeight=beamWeightFor(0,0);ok=ok&&beamInk(300,0)==50;
    beamWeight=beamWeightFor(1,0);ok=ok&&beamInk(300,0)==33;
    beamWeight=beamWeightFor(0,1);ok=ok&&beamInk(300,0)==38;
    beamWeight=beamWeightFor(1,1);ok=ok&&beamInk(300,0)==24;
    graceBeamPercent=80;cueBeamPercent=60;
    beamWeight=beamWeightFor(1,0);ok=ok&&beamInk(300,0)==40;
    beamWeight=beamWeightFor(0,1);ok=ok&&beamInk(300,0)==30;
    beamWeight=oldWeight;graceBeamPercent=oldGrace;cueBeamPercent=oldCue;style.beam=oldBeam;
    buffered=vectorMode=0;byteCount=oldBytes;
    ledgerExtension=pad;ledgerPercent=thick;
    DeleteDC(dc);dc=prior;
    return ok;
}
#include "workflow_test.h"
static int testVoicesAndBars(HWND win){
    clearSlices();cfg=initial;reset();editSetup(win);
    line(win,"BAR 16");CHECK(cfg.bars==16&&endOf(0)==LIMIT);
    line(win,"BAR 17");CHECK(*feedback&&cfg.bars==16);
    ready();line(win,"KSC A7 -2");line(win,"KSC ANEXT 3");
    line(win,"BLN A10 DOUBLE");line(win,"BLN LAST FINAL");line(win,"INP");
    CHECK(!setup&&cfg.rule[0][10]==BL_DOUBLE&&cfg.rule[0][16]==BL_FINAL);
    CHECK(cfg.change[0][6].key==6&&cfg.next[0].sig.key==11&&signatureSlot(6)!=SC_NEXT);
    for(int b=0;b<16;b++){
        Event *e=s.notes[0]+b*WHOLE;e->n=1;e->p[0]=34;e->dur=WHOLE;
    }
    s.t=0;line(win,"HPT");s.t=WHOLE;line(win,"NBN");s.t=2*WHOLE;line(win,"STE");
    CHECK(nmarks==3&&marks[0].code==HAUPT&&marks[1].code==NEBEN&&marks[2].code==STIMME_END);
    CHECK(!stimmePair(marks)&&!stimmePair(marks+1)&&!stimmePair(marks+2));
    anchor=7*WHOLE;s.t=4*WHOLE;line(win,"HPT");
    CHECK(nmarks==4&&stimmePair(marks+3)&&marks[3].t==4*WHOLE&&marks[3].end==7*WHOLE);
    preview();CHECK(s.notes[0]!=draft.notes[0]&&draft.notes[0][15*WHOLE].n);
    anchor=11*WHOLE;s.t=15*WHOLE;line(win,"NBN");
    CHECK(nmarks==5&&selected==4&&stimmePair(marks+4)&&marks[4].code==NEBEN);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(markVisible[4]&&grips[4][1].x<grips[4][2].x&&grips[4][1].y==grips[4][2].y);
    selectMark(-1);
    RECT b=closingBounds[4];
    CHECK(hitMark((b.left+b.right)/2,(b.top+b.bottom)/2)&&selected==4&&!handle);
    CHECK(markKey(VK_TAB,0)&&markKey(VK_TAB,0)&&handle==2);
    CHECK(markKey(VK_RIGHT,0)&&marks[4].delta[2].x>0&&!marks[4].delta[1].x);
    DWORD size;Project *p=packSlice(&size);
    CHECK(p&&p->version==27&&validProject(p,size)&&!validProject(p,size-1));
    unpackSlice(p);GlobalFree(p);
    CHECK(nmarks==5&&stimmePair(marks+4)&&marks[4].delta[2].x>0&&tail(0)==LIMIT);
    CHECK(cfg.change[0][6].key==6&&cfg.next[0].sig.key==11&&cfg.rule[0][10]==BL_DOUBLE);
    CHECK(cfg.rule[0][16]==BL_FINAL&&s.notes[0][15*WHOLE].n==1);
    clearSlices();cfg=initial;cfg.count=STAVES;cfg.bars=8;reset();
    CHECK(endOf(0)==tickLimit(&cfg)&&s.notes[0]+endOf(0)<s.notes[STAVES/2]);
    cfg.count=1;cfg.num=1;cfg.den=32;cfg.bars=BAR_CAPACITY;
    CHECK(endOf(0)==LIMIT&&barAt(&cfg,0,LIMIT-1)==BAR_CAPACITY-1);
    cfg.rule[0][BAR_CAPACITY]=BL_FINAL;p=packSlice(&size);
    CHECK(p&&validProject(p,size));unpackSlice(p);GlobalFree(p);
    CHECK(cfg.rule[0][BAR_CAPACITY]==BL_FINAL);
    clearSlices();cfg=initial;reset();return 0;
}
static int testWaves(HWND win){
    int result=testVoicesAndBars(win);if(result)return result;
    CHECK(waveKind(ARP,WAVY)==W_ARP&&waveKind(GLI,WAVY)==W_GLISS);
    CHECK(waveKind(LIN,TRILL_LINE)==W_TRILL&&waveKind(LIN,WAVY)==W_PLAIN);
    /* The bundled face supplies all five outlines, including overhangs. */
    if(!lstrcmpiA(face,"EB-Vivace Ursus")){
        for(int i=0;i<W_COUNT;i++){
            WaveGlyph *g=waveGlyph(i);
            CHECK(g&&g->count>3&&g->step>0);
            CHECK(waveCount(g,0,100)==0&&waveCount(g,2,100)==1);
            CHECK(waveCount(g,960,70)>waveCount(g,960,100));
            if(i<=W_ARP)CHECK(g->left<0&&g->right>g->step);
        }
    }
    HDC prior=dc;dc=CreateCompatibleDC(NULL);CHECK(dc);
    HBITMAP bitmap=CreateBitmap(512,320,1,1,NULL);CHECK(bitmap);
    HGDIOBJ old=SelectObject(dc,bitmap);
    PatBlt(dc,0,0,512,320,WHITENESS);
    Axis h={{30,60},420,0,420},v={{475,20},0,270,270};
    ghost=0;waveRun(&h,0,180,100,W_GLISS);waveRun(&h,240,420,100,W_GLISS);
    waveRun(&v,0,270,100,W_ARP);
    for(int x=35;x<445;x++){
        int ink=0;
        for(int y=30;y<90;y++)if(GetPixel(dc,x,y)==RGB(0,0,0)){ink=1;break;}
        if(x>215&&x<265)CHECK(!ink);
        if(x<205||x>275)CHECK(ink);
    }
    for(int y=25;y<285;y++){
        int ink=0;
        for(int x=450;x<500;x++)if(GetPixel(dc,x,y)==RGB(0,0,0)){ink=1;break;}
        CHECK(ink);
    }
    SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);dc=prior;
    clearSlices();cfg=initial;reset();
    for(int j=0;j<4;j++){
        Event *q=s.notes[0]+j*512;q->dur=512;q->n=1;q->p[0]=30+j*2;
    }
    s.notes[0][0].stem=1;
    s.notes[0][0].p[0]=pitchCenter(0,0)+4;
    preview();s.staff=0;s.t=1536;anchor=0;line(win,"LIN tr");
    CHECK(nmarks==1&&marks[0].kind==LIN&&marks[0].line.pattern==TRILL_LINE);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(lineTip[0]<=-50&&bases[0][1].y<=4*(lineTip[0]-12)&&bases[0][2].y==bases[0][1].y);
    s.t=512;anchor=0;line(win,"GLI -");
    CHECK(nmarks==2&&marks[1].kind==GLI&&!marks[1].text[0]);
    marks[1].cue=1;marks[1].delta[2].y=280;
    s.t=1024;line(win,"ARP");CHECK(nmarks==3&&marks[2].line.pattern==WAVY);
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder));
    for(int format=OUT_PDF;format<=OUT_EPS;format++){
        CHECK(GetTempFileNameW(folder,L"urs",0,file)&&exportScore(file,format,1)&&DeleteFileW(file));
    }
    return 0;
}
static int testBetaFeedback(HWND win){
    int result=testWaves(win);if(result)return result;
    POINT path[3];
    wedgePath((POINT){0,0},(POINT){0,120},24,path);
    CHECK(path[0].x==24&&path[2].x==-24&&path[0].y==120&&path[2].y==120);
    wedgePath((POINT){0,0},(POINT){-60,80},25,path);
    CHECK(path[0].x==-40&&path[0].y==95&&path[2].x==-80&&path[2].y==65);
    clearSlices();cfg=initial;cfg.count=2;reset();s.aligned=1;
    for(int k=0;k<2;k++)for(int t=0;t<WHOLE;t+=k?128:512){
        Event *note=s.notes[k]+t;note->dur=k?128:512;note->n=1;note->p[0]=30;
    }
    s.notes[0][512].clef=2;
    layout(100,500);
    for(int t=0;t<512;t+=128)
        CHECK(magnitude(xpos[1][t+128]-xpos[1][t]-25)<=1);
    layout(100,170);
    CHECK(xpos[0][512]-xpos[0][0]>=clefSlot(&s.notes[0][512],0)+13+style.tightGap);
    clearSlices();cfg=initial;cfg.bars=2;reset();
    Event *e=s.notes[0];e->n=1;e->dur=256;
    for(int side=-1;side<=1;side+=2){
        e->p[0]=pitchCenter(0,0)-side*12;
        CHECK(naturalLength(0,0,e,side>0,60*side)==60);
        e->stem=side;CHECK(naturalLength(0,0,e,side>0,60*side)==style.stem);
        e->stem=0;e->stemOverride=29;CHECK(naturalLength(0,0,e,side>0,60*side)==29);
        e->stemOverride=0;
    }
    CHECK(!crossedInk(0,WHOLE-256,WHOLE));
    cfg.rule[0][1]=BL_BOTH;CHECK(crossedInk(0,WHOLE-256,WHOLE)>=42);
    cfg.rule[0][1]=BL_SINGLE;
    editSetup(win);setupStaff=0;
    for(int n=0;n<=5;n++){
        CHECK(setCell(P_LINES,n)&&staffHalfSpan(0)==5*(n-1));
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    }
    CHECK(!setCell(P_LINES,6)&&setCell(P_LINES,0));line(win,"INP");
    CHECK(cfg.omittedLines[0]==5&&e->n==1);
    preview();s.staff=s.t=0;line(win,"ARP");CHECK(nmarks==1);
    marks[0].line.pattern=TRILL_LINE;
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,file));
    CHECK(saveProject(file)&&slices[0].data->version==26);
    CHECK(openProject(file)&&DeleteFileW(file)&&cfg.omittedLines[0]==5&&marks[0].line.pattern==TRILL_LINE);
    CHECK(GetTempFileNameW(folder,L"urs",0,file)&&exportScore(file,OUT_SVG,1)&&DeleteFileW(file));
    return 0;
}
static int testDotEditing(HWND win){
    int feedback=testBetaFeedback(win);if(feedback)return feedback;
    clearSlices();cfg=initial;cfg.count=1;cfg.bars=1;cfg.num=cfg.den=4;reset();
    Event *a=s.notes[0];
    a->dur=448;a->dots=2;a->n=2;a->p[0]=30;a->p[1]=32;
    a->countGrace=1;a->grace[0]=(Grace){28,3,0,0,1};a->small[0].dots=1;
    a[448].dur=384;a[448].dots=1;a[448].cue=1;
    preview();s.staff=s.t=0;focusAt(0);zoom=10;grid=10;panX=scrollY=follow=0;
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    int k=-1;
    for(int i=0;i<dotCount;i++)if(!dotHits[i].g&&!dotHits[i].t){k=i;break;}
    CHECK(dotCount==6&&k>=0&&k+3<dotCount);
    POINT p=dotHits[k].center;int base=xpos[0][0];
    LPARAM at=MAKELPARAM(p.x,p.y),to=MAKELPARAM(p.x+10,p.y);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,at);CHECK(dotDragging);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,to);
    SendMessageA(win,WM_LBUTTONUP,0,to);CHECK(!dotDragging&&a->dotX[0]==40);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(dotHits[k].center.x==p.x+10&&dotHits[k+2].center.x==p.x+10&&dotHits[k+1].center.x==p.x+16);
    CHECK(xpos[0][0]==base&&!a->xOffset&&a->dur==448&&a->dots==2);
    SendMessageA(win,WM_KEYDOWN,VK_LEFT,0);CHECK(a->dotX[0]==30);
    SendMessageA(win,WM_KEYDOWN,VK_HOME,0);CHECK(!a->dotX[0]);
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);CHECK(dotA<0);
    cycleNoteParts(0);CHECK(selectedMembers(0,0)==1);
    cycleNoteParts(0);CHECK(selectedMembers(0,0)==2);
    cycleNoteParts(0);CHECK(dotActive(0,0,0));
    cycleNoteParts(0);CHECK(dotA<0&&chordStaff<0);
    cycleNoteParts(1);CHECK(dotActive(0,0,0));dotKey(VK_ESCAPE);
    focusAt(1);cycleNoteParts(0);CHECK(dotActive(0,0,1));dotKey(VK_ESCAPE);focusAt(0);
    collectRows();CHECK(setCell(P_DOT_X,-10)&&a->dotX[0]==-10);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!a->dotX[0]);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(a->dotX[0]==-10);
    CHECK(setDotOffset(0,0,1,20)&&setDotOffset(0,448,0,15));
    CHECK(!setDotOffset(0,0,2,10)&&!setDotOffset(0,0,0,3201));
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,file));
    CHECK(saveProject(file)&&slices[0].data->version==24);
    CHECK(openProject(file)&&DeleteFileW(file));
    CHECK(a->dotX[0]==-10&&a->dotX[1]==20&&a[448].dotX[0]==15);
    CHECK(GetTempFileNameW(folder,L"urs",0,file)&&exportScore(file,OUT_SVG,1)&&DeleteFileW(file));
    int result=testCapacity();if(result)return result;
    result=testLabelZoom();if(result)return result;
    result=testRuler(win);if(result)return result;
    result=testStudy(win);if(result)return result;
    for(int split=0;split<=1;split++){
        result=testArrivals(win,split);if(result)return result;
    }
    return testPrelude(win);
}
static int testChordSelection(HWND win){
    clearSlices();cfg=initial;cfg.count=4;cfg.bars=1;cfg.num=cfg.den=4;
    cfg.pair[0]=0;cfg.pair[1]=1;cfg.pair[2]=cfg.pair[3]=0;reset();
    Event *a=s.notes[0];
    for(int i=0;i<2;i++){
        Event *e=a+i*256;e->dur=256;e->n=3;e->p[0]=26;e->p[1]=30;e->p[2]=34;e->stem=1;
        e->accidental[0]=0xe262;e->accidental[1]=0xe260;
    }
    a->beamEnd=256;preview();s.staff=s.t=0;s.pitch=26;zoom=8;panX=scrollY=follow=0;
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    LPARAM pt[2][3]={{0}};
    for(int i=0;i<noteCount;i++){
        NoteHit q=noteHits[i];if(!q.a&&q.t<=256&&q.j<3)pt[q.t/256][q.j]=MAKELPARAM(q.centre.x,q.centre.y);
    }
    CHECK(pt[0][0]&&pt[0][1]&&pt[1][2]);
    SendMessageA(win,WM_LBUTTONDBLCLK,MK_LBUTTON,pt[0][0]);
    CHECK(selectedMembers(0,0)==1);
    SendMessageA(win,WM_LBUTTONDOWN,MK_SHIFT|MK_LBUTTON,pt[0][1]);
    CHECK(selectedMembers(0,0)==3);
    SendMessageA(win,WM_LBUTTONDOWN,MK_CONTROL|MK_LBUTTON,pt[1][2]);
    CHECK(selectedMembers(0,0)==3&&selectedMembers(0,256)==4);
    SendMessageA(win,WM_SYSKEYDOWN,VK_DOWN,1L<<29);
    CHECK(memberStaff(0,a,0)==1&&memberStaff(0,a,1)==1&&!memberStaff(0,a,2));
    CHECK(memberStaff(0,a+256,2)==1&&!memberStaff(0,a+256,1));
    SendMessageA(win,WM_SYSKEYDOWN,VK_DOWN,1L<<29);
    CHECK(memberStaff(0,a,0)==3&&memberStaff(0,a+256,2)==3&&a->beamEnd==256);
    CHECK(!routeSelection(0,1));
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(noteCount>=6&&!glyphErrors);
    SendMessageA(win,WM_SYSKEYDOWN,VK_HOME,1L<<29);
    CHECK(!movedEvent(a)&&!movedEvent(a+256));
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);CHECK(chordStaff<0);
    anchor=0;s.t=256;line(win,"SEL 1 3");
    CHECK(selectedMembers(0,0)==5&&selectedMembers(0,256)==5);
    collectRows();CHECK(cells[0].id==P_PICKED&&setCell(P_PICKED_SIGN,1));
    CHECK(a->signVisibility==1&&a[256].signVisibility==1);
    line(win,"XST D");CHECK(memberStaff(0,a,0)==3&&!memberStaff(0,a,1)&&memberStaff(0,a+256,2)==3);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!movedEvent(a)&&!movedEvent(a+256));
    s.staff=0;anchor=0;s.t=256;line(win,"SEL 1 3");
    int before=nmarks;beginRange(TIE);CHECK(nmarks==before+2);
    CHECK(marks[before].pitch==26&&marks[before+1].pitch==34);
    return testDotEditing(win);
}
static int testDisplayStaff(HWND win){
    clearSlices();cfg=initial;cfg.count=5;cfg.bars=1;cfg.num=cfg.den=4;
    cfg.pair[0]=cfg.pair[2]=1;cfg.pair[1]=cfg.pair[3]=cfg.pair[4]=0;
    cfg.bass[0]=0;cfg.bass[2]=1;cfg.bass[4]=0;reset();
    Event *a=s.notes[0],*b=s.notes[1],*c=s.notes[2];
    a->dur=512;a->n=3;a->stem=1;a->p[0]=36;a->p[1]=22;a->p[2]=31;
    a->dots=1;a->accidental[1]=0xe262;a->accidental[2]=0xe260;
    b->dur=512;b->n=1;b->p[0]=28;b->stem=1;
    c->dur=512;c->n=1;c->p[0]=26;c->stem=1;c->accidental[0]=0xe261;
    preview();s.staff=s.t=0;s.pitch=22;zoom=10;panX=scrollY=0;
    layout(100,900);CHECK(voiceShift(0,0)==5&&!voiceShift(1,0));
    line(win,"XST D 1 3");CHECK(memberStaff(0,a,0)==2&&memberStaff(0,a,1)==2&&memberStaff(0,a,2)==0);
    CHECK(draft.notes[0][0].n==3&&a->dur==512&&c->n==1&&!a->beamEnd);
    layout(100,900);CHECK(voiceShift(0,0)==5&&voiceShift(1,0)-voiceShift(0,0)==5);
    Event paired={0};paired.n=2;paired.p[0]=30;paired.p[1]=31;
    paired.display[0]=2;paired.display[1]=3;
    CHECK(chordShift(0,&paired,1,1)==1&&chordShift(0,&paired,0,0)==-1);
    int signs[2];paired.accidental[0]=0xe262;paired.accidental[1]=0xe260;
    CHECK(signColumns(0,&paired,signs)==2);
    paired.display[1]=4;CHECK(!chordShift(0,&paired,1,1)&&signColumns(0,&paired,signs)==1);
    line(win,"XST E NOTE");CHECK(memberStaff(0,a,1)==4&&memberStaff(0,a,0)==2);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(memberStaff(0,a,1)==2);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(memberStaff(0,a,1)==4);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(noteCount>=5&&signCount>=3&&!glyphErrors);
    int found=0;
    for(int i=0;i<noteCount;i++)if(!noteHits[i].a&&noteHits[i].j==1){
        POINT p=noteHits[i].centre;
        CHECK(p.y==hitY[4]+5*(pitchCenter(4,0)-22));
        CHECK(pickNote(p.x,p.y,0,0)&&s.staff==0&&s.pitch==22);found=1;
    }
    CHECK(found);
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,file));
    CHECK(saveProject(file));CHECK(slices[0].data->version==23);CHECK(openProject(file));CHECK(DeleteFileW(file));
    preview();CHECK(memberStaff(0,a,1)==4&&memberStaff(0,a,0)==2);
    s.staff=s.t=0;line(win,"XST HOME");CHECK(!movedEvent(a));
    for(int direction=-1;direction<=1;direction+=2){
        a->stem=b->stem=direction;a->n=1;a->dots=0;a->p[0]=32;
        for(int delta=-7;delta<=7;delta++){
            b->p[0]=32+delta;layout(100,900);
            int d=voiceShift(0,0)-voiceShift(1,0);
            if(magnitude(delta)<=1)CHECK(magnitude(d)>=14);
            else CHECK(d==(delta>0?5:-5));
        }
    }
    s.staff=s.t=0;line(win,"XST E");CHECK(a->cross==4);
    line(win,"XST Z");CHECK(a->cross==4);
    /* Two native voices plus three arrivals. Rotate the source order
       and exhaust all stem combinations, including exact unisons. */
    for(int k=0;k<5;k++){
        Event *e=s.notes[k];ZeroMemory(e,sizeof *e);e->n=1;e->dur=512;e->cross=-k;
    }
    for(int rotation=0;rotation<5;rotation++)for(int stems=0;stems<32;stems++){
        for(int k=0;k<5;k++){
            Event *e=s.notes[k];e->p[0]=24+3*((k+rotation)%5);e->stem=stems&(1<<k)?1:-1;
        }
        resolveColumns();
        int ok=1;
        for(int i=0;i<5;i++)for(int j=0;j<i;j++){
            int d=stemDistance(j,i,0,stemPointsUp(j,0),stemPointsUp(i,0)),actual=voiceShift(i,0)-voiceShift(j,0);
            if(magnitude(actual)<magnitude(d))ok=0;
            if(stems==0||stems==31)if(actual!=5*(s.notes[j]->p[0]-s.notes[i]->p[0])/3)ok=0;
        }
        CHECK(ok);
        for(int k=0;k<5;k++){s.notes[k]->p[0]=30+(k&1);s.notes[k]->dots=k%3;}
        resolveColumns();
        for(int i=0;i<5;i++)for(int j=0;j<i;j++){
            int d=voiceShift(i,0)-voiceShift(j,0);
            if(magnitude(d)<14+6*s.notes[d>0?j:i]->dots)ok=0;
        }
        CHECK(ok);
        for(int k=0;k<5;k++)s.notes[k]->dots=0;
    }
    for(int k=0;k<5;k++){
        s.notes[k]->accidental[0]=0xe264;
        if(k)CHECK(extraSignSpace(k,0,4)>=signReach(k-1,0,4));
    }
    return testChordSelection(win);
}
static int test(HWND win){
    CHECK(testSmallStrokes());
    {
        DashPlan p=dashPlan(197,40,20,1);
        CHECK(p.count==3&&dashAt(p,3)==157&&dashAt(p,2)==105);
        CHECK(dashAt(dashPlan(197,40,20,0),2)==120);
        CHECK(dashPlan(60,40,20,1).ink==60);
        CHECK(dashPlan(22,7,2,1).count==1); /* No sub-unit gaps. */
    }
    /* Audit every palette binding and the live command index without executing examples. */
    CHECK(COUNT_OF(pointNames)==COUNT_OF(symbols));
    for(int i=0;i<COUNT_OF(groups);i++){
        CHECK(!groups[i].ids[COUNT_OF(groups[i].ids)-1]);
        for(int j=0;groups[i].ids[j];j++){
            ToolButton *b=findButton(groups[i].ids[j]);
            CHECK(b&&b->control&&GetDlgCtrlID(b->control)==TOOL_BASE+b->id);
        }
    }
    for(int i=0;i<GUIDE_COUNT;i++){
        GuideItem item=guideItem(i);
        CHECK(*item.syntax&&*item.action&&item.modes&&guideMatches(item,item.syntax));
    }
    {
        char text[80]="  tXt   Allegro  molto";cleanLine(text);
        CHECK(!lstrcmpA(text,"tXt Allegro  molto"));
        HWND panel=CreateDialogIndirectParamA(GetModuleHandleA(NULL),&guideTemplate.d,win,guideProc,0);
        CHECK(panel&&SendDlgItemMessageA(panel,RESULT_LIST,LB_GETCOUNT,0,0)==GUIDE_COUNT);
        SetDlgItemTextA(panel,SEARCH_BOX,"grace slashed");
        CHECK(guideDetails(panel)>=0&&!lstrcmpA(guideItem(guideSelection(panel)).syntax,"GRS"));
        SetDlgItemTextA(panel,SEARCH_BOX,"fermata");
        CHECK(guideSelection(panel)>=0&&!lstrcmpA(guideItem(guideSelection(panel)).syntax,"FER"));
        SetDlgItemTextA(panel,SEARCH_BOX,"save project as");
        CHECK(guideDetails(panel)>=FIRST_GESTURE);
        SetDlgItemTextA(panel,SEARCH_BOX,"YOF");
        CHECK(guideSelection(panel)>=0&&guideDetails(panel)<0);
        SendDlgItemMessageA(panel,LOCAL_ONLY,BM_CLICK,0,0);
        CHECK(guideSelection(panel)<0);
        DestroyWindow(panel);
        insertSyntax("TUP <duration key> <notes> <in time of>");
        CHECK(SendMessageA(entry,EM_GETSEL,0,0)==MAKELONG(4,GetWindowTextLengthA(entry)));
        submit(win);CHECK(*commandError&&GetWindowTextLengthA(entry));
        insertSyntax("VOI <upper staff> OFF");CHECK(SendMessageA(entry,EM_GETSEL,0,0)==MAKELONG(4,17));
        insertSyntax("GRA OFF");CHECK(SendMessageA(entry,EM_GETSEL,0,0)==MAKELONG(7,7));
        SetWindowTextA(entry,"");
    }
    CHECK(rhythmWeight(16)==100&&rhythmWeight(32)==160&&rhythmWeight(48)==208);
    {
        SpacingSpring v[4]={{100,16,1},{100,24,1},{100,16,1},{100,16,1}};
        int ticks[]={0,85,171,256,341};
        unsigned char signs[342]={0},bars[342]={0};signs[171]=1;
        balanceShortRuns(v,4,ticks,signs,bars,28,16,0);
        CHECK(v[0].minimum==16&&v[2].minimum==16);
        balanceShortRuns(v,4,ticks,signs,bars,28,16,50);
        CHECK(v[0].minimum==20&&v[2].minimum==20&&v[3].minimum==16);
    }
    for(int d=1;d<LIMIT;d++)if(rhythmWeight(d)>rhythmWeight(d+1))return __LINE__;
    for(int room=-10;room<=400;room++){
        SpacingSpring v[4]={{100,15,1},{160,30,4},{256,12,1},{100,11,1}};
        spanMinimum(v,3,70);spanMinimum(v+1,3,65);
        int shortage=justifySprings(v,4,room),sum=0,hard=0,minimum=0;
        for(int i=0;i<4;i++){
            sum+=v[i].width;hard+=v[i].protectedWidth;minimum+=v[i].minimum;
            if(v[i].width<(shortage?v[i].protectedWidth:v[i].minimum))return __LINE__;
        }
        if(sum!=max(hard,room)||shortage!=max(0,minimum-room)||
           sum-v[3].width<70||sum-v[0].width<65)return __LINE__;
    }
    example();
    Event *a=s.notes[0],*b=s.notes[1];
    CHECK(a[0].p[0]==30&&a[512].p[0]==29&&a[1024].p[0]==28&&a[1536].p[0]==29);
    CHECK(a[2048].n==2&&a[2560].p[1]==30&&a[3072].p[0]==28&&a[3584].n==0&&a[3584].dur==512);
    CHECK(b[0].p[0]==21&&b[1024].p[0]==18&&b[2048].p[0]==21&&b[3072].dur==1024&&tail(1)==END);
    key(VK_UP,1);CHECK(s.t==3584);
    for(int i=0;i<2;i++)key(VK_LEFT,0);
    CHECK(s.t==2560);
    key(VK_DELETE,0);key('7',0);CHECK(!a[2560].dur);
    key('5',0);CHECK(s.t==2816&&capacity(0,2816)==256);
    layout(200,950);CHECK(barX[0]!=barX[1]);
    key(VK_SPACE,0);layout(200,950);CHECK(barX[0]==barX[1]&&xpos[0][3072]==xpos[1][3072]);
    key(VK_F3,0);CHECK(a[2816].dur==256&&!a[2816].n);
    key(VK_ESCAPE,0);CHECK(s.preview);key(VK_F3,0);CHECK(!a[2816].dur);
    key(UNDO_EDIT,0);key(VK_TAB,0);key('E',0);key('6',0);key('G',0);key('6',0);key(VK_TAB,0);
    CHECK(s.t==3072&&a[2560].n==2&&!s.aligned);
    CHECK(a[2560].p[0]==30&&a[2560].p[1]==32);
    example();key(VK_LEFT,0);key(VK_DELETE,0);key('R',0);key('6',0);key('R',0);key('6',0);
    layout(200,950);CHECK(barX[0]!=barX[1]);
    key(VK_SPACE,0);layout(200,950);CHECK(barX[0]==barX[1]);
    key(VK_F3,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(paintOK);
    CHECK(braceCode(1)==braceCode(5));
    CHECK(!alternateBraces||(braceCode(3)==0xf400&&braceCode(6)==0xf403));
    beginSetup(win);
    CHECK(!tail(0));
    finishSetup(win,0);
    CHECK(tail(1)==END&&s.preview);
    cfg=initial;reset();beginSetup(win);
    const char *seq[]={"SYS","3","4","1","CLF","TR","BA","BA","SBL","BRK","A","B","BRACE",
        "BAR","3","KSG","-3","TSG","6/8","GAP","10","IN"};
    for(int i=0;i<sizeof seq/sizeof seq[0];i++){
        SetWindowTextA(entry,seq[i]);submit(win);CHECK(!*feedback);
    }
    CHECK(!setup&&cfg.count==3&&cfg.left==40&&cfg.right==10&&cfg.bars==3);
    CHECK(cfg.group==1&&cfg.layers[0].bottom==1&&cfg.line&&cfg.gap==100&&cfg.keySig==-3);
    CHECK(BAR==1536&&END==4608&&center(2)==22);
    key('5',0);key('4',0);
    char location[32];address(location);CHECK(!lstrcmpA(location,"A1:2 1/2"));
    key(VK_DOWN,1);key(VK_DOWN,1);key('7',0);key('6',0);
    address(location);CHECK(!lstrcmpA(location,"C2:1"));
    preview();layout(200,950);
    CHECK(tail(2)==4608&&xpos[0][1536]==xpos[2][1536]);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(!glyphErrors);
    cfg=initial;reset();beginSetup(win);
    const char *pianoSetup[]={"SYS","2","10","0","SBL","CLF","TR","BA","TSG","4/4",
        "BRK","A","B","BRACE","BAR","2","IN"};
    for(int i=0;i<sizeof pianoSetup/sizeof pianoSetup[0];i++){
        SetWindowTextA(entry,pianoSetup[i]);submit(win);CHECK(!*feedback);
    }
    CHECK(!setup&&cfg.line&&cfg.group&&cfg.left==100&&center(1)==22&&END==4096);
    beginSetup(win);
    SetWindowTextA(entry,"TSG");submit(win);
    SetWindowTextA(entry,"4/0");submit(win);
    CHECK(*feedback&&cfg.den==4&&stage==METER);
    finishSetup(win,0);
    example();
    editSetup(win);
    line(win,"SYS 1 0 0");CHECK(*feedback&&cfg.count==2);
    line(win,"BAR 1");CHECK(*feedback&&cfg.bars==2);
    line(win,"SYS 5 3 0");CHECK(!*feedback&&cfg.count==5);
    line(win,"brk a b bracket");CHECK(cfg.group==2&&cfg.layers[1].kind==2);
    line(win,"GAP A 8");line(win,"GAP B 14");line(win,"IN");
    CHECK(!setup&&tail(0)==4096&&tail(1)==4096&&cfg.gaps[0]==80&&cfg.gaps[1]==140);
    key(VK_F3,0);editSetup(win);
    line(win,"EDGE B 2 4");line(win,"GAP A 11");line(win,"DONE");
    CHECK(s.preview&&cfg.leftInset[1]==20&&cfg.rightInset[1]==40&&cfg.gaps[0]==110);
    key(VK_F3,0);CHECK(!s.preview&&tail(2)==0&&tail(1)==4096);
    editSetup(win);line(win,"BRK NONE");line(win,"BRK A B BRACKET");
    line(win,"BRK A B BRACE");CHECK(cfg.group==2&&cfg.layers[1].kind==1);
    line(win,"EDGE B 0 0");finishSetup(win,0);
    CHECK(cfg.leftInset[1]==20&&cfg.layers[1].kind==2);
    editSetup(win);line(win,"SYS 26");CHECK(stage==LEFT_SP);
    line(win,"0 0");line(win,"IN");CHECK(cfg.count==26);
    for(int i=0;i<24;i++)key(VK_DOWN,1);
    key('6',0);CHECK(s.staff==25&&tail(25)==512);
    key(UNDO_EDIT,0);CHECK(!tail(25));
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(scrollY>0&&!glyphErrors);
    cfg=piano;reset();
    key(VK_TAB,0);key(VK_OEM_PLUS,0);key('C',0);key('6',0);
    key('E',0);key(VK_OEM_MINUS,0);key('6',0);key(VK_TAB,0);
    CHECK(a[0].accidental[0]==0xe262&&a[0].accidental[1]==0xe260&&!s.pendingSign);
    key('R',1);CHECK(a[512].accidental[1]==0xe260);
    key(VK_LEFT,0);key(VK_DELETE,1);CHECK(a[512].n==1&&a[512].accidental[0]==0xe260);
    key(UNDO_EDIT,0);CHECK(a[512].n==2&&a[512].accidental[0]==0xe262);
    key(VK_RIGHT,0);key('0',0);key('6',0);CHECK(a[1024].accidental[0]==0xe261);
    selectSign(VK_OEM_PLUS,100);selectSign(VK_OEM_PLUS,101);CHECK(s.pendingSign==0xe263);
    key(VK_ESCAPE,0);CHECK(!s.pendingSign);
    reset();
    line(win,"SET");CHECK(setup==EDIT_SYSTEM);
    line(win,"BLC A B");line(win,"PLT 82.5");line(win,"GAP A 12.5");line(win,"INP");
    CHECK(!setup&&cfg.join[0]&&plateWidth()==825&&cfg.gaps[0]==125);
    key('1',0);dot(1);dot(2);dot(3);dot(4);dot(5);
    CHECK(a[0].dur==31&&a[0].dots==4);
    key(VK_BACK,0);CHECK(!a[0].dur&&s.t==0);
    key(UNDO_EDIT,0);CHECK(s.t==31&&a[0].dur==31);
    key(REDO_EDIT,0);CHECK(s.t==0&&!a[0].dur);
    key(UNDO_EDIT,0);key('5',0);CHECK(!future);
    reset();
    key('E',0);key(VK_OEM_4,0);key('6',0);dot(1);
    key(VK_OEM_PLUS,0);key('F',0);key('5',0);
    key('G',0);key('6',0);key('R',0);key('6',0);
    CHECK(a[0].dur==768&&a[768].accidental[0]==0xe262&&s.t==WHOLE);
    key('A',0);key('6',0);dot(1);dot(2);key('B',0);key('4',0);
    key('R',0);key('7',0);
    key(VK_DOWN,1);key('C',0);key('7',0);key('G',0);key('7',0);
    key('C',0);key('8',0);
    layout(200,950);CHECK(lines[0][1]==lines[1][1]&&signGap[0]==style.normalGap);
    int withSign=xpos[0][768];a[768].accidental[0]=0;
    layout(200,950);CHECK(xpos[0][768]==withSign);
    a[768].accidental[0]=0xe262;layout(200,335);CHECK(signGap[0]==style.tightGap);
    CHECK(crowding&&!overflow&&xpos[0][endOf(0)]==lines[0][cfg.bars]);
    layout(200,205);CHECK(overflow&&crowding);
    layout(200,950);CHECK(!crowding&&!overflow&&xpos[0][768]==withSign);
    preview();
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    int anchored=xpos[0][768]-systemX;
    SetWindowPos(win,NULL,0,0,815,570,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(!glyphErrors&&xpos[0][768]-systemX==anchored);
    cfg=piano;reset();editSetup(win);
    line(win,"RAS A 3");line(win,"RAS B 1.375mm");
    line(win,"KSC A2 -2");line(win,"TSC *2 3/4");
    line(win,"BRK A B BRACKET");line(win,"PLT 82");line(win,"INP");
    CHECK(!setup&&endOf(0)==3584&&endOf(1)==3584);
    CHECK(cfg.change[0][1].key==6&&!cfg.change[1][1].key&&staffSpace(1)==1375);
    const char *notes="E[5F5G5A5B5A5A5B5";
    while(*notes){key(*notes=='['?VK_OEM_4:*notes,0);notes++;}
    CHECK(s.t==2048);
    s.t=0;line(win,"BEM");CHECK(selecting);
    for(int n=0;n<3;n++)key(VK_RIGHT,0);
    key(VK_RETURN,0);CHECK(a[0].beamEnd==768);
    key(UNDO_EDIT,0);CHECK(!a[0].beamEnd);key(REDO_EDIT,0);
    CHECK(a[0].beamEnd==768);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    pickNote(MulDiv(xpos[0][1792],zoom,10),hitY[0],0,0);
    inputCommand("BEM");
    pickNote(MulDiv(xpos[0][1024],zoom,10),hitY[0],0,1);
    CHECK(a[1024].beamEnd==1792);
    s.t=2048;key('C',0);key('6',0);
    line(win,"CLF BA");CHECK(center(0)==22);
    key('C',0);key('6',0);key('G',0);key('6',0);
    CHECK(s.t==endOf(0));key(VK_DOWN,1);key('C',0);key('7',0);key('G',0);key('7',0);
    key('C',0);key('7',0);key('R',0);key('6',0);
    preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(!glyphErrors&&xpos[1][2048]==xpos[0][2048]);
    dc=GetDC(win);
    startBeam(0,0,0);CHECK(rise<0);
    startBeam(0,1024,0);CHECK(rise==0);
    ReleaseDC(win,dc);dc=NULL;
    CHECK(parseSize("0")==2300&&parseSize("8")==925&&parseSize("1.625MM")==1625);
    CHECK(!parseSize("0MM")&&!parseSize("9"));
    key(VK_F3,0);editSetup(win);line(win,"TSC A2 2/4");
    CHECK(*feedback&&endOf(0)==3584);finishSetup(win,0);
    cfg=piano;reset();editSetup(win);line(win,"TSC B2 6/8");line(win,"INP");
    CHECK(endOf(0)==4096&&endOf(1)==3584);
    preview();layout(100,900);CHECK(tail(0)==4096&&tail(1)==3584);
    cfg=piano;reset();key('6',0);dot(100);dot(101);
    CHECK(s.t==896&&a[0].dots==2&&a[0].written==896);
    key(UNDO_EDIT,0);CHECK(s.t==768);key(REDO_EDIT,0);CHECK(s.t==896);
    key('R',0);key('6',0);dot(102);CHECK(s.t==1664&&!a[896].n);
    reset();key('6',0);inputCommand("CLF BA");key('C',0);key('6',0);
    key(VK_LEFT,0);key(VK_BACK,0);CHECK(center(0)==34&&a[512].p[0]==21&&a[0].dur==512);
    key(UNDO_EDIT,0);CHECK(center(0)==22);
    cfg.change[0][1]=(Signature){3,4,0,6};s.t=2048;
    key(VK_BACK,0);CHECK(!cfg.change[0][1].key&&cfg.change[0][1].num);
    key(VK_BACK,0);CHECK(cfg.change[0][1].hidden&&endOf(0)==3584);
    key(UNDO_EDIT,0);CHECK(!cfg.change[0][1].hidden);
    key(UNDO_EDIT,0);CHECK(cfg.change[0][1].key==6);
    cfg=piano;cfg.count=3;cfg.bass[2]=1;cfg.gap=80;
    cfg.layers[0].bottom=2;cfg.group=2;cfg.layers[1]=(Group){0,2,2};cfg.plate=780;
    reset();line(win,"TUP 3:2");
    key('E',0);key(VK_OEM_4,0);key('5',0);
    address(location);CHECK(!lstrcmpA(location,"A1:1 1/3"));
    key('F',0);key('5',0);key('G',0);key('5',0);
    CHECK(s.t==512&&a[171].written==256&&a[341].dur==171);
    anchor=0;s.t=341;commitBeam();CHECK(a[0].beamEnd==341);
    s.t=512;key(VK_TAB,0);key('G',0);key('6',0);key('A',0);key(VK_RETURN,0);
    CHECK(a[512].n==2&&chordShift(0,a+512,1,1)==1);
    moveMember(1);CHECK(a[512].p[1]==34);moveMember(-1);
    key(VK_TAB,0);key(VK_OEM_PLUS,0);key('C',0);key('6',0);key('R',0);key('6',0);
    const char *shorts="E[4F4G4A4B4C4D4E4";
    while(*shorts){key(*shorts=='['?VK_OEM_4:*shorts,0);shorts++;}
    anchor=2048;s.t=2944;commitBeam();
    CHECK(a[2048].beamEnd==2944);
    preview();
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(hitCount==2&&!glyphErrors);
    CHECK(editBeamKey(VK_RIGHT,0));editBeamKey(VK_TAB,0);editBeamKey(VK_UP,0);
    editBeamKey(VK_RETURN,0);CHECK(a[0].adjustL<0&&draft.notes[0][0].adjustL==a[0].adjustL);
    CHECK(hitBeam(hits[0].p[1].x,hits[0].p[1].y));
    adjustBeam(originL,originR,4);editBeamKey(VK_ESCAPE,0);CHECK(!a[0].adjustR);
    CHECK(beamThickness(10,20)>style.beam);
    int oldEven=evenTuplets;evenTuplets=1;layout(200,950);
    CHECK(magnitude(2*xpos[0][171]-xpos[0][0]-xpos[0][341])<=1);
    evenTuplets=oldEven;
    s.staff=0;s.t=341;anchor=171;line(win,"SU");CHECK(a[0].stem==1);
    anchor=0;line(win,"FLP");CHECK(a[0].stem==-1&&draft.notes[0][0].stem==-1);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(a[0].stem==1&&s.preview);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(a[0].stem==-1&&s.preview);
    s.staff=0;s.t=171;line(win,"SD");CHECK(a[0].stem==-1);
    line(win,"SU");CHECK(a[0].stem==1);
    line(win,"FLP");CHECK(a[0].stem==-1&&draft.notes[0][0].stem==-1);
    s.t=512;line(win,"SU");CHECK(a[512].stem==1);line(win,"SO");CHECK(!a[512].stem);
    s.t=0;line(win,"SLR");CHECK(selecting==2);s.t=512;
    SendMessageA(win,WM_KEYDOWN,VK_RETURN,0);
    CHECK(selected==0&&marks[0].kind==SLUR);
    CHECK(handle==5);markKey(VK_TAB,0);nudgeMark(2,3,0);
    CHECK(marks[0].delta[2].x==2&&marks[0].delta[3].y==3&&!marks[0].delta[0].x&&!marks[0].delta[1].y);
    markKey(VK_TAB,1);CHECK(handle==5);
    nudgeMark(4,5,0);CHECK(marks[0].delta[0].x==4&&marks[0].delta[2].x==2);
    markKey(VK_HOME,0);markKey(VK_TAB,0);
    markKey(VK_TAB,0);markKey(VK_TAB,0);
    markKey(VK_RIGHT,1);markKey(VK_UP,1);
    CHECK(marks[0].delta[2].x==grid&&marks[0].delta[3].x==-grid&&marks[0].delta[3].y==-grid);
    flipObject();CHECK(marks[0].side==1&&marks[0].delta[2].y==grid);
    markKey(VK_RETURN,0);
    anchor=2944;s.t=2048;line(win,"FSL");CHECK(selected==1&&marks[1].kind==FLAT);
    markKey(VK_RETURN,0);
    s.t=341;s.pitch=a[341].p[0];line(win,"TIE");s.t=512;finishRange();
    CHECK(selected==2&&marks[2].kind==TIE);
    markKey(VK_RETURN,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(markVisible[0]&&markVisible[1]&&markVisible[2]);
    CHECK(hitMark(grips[0][0].x,grips[0][0].y));
    markKey(VK_ESCAPE,0);
    SendMessageA(win,WM_KEYDOWN,VK_F7,0);
    CHECK(selected==0||selected==2);markKey(VK_RETURN,0);
    static WCHAR folder[MAX_PATH],path[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,path));
    CHECK(!openProject(path)&&nmarks==3);
    int savedZoom=zoom;
    zoomAt(win,32,400,250);SendMessageA(win,WM_PAINT,0,0);
    CHECK(zoom==32&&panX>0&&scrollMax>0&&markVisible[0]);
    CHECK(barW>0&&barH>0);
    int px=panX,py=scrollY;
    /* Slide the blank paper margin under the fixed letters. */
    {RECT track;GetWindowRect(hbar,&track);MapWindowPoints(NULL,win,(POINT *)&track,2);
     CHECK(track.left==LEFT_PANEL);}
    probeStaffId=1;panX=scrollY=follow=0;
    SendMessageA(win,WM_PAINT,0,0);
    /* At 320% the top paper margin alone can fill the test window. */
    scrollY=max(0,MulDiv(hitY[0]-TOPBAR-100,10,zoom));
    SendMessageA(win,WM_PAINT,0,0);
    CHECK(hitY[0]>TOPBAR+25&&hitY[0]<TOPBAR+125);
    CHECK(staffPixel.x>LEFT_PANEL&&staffPixel.x<PLATE_LEFT);
    CHECK(PLATE_LEFT<systemX&&staffBackdrop==DESK_GREY);
    static POINT idStart;idStart=staffPixel;
    int firstY=hitY[0],firstX=systemX;
    panX=20+MulDiv(staffGutter,10,zoom);SendMessageA(win,WM_PAINT,0,0);
    CHECK(staffBackdrop==PAPER);
    CHECK(systemX<firstX&&staffPixel.x==idStart.x&&staffPixel.y==idStart.y);
    scrollY+=5;SendMessageA(win,WM_PAINT,0,0);
    CHECK(hitY[0]<firstY&&staffPixel.x==idStart.x&&staffPixel.y-idStart.y==hitY[0]-firstY);
    probeStaffId=0;panX=px;scrollY=py;
    SendMessageA(win,WM_HSCROLL,SB_BOTTOM,(LPARAM)hbar);
    SendMessageA(win,WM_VSCROLL,SB_BOTTOM,(LPARAM)vbar);
    SendMessageA(win,WM_PAINT,0,0);
    CHECK(panX==panMax&&scrollY==scrollMax);
    CHECK(GetScrollPos(hbar,SB_CTL)==panMax&&GetScrollPos(vbar,SB_CTL)==scrollMax);
    SendMessageA(win,WM_HSCROLL,SB_LINEUP,(LPARAM)hbar);
    SendMessageA(win,WM_VSCROLL,SB_PAGEUP,(LPARAM)vbar);
    CHECK(panX<panMax&&scrollY<scrollMax);
    SendMessageA(win,WM_HSCROLL,MAKEWPARAM(SB_THUMBTRACK,panMax/2),(LPARAM)hbar);
    SendMessageA(win,WM_VSCROLL,MAKEWPARAM(SB_THUMBPOSITION,scrollMax/2),(LPARAM)vbar);
    CHECK(panX==panMax/2&&scrollY==scrollMax/2);
    /* Test shifted wheels and native horizontal events with a real scrollbar. */
    {
        int x=panX,y=scrollY;
        CHECK(x>=80&&panMax-x>=80);
        SendMessageA(win,WM_MOUSEWHEEL,MAKEWPARAM(MK_SHIFT,-WHEEL_DELTA),0);
        SendMessageA(win,WM_PAINT,0,0);
        CHECK(panX==x+80&&scrollY==y&&GetScrollPos(hbar,SB_CTL)==x+80);
        SendMessageA(win,WM_MOUSEWHEEL,MAKEWPARAM(MK_SHIFT,WHEEL_DELTA),0);
        CHECK(panX==x&&scrollY==y);
        for(int i=0;i<WHEEL_DELTA;i++)SendMessageA(win,WM_MOUSEHWHEEL,MAKEWPARAM(0,1),0);
        CHECK(panX==x+80&&scrollY==y);
        SendMessageA(win,WM_MOUSEHWHEEL,MAKEWPARAM(MK_SHIFT,-WHEEL_DELTA),0);
        CHECK(panX==x&&scrollY==y);
        panX=0;SendMessageA(win,WM_MOUSEHWHEEL,MAKEWPARAM(0,-WHEEL_DELTA),0);CHECK(!panX);
        panX=panMax;SendMessageA(win,WM_MOUSEWHEEL,MAKEWPARAM(MK_SHIFT,-WHEEL_DELTA),0);CHECK(panX==panMax);
    }
    panX=px;scrollY=py;SendMessageA(win,WM_PAINT,0,0);
    int oldPan=panX;
    SendMessageA(win,WM_MBUTTONDOWN,0,MAKELPARAM(400,250));
    SendMessageA(win,WM_MOUSEMOVE,MK_MBUTTON,MAKELPARAM(336,218));
    SendMessageA(win,WM_MBUTTONUP,0,MAKELPARAM(336,218));
    CHECK(panX==oldPan+20&&!panning);
    zoomAt(win,savedZoom,400,250);
    CHECK(saveProject(path));
    reset();CHECK(!nmarks);
    CHECK(openProject(path));
    HANDLE damaged=CreateFileW(path,GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    CHECK(damaged!=INVALID_HANDLE_VALUE);
    DWORD done;SetFilePointer(damaged,8,NULL,FILE_BEGIN);
    CHECK(WriteFile(damaged,"oops",4,&done,NULL)&&CloseHandle(damaged));
    CHECK(!openProject(path)&&DeleteFileW(path));
    CHECK(!s.preview&&nmarks==3&&marks[0].delta[3].x==-grid&&marks[0].side==1);
    CHECK(a[0].stem==-1&&a[0].adjustL<0&&a[0].beamEnd==341&&tail(1)==0);
    example();s.staff=0;s.t=2048;s.pitch=30;
    line(win,"TIE");s.t=2560;finishRange();
    CHECK(nmarks==2&&marks[0].pitch==28&&marks[1].pitch==30&&selected==1);
    CHECK(marks[0].side==1&&marks[1].side==-1);
    key(UNDO_EDIT,0);CHECK(!nmarks);key(REDO_EDIT,0);CHECK(nmarks==2);
    s.t=2560;anchor=2048;line(win,"TIE");CHECK(nmarks==2);
    selectMark(0);removeMark();CHECK(nmarks==1&&marks[0].pitch==30);
    markKey(VK_RETURN,0);
    s.t=0;line(win,"TIE");s.t=512;finishRange();CHECK(nmarks==1&&selecting==2);
    cancelSpan();line(win,"ACC");CHECK(selected==1);
    flipObject();CHECK(marks[1].side==1);
    markKey(VK_ESCAPE,0);CHECK(marks[1].side==1);
    selectMark(0);SendMessageA(win,WM_KEYDOWN,VK_DELETE,0);CHECK(nmarks==1&&a[2048].n==2);
    key(UNDO_EDIT,0);CHECK(nmarks==2&&marks[0].kind==TIE);
    anchor=1024;s.t=0;SendMessageA(win,WM_KEYDOWN,VK_DELETE,0);
    CHECK(!a[0].dur&&!a[1024].dur&&a[1536].dur&&nmarks==1);
    key(UNDO_EDIT,0);CHECK(a[0].dur&&a[1024].dur&&nmarks==2);
    preview();s.staff=0;s.t=0;anchor=1536;line(win,"CRE");
    CHECK(nmarks==3&&marks[2].kind==CRESC);
    markKey(VK_RETURN,0);anchor=1536;line(win,"TEN");CHECK(nmarks==7);
    markKey(VK_RETURN,0);anchor=1536;SendMessageA(win,WM_KEYDOWN,VK_DELETE,0);
    CHECK(nmarks==1&&a[0].dur);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(nmarks==7);
    s.staff=0;s.t=2048;line(win,"DYN mf");CHECK(marks[7].kind==DYNAMIC);
    CHECK(makeEditor(win,NULL));
    SetWindowTextW(editor,L"Tr\u00e8s doux \u00fc");
    selectText(0,4);TextRun run1={0,300,2,L"Arial"};formatText(&run1);
    selectText(4,-1);TextRun run2={4,210,0,L"Times New Roman"};formatText(&run2);
    selectText(11,11);insertMusic(2);
    CHECK(collectLabel());CHECK(working.count>=3&&working.chars[2]==0xe8&&working.chars[10]==0xfc);
    CHECK(working.chars[11]==0xe262&&working.run[0].twips==300&&working.run[1].twips==210);
    DestroyWindow(editor);s.t=0;
    int labelIndex=addMark(WORDS,0,0,0,0,NULL);marks[labelIndex].rich=working;
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path));
    CHECK(marks[labelIndex].rich.chars[11]==0xe262&&marks[labelIndex].rich.run[1].twips==210);
    CHECK(makeEditor(win,marks+labelIndex)&&collectLabel()&&working.run[0].twips==300);
    DestroyWindow(editor);preview();selectMark(2);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(markVisible[2]&&markVisible[labelIndex]&&bounds[labelIndex].right>bounds[labelIndex].left);
    CHECK(dragDelta(0,zoom)==40);
    /* Both orders through the UI, including the insertion point after entry. */
    cfg=initial;reset();zoom=10;panX=0;key('5',0);key('5',0);key('5',0);
    CHECK(s.t==768);
    key(VK_LEFT,1);key(VK_LEFT,1);key(VK_LEFT,1);
    CHECK(anchor==512&&s.t==0);line(win,"BEM");CHECK(a[0].beamEnd==512);
    line(win,"UNB");s.t=tail(0);line(win,"SLR");CHECK(anchor==512);
    SendMessageA(win,WM_KEYDOWN,VK_LEFT,0);SendMessageA(win,WM_KEYDOWN,VK_LEFT,0);
    SendMessageA(win,WM_KEYDOWN,VK_RETURN,0);
    CHECK(nmarks==1&&marks[0].t==0&&marks[0].end==512);
    markKey(VK_DELETE,0);preview();
    RECT beforeDrag;GetWindowRect(win,&beforeDrag);
    SetWindowPos(win,NULL,0,0,1600,720,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    for(int reverse=0;reverse<2;reverse++){
        int from=reverse?512:0,to=512-from;
        LPARAM startPt=MAKELPARAM(xpos[0][from],hitY[0]),endPt=MAKELPARAM(xpos[0][to],hitY[0]);
        SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,startPt);
        SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,endPt);
        SendMessageA(win,WM_LBUTTONUP,0,endPt);
        CHECK(anchor==from&&s.t==to);
        line(win,"BEM");CHECK(a[0].beamEnd==512);
        line(win,"UNB");CHECK(!a[0].beamEnd);
        SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,startPt);
        SendMessageA(win,WM_LBUTTONUP,0,startPt);
        SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON|MK_SHIFT,endPt);
        SendMessageA(win,WM_LBUTTONUP,0,endPt);
        line(win,"SLR");CHECK(nmarks==1&&marks[0].t==0&&marks[0].end==512);
        markKey(VK_DELETE,0);
    }
    SetWindowPos(win,NULL,0,0,beforeDrag.right-beforeDrag.left,beforeDrag.bottom-beforeDrag.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    CHECK(curveWeight(0,1000)==0&&curveWeight(500,1000)==1000);
    CHECK(curveWeight(125,1000)==156&&curveWeight(375,1000)==844);
    for(int j=0;j<500;j++){
        CHECK(curveWeight(j,1000)<=curveWeight(j+1,1000));
        CHECK(curveWeight(j,1000)==curveWeight(1000-j,1000));
    }
    POINT flatTest[5]={{0,0},{0,0},{500,-300},{1500,-300},{2000,0}};
    for(int t=0;t<=500;t+=10){
        POINT left=curvePoint(flatTest,1,t),right=curvePoint(flatTest,1,1000-t);
        CHECK(left.y==right.y&&left.x+right.x==2000);
        CHECK(t<250||left.y==-300);
        CHECK(left.y<=0&&left.y>=-300);
    }
    flatTest[3].y=-200;
    CHECK(curvePoint(flatTest,1,500).y==-250);
    CHECK(magnitude(curvePoint(flatTest,1,240).y+302)<=1);
    SendMessageA(win,WM_KEYDOWN,VK_F2,0);CHECK(workspace()==1&&a[0].dur);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(inspectorWidth&&cellCount>=2&&cells[0].id==P_CLEF&&SendMessageA(staffList,LB_GETCOUNT,0,0)==cfg.count);
    SendMessageA(win,WM_KEYDOWN,VK_F3,0);CHECK(workspace()==2&&a[0].dur);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);CHECK(!inspectorWidth);
    anchor=0;s.t=512;commitBeam();
    SendMessageA(win,WM_KEYDOWN,VK_F4,0);CHECK(workspace()==4);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);CHECK(hitCount==1);
    POINT grip=hits[0].p[0];
    LPARAM origin=MAKELPARAM(grip.x,grip.y),dest=MAKELPARAM(grip.x,grip.y+zoom);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,origin);CHECK(dragging);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,dest);
    SendMessageA(win,WM_LBUTTONUP,0,dest);
    CHECK(a[0].adjustL==20&&draft.notes[0][0].adjustL==20&&!dragging);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(a[0].adjustL==0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,origin);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,dest);
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);
    SendMessageA(win,WM_LBUTTONUP,0,dest);CHECK(!a[0].adjustL&&!dragging);
    SendMessageA(win,WM_KEYDOWN,VK_F3,0);CHECK(!a[768].dur&&workspace()==2);
    reset();
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(findButton('6')->visible&&!findButton(600)->visible);
    int priorZoom=zoom;SendMessageA(zoomTools[2],BM_CLICK,0,0);CHECK(zoom>priorZoom);
    zoom=priorZoom;panX=scrollY=0;
    char caption18[64];
    for(int i=0;i<4;i++){
        GetWindowTextA(buttons[i].control,caption18,64);
        CHECK(caption18[0]=="OSUR"[i]&&!caption18[1]);
    }
    GetWindowTextA(findButton(600)->control,caption18,64);
    CHECK(lstrlenA(caption18)==17&&!lstrcmpA(caption18+14,"SYS"));
    HBITMAP art=LoadBitmapA(GetModuleHandleA(NULL),MAKEINTRESOURCEA(100));
    BITMAP dims;CHECK(art&&GetObjectA(art,sizeof dims,&dims));
    CHECK(dims.bmWidth==320&&dims.bmHeight==360);DeleteObject(art);
    if(scrollWidth){
        SendMessageA(win,WM_VSCROLL,SB_BOTTOM,(LPARAM)paletteScroll);
        SendMessageA(win,WM_PAINT,0,0);CHECK(findButton(925)->visible);
        SendMessageA(win,WM_VSCROLL,SB_TOP,(LPARAM)paletteScroll);
        SendMessageA(win,WM_PAINT,0,0);CHECK(findButton('6')->visible);
    }
    SendMessageA(findButton('6')->control,BM_CLICK,0,0);CHECK(a[0].dur==512);
    SendMessageA(modes[2],BM_CLICK,0,0);
    CHECK(s.preview&&workspace()==4);
    SendMessageA(modes[0],BM_CLICK,0,0);
    CHECK(workspace()==1&&a[0].dur);switchWorkspace(win,VK_F3);
    reset();SendMessageA(win,WM_COMMAND,MARY_SAMPLE,0);
    CHECK(cfg.count==2&&a[2048].n==2&&workspace()==2);
    CHECK(OLD_ONSET==48);
    {
        Event chord={0};int cols[MAXNOTES],saved=interlockSigns;
        chord.n=2;chord.p[0]=28;chord.p[1]=34;
        chord.accidental[0]=chord.accidental[1]=0xe263;
        interlockSigns=0;CHECK(signColumns(0,&chord,cols)==2);
        interlockSigns=1;CHECK(signColumns(0,&chord,cols)==1);
        chord.signX[0]=-20;CHECK(signColumns(0,&chord,cols)==1&&chord.signX[0]==-20);
        chord.p[1]=29;CHECK(signColumns(0,&chord,cols)==2);
        interlockSigns=saved;
    }
    SendMessageA(win,WM_KEYDOWN,VK_F8,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(!DOCK&&!findButton('6')->visible);
    SendMessageA(win,WM_KEYDOWN,VK_F8,0);
    cfg=initial;reset();s.staff=0;
    int pitches[]={28,30,32,35},keys[]={VK_OEM_PLUS,VK_OEM_MINUS,'0',VK_OEM_PLUS};
    for(int repeat=0;repeat<2;repeat++){
        key(VK_TAB,0);
        for(int j=0;j<4;j++){
            int k=repeat?3-j:j;
            s.pitch=pitches[k];key(keys[k],0);key('6',0);
        }
        key(VK_TAB,0);
    }
    int ca[MAXNOTES],cb[MAXNOTES];
    CHECK(signColumns(0,a,ca)==3&&signColumns(0,a+512,cb)==3);
    for(int j=0;j<4;j++)CHECK(ca[j]==cb[3-j]);
    CHECK(ca[0]==1&&ca[3]==1);
    zoom=10;preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(signCount==8);
    int stable=xpos[0][512];POINT pos=signHits[1].center;
    LPARAM at=MAKELPARAM(pos.x,pos.y),moved=MAKELPARAM(pos.x-zoom,pos.y+3*zoom);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,at);CHECK(signDragging&&signMember==1);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,moved);
    SendMessageA(win,WM_LBUTTONUP,0,moved);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(signHits[1].center.x==pos.x-zoom&&xpos[0][512]==stable);
    int beforeSpace=xpos[0][0];
    SendMessageA(win,WM_KEYDOWN,VK_SPACE,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(a->signX[1]==-40&&draft.notes[0][0].signX[1]==-40&&!a->signX[0]);
    CHECK(signHits[1].center.x-xpos[0][0]==pos.x-beforeSpace-zoom&&signHits[1].center.y==pos.y);
    CHECK(xpos[0][0]>=beforeSpace);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!a->signX[1]);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(a->signX[1]==-40);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&a->signX[1]==-40);
    s.t=0;preview();signStaff=-1;
    CHECK(signKey(VK_F9,0)&&signKey(VK_TAB,0)&&signMember==1);
    CHECK(signKey(VK_HOME,0)&&!a->signX[1]);
    CHECK(signKey(VK_LEFT,0)&&a->signX[1]==-grid);
    CHECK(signKey(VK_ESCAPE,0));
    s.t=0;anchor=512;line(win,"TIE");CHECK(nmarks==4);
    for(int j=0;j<4;j++)CHECK(marks[j].pitch==pitches[j]&&marks[j].side==(j<2?1:-1));
    selectMark(1);flipObject();markKey(VK_RETURN,0);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&nmarks==4&&marks[1].side==-1);
    preview();s.t=0;line(win,"DYN p");int dynIndex=selected;
    markKey(VK_RETURN,0);s.t=512;line(win,"TXT test");
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(dynIndex==4&&selected==5&&markVisible[5]);
    CHECK(bases[4][0].x%10==0&&bases[5][0].x%10==0);
    for(int j=0;j<4;j++)for(int k=1;k<=4;k++)
        CHECK(!(bases[j][k].x%10)&&!(bases[j][k].y%10));
    grid=0;moveOnGrid(3,-7,0);CHECK(marks[5].delta[0].y==-7);
    grid=10;moveOnGrid(10,0,0);
    CHECK(marks[5].delta[0].x==10&&marks[5].delta[0].y==-7);
    cfg=initial;reset();s.staff=0;
    for(int i=0;i<2;i++){
        key(VK_TAB,0);
        for(int j=0;j<3;j++){s.pitch=pitches[j];key('6',0);}
        key(VK_TAB,0);
    }
    s.t=512;anchor=0;line(win,"TIE");CHECK(nmarks==3&&marks[1].side==1);
    {
        int off=penStyle.tieOffset,gap=penStyle.tieStemGap;
        penStyle.tieOffset=4;penStyle.tieStemGap=5;
        CHECK(tieStemInset(a,pitches[2],-1,1,1,12,0)==11);
        CHECK(tieStemInset(a,pitches[1],1,1,1,12,0)==11);
        CHECK(!tieStemInset(a,pitches[0],1,1,1,12,0));
        CHECK(!tieStemInset(a,pitches[1],1,-1,1,12,0));
        CHECK(tieStemInset(a,pitches[1],-1,-1,0,12,0)==11);
        CHECK(!tieStemInset(a,pitches[2],-1,-1,0,12,0));
        CHECK(!tieStemInset(a,pitches[2],-1,1,1,12,11));
        penStyle.tieStemGap=0;CHECK(!tieStemInset(a,pitches[2],-1,1,1,12,0));
        penStyle.tieOffset=off;penStyle.tieStemGap=gap;
    }
    key(UNDO_EDIT,0);CHECK(!nmarks);
    a[0].stem=a[512].stem=-1;
    s.t=0;anchor=512;line(win,"TIE");CHECK(nmarks==3&&marks[1].side==-1);
    key(UNDO_EDIT,0);a[512].accidental[1]=0xe262;
    s.t=0;anchor=512;line(win,"TIE");CHECK(nmarks==2&&marks[1].pitch==32);
    cfg=initial;reset();s.staff=0;s.pitch=31;
    line(win,"GRA");key('4',0);CHECK(!s.t&&!tail(0)&&a->countGrace==1&&!a->dur);
    int shortGrace=graceStep(a->grace),singleWidth=graceWidth(a);
    for(int level=0;level<=7;level++){
        a->grace[0].level=level;CHECK(graceWidth(a)==singleWidth);
    }
    a->grace[0].level=4;
    CHECK(singleWidth==graceGap+6+MulDiv(6,gracePercent,100));
    graceGap++;CHECK(graceWidth(a)==singleWidth+1);graceGap--;
    line(win,"GRS");key('5',0);CHECK(!s.t&&a->countGrace==2&&a->grace[1].slash);
    CHECK(magnitude(graceStep(a->grace+1)*5-8*shortGrace)<=6);
    CHECK(graceWidth(a)==shortGrace+singleWidth&&graceAdvance(a,1)==singleWidth);
    key(VK_BACK,0);CHECK(a->countGrace==1);key(UNDO_EDIT,0);CHECK(a->countGrace==2);
    line(win,"CUE ON");line(win,"GRA");key('5',0);
    CHECK(a->countGrace==3&&graceScale(a->grace+2)==gracePercent*cuePercent);
    line(win,"GRA OFF");key('6',0);CHECK(s.t==512&&a->cue&&a->dur==512);
    line(win,"CUE OFF");key('6',0);CHECK(!a[512].cue&&s.t==1024);
    layout(100,800);CHECK(xpos[0][0]==100+graceWidth(a));
    s.t=512;line(win,"ACC");line(win,"CUE");CHECK(marks[0].cue);
    CHECK(onsetSize(3)==64&&GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&marks[0].cue&&a->cue&&a->countGrace==3&&a->grace[1].slash);
    preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(paintOK&&!glyphErrors);
    /* Same-tick selections must not edit the measured host. */
    key(VK_F3,0);clearSlices();cfg=initial;reset();s.pitch=30;
    line(win,"GRS");key('4',0);key('4',0);key('4',0);key(VK_ESCAPE,0);
    key('8',0);CHECK(s.t==WHOLE&&a->countGrace==3);
    s.t=0;spanKey(VK_LEFT,0);CHECK(graceAt()==3);
    spanKey(VK_LEFT,1);spanKey(VK_LEFT,1);
    CHECK(graceAt()==1&&anchorGrace==3);line(win,"BEM");
    CHECK(a->small[0].end==2&&!a->beamEnd&&a->dur==WHOLE);
    spanKey(VK_RIGHT,1);spanKey(VK_RIGHT,1);copySelection();cancelSpan();
    CHECK(graceClip.countGrace==3&&graceClip.small[0].end==2);
    CHECK(pasteSelection()&&a->countGrace==6&&a->small[3].end==5);
    restore(0);CHECK(a->countGrace==3);focusAt(1);graceClip.countGrace=0;
    key(VK_OEM_PLUS,0);CHECK(a->grace[0].sign==3);
    key(VK_OEM_PERIOD,0);CHECK(a->small[0].dots==1);
    restore(0);restore(0);focusAt(1);
    spanKey(VK_RIGHT,0);line(win,"BSB");CHECK(a->small[1].cut==1);
    line(win,"BSB 0");CHECK(!a->small[1].cut);
    line(win,"CUE");CHECK(a->grace[1].cue&&!a->cue);
    moveMember(1);CHECK(a->grace[1].pitch==31&&a->p[0]==30);
    moveMember(-1);line(win,"CUE");
    line(win,"SD");CHECK(!graceUp(a,2)&&!a->stem);
    flipObject();CHECK(graceUp(a,2));
    spanKey(VK_LEFT,0);beginRange(SLUR);
    for(int i=0;i<3;i++)spanKey(VK_RIGHT,0);
    finishRange();CHECK(nmarks==1&&marks[0].startGrace==1&&!marks[0].endGrace);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==19);
    CHECK(openProject(path)&&DeleteFileW(path)&&a->small[0].end==2&&marks[0].startGrace==1);
    preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(paintOK&&!glyphErrors&&hitCount&&hits[0].g==1);
    s.staff=s.t=0;selected=-1;focusAt(2);
    {
        char label[512],expected[512];address(expected);
        int dx=a->small[1].signX;a->small[1].signX=20;
        selectAccidental(0,0,MAXNOTES+1);statusLine(label,1000);
        char goal[512];wsprintfA(goal,"ENGRAVE   %s   Grace accidental 2   X 0.5 sp   Y locked   Tab cycles",expected);
        label[lstrlenA(goal)]=0;CHECK(!lstrcmpA(label,goal));
        signStaff=-1;a->small[1].signX=dx;
        SendMessageA(win,WM_COMMAND,725,0);CHECK(a->countGrace==3);
        int fullGrace=graceWidth(a);
        line(win,"HID");CHECK(a->small[1].hidden&&graceWidth(a)==fullGrace);
        line(win,"HNG");CHECK(a->small[1].hidden&&a->graceNeglect==2&&graceWidth(a)<fullGrace);
        SendMessageA(win,WM_COMMAND,518,0);CHECK(!a->small[1].hidden);
    }
    if(cfg.count>1){
        line(win,"XST DOWN");CHECK(a->small[1].cross==1&&!a->cross);
        SendMessageA(win,WM_COMMAND,953,0);CHECK(!a->small[1].cross);
    }
    line(win,"ACC");CHECK(marks[nmarks-1].startGrace==2);selectMark(-1);
    focusAt(2);static Properties gp;CHECK(readTarget(&gp)&&gp.g==2&&gp.pitch==30);
    CHECK(applyTarget(gp,8,0,1,1,0,0,0,&gp)&&a->small[1].x==10&&a->grace[1].cue&&!a->cue);
    CHECK(readTarget(&gp)&&gp.slash);
    static Properties noSlash;noSlash=gp;noSlash.slash=0;
    CHECK(applyTarget(gp,8,0,1,1,0,0,0,&noSlash)&&!a->grace[0].slash&&!a->grace[2].slash);
    CHECK(applyTarget(noSlash,8,0,1,1,0,0,0,&gp)&&a->grace[0].slash&&a->grace[2].slash);
    chooseBeam(0,1);adjustBeam(0,0,5);commitBeamPosition();
    CHECK(draft.notes[0][0].small[0].tip!=0&&!a->adjustL);
    editA=-1;focusAt(2);deleteGrace(1);CHECK(a->countGrace==2&&a->small[0].end==1);
    restore(0);CHECK(a->countGrace==3&&a->small[0].end==2);
    CHECK(GetTempFileNameW(folder,L"urs",0,path));
    CHECK(exportScore(path,OUT_PDF,1));
    CHECK(DeleteFileW(path));
    for(int file=0;file<2;file++){
        const WCHAR *sample=file?L"usertests/Tuplet spacing test.urs":L"usertests/Marks test 1.urs";
        if(GetFileAttributesW(sample)!=INVALID_FILE_ATTRIBUTES){
            CHECK(openProject(sample));preview();
            InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);CHECK(paintOK);
        }
    }
    /* Native style controls, staged edits and complete file round trips. */
    static WCHAR originalPath[MAX_PATH];
    lstrcpyW(originalPath,activeStylePath);
    StyleValues original,changed,reloaded;
    styleValues(&original,0);
    HWND hs=CreateDialogIndirectParamW(GetModuleHandleW(NULL),&hsTemplate.d,win,hsProc,0);
    CHECK(hs&&hsRead(hs,&changed)<0);
    for(int j=0;j<FIELD_COUNT;j++)CHECK(original.v[j]==changed.v[j]);
    for(int j=0;j<9;j++){
        hsPage(hs,j);
        for(int k=0;k<FIELD_COUNT;k++)
            CHECK(!!(GetWindowLongW(GetDlgItem(hs,HS_INPUT+k),GWL_STYLE)&WS_VISIBLE)==(fields[k].page==j));
    }
    SetDlgItemTextW(hs,HS_INPUT+5,L"0.4");SetDlgItemTextW(hs,HS_INPUT+6,L"0.5");
    CHECK(hsRead(hs,&changed)==6);
    SetDlgItemTextW(hs,HS_INPUT+6,L"0.2");SetDlgItemTextW(hs,HS_INPUT+14,L"0.001");
    CHECK(hsRead(hs,&changed)==14);
    SetDlgItemTextW(hs,HS_INPUT+13,L"0.05");SetDlgItemTextW(hs,HS_INPUT+14,L"0.28");
    SetDlgItemTextW(hs,HS_INPUT+1,L"123.4");CheckDlgButton(hs,HS_INPUT+11,0);
    SendDlgItemMessageW(hs,HS_INPUT,CB_SETCURSEL,5,0);
    SetDlgItemTextW(hs,HS_FONT,L"Arial");
    for(int j=0;j<FIELD_COUNT;j++){
        if(fields[j].live==&penStyle.tieStemGap){
            CHECK(fields[j].initial==5);SetDlgItemTextW(hs,HS_INPUT+j,L"0.7");
        }
        if(fields[j].live==&ledgerExtension)SetDlgItemTextW(hs,HS_INPUT+j,L"0.4");
        if(fields[j].live==&graceBeamPercent)SetDlgItemTextW(hs,HS_INPUT+j,L"80");
        if(fields[j].live==&cueBeamPercent)SetDlgItemTextW(hs,HS_INPUT+j,L"60");
        if(fields[j].live==&ledgerPercent)SetDlgItemTextW(hs,HS_INPUT+j,L"110");
    }
    CHECK(hsRead(hs,&changed)<0&&style.plate==original.v[1]);
    CHECK(!lstrcmpW(changed.family,L"Arial"));
    int badStyle;
    CHECK(GetTempFileNameW(folder,L"sty",0,path)&&writeStyleFile(path,&changed));
    CHECK(readStyleFile(path,&reloaded,&badStyle));
    for(int j=0;j<FIELD_COUNT;j++)CHECK(changed.v[j]==reloaded.v[j]);
    CHECK(!lstrcmpW(changed.family,reloaded.family));
    hsFill(hs,&reloaded,path);
    SendMessageW(hs,WM_COMMAND,HS_APPLY,0);
    CHECK(style.reference==rastral[5]&&style.plate==1234&&!style.french&&penStyle.belly==28&&penStyle.tip==5);
    CHECK(penStyle.tieStemGap==7);
    CHECK(ledgerExtension==4&&ledgerPercent==110&&graceBeamPercent==80&&cueBeamPercent==60);
    CHECK(!lstrcmpW(path,activeStylePath)&&IsWindow(hs));
    SetDlgItemTextW(hs,HS_INPUT+1,L"65.5");DestroyWindow(hs);CHECK(style.plate==1234);
    CHECK(WritePrivateProfileStringW(L"Engraving",L"StemLength",L"wrong",path));
    CHECK(!readStyleFile(path,&reloaded,&badStyle)&&badStyle==8&&style.plate==1234);
    CHECK(DeleteFileW(path));installStyle(&original,originalPath);
    cfg=initial;reset();beginSetup(win);
    line(win,"SYS 2 3 0");line(win,"BAR 2");line(win,"BLC ALL");
    line(win,"BLN 0 START");line(win,"BLN *1 BOTH");line(win,"BLN LAST FINAL");
    CHECK(!*feedback&&cfg.rule[0][0]==BL_START&&cfg.rule[1][1]==BL_BOTH&&cfg.rule[0][2]==BL_FINAL);
    line(win,"VIS *1 TIME KEEP");CHECK(cfg.change[0][0].hidden==5);
    line(win,"INP");key('5',0);key('5',0);key('5',0);s.t=512;anchor=0;
    line(win,"GRP 3");CHECK(a[0].beamEnd==512);
    line(win,"RPT 1");CHECK(s.t==1536&&a[768].beamEnd==1280);
    key(UNDO_EDIT,0);CHECK(!a[768].dur);key(REDO_EDIT,0);CHECK(a[768].beamEnd==1280);
    anchor=0;s.t=512;line(win,"RPT 1");CHECK(ranged()&&!a[1536].dur);cancelSpan();
    layout(100,950);CHECK(xpos[0][END]==950-rules[BL_FINAL].width);
    CHECK(xpos[0][BAR]-lines[0][1]==rules[BL_BOTH].width+19);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&cfg.rule[0][2]==BL_FINAL&&cfg.rule[1][0]==BL_START);
    line(win,"NXT");CHECK(setup==NEW_SYSTEM&&cfg.left==0&&cfg.join[0]&&!cfg.rule[1][0]&&cfg.change[0][0].hidden==1);
    finishSetup(win,0);CHECK(cfg.left==30&&a[768].dur);
    line(win,"ENG");s.t=0;anchor=512;line(win,"SLR");CHECK(selected==0&&handle==5);
    markKey(VK_RETURN,0);s.t=0;line(win,"DYN p");CHECK(selected==1);
    SendMessageA(win,WM_KEYDOWN,VK_RIGHT,0);SendMessageA(win,WM_KEYDOWN,VK_RIGHT,1L<<30);
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);CHECK(marks[1].delta[0].x==20);
    selectMark(0);markKey(VK_UP,0);markKey(VK_ESCAPE,0);CHECK(marks[0].delta[0].y==-10);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(hitCount>=2);chooseBeam(0,0);editBeamKey(VK_UP,0);editBeamKey(VK_ESCAPE,0);
    CHECK(a[0].adjustL<0);SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!a[0].adjustL);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!marks[0].delta[0].y);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!marks[1].delta[0].x);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(marks[1].delta[0].x==20);
    selectMark(0);handle=2;int priorHead=head;
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    POINT node=grips[0][2];LPARAM start17=MAKELPARAM(node.x,node.y),end17=MAKELPARAM(node.x,node.y-zoom);
    SendMessageA(win,WM_LBUTTONDOWN,0,start17);CHECK(markDrag&&handle==2);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,end17);SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);
    CHECK(head==priorHead&&!markDrag&&!marks[0].delta[2].y);
    SendMessageA(win,WM_LBUTTONDOWN,0,start17);SendMessageA(win,WM_LBUTTONUP,0,end17);CHECK(GetCapture()!=win);
    CHECK(marks[0].delta[2].y==-40);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!marks[0].delta[2].y);
    int read17;CHECK(readOffset("-0.125",&read17)&&read17==-5&&!readOffset("1.01",&read17));
    s.t=0;line(win,"TXT 1");s.t=256;line(win,"TXT 2");markKey(VK_UP,0);markKey(VK_RETURN,0);
    anchor=0;s.t=256;line(win,"ALN");CHECK(!marks[3].delta[0].y);
    CHECK(moveLabels(0,0,20)&&marks[3].delta[0].y==20&&marks[2].delta[0].y==20);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!marks[2].delta[0].y);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(marks[3].delta[0].y==-10);
    selectMark(0);Properties props17;
    CHECK(readTarget(&props17)&&props17.type==PT_MARK);
    Properties changed17=props17;changed17.hidden=1;
    CHECK(applyTarget(props17,5,-10,props17.side,1,FLAT,48,0,&changed17));
    CHECK(marks[0].hidden&&marks[0].kind==FLAT&&marks[0].delta[0].y==-10);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&marks[0].hidden&&marks[0].cue&&marks[0].delta[0].x==10);
    key(VK_SPACE,0);CHECK(a[0].beamEnd==512&&marks[0].end==512&&marks[0].delta[0].y==-10);
    cfg=initial;reset();beginSetup(win);
    SendMessageA(cmdLog,LB_RESETCONTENT,0,0);
    line(win,"SYS");line(win,"2");line(win,"4");line(win,"0");
    CHECK(SendMessageA(cmdLog,LB_GETCOUNT,0,0)==1);
    char buf16[256];SetWindowTextA(entry,"draft");historyStep(1);GetWindowTextA(entry,buf16,256);
    CHECK(!lstrcmpA(buf16,"SYS 2 4 0"));historyStep(0);GetWindowTextA(entry,buf16,256);
    CHECK(!lstrcmpA(buf16,"draft"));
    line(win,"INP");key('6',0);line(win,"SPC");CHECK(s.aligned);
    line(win,"ENG");CHECK(s.preview);line(win,"HIS");CHECK(logOpen&&logHeight);
    line(win,"UNKNOWN");CHECK(!setup&&s.preview&&GetWindowTextLengthA(entry)&&*commandError);
    line(win,"  input  ");CHECK(workspace()==2&&!*commandError);
    SendMessageA(findButton(521)->control,BM_CLICK,0,0);CHECK(graceMode==2);
    SendMessageA(win,WM_INITMENU,(WPARAM)GetMenu(win),0);
    CHECK(GetMenuState(edit,521,MF_BYCOMMAND)&MF_CHECKED);
    line(win,"gra   off ");CHECK(!graceMode);
    line(win,"engrave");CHECK(workspace()==4);
    line(win,"KSG 0");CHECK(workspace()==1&&!*feedback);
    line(win,"ENG");CHECK(workspace()==4);
    SendMessageA(win,WM_INITMENU,(WPARAM)GetMenu(win),0);
    CHECK((GetMenuState(edit,521,MF_BYCOMMAND)&MF_GRAYED)&&!(GetMenuState(edit,524,MF_BYCOMMAND)&MF_GRAYED));
    SendMessageA(win,WM_COMMAND,VK_F12,0);CHECK(!logOpen&&!logHeight);
    /* Paired voices remain two independent sources in every stored slice. */
    clearSlices();cfg=initial;reset();beginSetup(win);
    line(win,"SYS 3 0 0");line(win,"CLF TR TR BA");line(win,"VOI A B");
    line(win,"VOI B C");CHECK(cfg.pair[0]&&!cfg.pair[1]);
    line(win,"PAG A4");line(win,"PLT 78");line(win,"TOP 6");CHECK(cfg.pageTop==61);line(win,"GAP A 10");line(win,"INP");
    CHECK(!setup&&voice(0)==1&&voice(1)==-1&&paper.height==29700&&plateWidth()==780);
    s.pitch=36;key('6',0);s.pitch=34;key('6',0);key('R',0);key('6',0);
    line(win,"HR");CHECK(s.rest==2);key('6',0);CHECK(a[1536].hidden&&!a[1536].n);
    key(VK_DOWN,1);s.pitch=35;key('6',0);s.pitch=32;key('6',0);key('R',0);key('6',0);
    CHECK(stemPointsUp(0,0)&&!stemPointsUp(1,0));
    s.t=1024;line(win,"ENG");CHECK(s.preview&&merged(1));
    SendMessageA(win,WM_PAINT,0,0);
    CHECK(hitY[0]==hitY[1]&&hitY[2]>hitY[1]);
    CHECK(xpos[1][0]>xpos[0][0]&&xpos[1][512]==xpos[0][512]);
    a[512].p[0]=29;layout(100,900);
    CHECK(xpos[0][512]-xpos[1][512]==scaled(0,crossGap));
    a[512].p[0]=31;layout(100,900);
    CHECK(xpos[0][512]-xpos[1][512]==scaled(0,14));
    a[512].p[0]=34;InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(restY(0,a+1024)==-30&&restY(1,s.notes[1]+1024)==30);
    CHECK(pickNote(MulDiv(xpos[1][1024],zoom,10),hitY[1]+3*zoom,0,0)&&s.staff==1&&s.t==1024);
    noteFocus=1;SendMessageA(win,WM_KEYDOWN,VK_DOWN,0);CHECK(draft.notes[1][1024].restSteps==1);
    line(win,"HID");CHECK(draft.notes[1][1024].hidden);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!s.notes[1][1024].hidden);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(s.notes[1][1024].hidden);
    line(win,"EXT");CHECK(extensions);line(win,"EXT");CHECK(!extensions);
    line(win,"INP");CHECK(!merged(1)&&!s.notes[1][1536].dur);
    line(win,"SET");line(win,"VOI A OFF");CHECK(!cfg.pair[0]);
    line(win,"VOI A B");line(win,"INP");
    line(win,"NXT");finishSetup(win,0);CHECK(sliceCount==1&&s.notes[1][1024].hidden);
    line(win,"NXT");line(win,"INP");CHECK(sliceCount==2&&sliceIndex==1&&!tail(0)&&cfg.pair[0]);
    s.pitch=31;key('8',0);s.t=0;line(win,"DYN p");CHECK(nmarks==1);
    line(win,"SLC 1");CHECK(sliceIndex==0&&!nmarks&&a[0].p[0]==36);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    clearSlices();CHECK(openProject(path)&&DeleteFileW(path));
    CHECK(sliceCount==2&&sliceIndex==0&&paper.height==29700&&cfg.pair[0]&&a[1536].hidden);
    CHECK(s.notes[1][1024].hidden&&s.notes[1][1024].restSteps==1);
    line(win,"ENG");line(win,"SLC 2");CHECK(s.preview&&nmarks==1&&a[0].p[0]==31);
    line(win,"SLC 1");CHECK(s.preview&&!nmarks&&a[0].p[0]==36);
    line(win,"INP");
    static WCHAR linked19[MAX_PATH];
    CHECK(GetTempFileNameW(folder,L"sty",0,linked19)&&DeleteFileW(linked19)&&lstrlenW(linked19)<MAX_PATH-5);
    lstrcatW(linked19,L".ini");CHECK(writeStyleFile(linked19,&changed));
    installStyle(&changed,linked19);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    installStyle(&original,originalPath);
    CHECK(openProject(path)&&!lstrcmpiW(activeStylePath,linked19)&&style.plate==1234);
    CHECK(DeleteFileW(linked19)&&openProject(path)&&!lstrcmpiW(missingStyle,linked19)&&style.plate==1234&&DeleteFileW(path));
    installStyle(&changed,linked19);activeModified=1;style.plate=1333;
    CHECK(writeStyleFile(linked19,&original)&&GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    settings();
    CHECK(openProject(path)&&activeModified&&style.plate==1333&&!lstrcmpiW(activeStylePath,linked19));
    CHECK(DeleteFileW(path)&&DeleteFileW(linked19));
    installStyle(&original,originalPath);
    lstrcpyW(activeStylePath,L"C:\\Ursus-not-present-19.ini");
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&lstrcmpW(activeStylePath,L"C:\\Ursus-not-present-19.ini"));
    clearSlices();cfg=initial;cfg.num=3;cfg.den=4;cfg.bars=2;reset();
    line(win,"MBR");CHECK(s.t==1536&&a[0].barRest&&written(a)==WHOLE);
    line(win,"ENG");CHECK(a[1536].barRest&&a[1536].dur==1536&&!draft.notes[0][1536].dur);
    layout(100,701);CHECK(xpos[0][0]==(100+lines[0][1])/2&&xpos[0][1536]==(lines[0][1]+1+700)/2);
    line(win,"INP");CHECK(!a[1536].dur&&a[0].barRest);
    cfg=initial;cfg.num=1;cfg.den=8;reset();
    /* A span follows its anchors even after moving both grips and body. */
    {
        int kinds[]={SLUR,FLAT,TIE,CRESC,DIMIN,GLI,POR,LIN,WORDS,WORDS};
        int baseX[4],oldBar;
        cfg.bars=2;reset();
        for(int j=0;j<8;j++)key('3',0);
        preview();captureSpacing();layout(100,360);
        oldBar=lines[0][1];
        for(int j=0;j<4;j++)baseX[j]=xpos[0][64*j];
        nmarks=1;
        for(int i=0;i<COUNT_OF(kinds);i++){
            ZeroMemory(&marks[0],sizeof marks[0]);
            marks[0].kind=kinds[i];marks[0].end=320;
            marks[0].delta[0].x=-240;marks[0].delta[1].x=-80;
            marks[0].delta[2].x=marks[0].delta[4].x=480;
            if(kinds[i]==WORDS){
                marks[0].t=marks[0].end=128;
                lstrcpyA(marks[0].text,"molto cantabile");
                marks[0].delta[0].x=i==8?-400:400;
            }
            line(win,"RSP");layout(100,360);
            CHECK(!manual[0][128].left&&!manual[0][128].right);
            CHECK(!manual[0][0].left&&!manual[0][320].right);
            CHECK(lines[0][1]==oldBar);
            for(int j=0;j<4;j++)CHECK(xpos[0][64*j]==baseX[j]);
        }
        resetMarks();cfg.bars=1;reset();
    }
    for(int j=0;j<4;j++){if(j%2)key(VK_OEM_PLUS,0);key('3',0);}
    preview();layout(100,204);
    CHECK(onsetGap[0][64]==style.tightGap&&xpos[0][64]-xpos[0][0]==28&&xpos[0][128]-xpos[0][64]==28);
    layout(100,400);CHECK(onsetGap[0][64]==style.normalGap);
    s.t=0;noteFocus=1;static Properties target20;CHECK(readTarget(&target20));
    CHECK(applyTarget(target20,40,0,0,0,0,0,0,&target20)&&a[0].xOffset==40);
    line(win,"RSP");CHECK(manual[0][0].right==10);
    s.t=0;line(win,"ARP");CHECK(selected==0&&marks[0].kind==ARP);
    s.t=64;anchor=128;line(win,"GLI slide");CHECK(nmarks==2&&marks[1].line.pattern==WAVY&&!lstrcmpA(marks[1].text,"slide"));
    s.t=128;anchor=192;line(win,"POR -");CHECK(nmarks==3&&!marks[2].text[0]);
    s.t=192;anchor=0;line(win,"LIN 8va");CHECK(nmarks==4&&selected==3&&marks[3].kind==LIN);
    static Properties lin20,mod20;CHECK(readTarget(&lin20));mod20=lin20;
    mod20.line=(LineStyle){DASHED,32,20,-40,60};
    CHECK(applyTarget(lin20,0,-60,-1,0,LIN,48,0,&mod20));
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(markVisible[0]&&markVisible[1]&&markVisible[2]&&markVisible[3]&&lastGrip(LIN)==2);
    CHECK(hitMark(grips[3][2].x,grips[3][2].y)&&handle==2);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&nmarks==4&&marks[3].line.endHook==60&&a->xOffset==40);
    CHECK(!marks[3].lineFlags);
    SetWindowPos(win,NULL,0,0,1600,720,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    if(!s.preview)preview();
    s.t=192;anchor=0;line(win,"OTT 8ba");
    CHECK(nmarks==5&&selected==4&&ottava(marks+4)&&marks[4].side==1&&marks[4].line.endHook==-40);
    s.t=192;anchor=0;line(win,"OTT 15 BELOW");
    CHECK(nmarks==6&&marks[5].side==1&&!lstrcmpA(marks[5].text,"15"));
    s.t=192;anchor=0;line(win,"OTT 15ma");
    CHECK(nmarks==7&&marks[6].side==-1&&marks[6].line.pattern==DASHED);
    CHECK(readTarget(&lin20));mod20=lin20;mod20.lineFlags|=DASH_HOOKS;
    CHECK(applyTarget(lin20,0,0,-1,0,LIN,48,0,&mod20));
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(markVisible[6]&&bounds[6].right>bounds[6].left);
    /* Label bounds run from baseline - height to baseline + height/5.
       Check both placements and the numeric variant in device space. */
    for(int i=4;i<=6;i++){
        RECT box=bounds[i];int h=box.bottom-box.top;
        CHECK(h>0&&magnitude(box.bottom-h/6-grips[i][1].y)<=1);
        CHECK(grips[i][3].y<grips[i][1].y);
    }
    {
        POINT q=grips[6][3];LPARAM at=MAKELPARAM(q.x,q.y);
        SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,at);
        CHECK(markDrag&&selected==6&&!handle);SendMessageA(win,WM_LBUTTONUP,0,at);
        SendMessageA(win,WM_LBUTTONDBLCLK,MK_LBUTTON,at);
        CHECK(markDrag&&handle==3);SendMessageA(win,WM_LBUTTONUP,0,at);
        nudgeMark(12,5,0);
        q=grips[6][0];at=MAKELPARAM(q.x,q.y);
        SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,at);
        CHECK(markDrag&&!handle);SendMessageA(win,WM_LBUTTONUP,0,at);
        SendMessageA(win,WM_LBUTTONDBLCLK,MK_LBUTTON,at);
        CHECK(markDrag&&handle==4);SendMessageA(win,WM_LBUTTONUP,0,at);
        nudgeMark(0,-9,0);handle=0;nudgeMark(8,0,0);
        CHECK(marks[6].delta[3].x==12&&marks[6].delta[4].y==-9&&marks[6].delta[0].x==8);
    }
    SetWindowPos(win,NULL,0,0,beforeDrag.right-beforeDrag.left,beforeDrag.bottom-beforeDrag.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    marks[3].lineFlags=FIXED_GAP;
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==21);
    CHECK(openProject(path)&&DeleteFileW(path)&&marks[3].lineFlags==FIXED_GAP&&
        marks[6].lineFlags==(OTTAVA|DASH_HOOKS)&&marks[6].delta[3].x==12&&marks[6].delta[4].y==-9);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    /* A boundary clef occupies the outgoing bar, never the incoming
       accidental clearance. Check a reduced staff and a narrow natural. */
    clearSlices();cfg=initial;cfg.bars=2;cfg.ras[0]=1375;reset();
    key('7',0);key('7',0);key('0',0);key('6',0);
    CHECK(a[WHOLE].accidental[0]==0xe261);
    preview();layout(100,950);
    int afterRule=xpos[0][WHOLE]-lines[0][1],oldRule=lines[0][1];
    CHECK(afterRule==rules[0].width+scaled(0,14+signAdvance[1]+style.normalGap));
    a[WHOLE].clef=2;layout(100,950);
    CHECK(clefBar(0,WHOLE)==1&&!clefBar(0,WHOLE+1)&&lines[0][1]==oldRule);
    CHECK(xpos[0][WHOLE]-lines[0][1]==afterRule);
    CHECK(clefGap40(1)==40&&clefGap40(0)==26);
    CHECK(clefSlot(&a[WHOLE],1)==MulDiv(clefAdvance[1],style.small,100)+10);
    CHECK(clefSlot(&a[WHOLE],0)==MulDiv(clefAdvance[1],style.small,100)+7);
    layout(100,185);
    CHECK(lines[0][1]-xpos[0][WHOLE/2]>=scaled(0,clefSlot(&a[WHOLE],1))+7+style.tightGap);
    /* A down-stem second moves all accidental columns left, even if
       the displaced head itself carries no sign. Test actual paint bounds. */
    {
        Event *ch=a+WHOLE;ch->clef=0;ch->n=3;
        ch->p[0]=33;ch->p[1]=34;ch->p[2]=36;
        ch->accidental[0]=0;ch->accidental[1]=ch->accidental[2]=0xe261;
        ch->stem=1;layout(100,950);
        int plain=signReach(0,WHOLE,style.normalGap);
        CHECK(!displacedHeadLeft(0,WHOLE));
        ch->stem=-1;
        CHECK(signReach(0,WHOLE,style.normalGap)==plain+chordHeadAdvance[2]-1);
        for(int density=950;density>=150;density-=40){
            layout(100,density);
            int gap=onsetGap[0][WHOLE];
            CHECK(xpos[0][WHOLE]-lines[0][1]>=rules[BL_SINGLE].width+
                scaled(0,14+signReach(0,WHOLE,gap)));
        }
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        int found=0;
        for(int i=0;i<signCount;i++)if(signHits[i].a==0&&signHits[i].t==WHOLE){
            CHECK(signHits[i].bounds.left+1>=scoreX(lines[0][1]+rules[BL_SINGLE].width));
            found++;
        }
        CHECK(found==2);
        ch->cue=1;CHECK(displacedHeadLeft(0,WHOLE)==MulDiv(chordHeadAdvance[2],cuePercent,100)-1);
        ch->cue=0;ch->p[1]=35;ch->p[2]=37;CHECK(!displacedHeadLeft(0,WHOLE));
        /* A bare second below the staff must keep the same rule-to-head
           clearance as an ordinary chord, even in a crowded measure. */
        ch->accidental[1]=ch->accidental[2]=0;
        ch->p[0]=19;ch->p[1]=20;ch->p[2]=24;
        for(int small=0;small<2;small++)for(int tight=0;tight<2;tight++){
            int right=tight?185:950;ch->cue=small;
            ch->stem=1;layout(100,right);
            int normal=xpos[0][WHOLE]-lines[0][1];
            CHECK(normal==rules[BL_SINGLE].width+19);
            ch->stem=-1;layout(100,right);
            int extra=scaled(0,displacedHeadLeft(0,WHOLE));
            CHECK(extra>0&&xpos[0][WHOLE]-lines[0][1]==normal+extra);
            ch->p[1]=21;layout(100,right);
            CHECK(xpos[0][WHOLE]-lines[0][1]==normal);
            ch->p[1]=20;
        }
    }
    /* Equal quarters must have the same closing interval at simple,
       repeat and system-final rules, measured to the leftmost ink. */
    clearSlices();cfg=initial;cfg.bars=3;cfg.rule[0][2]=BL_BOTH;cfg.rule[0][3]=BL_FINAL;reset();
    for(int i=0;i<12;i++)key('6',0);
    preview();layout(100,850);
    int stride=xpos[0][512]-xpos[0][0];
    for(int b=1;b<=3;b++){
        int edge=b==3?850-rules[BL_FINAL].width:lines[0][b];
        CHECK(magnitude(edge-xpos[0][b*WHOLE-512]+5-stride)<=1);
    }
    /* Engrave-only adjustments survive a project round trip. */
    clearSlices();cfg=initial;cfg.bars=2;cfg.keySig=3;
    cfg.change[0][1]=(Signature){3,4,0,6,0};cfg.next[0].clef=2;reset();
    key('6',0);line(win,"CLF BA");key('6',0);
    preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    {
        StaffRef accidental={0,0,SC_KEY,2},meter={1,0,SC_TIME,1};
        RECT box;Properties prop;
        CHECK(staffBox(accidental,&box));
        int x=(box.left+box.right)/2,y=(box.top+box.bottom)/2;
        CHECK(staffHit(x,y,0,0)&&staffChoice.kind==SC_KEY&&!staffChoice.part);
        CHECK(staffKey(VK_TAB,0)&&staffChoice.part==1);
        CHECK(staffHit(x,y,1,0)&&sameStaffRef(staffChoice,accidental));
        CHECK(staffKey(VK_RIGHT,0)&&staffLive(accidental).x>0);
        CHECK(staffKey(VK_HOME,0)&&!staffEdits.count);
        CHECK(readTarget(&prop)&&prop.type==PT_STAFF);
        CHECK(applyTarget(prop,40,-10,0,0,0,0,0,&prop));
        line(win,"RSP");CHECK(staffExtra(0,SC_KEY,0,1)==10);
        CHECK(staffBox(meter,&box));
        CHECK(staffBox((StaffRef){512,0,SC_CLEF,0},&box));
        CHECK(staffBox((StaffRef){0,0,SC_LAST,0},&box));
        chooseStaff(meter,WHOLE);
        CHECK(staffKey(VK_DELETE,0)&&staffLive(meter).hidden);
        SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!staffLive(meter).hidden);
        SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(staffLive(meter).hidden);
        dropStaffChoice();s.t=0;localMark(0);CHECK(staffActive());
        CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
        CHECK(openProject(path)&&DeleteFileW(path));
        CHECK(staffValue(&staffEdits,meter).hidden&&staffValue(&staffEdits,accidental).y==-10);
    }
    {
        int l,r;
        LedgerHead top[]={{100,-25,0,0},{111,-30,0,0}};
        LedgerHead bottom[]={{100,30,0,0},{111,25,0,0}};
        CHECK(ledgerSpan(top,2,-30,12,4,&l,&r)&&l==107&&r==127);
        CHECK(ledgerSpan(bottom,2,30,12,4,&l,&r)&&l==96&&r==116);
        CHECK(!ledgerSpan(bottom,2,-30,12,4,&l,&r));
        LedgerHead high={100,-50,1,4*96};
        CHECK(ledgerSpan(&high,1,-30,12,4,&l,&r)&&l==96&&r==116);
        CHECK(ledgerSpan(&high,1,-40,12,4,&l,&r)&&l==96);
        CHECK(ledgerSpan(&high,1,-50,12,4,&l,&r)&&l==97&&r==116);
        high.signRight40-=8;CHECK(ledgerSpan(&high,1,-50,12,4,&l,&r)&&l==96);
        high.signRight40=404;CHECK(ledgerSpan(&high,1,-50,12,4,&l,&r)&&l==100);
        Event held={0};held.n=1;held.dur=512;held.p[0]=34;
        CHECK(shadowPitch(&held,1,40)&&shadowPitch(&held,1,28));
        CHECK(!shadowPitch(&held,1,34)&&!shadowPitch(&held,0,40));
    }
    /* Staff navigation uses onset ticks, with ties going left. */
    clearSlices();cfg=piano;reset();
    key('7',0);key('7',0);key(VK_DOWN,1);CHECK(s.staff==1&&!s.t);
    key('7',0);key('R',0);key('7',0);
    s.t=1024;key(VK_UP,1);CHECK(!s.staff&&s.t==1024);
    key(VK_DOWN,1);CHECK(s.staff==1&&s.t==1024&&!b[s.t].n);
    s.t=512;key(VK_UP,1);CHECK(!s.staff&&!s.t);
    s.t=513;key(VK_DOWN,1);CHECK(s.staff==1&&s.t==1024&&!b[s.t].n);
    s.t=511;key(VK_UP,1);CHECK(!s.staff&&!s.t);
    s.t=2048;key(VK_DOWN,1);CHECK(s.staff==1&&s.t==1024);
    CHECK(nearestOnset(0,END)==1024);
    a[0].dur=0;CHECK(nearestOnset(0,0)==1024);
    cfg=initial;cfg.bars=2;cfg.num=1;cfg.den=4;reset();
    cfg.change[0][1]=(Signature){2,4,0,11,0};
    s.pitch=34;key('5',0);key('5',0);
    line(win,"CLF BA");s.pitch=22;key('5',0);key('5',0);
    s.t=768;anchor=0;line(win,"BEM");CHECK(a->beamEnd==768&&beamable(0,0,768));
    CHECK(!stemPointsUp(0,768));
    line(win,"CLF NEXT TE");CHECK(cfg.next[0].clef==C_TE+1&&!a[768].clef);
    key(UNDO_EDIT,0);CHECK(!cfg.next[0].clef);key(REDO_EDIT,0);CHECK(cfg.next[0].clef==C_TE+1);
    s.t=END;line(win,"CLF TR");CHECK(cfg.next[0].clef==1&&!a[END].clef);
    line(win,"CLF NEXT NONE");CHECK(!cfg.next[0].clef);
    preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(hitCount&&rise==0&&!beamUp&&base>40);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&a->beamEnd==768&&a[512].clef==2);
    s.t=512;line(win,"UNB");CHECK(!a->beamEnd);
    s.t=0;anchor=768;line(win,"GRP 4");CHECK(a->beamEnd==768);
    cancelSpan();s.t=256;line(win,"CLF AL");CHECK(beamable(0,0,768));
    a[256].n=0;CHECK(beamable(0,0,768));
    a[0].n=a[768].n=0;CHECK(beamable(0,0,768));
    s.t=0;line(win,"UNB");line(win,"BEM NEXT");CHECK(a->beamEdge==1&&a->beamEnd==768);
    line(win,"UNB");s.t=0;line(win,"BEM PREV");CHECK(a->beamEdge==-1&&beamOwner(0,0)==0);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&openProject(path)&&DeleteFileW(path));
    CHECK(a->beamEdge==-1&&beamable(0,0,0));
    if(!s.preview)preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);CHECK(hitCount);
    chooseBeam(0,1);CHECK(virtualHandle()&&editBeamKey(VK_LEFT,0)&&a->beamReach==-10);
    CHECK(editBeamKey(VK_RIGHT,0)&&!a->beamReach);
    cfg=initial;cfg.bars=4;cfg.num=1;cfg.den=4;reset();
    for(int j=0;j<4;j++)key('5',0);
    s.t=0;anchor=768;line(win,"GRP 4");line(win,"RPT 1");
    CHECK(a[1024].beamEnd==1792&&beamable(0,1024,1792));
    /* Free stems use local fortieths. Beam offsets and rest steps are independent. */
    clearSlices();cfg=initial;reset();s.pitch=30;key('5',0);key('5',0);key('5',0);
    s.t=512;anchor=256;line(win,"BEM");preview();s.t=0;
    {
        CHECK(onsetSize(18)==168&&sizeof(GraceEdit)==6&&onsetSize(16)==160&&onsetSize(15)==144&&onsetSize(14)==132&&onsetSize(12)==124&&onsetSize(5)==108);
        int oldGrid=grid;grid=5;
        CHECK(nudgeStem(VK_UP)&&a[0].stemY==-5&&draft.notes[0][0].stemY==-5);
        SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!a[0].stemY);
        SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(a[0].stemY==-5);
        CHECK(nudgeStem(VK_HOME)&&!a[0].stemY);
        CHECK(nudgeStem(VK_DOWN)&&a[0].stemY==5);
        s.t=256;CHECK(!nudgeStem(VK_UP));s.t=512;CHECK(!nudgeStem(VK_DOWN));s.t=0;
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
        CHECK(openProject(path)&&DeleteFileW(path)&&a[0].stemY==5);
        CHECK(stemOffset(35,1,320)==100&&stemOffset(35,0,-320)==-100);
        grid=oldGrid;
    }
    /* A roomy inline clef leaves equal rhythmic steps intact. */
    clearSlices();cfg=initial;cfg.bars=1;reset();
    for(int j=0;j<4;j++)key('6',0);
    a[512].clef=2;layout(100,800);
    CHECK(magnitude((xpos[0][512]-xpos[0][0])-(xpos[0][1024]-xpos[0][512]))<=1);
    layout(100,160);
    CHECK(xpos[0][512]-xpos[0][0]>=clefSlot(a+512,0)+13+style.tightGap);
    a[512].clef=0;s.t=0;spanKey(VK_LEFT,1);CHECK(spanEdge==-1&&anchor==0);
    beginRange(TIE);
    CHECK(nmarks==1&&marks[0].edge==-1&&!selecting);
    s.t=1536;spanKey(VK_RIGHT,1);CHECK(spanEdge==1&&anchor==1536);
    beginRange(SLUR);
    CHECK(nmarks==2&&marks[1].edge==1&&!selecting);
    s.t=0;line(win,"FSL PREV");CHECK(nmarks==3&&marks[2].edge==-1);
    s.t=1536;anchor=0;beginRange(TIE);CHECK(nmarks==4&&selected==3);
    preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    for(int i=1;i<=3;i++){
        selectMark(i);CHECK(markVisible[i]);
        handle=2;nudgeMark(20,7,0);handle=3;nudgeMark(10,-3,0);
        int separation=curveX(3)-curveX(2);
        line(win,"SYM");
        CHECK(curveX(2)+curveX(3)==curveX(1)+curveX(4));
        CHECK(magnitude(curveX(3)-curveX(2)-separation)<=1);
        CHECK(marks[i].delta[2].y==7&&marks[i].delta[3].y==-3);
        int span=curveX(4)-curveX(1),l=curveX(2)-curveX(1),r=curveX(3)-curveX(1);
        handle=4;nudgeMark(span,12,0);
        CHECK(curveX(2)-curveX(1)==2*l&&curveX(3)-curveX(1)==2*r);
        CHECK(marks[i].delta[2].y==7&&marks[i].delta[3].y==-3);
        handle=1;nudgeMark(span,0,0);
        CHECK(curveX(2)-curveX(1)==l&&curveX(3)-curveX(1)==r);
    }
    selectMark(-1);s.t=512;
    CHECK(pickNote(MulDiv(lines[0][cfg.bars],zoom,10),hitY[0],1,0));
    CHECK(spanEdge==1&&anchor==512);line(win,"FSL");
    CHECK(marks[4].edge==1&&marks[4].t==512&&!spanEdge);
    s.t=1024;beginRange(SLUR);SendMessageA(win,WM_KEYDOWN,VK_HOME,0);
    CHECK(marks[5].edge==-1&&marks[5].t==1024);
    /* A zero-time boundary after six real bars. */
    clearSlices();cfg=initial;reset();editSetup(win);
    line(win,"TSG 2/4");line(win,"BAR 6");line(win,"CLF AL");line(win,"KSG 5");
    line(win,"KSC *2 2");line(win,"KSC A3 -3");line(win,"KSC A7 0");
    line(win,"TSC *NEXT 3/8");line(win,"CLC ANEXT TE");line(win,"INP");
    CHECK(!setup&&endOf(0)==6144&&center(0)==28&&cfg.next[0].clef==C_TE+1);
    CHECK(keyPlan(0,1,cfg.change[0][1]).naturals==3&&keyPlan(0,2,cfg.change[0][2]).naturals==2);
    CHECK(keyPlan(0,6,cfg.next[0].sig).naturals==3);
    key('6',0);line(win,"CLF PE");key('6',0);line(win,"CLF TE");CHECK(center(0)==26);
    key('6',0);s.t=0;line(win,"TIE 0");line(win,"TIE NEXT");line(win,"TIE NEXT");
    CHECK(nmarks==2&&marks[0].edge==-1&&marks[1].edge==1);
    line(win,"FSL NEXT");line(win,"DIM 0");line(win,"LIN NEXT");CHECK(nmarks==5);
    preview();layout(100,1450);
    {
        Signature next=cfg.next[0].sig;
        CourtesyPlan both=courtesyPlan(0,next);
        CHECK(lines[0][6]==1450-rules[0].width-scaled(0,both.width));
        CHECK(both.width<96);
        Signature timeOnly=next;timeOnly.key=0;
        Signature cancelOnly=next;cancelOnly.num=0;
        int meter=changeWidth(0,6,timeOnly),cancel=changeWidth(0,6,cancelOnly);
        CHECK(cancel==10+2*12+inkWidth(0xe261,6));
        CHECK(magnitude(meter-10-max(digitsWidth(3),digitsWidth(8)))<=1);
        CHECK(both.width==meter+cancel-5);
        timeOnly.num=12;CHECK(changeWidth(0,6,timeOnly)>meter);
        timeOnly.common=1;CHECK(changeWidth(0,6,timeOnly)==inkWidth(0xe08a,24)+10);
        timeOnly.hidden=1;CHECK(!changeWidth(0,6,timeOnly));
        timeOnly.hidden=5;CHECK(changeWidth(0,6,timeOnly)==inkWidth(0xe08a,24)+10);
        cancelOnly.key=10;CourtesyPlan replace=courtesyPlan(0,cancelOnly);
        int first=replace.natural+inkLeft(0xe261),last=replace.key+inkLeft(0xe262);
        CHECK(first==5&&last-(first+24+inkWidth(0xe261,6))==5);
        CHECK(replace.width-last-12-inkWidth(0xe262,9)==5);
    }
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(markVisible[0]&&markVisible[1]&&markVisible[4]);
    CHECK(bases[1][4].x-bases[0][1].x==outgoingX[0]-incomingX[0]);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    CHECK(openProject(path)&&DeleteFileW(path)&&nmarks==5&&marks[4].edge==1);
    CHECK(cfg.bass[0]==C_AL&&cfg.next[0].sig.key==8&&a[512].clef==C_PE+1);
    clearSlices();example();
    line(win,"PAG CONCERT");CHECK(paper.width==22860);
    line(win,"PAG A4");line(win,"MGN 18 20 18 20");CHECK(paper.width==21000&&paper.left==1800);
    CHECK(appendSlice());cfg=initial;reset();key('E',0);key('8',0);
    CHECK(appendSlice());example();CHECK(appendSlice());example();
    SendMessageA(win,WM_KEYDOWN,VK_F5,0);CHECK(assembly&&sliceCount==4);
    SendMessageA(win,WM_KEYDOWN,'B',0);CHECK(pageCount==2&&assemblyPage==1);
    SendMessageA(win,WM_KEYDOWN,VK_LEFT,0);
    CHECK(!assemblyPage&&systemHeight[0]!=systemHeight[1]);
    int difference=nominalY[2]-nominalY[1]-systemHeight[1]-(nominalY[1]-systemHeight[0]);
    CHECK(difference>=-1&&difference<=1);
    SendMessageA(win,WM_KEYDOWN,VK_UP,0);CHECK(placements[2].shift<0);
    {
        int lastOffset=placements[2].shift;
        selectSlice(win,1);shiftSlice(win,120);
        selectSlice(win,2);pickSystem(win,0,1);
        CHECK(canDistribute()&&rangeSlice==2&&sliceIndex==0);
        line(win,"DST");
        CHECK(magnitude(gapAbove(1)-gapAbove(2))<=1);
        CHECK(!placements[0].shift&&placements[2].shift==lastOffset&&!placements[3].shift);
        int middle=placements[1].shift;
        SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(placements[1].shift==120);
        SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(placements[1].shift==middle);
        pickSystem(win,3,1);CHECK(sliceIndex==0&&rangeSlice==2);
        selectSlice(win,0);pickSystem(win,2,1);
        shiftSlice(win,-nominalY[2]);CHECK(!distributeSystems()&&placements[1].shift==middle);
        shiftSlice(win,lastOffset);
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        CHECK(GetTempFileNameW(folder,L"urs",0,path)&&writeDraft(path));
        CHECK(!lstrcmpW(projectPath,path));
        shiftSlice(win,lastOffset-40);
        SendMessageA(win,WM_COMMAND,511,0);
        SendMessageA(win,WM_KEYDOWN,VK_F3,0);
        CHECK(readDraft(path)&&placements[2].shift==lastOffset-40&&placements[1].shift==middle);
        CHECK(placements[3].breakBefore&&paper.left==1800);
        WCHAR copyPath[MAX_PATH];
        CHECK(GetTempFileNameW(folder,L"urs",0,copyPath)&&writeDraft(copyPath));
        CHECK(!lstrcmpW(projectPath,copyPath)&&!writeDraft(folder)&&!lstrcmpW(projectPath,copyPath));
        CHECK(DeleteFileW(copyPath)&&DeleteFileW(path));
    }
    SendMessageA(win,WM_KEYDOWN,VK_F11,0);CHECK(assembly&&pageCount==2);
    {
        int was=sliceIndex,undo=pagePast,unit=layoutUnit,open=logOpen;
        const char *bad[]={"UNT XX","SLM 0","SLC 9999","PTX CENTER -1mm","YOF bad","PAG bad","bogus"};
        for(int j=0;j<COUNT_OF(bad);j++){
            line(win,bad[j]);CHECK(*commandError&&GetWindowTextLengthA(entry)==lstrlenA(bad[j]));
            CHECK(assembly&&sliceIndex==was&&pagePast==undo&&layoutUnit==unit);
        }
        line(win,"history");CHECK(logOpen!=open&&!*commandError);
        line(win,"HIS");CHECK(logOpen==open&&assembly);
        line(win,"Layout");CHECK(assembly&&pagePast==undo);
    }
    CHECK(GetTempFileNameW(folder,L"urs",0,path));
    CHECK(exportScore(path,OUT_PDF,0));
    CHECK(DeleteFileW(path));
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_EPS,0)&&DeleteFileW(path));
    assemblyMode(win,0);clearSlices();CHECK(!*projectPath);
    /* A4, two visible staves, 7 sp gap. Move #2 up 106 sp, then add #3. */
    paper=defaultPaper;style.reference=1750;cfg=piano;cfg.left=0;cfg.gap=70;reset();
    CHECK(appendSlice());reset();assemblyMode(win,1);
    shiftSlice(win,-185500);
    int placed=selectedY(1);CHECK(placed>systemHeight[0]);
    assemblyMode(win,0);
    line(win,"NXT");line(win,"INP");CHECK(sliceCount==3&&!setup);
    assemblyMode(win,1);
    CHECK(selectedY(1)==placed&&placements[1].shift!=-185500);
    CHECK(!placements[0].shift&&!placements[2].shift&&assemblyInk(win));
    selectSlice(win,1);shiftSlice(win,-185500);
    assemblyMode(win,0);assemblyMode(win,1);
    CHECK(!placements[1].shift&&pagePast==1&&assemblyInk(win));
    restorePage(win,0);CHECK(placements[1].shift==-185500);
    restorePage(win,1);CHECK(!placements[1].shift);
    assemblyMode(win,0);clearSlices();
    cfg=piano;reset();editSetup(win);
    line(win,"BRC A B 4");CHECK(cfg.group==1&&cfg.layers[0].kind==6);
    line(win,"BRC A B AUTO");CHECK(cfg.layers[0].kind==1);
    line(win,"BRC A B 2");line(win,"INP");CHECK(!setup&&cfg.layers[0].kind==4);
    s.pitch=30;key('4',0);key(VK_OEM_PLUS,0);key('4',0);
    CHECK(flagClearance(0,0,128)>0);
    a[128].p[0]=10;CHECK(!flagClearance(0,0,128));a[128].p[0]=30;
    a[0].beamEnd=128;CHECK(!flagClearance(0,0,128));a[0].beamEnd=0;
    s.t=0;layout(100,900);int bare=xpos[0][0];
    line(win,"SPR 1.5");layout(100,900);
    CHECK(nmarks==1&&spacerAt(0,0)==15&&xpos[0][0]==bare+15&&tail(0)==256);
    line(win,"SPR 2");CHECK(nmarks==1&&marks[0].code==20);
    line(win,"SPR 0");CHECK(!nmarks);
    line(win,"SPR 1.5");selected=-1;preview();
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);CHECK(s.preview);
    a[0].xOffset=draft.notes[0][0].xOffset=160;
    layoutAfterHead(systemHeadWidth()+cfg.left,plateWidth()-cfg.right);
    int engraved=xpos[0][128];
    assemblyMode(win,1);CHECK(assembly&&slices[0].data->version==11);
    CHECK(restorePositions(loadForPage(0),50)&&xpos[0][128]==engraved+50);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&writeDraft(path));
    assemblyMode(win,0);CHECK(readDraft(path)&&DeleteFileW(path));
    CHECK(spacerAt(0,0)==15&&cfg.layers[0].kind==4);
    POINT curve[5]={{0,0},{0,0},{100,-50},{300,-50},{400,0}};
    int shortCount=sampleRibbon(curve,0);
    curve[4].x=18000;curve[3].x=13000;curve[2].x=5000;
    CHECK(sampleRibbon(curve,0)>shortCount&&ribbonCount<=RIBBON_LIMIT+1);
    CHECK(sampleRibbon(curve,1)>shortCount);
    s.t=0;anchor=128;line(win,"SLR");CHECK(nmarks==2);
    preview();
    CHECK(GetTempFileNameW(folder,L"urs",0,path));
    CHECK(exportScore(path,OUT_PDF,1));
    CHECK(DeleteFileW(path));
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_EPS,1)&&DeleteFileW(path));
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    /* Clipboard: one transaction, complete beam and rich mark, no overlap. */
    clearSlices();paper=defaultPaper;cfg=initial;cfg.bars=2;reset();
    s.pitch=28;key('5',0);s.pitch=30;key('5',0);
    a[0].beamEnd=256;
    s.t=0;line(win,"TXT Allegro");
    marks[0].rich.count=1;marks[0].rich.chars[0]=L'A';marks[0].rich.chars[1]=0;
    marks[0].rich.run[0].twips=240;lstrcpyW(marks[0].rich.run[0].family,L"Times New Roman");
    selected=-1;s.t=256;anchor=0;copySelection();
    CHECK(clipEventCount==2&&clipMarkCount==1&&clipLength==512);
    cancelSpan();s.t=512;CHECK(pasteSelection()&&a[512].beamEnd==768&&a[768].p[0]==30&&nmarks==2);
    CHECK(marks[1].t==512&&marks[1].rich.run[0].twips==240);
    s.t=512;CHECK(!pasteSelection());restore(0);CHECK(!a[512].dur&&nmarks==1);restore(1);CHECK(a[512].dur&&nmarks==2);
    selectMark(0);marked[1]=1;copySelection();CHECK(clipMarkCount==2&&!clipEventCount);
    selected=-1;s.t=1024;CHECK(pasteSelection()&&marks[2].t==1024&&marks[3].t==1536);
    CHECK(!a[1024].dur&&marks[2].rich.run[0].twips==240);
    /* Shared staff-head columns with a smaller staff and different keys. */
    clearSlices();cfg=initial;cfg.count=3;cfg.ras[0]=1200;cfg.keySig=-4;cfg.bass[2]=C_BA;
    cfg.change[0][0].key=7;reset();preview();
    CHECK(systemHeadWidth()>headMeterX&&headMeterX>headKeyX&&headKeyX>headClefX);
    CHECK(initialKey(0)==-1&&initialKey(1)==-4);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    /* Staff count, named addresses, extended pitch and versioned round trip. */
    clearSlices();cfg=initial;reset();editSetup(win);
    line(win,"SYS 28 20 3");CHECK(cfg.count==28&&cfg.left==200);
    line(win,"KSC AA1 -4");CHECK(cfg.change[26][0].key==4);
    line(win,"EDGE AB 2 2");CHECK(cfg.leftInset[27]==20&&cfg.rightInset[27]==20);
    line(win,"EDGE AB 1000 1000");CHECK(cfg.leftInset[27]==20);
    line(win,"INP");CHECK(!setup);
    s.staff=26;s.pitch=MAXPITCH;key('6',0);CHECK(s.notes[26][0].p[0]==MAXPITCH);
    s.pitch=0;key('6',0);CHECK(s.notes[26][512].p[0]==0);
    char addr[32];addressAt(addr,26,0);CHECK(!lstrcmpA(addr,"AA1:1"));
    Mark *lab=marks+nmarks++;ZeroMemory(lab,sizeof *lab);lab->kind=STAFFLABEL;lab->a=26;lab->code=27;lab->side=-1;
    lab->rich.count=1;lab->rich.chars[0]=L'P';lab->rich.run[0].twips=200;lstrcpyW(lab->rich.run[0].family,L"Times New Roman");
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==12);
    CHECK(openProject(path)&&DeleteFileW(path)&&cfg.count==28&&initialKey(26)==-4&&s.notes[26][0].p[0]==MAXPITCH&&s.notes[26][512].p[0]==0&&marks[0].code==27);
    /* Mixed text changes: preserve font, weight and relative point sizes. */
    HWND edHost=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,640,300,win,NULL,GetModuleHandleW(NULL),NULL);
    CHECK(edHost&&makeEditor(edHost,NULL));
    textControls(edHost);SetFocus(editor);updateTextControls(edHost);
    WCHAR shownFace[LF_FACESIZE];GetDlgItemTextW(edHost,RT_FACE,shownFace,LF_FACESIZE);
    CHECK(!lstrcmpiW(shownFace,textFamily));
    SendMessageW(editor,WM_CHAR,'A',1);
    CHECK(collectLabel()&&working.count==1&&!lstrcmpiW(working.run[0].family,textFamily)&&working.run[0].twips==20*textSize);
    SetWindowTextW(editor,L"AB\xe1d5");TextRun rt={0};rt.twips=200;rt.flags=1;lstrcpyW(rt.family,L"Times New Roman");
    selectText(0,1);formatText(&rt);rt.twips=300;rt.flags=2;lstrcpyW(rt.family,L"Arial");
    selectText(1,2);formatText(&rt);rt.twips=400;rt.flags=0;
    MultiByteToWideChar(CP_ACP,0,face,-1,rt.family,LF_FACESIZE);
    selectText(2,3);formatText(&rt);selectText(0,3);
    CHECK(scaleText(150)&&collectLabel()&&working.count==3&&working.run[0].twips==300&&working.run[1].twips==450&&working.run[2].twips==600);
    CHECK(working.run[0].flags==1&&working.run[1].flags==2&&!lstrcmpW(working.run[1].family,L"Arial")&&working.chars[2]==0xe1d5);
    CHECK(!lstrcmpW(working.run[2].family,rt.family));
    SetWindowTextW(editor,L"Uber");selectText(1,1);CHECK(accentLetter(3));
    WCHAR accentCheck[16];GetWindowTextW(editor,accentCheck,16);CHECK(accentCheck[0]==0xdc);
    selectText(0,2);CHECK(!accentLetter(0));
    SetWindowTextW(editor,L"Violin\rUber");
    selectText(8,8);CHECK(accentLetter(3));
    SendDlgItemMessageW(edHost,RT_ALIGN,CB_SETCURSEL,ALIGN_RIGHT,0);
    CHECK(collectLabel()&&!lstrcmpW(working.chars,L"Violin\r\x00dc" L"ber")&&blockAlignment(&working)==ALIGN_RIGHT);
    CHECK(rowOrigin(ALIGN_LEFT,120,64)==0&&rowOrigin(ALIGN_RIGHT,120,64)==56&&rowOrigin(ALIGN_CENTER,120,64)==28);
    DestroyWindow(edHost);
    /* Delete/reorder/undo/redo and packed order through Save As. */
    clearSlices();cfg=initial;reset();s.pitch=28;key('6',0);
    CHECK(appendSlice());reset();s.pitch=29;key('6',0);
    CHECK(appendSlice());reset();s.pitch=30;key('6',0);
    assemblyMode(win,1);CHECK(assembly&&sliceCount==3);
    Project *second=slices[1].data,*third=slices[2].data;
    CHECK(arrangeSlice(0,0)&&slices[0].data==third);
    selectSlice(win,2);CHECK(arrangeSlice(2,1)&&sliceCount==2);
    restorePage(win,0);CHECK(sliceCount==3&&slices[2].data==second);
    restorePage(win,1);CHECK(sliceCount==2&&slices[0].data==third);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    assemblyMode(win,0);CHECK(openProject(path)&&DeleteFileW(path)&&sliceCount==2);
    CHECK(goSlice(0)&&a[0].p[0]==30);CHECK(goSlice(1)&&a[0].p[0]==28);
    assemblyMode(win,1);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(findButton(913)->visible&&findButton(916)->visible);
    RECT listRect;GetWindowRect(sliceList,&listRect);MapWindowPoints(NULL,win,(POINT *)&listRect,2);
    CHECK(listRect.left>LEFT_PANEL&&listRect.right-listRect.left<=RIGHT_PANEL);
    int beforeZoom=zoom;SendMessageA(zoomTools[2],BM_CLICK,0,0);UpdateWindow(win);CHECK(zoom>beforeZoom);
    assemblyZoom=0;
    PageText *tx=pageTexts.item;pageTexts.count=1;ZeroMemory(tx,sizeof *tx);
    tx->page=assemblyPage;tx->center=1;tx->x=paper.width/2;tx->y=1000;
    tx->rich=working;pageTextIndex=0;CHECK(validPageTexts(&pageTexts));
    CHECK(pageTextMove(0,100,1)&&tx->y==1100&&tx->center);
    restorePage(win,0);CHECK(tx->y==1000&&tx->center);
    restorePage(win,1);CHECK(tx->y==1100&&tx->center);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path));
    assemblyMode(win,0);CHECK(openProject(path)&&DeleteFileW(path)&&pageTexts.count==1&&tx->y==1100);
    CHECK(blockAlignment(&tx->rich)==ALIGN_RIGHT&&tx->rich.chars[6]==13);
    paper.left=1200;paper.right=2600;assemblyMode(win,1);
    CHECK(GetTempFileNameW(folder,L"urs",0,path));
    CHECK(exportScore(path,OUT_PDF,0));
    CHECK(DeleteFileW(path));
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,0)&&DeleteFileW(path));
    CHECK(magnitude((textBox[0].left+textBox[0].right)/2-10*physical(paper.width/2))<=10);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_EPS,0)&&DeleteFileW(path));
    assemblyMode(win,0);

    clearSlices();cfg=piano;reset();line(win,"TUP 3:2");
    key('5',0);key('5',0);key('5',0);anchor=0;s.t=341;commitBeam();preview();s.t=171;
    line(win,"TUB SHOW");line(win,"TUN HIDE");line(win,"TUB UP");
    CHECK(a[0].bracketMode==2&&a[0].hideNumber&&a[0].bracketY==-5);
    line(win,"XST DOWN");CHECK(a[171].cross==1&&draft.notes[0][171].cross==1);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    line(win,"XST HOME");CHECK(!a[171].cross);
    /* A mixed beam followed by four transferred sixteenths over a
       repeated down-stem voice. Last two crossings are wider than seconds. */
    clearSlices();cfg=piano;cfg.bars=1;reset();
    for(int i=0;i<8;i++){
        int t=i*128;
        b[t].n=1;b[t].dur=128;b[t].p[0]=pitchCenter(1,t)+3;b[t].stem=-1;
        if(i==1)continue;
        a[t].n=1;a[t].dur=i?128:256;
        a[t].p[0]=i?b[t].p[0]+4-i:pitchCenter(0,0)-6;
        a[t].cross=i?1:0;
    }
    a[0].beamEnd=b[0].beamEnd=384;a[512].beamEnd=b[512].beamEnd=896;
    a[1024].n=a[1536].n=1;a[1024].dur=a[1536].dur=512;
    a[1024].p[0]=pitchCenter(0,1024)-3;a[1536].p[0]=pitchCenter(0,1536);
    a[1024].trem=-3;a[1536].stemY=-20;
    preview();layout(100,950);
    CHECK(!voiceShift(0,256)&&voiceShift(0,384)==14&&voiceShift(0,512)==14);
    CHECK(voiceShift(0,640)==14&&voiceShift(0,768)==crossGap&&voiceShift(0,896)==crossGap);
    CHECK(xpos[0][896]-rhythmX[0][896]==scaled(0,crossGap)&&!voiceShift(1,896));
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(tupleCount>=2&&tupleHits[0].inner==2&&tupleHits[1].r.top<tupleHits[0].r.top);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1));
    CHECK(DeleteFileW(path));
    joinCount=4;joins[0].up=0;joins[1].up=1;joins[2].up=0;joins[3].up=1;
    CHECK(beamSide(0,1)==1&&beamSide(2,3)==-1&&beamSide(3,3)==1);
    int saveFrench=style.french,sideTest[3]={0,1,1};style.french=1;joins[1].levels=3;
    CHECK(!stemJoinDepth(1,2,3,sideTest)&&!stemJoinDepth(1,3,2,sideTest)&&stemJoinDepth(1,3,3,sideTest)==2);
    for(int french=0;french<=1;french++)for(int up=0;up<=1;up++){
        style.french=french;
        int opposite[10]={0};
        joins[1].up=up;
        for(int n=2;n<=9;n++){
            joins[1].levels=n;opposite[n-1]=up?-1:1;
            CHECK(stemJoinDepth(1,n,n-1,opposite)==n-1);
            CHECK(stemJoinDepth(1,n-1,n,opposite)==n-1);
            CHECK(stemJoinDepth(1,n,n,opposite)==0);
        }
    }
    style.french=saveFrench;joinCount=0;
    clearSlices();cfg=piano;reset();
    key('6',0);key('6',0);key('6',0);
    s.t=0;anchor=1024;line(win,"SLR");CHECK(nmarks==1);
    selectMark(-1);s.t=1024;line(win,"UBW");CHECK(nmarks==2&&marks[1].code==0xe612);
    selectMark(-1);s.t=0;line(win,"DYN p");selectMark(-1);s.t=512;line(win,"DYN f");
    CHECK(nmarks==4);marks[3].delta[0].x=17;
    selectMark(-1);s.t=1024;key(VK_DELETE,0);CHECK(nmarks==2&&!a[1024].dur);
    key(UNDO_EDIT,0);CHECK(nmarks==4&&a[1024].dur);
    selectMark(2);marked[3]=1;copySelection();selectMark(-1);
    s.staff=1;s.t=0;key('8',0);s.t=0;
    CHECK(pasteSelection()&&nmarks==6&&marks[5].t==512&&marks[5].delta[0].x==17&&!b[512].dur);
    selectMark(-1);preview();
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    CHECK(rhythmX[1][512]==rhythmX[0][512]);
    CHECK(COUNT_OF(symbols)==COUNT_OF(pointNames));
    {
        struct {DLGTEMPLATE dlg;WORD menu,cls,title;} testForm={0};
        testForm.dlg.style=WS_POPUP|WS_CAPTION;
        HWND picker=CreateDialogIndirectParamA(GetModuleHandleA(NULL),&testForm.dlg,win,pointProc,3);
        CHECK(picker&&pointChoice(picker)>=0&&pointGroup(pointChoice(picker))==3);
        pointList(picker,2);CHECK(pointChoice(picker)>=0&&symbols[pointChoice(picker)].kind==ORNAMENT);
        pointList(picker,1);CHECK(pointChoice(picker)>=0&&pointGroup(pointChoice(picker))==1);
        DestroyWindow(picker);
    }
    selectMark(3);copySelection();line(win,"PST B");
    CHECK(nmarks==7&&marks[6].a==1&&marks[6].t==512);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&openProject(path)&&DeleteFileW(path));
    CHECK(nmarks==7&&marks[6].t==512&&marks[6].delta[0].x==17);
    selectMark(-1);s.staff=0;s.t=512;key(VK_BACK,0);
    CHECK(!a[0].dur&&nmarks==6);
    key(UNDO_EDIT,0);CHECK(a[0].dur&&nmarks==7);
    s.t=1024;anchor=0;CHECK(applyRange(DROP_EVENTS)&&nmarks==5);
    for(int i=0;i<nmarks;i++)CHECK(marks[i].kind==DYNAMIC);
    clearSlices();cfg=piano;reset();key('6',0);key('6',0);key('6',0);
    s.t=1024;anchor=512;line(win,"CRE");CHECK(nmarks==1);
    marks[0].delta[2].y=25;selectMark(0);copySelection();
    s.staff=1;s.t=0;key('8',0);line(win,"PST B");
    CHECK(nmarks==2&&marks[1].a==1&&marks[1].t==512&&marks[1].end==1024&&marks[1].delta[2].y==25);
    selectMark(-1);preview();
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    CHECK(bases[0][1].x==bases[1][1].x&&bases[0][2].x==bases[1][2].x);
    CHECK(storeSlice());const Positions *snapshot=loadForPage(0);rhythmX[1][512]=-1;
    CHECK(restorePositions(snapshot,0)&&rhythmX[1][512]==rhythmX[0][512]&&rhythmX[1][512]>0);
    /* Replace a laid-out project and export a differently sized system.
       No previous slice positions may participate in this standalone SVG. */
    clearSlices();CHECK(!restorePositions(NULL,0));
    cfg=initial;reset();beginSetup(win);line(win,"SYS 4 16 0");
    line(win,"BRK B C SBK");CHECK(*feedback&&!cfg.group);
    line(win,"BRK A D");CHECK(stage==COMMAND&&cfg.group==1&&cfg.layers[0].kind==2);
    line(win,"BRK B C SBK");CHECK(cfg.group==2&&cfg.layers[1].kind==SUBBRACKET);
    for(int j=1;j<=4;j++){
        char cmd[32];wsprintfA(cmd,"BRK C D BRC%d",j);line(win,cmd);
        CHECK(cfg.group==3&&cfg.layers[2].kind==j+2);line(win,"BRK POP");
    }
    line(win,"BRK C D BRK");CHECK(cfg.layers[2].kind==2);line(win,"BRK POP");
    line(win,"BRK C D BRACE4");CHECK(cfg.layers[2].kind==6);
    line(win,"BRC C D BRC2");CHECK(cfg.layers[2].kind==4);line(win,"BRK POP");
    line(win,"BRK C D BRC");CHECK(cfg.group==3&&cfg.layers[2].kind==1);
    line(win,"BRK");line(win,"A");line(win,"D");line(win,"");CHECK(cfg.group==4&&cfg.layers[3].kind==2);
    line(win,"BRK POP");CHECK(cfg.group==3);
    SendMessageA(win,WM_COMMAND,915,0);CHECK(GetWindowTextLengthA(entry)==4);
    setupCount=labelsChanged=1;lab=setupMarks;ZeroMemory(lab,sizeof *lab);
    lab->kind=STAFFLABEL;lab->a=1;lab->code=2;lab->side=-1;
    lab->rich.count=1;lab->rich.chars[0]=L'V';lab->rich.run[0].twips=200;lstrcpyW(lab->rich.run[0].family,L"Times New Roman");
    line(win,"INP");CHECK(!setup&&nmarks==1&&marks[0].code==2);
    preview();selectMark(0);grid=10;markKey(VK_RIGHT,0);markKey(VK_UP,0);
    CHECK(marks[0].delta[0].x==10&&marks[0].delta[0].y==-10);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    int oldBaseY=bases[0][0].y;
    cfg.gaps[1]=180;
    CHECK(GetTempFileNameW(folder,L"urs",0,path));
    CHECK(exportScore(path,OUT_PDF,1));
    CHECK(DeleteFileW(path));
    CHECK(bases[0][0].y!=oldBaseY&&marks[0].delta[0].x==10&&marks[0].delta[0].y==-10);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==14);
    CHECK(openProject(path)&&DeleteFileW(path)&&cfg.layers[1].kind==SUBBRACKET&&marks[0].delta[0].y==-10);
    clearSlices();cfg=initial;reset();s.t=1792;line(win,"TUP 5 3 2");CHECK(!a[1792].dur);
    s.t=0;line(win,"TUP 5 3 2");CHECK(!s.t&&a[0].slot.vacant&&a[171].slot.vacant&&a[341].slot.vacant);
    key(UNDO_EDIT,0);CHECK(!a[0].dur&&!a[171].dur);key(REDO_EDIT,0);CHECK(a[341].dur==171);
    line(win,"TUP DEL");CHECK(!a[0].dur&&!a[341].dur);key(UNDO_EDIT,0);
    key('6',0);CHECK(s.t==341&&a[0].written==512&&!a[171].dur);
    key('6',0);CHECK(s.t==341&&a[341].slot.vacant);
    key('5',0);CHECK(s.t==512);
    line(win,"TUP 5 3:2");key('4',0);CHECK(s.t==597&&a[597].written==128);
    key('4',0);CHECK(s.t==683);line(win,"TUP 4 3 2");
    CHECK(s.t==683&&a[683].slot.n==3&&a[740].slot.n==3&&a[796].slot.n==3);
    line(win,"TUP DEL");CHECK(!a[683].slot.n&&a[683].slot.vacant&&!a[796].dur);
    key(UNDO_EDIT,0);CHECK(a[683].slot.n==3);
    key('4',0);key('4',0);key('4',0);CHECK(s.t==853);
    key('5',0);CHECK(s.t==1024);
    line(win,"TUP 5 3 2");key('5',0);dot(100);
    CHECK(s.t==1280&&a[1024].dots==1&&a[1280].written==128);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==15);
    CHECK(openProject(path)&&DeleteFileW(path)&&a[740].slot.n==3&&a[0].dur==341);
    /* Input and Engrave share the same commands and undo history. */
    s.t=740;line(win,"TUN IN UP");line(win,"TUB HIDE");
    CHECK(!s.preview&&a[683].innerOffset[1]==-20&&a[512].bracketMode==1);
    key(UNDO_EDIT,0);CHECK(!a[512].bracketMode&&a[683].innerOffset[1]==-20);
    line(win,"TUB IN HIDE");line(win,"TUN RIGHT");
    CHECK(a[683].innerMode==1&&a[512].numberX==5);
    line(win,"ENG");CHECK(s.preview&&a[512].numberX==5&&a[683].innerMode==1);
    line(win,"TUN RESET");line(win,"INP");
    CHECK(!s.preview&&!a[512].numberX&&a[683].innerOffset[1]==-20&&a[683].innerMode==1);
    line(win,"TUB IN RESET");line(win,"TUN IN RESET");
    CHECK(!a[683].innerMode&&!a[683].innerOffset[1]);
    preview();CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    /* Simulate an intervening staff onset and a sharp on the middle note. */
    {
        WCHAR sign=a[740].accidental[0];a[740].accidental[0]=0xe262;
        xpos[0][683]=100;xpos[0][740]=167;xpos[0][796]=200;
        balanceInner(0,683,0,0);
        CHECK(xpos[0][740]==150&&xpos[0][683]==100&&xpos[0][796]==200);
        xpos[0][740]=130;xpos[0][796]=140;
        balanceInner(0,683,0,0);CHECK(xpos[0][740]==130);
        a[740].accidental[0]=sign;
    }
    panX=scrollY=0;zoom=10;grid=5;
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(tupleCount>0);
    s.t=740;line(win,"TUN IN UP");line(win,"TUB IN HIDE");
    CHECK(a[683].innerOffset[1]==-20&&a[683].innerMode==1&&!a[512].bracketMode);
    line(win,"TUB IN SHOW");CHECK(a[683].innerMode==2);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    for(int part=0;part<2;part++){
        int i=0;while(i<tupleCount&&(tupleHits[i].t!=0||tupleHits[i].part!=part))i++;
        CHECK(i<tupleCount);
        RECT r=tupleHits[i].r;int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
        SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
        CHECK(tupleDrag&&tupleWhole&&tuplePart==part&&tupleStaff==0);
        int number=tupleOffset(a,0,0),bracket=tupleOffset(a,0,2);
        SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x+10,y));
        CHECK(tupleOffset(a,0,0)==number+40&&tupleOffset(a,0,2)==bracket+40);
        SendMessageA(win,WM_LBUTTONUP,0,MAKELPARAM(x,y));
        CHECK(tupleOffset(a,0,0)==number&&tupleOffset(a,0,2)==bracket);
        SendMessageA(win,WM_LBUTTONDBLCLK,MK_LBUTTON,MAKELPARAM(x,y));
        CHECK(tupleDrag&&!tupleWhole&&tuplePart==part&&tupleStaff==0);
        SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x+10,y));
        SendMessageA(win,WM_LBUTTONUP,0,MAKELPARAM(x+10,y));
        CHECK(!tupleDrag&&tupleOffset(a,0,part*2)==40);
        SendMessageA(win,WM_KEYDOWN,VK_UP,0);
        CHECK(tupleOffset(a,0,part*2+1)==-5);
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    }
    CHECK(tupleOffset(a,0,0)==40&&tupleOffset(a,0,1)==-5);
    SendMessageA(win,WM_KEYDOWN,'X',0);CHECK(a->bracketMode==TUP_FLIP);
    SendMessageA(win,WM_KEYDOWN,'X',0);CHECK(!a->bracketMode);
    SendMessageA(win,WM_KEYDOWN,VK_DELETE,0);CHECK(a->bracketMode==1&&!a->hideNumber);
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(!a->bracketMode);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==16);
    CHECK(openProject(path)&&DeleteFileW(path)&&a[683].innerOffset[1]==-20&&tupleOffset(a,0,1)==-5);
    if(!s.preview)preview();
    tupleStaff=0;tupleTick=683;tupleInner=1;tuplePart=1;
    SendMessageA(win,WM_KEYDOWN,'X',0);CHECK(a[683].innerMode==(2|TUP_FLIP));
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==18);
    CHECK(openProject(path)&&DeleteFileW(path)&&a[683].innerMode==(2|TUP_FLIP));
    clearSlices();cfg=initial;reset();
    for(int i=0;i<4;i++)key('3',0);
    anchor=0;s.t=192;line(win,"BEM");CHECK(a->beamEnd==192);
    s.t=128;line(win,"BSB");CHECK(a[128].cut==2);
    line(win,"BSB 1");CHECK(a[128].cut==1);
    line(win,"BSB 3");CHECK(a[128].cut==1);
    line(win,"BSB 0");CHECK(!a[128].cut);key(UNDO_EDIT,0);CHECK(a[128].cut==1);
    s.t=256;key('6',0);key('6',0);key('6',0);
    s.t=256;line(win,"TR2 3");CHECK(a[256].trem==-3&&a[768].dur==512);
    s.t=1280;line(win,"TRM 2");CHECK(a[1280].trem==2);
    preview();CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,OUT_SVG,1)&&DeleteFileW(path));
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&openProject(path)&&DeleteFileW(path));
    CHECK(a[128].cut==1&&a[256].trem==-3&&a[1280].trem==2);
    if(!s.preview)preview();
    SetWindowPos(win,NULL,0,0,1600,720,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    panX=scrollY=0;zoom=10;grid=10;
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    int ti=0;while(ti<tupleCount&&tupleHits[ti].inner!=2)ti++;
    CHECK(ti+1<tupleCount&&tupleHits[ti].t==256);
    int lx=tupleHits[ti].r.left+6,ly=tupleHits[ti].r.top+6;
    CHECK(tupleHits[ti+1].r.left+6-lx>=5);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(lx,ly));
    CHECK(tupleDrag&&tupleInner==2&&!tuplePart);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON|MK_SHIFT,MAKELPARAM(lx+3,ly+5));
    SendMessageA(win,WM_LBUTTONUP,MK_SHIFT,MAKELPARAM(lx+3,ly+5));
    CHECK(a[256].tremDelta[0]==10&&a[256].tremDelta[2]==-10);
    CHECK(a[256].tremDelta[1]==20&&a[256].tremDelta[3]==20);
    SendMessageA(win,WM_KEYDOWN,VK_TAB,0);SendMessageA(win,WM_KEYDOWN,VK_UP,0);
    CHECK(a[256].tremDelta[3]==10&&a[256].tremDelta[1]==20);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(a[256].tremDelta[3]==20);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&slices[0].data->version==17);
    CHECK(openProject(path)&&DeleteFileW(path)&&a[256].tremDelta[2]==-10);
    clearSlices();paper=defaultPaper;cfg=piano;reset();editSetup(win);line(win,"RAS ALL 5");CHECK(sliceSpace()==1500&&staffSpace(0)==1500);
    line(win,"RAS A 6");CHECK(sliceSpace()==1500&&staffSpace(0)==1375);line(win,"INP");
    CHECK(appendSlice());cfg=initial;cfg.ras[0]=2300;reset();assemblyMode(win,1);
    CHECK(systemHeight[1]==9200);line(win,"UNT IN");line(win,"YOF -0.1");CHECK(placements[1].shift==-2540);
    line(win,"YOF 12pt");CHECK(placements[1].shift==4233);line(win,"UNT MM");CHECK(pageValue("6pc",0)==2540);
    assemblyMode(win,0);
    clearSlices();
    cfg=piano;cfg.bars=1;reset();evenTuplets=1;
    /* Independent regular divisions must meet at the following onset. */
    for(int beat=0;beat<2;beat++)for(int k=0;k<2;k++){
        int m=beat?4:2,n=m+!k;
        for(int j=0;j<n;j++){
            int tick=beat*512+MulDiv(512,j,n);
            Event *e=&s.notes[k][tick];
            e->dur=beat*512+MulDiv(512,j+1,n)-tick;
            e->n=1;e->p[0]=pitchCenter(k,tick)+j-2;
            if(!k){e->actual=n;e->normal=m;e->written=512/m;e->index=j;}
        }
        s.notes[k][beat*512].beamEnd=beat*512+MulDiv(512,n-1,n);
    }
    for(int k=0;k<2;k++){
        Event *e=&s.notes[k][1024];
        e->n=1;e->dur=1024;e->p[0]=pitchCenter(k,1024);
    }
    a[171].accidental[0]=0xe262;
    preview();
    for(int width=360;width<=960;width+=37){
        layoutAfterHead(100,100+width);
        for(int beat=0;beat<2;beat++){
            int t=beat*512,end=t+512;
            CHECK(xpos[0][end]==xpos[1][end]);
            for(int k=0;k<2;k++){
                int n=(beat?4:2)+!k;
                for(int j=1;j<n;j++){
                    int u=t+MulDiv(512,j,n);
                    CHECK(xpos[k][u]==xpos[k][t]+MulDiv(xpos[k][end]-xpos[k][t],j,n));
                }
            }
        }
    }
    CHECK(xpos[0][0]==104);
    a[0].accidental[0]=0xe260;
    layoutAfterHead(100,960);CHECK(onsetGap[0][0]==style.normalGap+1);
    layoutAfterHead(100,140);CHECK(onsetGap[0][0]==style.tightGap);
    a[0].accidental[0]=0;
    layoutAfterHead(100,140);CHECK(xpos[0][0]==100);
    evenTuplets=0;CHECK(!evenGroup(0,0));evenTuplets=1;
    a[171].clef=2;CHECK(!sharedBeat(0,1,0,WHOLE).end);a[171].clef=0;
    /* The straight lower run must divide its span independently. */
    xpos[1][512]=100;xpos[1][1024]=300;
    balanceAgainstNested(1,512,1024,0,1);
    CHECK(xpos[1][640]==150&&xpos[1][768]==200&&xpos[1][896]==250);
    /* Sweep every rest distribution, including both outside edges. */
    clearSlices();cfg=initial;cfg.count=1;cfg.bars=1;cfg.num=4;cfg.den=4;reset();
    zoom=10;panX=scrollY=0;
    for(int i=0;i<4;i++)key('5',0);
    s.t=0;anchor=768;line(win,"BEM");CHECK(a->beamEnd==768);
    preview();
    CHECK(headRight[0xe4e6-0xe000]>headLeft[0xe4e6-0xe000]);
    CHECK(inkAbove[0xe4e6-0xe000]+inkBelow[0xe4e6-0xe000]>0);
    for(int mask=0;mask<16;mask++){
        for(int i=0;i<4;i++)a[i*256].n=!(mask&(1<<i));
        CHECK(beamable(0,0,768));
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        CHECK(joinCount==4&&hitCount==1&&hits[0].p[1].x>hits[0].p[0].x);
        for(int i=0;i<4;i++)CHECK(!!joins[i].rest==!!(mask&(1<<i)));
        if(mask&1)CHECK(magnitude(joins[0].x-hits[0].p[0].x)<=1);
        if(mask&8)CHECK(magnitude(joins[3].x+1-hits[0].p[1].x)<=1);
    }
    for(int i=0;i<4;i++)a[i*256].n=draft.notes[0][i*256].n;
    s.t=0;signStaff=editA=selected=tupleStaff=-1;cancelSpan();dropStaffChoice();
    anchor=768;
    static RECT spanInk;spanInk=selectionBounds(win);
    CHECK(!IsRectEmpty(&spanInk));
    CHECK(spanInk.left<=scoreX(xpos[0][0]));
    CHECK(spanInk.right>=scoreX(xpos[0][768]));
    cancelSpan();
    /* An ignored event has no spring of its own. A concurrent event still has one. */
    s.t=256;a[256].accidental[0]=0xe262;
    captureSpacing();layout(100,720);
    int keepX=xpos[0][256],afterX=xpos[0][512];
    line(win,"HID");captureSpacing();layout(100,720);
    CHECK(a[256].hidden==HIDDEN_KEEP&&xpos[0][256]==keepX&&xpos[0][512]==afterX);
    line(win,"HNG");captureSpacing();layout(100,720);
    CHECK(a[256].hidden==NEGLECT&&xpos[0][256]==xpos[0][512]);
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&openProject(path)&&DeleteFileW(path));
    CHECK(a[256].hidden==NEGLECT&&slices[0].data->version==22);
    cfg.count=2;s.aligned=1;
    s.notes[1][256]=a[256];s.notes[1][256].hidden=0;s.notes[1][256].accidental[0]=0;
    layout(100,720);CHECK(xpos[0][256]==xpos[1][256]&&xpos[1][256]<xpos[1][512]);
    s.notes[1][256].hidden=NEGLECT;layout(100,720);CHECK(xpos[0][256]==xpos[0][512]);
    cfg.count=1;s.t=256;line(win,"HNG");CHECK(!a[256].hidden);preview();
    signStaff=signMember=0;signTimeIndex=256;
    SendMessageA(win,WM_COMMAND,519,0);CHECK(neglectedSign(a+256,0)&&!signReach(0,256,style.normalGap));
    SendMessageA(win,WM_COMMAND,518,0);CHECK(!signHidden(a+256,0,0)&&signReach(0,256,style.normalGap)>0);
    signStaff=-1;anchor=0;s.t=768;line(win,"HNG");layout(100,720);
    CHECK(a->hidden==NEGLECT&&a[768].hidden==NEGLECT&&xpos[0][0]==xpos[0][768]);
    line(win,"HID");CHECK(!a->hidden&&!a[768].hidden);cancelSpan();
    a[256].accidental[0]=draft.notes[0][256].accidental[0]=0;s.t=0;
    a->accidental[0]=0xe262;projectCommand(win,"HID");CHECK(a->hidden&&signHidden(a,0,1));
    collectRows();CHECK(setCell(P_PART+INK_HEAD,2)&&!partHidden(a,INK_HEAD)&&partHidden(a,INK_STEM));
    CHECK(setCell(P_PART+INK_HEAD,0)&&partHidden(a,INK_HEAD));
    signStaff=signTimeIndex=signMember=0;projectCommand(win,"HID");CHECK(!signHidden(a,0,1));
    signStaff=-1;editA=editT=editGrace=0;projectCommand(win,"HID");CHECK(a->beamHidden);
    collectRows();CHECK(setCell(P_WEIGHT,24)&&a->weightOverride==6);
    CHECK(setCell(P_CLEAR,0)&&a->restClearance==1);
    CHECK(setCell(P_CLEAR,-1)&&!a->restClearance);
    editA=-1;line(win,"TAPE");CHECK(nmarks==1&&marks[0].kind==TAPE);
    collectRows();CHECK(cellCount&&cells[cellCount-1].dialog==coverageDialog);
    coverageDraft=*marks;chooseFamily(6,0);CHECK(!familyState(6)&&marks->targets==MASK_ALL);
    chooseFamily(6,1);CHECK(familyState(6)==BST_CHECKED);
    {
        static struct {DLGTEMPLATE dlg;WORD menu,cls,title;} form;
        form.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU;
        HWND panel=CreateDialogIndirectParamA(GetModuleHandleA(NULL),&form.dlg,win,coverageProc,0);
        CHECK(panel&&GetDlgItem(panel,211)&&IsDlgButtonChecked(panel,106)==BST_CHECKED);
        SendMessageA(panel,WM_COMMAND,44,0);CHECK(!coverageDraft.targets);
        SendMessageA(panel,WM_COMMAND,106,0);CHECK(coverageDraft.targets==MASK_BEAM);
        SendMessageA(panel,WM_COMMAND,43,0);CHECK(coverageDraft.targets==MASK_ALL);
        DestroyWindow(panel);
    }
    gridFocus=1;gridRow=0;CHECK(inspectorMessage(win,WM_KEYDOWN,VK_DOWN,0)&&gridRow==1);
    gridFocus=0;
    CHECK(setCell(P_WIDTH,212)&&setCell(P_TARGET+6,0)&&!(marks->targets&MASK_BEAM));
    CHECK(setCell(P_WIDTH,0)&&tapeSize(marks).x==4*tapeWidth);
    CHECK(setCell(P_WIDTH,212)&&tapeSize(marks).x==210);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    int heightCell=0;while(heightCell<cellCount&&cells[heightCell].id!=P_HEIGHT)heightCell++;
    CHECK(heightCell<cellCount);openCell(win,heightCell);SetWindowTextA(cellText,"1.75");closeCell(win,1);
    CHECK(marks->delta[1].y==70&&!(marks->inherit&AUTO_SECOND));
    {
        static Mark sample;sample=*marks;POINT origin=sample.delta[0];
        resizeBox(&sample,BOX_LEFT,12,8);resizeBox(&sample,BOX_TOP,12,8);
        CHECK(sample.delta[0].x==origin.x+10&&sample.delta[0].y==origin.y+10);
        CHECK(tapeSize(&sample).x==200&&tapeSize(&sample).y==60);
        resizeBox(&sample,BOX_RIGHT,12,8);resizeBox(&sample,BOX_BOTTOM,12,8);
        CHECK(tapeSize(&sample).x==210&&tapeSize(&sample).y==70);
    }
    HWND choices=CreateWindowA("LISTBOX","",WS_CHILD|LBS_MULTIPLESEL,0,0,1,1,win,NULL,GetModuleHandleA(NULL),NULL);
    CHECK(choices);listTargets(choices,3);CHECK(SendMessageA(choices,LB_GETCOUNT,0,0)==4);DestroyWindow(choices);
    unsigned picked=objectKey(MASK_NOTE,0,256,0);
    CHECK(covers(marks,picked)&&!covers(marks,objectKey(MASK_BEAM,0,0,0)));
    marks->exceptions[0]=picked;
    CHECK(!covers(marks,picked)&&covers(marks,objectKey(MASK_NOTE,0,512,0)));
    /* Pixel-level GDI check. An overlapping tape must not erase an exempt item. */
    {
        HDC old=dc,screen=GetDC(win);dc=CreateCompatibleDC(screen);
        HBITMAP surface=CreateCompatibleBitmap(screen,80,64);
        HGDIOBJ prior=SelectObject(dc,surface);PatBlt(dc,0,0,80,64,WHITENESS);
        tapes[0]=(TapeBox){{20,10,60,54},MASK_ALL,0};tapeCount=1;
        WITH_INK(objectKey(MASK_NOTE,0,512,0),0)box(5,14,70,6,INK);
        WITH_INK(picked,0)box(5,25,70,6,INK);
        WITH_INK(objectKey(MASK_NOTE,0,512,0),1)box(5,35,70,6,INK);
        CHECK(GetPixel(dc,12,16)==INK&&GetPixel(dc,30,16)==PAPER&&GetPixel(dc,30,27)==INK&&GetPixel(dc,30,37)==INK);
        tapeCount=0;printingScore=1;CHECK(!shadows()&&!visiblePart(a,INK_HEAD));ghost=printingScore=0;
        SelectObject(dc,prior);DeleteObject(surface);DeleteDC(dc);ReleaseDC(win,screen);dc=old;
    }
    for(int i=0;i<2;i++){
        showHidden=i;InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        CHECK(!ghost&&!tapeCount&&markVisible[0]);
    }
    CHECK(GetTempFileNameW(folder,L"urs",0,path)&&saveProject(path)&&openProject(path)&&DeleteFileW(path));
    CHECK(nmarks==1&&marks->kind==TAPE&&!covers(marks,picked)&&marks->delta[1].x==210&&a->hidden&&a->beamHidden&&a->weightOverride==6);
    for(int i=0;i<3;i++){
        int formats[]={OUT_PDF,OUT_SVG,OUT_EPS};
        CHECK(GetTempFileNameW(folder,L"urs",0,path)&&exportScore(path,formats[i],1)&&DeleteFileW(path));
    }
    for(int step=0;step<24;step++){
        SendMessageA(win,WM_VSCROLL,(step&1)?SB_TOP:SB_BOTTOM,(LPARAM)paletteScroll);
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        for(int i=4;i<COUNT_OF(buttons);i++)if(buttons[i].visible){
            char expected[64],actual[64];paletteLabel(expected,buttons+i);
            GetWindowTextA(buttons[i].control,actual,64);CHECK(!lstrcmpA(expected,actual));
        }
    }
    return testDisplayStaff(win);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
    /* The CRT-free entry receives the full command line. Accept a
       quoted final switch and whitespace appended by a launcher. */
    int len=lstrlenA(cmd);
    while(len&&(cmd[len-1]==' '||cmd[len-1]=='\t'))len--;
    int quoted=len&&cmd[len-1]=='"';
    int at=len-quoted-6;
    if(at>=0&&(!quoted||(at&&cmd[at-1]=='"'))){
        int start=at-quoted;
        unattended=(!start||cmd[start-1]==' '||cmd[start-1]=='\t');
        for(int i=0;i<6;i++)if(cmd[at+i]!="--test"[i])unattended=0;
    }
    if(unattended)SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);
    testStep(__LINE__);
    WNDCLASSA wc={0};MSG m;
    wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName="UrsusInput";
    initTools();wc.hIcon=appIcon;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.style=CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS;
    if(!RegisterClassA(&wc))return 1;
    testStep(__LINE__);settings();zoom=style.zoom;testStep(__LINE__);
    ui=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
    if(!loadMusic()){
        if(!unattended)MessageBoxA(NULL,"Install EB-Vivace, Finale Maestro, Bravura or Leland, then reopen Ursus.","Music font required",MB_ICONERROR);
        return 3;
    }
    testStep(__LINE__);cfg=initial;reset();
    HWND win=CreateWindowA(wc.lpszClassName,"Ursus - Setup",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,min(1210,GetSystemMetrics(SM_CXSCREEN)),min(770,GetSystemMetrics(SM_CYSCREEN)-44),NULL,menus(),inst,NULL);
    if(!win)return 2;
    RECT r;GetClientRect(win,&r);
    consoleFont=interfaceFont(13,400,"Courier New",0);
    entry=CreateWindowExA(0,"EDIT","",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,1,1,win,NULL,inst,NULL);
    cmdLog=CreateWindowExA(WS_EX_CLIENTEDGE,"LISTBOX","",WS_CHILD|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_HSCROLL|LBS_HASSTRINGS,0,0,1,1,win,NULL,inst,NULL);
    hbar=CreateWindowA("SCROLLBAR","",WS_CHILD|SBS_HORZ,0,0,1,1,win,NULL,inst,NULL);
    vbar=CreateWindowA("SCROLLBAR","",WS_CHILD|SBS_VERT,0,0,1,1,win,NULL,inst,NULL);
    if(!entry||!cmdLog||!hbar||!vbar||!createControls(win,inst)||!createInspector(win,inst))return 4;
    HICON small=(HICON)LoadImageA(inst,MAKEINTRESOURCEA(1),IMAGE_ICON,16,16,0);
    if(!small)small=loadCustom("Application",16);
    if(small)SendMessageA(win,WM_SETICON,ICON_SMALL,(LPARAM)small);
    SendMessageA(entry,WM_SETFONT,(WPARAM)consoleFont,TRUE);
    SendMessageA(cmdLog,WM_SETFONT,(WPARAM)consoleFont,TRUE);
    arrangeConsole(win,r.right,r.bottom);
    SendMessageA(entry,EM_SETLIMITTEXT,240,0);
    if(unattended)return test(win);
    ShowWindow(win,show);beginSetup(win);UpdateWindow(win);
    if(IsWindowVisible(win)&&!IsIconic(win))showSplash(win,1);
    while(GetMessageA(&m,NULL,0,0)>0){
        if(splash&&(m.message==WM_KEYDOWN||m.message==WM_SYSKEYDOWN||m.message==WM_LBUTTONDOWN||m.message==WM_NCLBUTTONDOWN)){
            int consume=m.hwnd==splash||(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE);
            DestroyWindow(splash);
            if(consume)continue;
        }
        if(m.message==WM_KEYDOWN&&inspectorWidth&&m.wParam==VK_F6&&GetKeyState(VK_CONTROL)<0){
            closeCell(win,1);SendMessageA(win,WM_KEYDOWN,VK_F6,0);continue;
        }
        if(m.hwnd==cellText||m.hwnd==cellChoice||m.hwnd==staffList){
            if(m.message==WM_KEYDOWN&&(m.wParam==VK_ESCAPE||m.wParam==VK_RETURN||m.wParam==VK_TAB)){
                closeCell(win,m.wParam!=VK_ESCAPE);
                gridFocus=m.wParam!=VK_ESCAPE;
                SetFocus(setup&&!gridFocus?entry:win);InvalidateRect(win,NULL,FALSE);continue;
            }
            TranslateMessage(&m);DispatchMessageA(&m);continue;
        }
        toolHover(win,&m);
        if(keyMonitor&&(m.message==WM_KEYDOWN||m.message==WM_SYSKEYDOWN)&&m.wParam!=VK_CONTROL&&m.wParam!=VK_SHIFT&&m.wParam!=VK_MENU){
            wsprintfA(keyReport,"KBD  VK=%02X  Ctrl=%d  L=%d R=%d  Shift=%d Alt=%d  Focus=%s",(unsigned)m.wParam,
                GetKeyState(VK_CONTROL)<0,GetKeyState(VK_LCONTROL)<0,GetKeyState(VK_RCONTROL)<0,
                GetKeyState(VK_SHIFT)<0,GetKeyState(VK_MENU)<0,m.hwnd==entry?"command":m.hwnd==win?"score":"control");
            OutputDebugStringA(keyReport);InvalidateRect(win,NULL,FALSE);
        }
        if(m.message==WM_KEYDOWN&&m.wParam==VK_F1){
            if(!(m.lParam&(1L<<30)))commandGuide(win);
            continue;
        }
        if(m.message==WM_KEYDOWN&&m.wParam==VK_F12){if(!(m.lParam&(1L<<30)))toggleLog(win);continue;}
        if(m.hwnd==cmdLog&&m.message==WM_KEYDOWN){
            if(m.wParam==VK_ESCAPE){toggleLog(win);continue;}
            if(m.wParam==VK_RETURN){SendMessageA(win,WM_COMMAND,MAKEWPARAM(0,LBN_DBLCLK),(LPARAM)cmdLog);continue;}
        }
        if(m.hwnd!=cmdLog&&m.hwnd!=sliceList&&(m.message==WM_MOUSEWHEEL||m.message==WM_MOUSEHWHEEL)){
            SendMessageA(win,m.message,m.wParam,m.lParam);continue;
        }
        if(m.hwnd==entry&&m.message==WM_KEYDOWN){
            if((m.wParam=='O'||m.wParam=='S'||m.wParam=='N')&&GetKeyState(VK_CONTROL)<0){
                SendMessageA(win,WM_KEYDOWN,m.wParam,m.lParam);continue;
            }
            if(m.wParam==VK_UP||m.wParam==VK_DOWN){historyStep(m.wParam==VK_UP);continue;}
            if(m.wParam==VK_RETURN){submit(win);continue;}
            if(m.wParam==VK_ESCAPE){
                recall=-1;
                if(!setup|| (stage==COMMAND&&GetWindowTextLengthA(entry))){SetWindowTextA(entry,"");if(!setup)SetFocus(win);}
                else if(stage==COMMAND)finishSetup(win,0);
                else beginSetup(win);
                continue;
            }
            if((m.wParam>=VK_F1&&m.wParam<=VK_F5)||m.wParam==VK_F11||m.wParam==VK_F8||m.wParam==VK_PRIOR||m.wParam==VK_NEXT){
                SendMessageA(win,WM_KEYDOWN,m.wParam,0);continue;
            }
        }
        if(m.hwnd==entry)TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}


















