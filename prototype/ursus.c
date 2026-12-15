#define WIN32_LEAN_AND_MEAN
#include <windows.h>
/* No CRT startup or runtime dependency. */
void *memcpy(void *dst,const void *src,unsigned n){
    volatile char *d=dst;const char *b=src;while(n--)*d++=*b++;return dst;
}
void *memset(void *dst,int v,unsigned n){
    volatile char *d=dst;while(n--)*d++=(char)v;return dst;
}
#include "model.h"
#include "layout.h"
#include "marks.h"
#include "setup.h"
#include "project.h"
static HDC dc;
static int zoom=10;
static int paintOK,systemX,panX,panMax;
static HFONT ui;
#define INK RGB(0,0,0)
#define TEAL RGB(0,65,160)
#define DIM RGB(90,90,90)
#define RED RGB(199,55,40)
#define PAPER RGB(255,255,255)
static void box(int x,int y,int w,int h,COLORREF color){
    RECT r={x,y,x+w,y+h};
    HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);
}
static void label(int x,int y,HFONT font,COLORREF c,const char *str){
    SelectObject(dc,font);SetTextColor(dc,c);TextOutA(dc,x,y,str,lstrlenA(str));
}
#include "accidental_edit.h"
#include "smufl.h"
#include "rich.h"
#include "mark_draw.h"
#include "house_dialog.h"
static void digits(int x,int y,int n){
    int width=advance(0xe080+n%10);
    if(n<10){centered(x,y,0xe080+n,INK);return;}
    int first=advance(0xe081);
    x-=(first+width)/2;
    glyph(x,y,0xe081,INK);glyph(x+first,y,0xe080+n%10,INK);
}
static int keyOffset(int n){return cfg.keySig<0?(102*n+5)/10:12*n;}
static int keyWidth(void){return keyOffset(max(cfg.keySig,-cfg.keySig));}
static int hitY[STAVES];
static void smallClef(int x,int y,int bass){
    HFONT old=music;
    music=CreateFontA(-MulDiv(40,style.small,100),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    glyph(x,y+(bass?-10:10),bass?0xe062:0xe050,INK);
    SelectObject(dc,old);DeleteObject(music);music=old;
}
static void drawStaff(int a,int x,int y,int right){
    hitY[a]=MulDiv(y,zoom,10);
    int state=SaveDC(dc);
    SetWindowExtEx(dc,10*style.reference,10*style.reference,NULL);
    SetViewportExtEx(dc,zoom*staffSpace(a),zoom*staffSpace(a),NULL);
    SetViewportOrgEx(dc,0,hitY[a],NULL);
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
    if(anchor>=0&&!setup&&s.staff==a){
        int l=staffX(a,min(anchor,s.t)),r=staffX(a,max(anchor,s.t));
        box(l-9,-20,r-l+18,41,RGB(195,220,255));
    }
    char name[2]={(char)('A'+a),0};
    label(6,y-9,ui,!setup&&s.staff==a?TEAL:DIM,name);
    for(int i=-2;i<=2;i++)box(x,y+i*10,right-x,1,INK);
    for(int i=1;i<cfg.bars;i++)box(local(a,lines[a][i]),y-20,1,41,INK);
    box(right,y-20,2,41,INK);
    int bass=cfg.bass[a];
    glyph(x+10,y+(bass?-10:10),bass?0xe062:0xe050,INK);
    static const int sharp[]={4,1,5,2,-1,3,0},flat[]={0,3,-1,2,-2,1,-3};
    if(!(cfg.change[a][0].hidden&2))for(int i=0;i<max(cfg.keySig,-cfg.keySig);i++){
        int step=(cfg.keySig>0?sharp[i]:flat[i])-2*bass;
        centered(x+50+keyOffset(i),y-5*step,cfg.keySig>0?0xe262:0xe260,INK);
    }
    int meter=x+keyWidth()+64;
    if(cfg.change[a][0].hidden&1){}else if(cfg.common)centered(meter,y,0xe08a,INK);
    else {digits(meter,y-10,cfg.num);digits(meter,y+10,cfg.den);}
    int previousKey=cfg.change[a][0].hidden&2?0:cfg.keySig;
    for(int b=1;b<cfg.bars;b++){
        int left=local(a,lines[a][b])+12;
        Signature q=cfg.change[a][b];
        if(q.key){
            int value=q.key-8,k=value?value:previousKey;
            int low=setup==NEW_SYSTEM?bass:pitchCenter(a,barStart(&cfg,a,b))==22;
            for(int j=0;j<magnitude(k);j++){
                int step=(k>0?sharp[j]:flat[j])-2*low;
                centered(left,y-step*5,!value?0xe261:value>0?0xe262:0xe260,INK);
                left+=12;
            }
            previousKey=value;left+=8;
        }
        if(q.num&&!(q.hidden&1)){
            if(q.common)centered(left+9,y,0xe08a,INK);
            else{digits(left+9,y-10,q.num);digits(left+9,y+10,q.den);}
        }
    }
    int last=tail(a);
    for(int t=0;t<last;){
        Event *e=&s.notes[a][t];
        int px=staffX(a,t);
        graceRun(a,t,px,e);
        if(e->clef)smallClef(px-graceWidth(e)-36,y,e->clef==2);
        if(e->dur){
            HFONT original=music;if(e->cue)music=sizedFont(cuePercent*100);
            if(e->beamEnd&&beamable(a,t,e->beamEnd))startBeam(a,t,y);
            if(e->actual&&!e->index){
                int lastTime=t+tupletTime(e->actual-1,e->written,e->actual,e->normal);
                if(lastTime<endOf(a)){
                    int l=px-6,r=staffX(a,lastTime)+6,m=(l+r)/2;
                    int top=-67;
                    for(int j=0;j<e->actual;j++){
                        Event *v=&s.notes[a][t+tupletTime(j,e->written,e->actual,e->normal)];
                        for(int h=0;h<v->n;h++)top=min(top,(pitchCenter(a,t)-v->p[h])*5-52);
                    }
                    if(e->beamEnd==lastTime&&beamLast==lastTime)top=midY+MulDiv(base+slopeAt(m),1,2)+(beamUp?-14:14);
                    int tupletDC=SaveDC(dc);
                    POINT point={4*x+snapUnit(4*(m-x),10),snapUnit(4*top,10)};
                    ScaleWindowExtEx(dc,4,1,4,1,NULL);LPtoDP(dc,&point,1);
                    RestoreDC(dc,tupletDC);tupletDC=SaveDC(dc);
                    SetViewportOrgEx(dc,point.x,point.y,NULL);
                    l-=m;r-=m;m=top=0;
                    if(e->beamEnd!=lastTime){
                        box(l,top,1,6,INK);box(r,top,1,6,INK);
                        box(l,top,max(1,m-l-7),1,INK);box(m+7,top,max(1,r-m-7),1,INK);
                    }
                    centered(m,top,0xe880+e->actual,INK);
                    RestoreDC(dc,tupletDC);
                }
            }
            event(a,t,px,y,e,x);
            if(e->cue){SelectObject(dc,original);DeleteObject(music);music=original;}
            t+=e->dur;}
        else{
            t+=capacity(a,t);
        }
    }
    if(!setup&&last<endOf(a))graceRun(a,last,staffX(a,last),&s.notes[a][last]);
    if(!setup)renderMarks(a,x);
    if(!setup&&s.preview&&noteFocus&&a==s.staff){
        box(staffX(a,s.t)-9,-20,2,41,TEAL);
        box(staffX(a,s.t)-12,(center(a)-s.pitch)*5-1,5,2,TEAL);
    }
    if(!setup&&!s.preview&&a==s.staff){
        int px=staffX(a,s.t),z=y+5*(center(a)-s.pitch);
        if(s.t==last&&s.notes[a][s.t].clef)smallClef(px-graceWidth(&s.notes[a][s.t])-36,y,s.notes[a][s.t].clef==2);
        box(px-11,y-66,2,132,TEAL);
        for(int i=0;i<7;i++)box(px-10+i,z-6+i,1,13-2*i,TEAL);
        if(s.pendingSign)centered(px-21,z,s.pendingSign,TEAL);
        if(s.rest)label(px-4,z-10,ui,TEAL,"R");
        else if(!s.notes[a][s.t].dur){
            int w=advance(0xe0a4);
            for(int j=30;j<=magnitude(z-y);j+=10)
                box(px-w/2-4,y+(z>y?j:-j),w+8,1,RGB(150,165,185));
            centered(px,z,0xe0a4,RGB(150,165,185));
        }
    }
    RestoreDC(dc,state);
}
#include "workspace.h"
static int viewSpan,panning,startPan,startScroll;
static POINT panOrigin;
static void zoomAt(HWND win,int target,int x,int y){
    RECT r;GetClientRect(win,&r);
    y-=TOPBAR;
    int next=max(5,min(48,target));
    int oldTop=max(104,(MulDiv(r.bottom-48-TOPBAR,10,zoom)-viewSpan)/2);
    int newTop=max(104,(MulDiv(r.bottom-48-TOPBAR,10,next)-viewSpan)/2);
    panX+=MulDiv(x,10,zoom)-MulDiv(x,10,next);
    scrollY+=MulDiv(y,10,zoom)-MulDiv(y,10,next)+newTop-oldTop;
    follow=0;zoom=next;InvalidateRect(win,NULL,FALSE);
}
static void scoreView(int w,int h){
    signCount=0;
    hitCount=0;ZeroMemory(markVisible,sizeof markVisible);
    char pos[32],status[128];
    int screenW=w,screenH=h;
    int state=SaveDC(dc);
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,SP(1),SP(1),NULL);
    SetViewportExtEx(dc,zoom,zoom,NULL);
    w=MulDiv(w-DOCK,SP(1),zoom);
    h=MulDiv(h-48-TOPBAR,SP(1),zoom)+48;
    int posY[STAVES]={0},depth[STAVES]={0},offset[GROUPS];
    int plate=s.preview&&setup!=NEW_SYSTEM;
    int autoStep=plate?SP(21.2):max(142,min(212,(h-48)/cfg.count));
    for(int a=1;a<cfg.count;a++){
        int gap=cfg.gaps[a-1]?cfg.gaps[a-1]:cfg.gap;
        posY[a]=posY[a-1]+scaled(a-1,20)+scaled(a,20)+(gap?gap:autoStep-40);
    }
    int span=posY[cfg.count-1],room=h-48;
    viewSpan=span;scrollMax=max(0,span+208-room);
    scrollY=max(0,min(scrollY,scrollMax));
    if(follow&&!setup){
        int at=posY[s.staff];
        if(at<scrollY)scrollY=at;
        if(at+208>room+scrollY)scrollY=at+208-room;
        follow=0;
    }
    int first=max(104,(room-span)/2)-scrollY;
    for(int a=0;a<cfg.count;a++)posY[a]+=first+MulDiv(TOPBAR,10,zoom);
    int gutter=46;
    for(int i=0;i<cfg.group;i++){
        Group g=cfg.layers[i];
        int inset=0;
        for(int a=g.top;a<=g.bottom;a++)inset=max(inset,depth[a]);
        offset[i]=inset;

        int thickness=g.kind==1?style.brace+1:20-style.hook;
        for(int a=g.top;a<=g.bottom;a++)depth[a]=inset+thickness;
        gutter=max(gutter,depth[g.top]+24);
    }
    int x=gutter+cfg.left,right=(plate?gutter+plateWidth():w-SP(4.8))-cfg.right;
    int l=0,r=0;
    for(int a=0;a<cfg.count;a++){
        l=max(l,cfg.leftInset[a]);r=max(r,cfg.rightInset[a]);
    }
    int headWidth=0;
    for(int i=0;i<cfg.count;i++)headWidth=max(headWidth,scaled(i,keyWidth()+100));
    int minimum=x+headWidth+14+(l+r)+cfg.bars*62;
    minimum=plate?right:max(minimum,right);
    layout(x+headWidth,minimum-14);
    if(!plate)minimum+=overflow;
    panMax=max(0,minimum+overflow+cfg.right+SP(4.8)-w);panX=min(panMax,max(0,panX));
    right=minimum-panX;x-=panX;systemX=MulDiv(x,zoom,SP(1));
    layout(x+headWidth,right-14);
    box(0,0,w+2,h,PAPER);
    if(plate){
        box(x-cfg.left-SP(0.2),0,1,h+100,RGB(207,207,207));
        box(right+cfg.right+SP(0.2),0,1,h+100,RGB(207,207,207));
    }
    if(cfg.line)box(x,posY[0]-scaled(0,20),2,span+scaled(0,20)+scaled(cfg.count-1,20)+1,INK);
    for(int i=0;i<cfg.group;i++){
        Group g=cfg.layers[i];
        int top=posY[g.top]-scaled(g.top,20),bottom=posY[g.bottom]+scaled(g.bottom,20),edge=x-offset[i];
        if(bottom<0||top>h+100)continue;
        if(g.kind==1)drawBrace(edge-1,bottom,bottom-top);
        else{
            edge+=style.hook;
            box(edge-18,top-2,5,bottom-top+5,INK);
            glyph(edge-18,top-2,0xe003,INK);
            glyph(edge-18,bottom+2,0xe004,INK);
        }
    }
    for(int a=0;a<cfg.count;a++)if(posY[a]>-110&&posY[a]<room+110+MulDiv(TOPBAR,10,zoom))
        drawStaff(a,x+cfg.leftInset[a],posY[a],right-cfg.rightInset[a]);
    for(int a=0;a+1<cfg.count;a++)if(cfg.join[a]){
        int y=posY[a]+scaled(a,20),length=posY[a+1]-scaled(a+1,20)-y;
        for(int b=1;b<cfg.bars;b++)if(lines[a][b]==lines[a+1][b])box(lines[a][b],y,1,length,INK);
        int end=right-cfg.rightInset[a];
        if(cfg.rightInset[a]==cfg.rightInset[a+1])box(end,y,2,length,INK);
    }
    RestoreDC(dc,state);drawGuides(screenW,screenH-48);handles();markHandles();signHandles(screenW-DOCK,screenH-48);w=screenW;h=screenH;
    RECT bar={0,h-48,w,h};
    FillRect(dc,&bar,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&bar,EDGE_ETCHED,BF_TOP);
    if(setup){
        label(8,h-40,ui,GetSysColor(COLOR_BTNTEXT),prompt);
        wsprintfA(status,"%d staves    %d bars    %d/%d    Margins %d.%d, %d.%d sp    Key %d",
            cfg.count,cfg.bars,cfg.num,cfg.den,cfg.left/10,cfg.left%10,cfg.right/10,cfg.right%10,cfg.keySig);
        if(cfg.group&&cfg.layers[cfg.group-1].kind==1){
            const char *sizes[]={"small","regular","large","largest"};
            Group g=cfg.layers[cfg.group-1];
            int span=posY[g.bottom]-posY[g.top]+scaled(g.top,20)+scaled(g.bottom,20);
            wsprintfA(status+lstrlenA(status),"    %d.%d sp %s",span/10,span%10,
                alternateBraces?sizes[braceSize(span)]:"standard");
        }
        if(w>960)wsprintfA(status+lstrlenA(status),"   %d.%03d mm/sp",style.reference/1000,style.reference%1000);
        label(330,h-40,ui,GetSysColor(COLOR_BTNTEXT),status);
        label(8,h-19,ui,*feedback?RED:GetSysColor(COLOR_BTNTEXT),
            !*feedback&&setup==ENGRAVE_LAYOUT?"GAP A 12     EDGE B 2 4     BRK A B BRACKET     DONE   Apply and respace     Esc   Cancel":
            *feedback?feedback:"SYS   SBL   CLF   KSG   TSG   BRK   BAR   GAP   EDGE   BLC   PLT    INP   Apply      Esc   Cancel      F1   Help");
        return;
    }
    address(pos);
    wsprintfA(status,"%s    %s    %c%d    %s",s.preview?"Engrave":"Input",pos,
              "CDEFGAB"[s.pitch%7],s.pitch/7,s.chord?"Chord":s.rest?"Rest":"");
    if(graceMode)lstrcatA(status,graceMode==2?"  Slashed grace":"  Grace");
    if(cueMode)lstrcatA(status,"  Cue");
    if(s.pendingSign){
        static const char *signs[]={"Flat","Natural","Sharp","Double sharp","Double flat"};
        lstrcatA(status,"  ");lstrcatA(status,signs[s.pendingSign-0xe260]);
    }
    COLORREF text=GetSysColor(COLOR_BTNTEXT);
    if(tupletN)wsprintfA(status+lstrlenA(status),"  %d:%d",tupletN,tupletD);
    if(s.dots)lstrcatA(status,&"...."[4-s.dots]);
    label(10,h-42,ui,text,"Command");
    label(324,h-42,ui,text,status);
    char plateLabel[60];
    int physical=MulDiv(plateWidth(),style.reference,1000);
    wsprintfA(plateLabel,"%d.%d sp  /  %d.%d mm%s",plateWidth()/10,plateWidth()%10,physical/10,physical%10,overflow?"  Overfull":"");
    label(w<750?482:530,h-42,ui,text,plate?plateLabel:s.aligned?"Lineup + Justify":"Independent staves");
    if(w>860){
        char sizeText[80];int um=staffSpace(s.staff);
        wsprintfA(sizeText,"%s   %d.%03d mm/sp",face,um/1000,um%1000);
        label(w-186,h-42,ui,text,sizeText);
    }
    label(10,h-22,ui,text,*notice?notice:"F5   Setup / layout      F1   Keyboard help");
}
static const char *actions[]={"BEM","UNB","SU","SD","SO","CLF TR","CLF BA","CLF NONE"};
static int rangeDrag,rangeX;
static int pickNote(int x,int y,int extend,int confirm){
    int staff=-1,distance=100000;
    for(int a=0;a<cfg.count;a++)if(magnitude(hitY[a]-y)<distance){
        staff=a;distance=magnitude(hitY[a]-y);
    }
    if(staff<0||distance>zoom*8)return 0;
    int best=-1;distance=zoom*3;
    for(int i=0;i<endOf(staff);i++)if(s.notes[staff][i].dur){
        int d=magnitude(x-MulDiv(xpos[staff][i],zoom,10));
        if(d<distance){best=i;distance=d;}
    }
    if(best<0)return 0;
    if(staff!=s.staff&&selecting){notice="Choose an endpoint on the same staff.";return 0;}
    if(staff!=s.staff||(!extend&&!selecting))cancelSpan();
    else if(extend&&anchor<0)anchor=rangeStart(s.staff,s.t);
    s.staff=staff;s.t=best;
    Event *e=&s.notes[staff][best];
    if(e->n){
        int bestDistance=100000;
        for(int j=0;j<e->n;j++){
            int d=magnitude(y-hitY[staff]-MulDiv(scaled(staff,(center(staff)-e->p[j])*5),zoom,10));
            if(d<bestDistance){bestDistance=d;s.pitch=e->p[j];}
        }
    }
    s.chord=s.rest=s.pendingSign=s.dots=0;
    if(confirm&&selecting)finishRange();
    return 1;
}
static HMENU gridMenu,arts,dyn,edit,range,curves;
static const int grids[]={40,20,10,5,0};
static const char *markActions[]={"CRE","DIM","ACC","STA","TEN","STI","MAR","FER","TR","TURN","MOR","INV",
    "DYN ppp","DYN pp","DYN p","DYN mp","DYN mf","DYN f","DYN ff","DYN fff","DYN sfz","DYN fp"};
static HMENU menus(void){
    HMENU menu=CreateMenu(),file=CreatePopupMenu();edit=CreatePopupMenu();
    AppendMenuA(file,MF_STRING,510,"&Open project...\tCtrl+O");
    AppendMenuA(file,MF_STRING,511,"&Save project as...\tCtrl+S");
    AppendMenuA(file,MF_STRING,512,"&New draft\tCtrl+N");
    AppendMenuA(file,MF_STRING,VK_F10,"&Mary Had a Little Lamb\tF10");
    AppendMenuA(file,MF_SEPARATOR,0,NULL);
    AppendMenuA(file,MF_STRING,513,"&House Style...\tHST");
    AppendMenuA(file,MF_SEPARATOR,0,NULL);
    AppendMenuA(file,MF_STRING,500,"E&xit");
    AppendMenuA(edit,MF_STRING,UNDO_EDIT,"&Undo\tCtrl+Z");
    AppendMenuA(edit,MF_STRING,REDO_EDIT,"&Redo\tCtrl+Shift+Z");
    AppendMenuA(edit,MF_STRING,VK_BACK,"Delete &previous\tBackspace");
    AppendMenuA(edit,MF_STRING,VK_DELETE,"&Delete event\tDel");
    AppendMenuA(edit,MF_STRING,VK_TAB,"Toggle &chord mode\tTab");
    AppendMenuA(edit,MF_STRING,501,"&Repeat\tShift+R");
    AppendMenuA(edit,MF_STRING,VK_SPACE,"&Space (Lineup and Justify)\tSpace");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)file,"&File");
    HMENU nav=CreatePopupMenu();
    AppendMenuA(nav,MF_STRING,VK_F2,"&Setup\tF2");
    AppendMenuA(nav,MF_STRING,VK_F3,"&Input\tF3");
    AppendMenuA(nav,MF_STRING,VK_F4,"&Engrave\tF4");
    AppendMenuA(nav,MF_SEPARATOR,0,NULL);
    AppendMenuA(nav,MF_STRING|MF_CHECKED,VK_F8,"Tool &palette\tF8");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)nav,"&Workspace");
    HMENU tools=CreatePopupMenu();
    AppendMenuA(tools,MF_STRING,VK_F5,"&Edit current system / layout\tF5");
    for(int i=0;i<16;i++)if(i!=7&&i!=10)AppendMenuA(tools,MF_STRING,600+i,findButton(600+i)->caption);
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)tools,"&System");
    AppendMenuA(edit,MF_SEPARATOR,0,NULL);
    const char *names[]={"Beam (BEM)\tShift+B","Remove beam (UNB)","Stem up (SU)","Stem down (SD)",
        "Default stem (SO)","Treble change","Bass change","Remove clef change"};
    for(int i=0;i<8;i++)AppendMenuA(edit,MF_STRING,700+i,names[i]);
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
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)range,"&Range");
    curves=CreatePopupMenu();
    AppendMenuA(curves,MF_STRING,720,"&Slur (SLR)\tShift+S");
    AppendMenuA(curves,MF_STRING,721,"&Flat slur (FSL)");
    AppendMenuA(curves,MF_STRING,722,"&Tie (TIE)");
    AppendMenuA(curves,MF_STRING,730,"Crescendo (CRE)");
    AppendMenuA(curves,MF_STRING,731,"Diminuendo (DIM)");
    arts=CreatePopupMenu();dyn=CreatePopupMenu();
    const char *artNames[]={"Accent","Staccato","Tenuto","Staccatissimo","Marcato","Fermata","Trill","Turn","Mordent","Inverted turn"};
    for(int i=2;i<12;i++)AppendMenuA(arts,MF_STRING,730+i,artNames[i-2]);
    for(int i=12;i<22;i++)AppendMenuA(dyn,MF_STRING,730+i,markActions[i]+4);
    AppendMenuA(curves,MF_POPUP,(UINT_PTR)arts,"Articulations and ornaments");
    AppendMenuA(curves,MF_POPUP,(UINT_PTR)dyn,"Dynamics");
    AppendMenuA(curves,MF_STRING,724,"Text / edit text... (TXT)");
    AppendMenuA(curves,MF_STRING,725,"Delete selected mark (DEL)");
    AppendMenuA(curves,MF_SEPARATOR,0,NULL);
    AppendMenuA(curves,MF_STRING,723,"F&lip object (FLP)\tX");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)curves,"&Marks");
    gridMenu=CreatePopupMenu();
    const char *sizes[]={"1 sp","0.5 sp","0.25 sp","0.125 sp","Off"};
    for(int i=0;i<5;i++)AppendMenuA(gridMenu,MF_STRING,760+i,sizes[i]);
    CheckMenuRadioItem(gridMenu,760,764,762,MF_BYCOMMAND);
    AppendMenuA(gridMenu,MF_SEPARATOR,0,NULL);
    AppendMenuA(gridMenu,MF_STRING|MF_CHECKED,765,"Red crosshairs");
    AppendMenuA(menu,MF_POPUP,(UINT_PTR)gridMenu,"&Grid");

    AppendMenuA(menu,MF_STRING,VK_F1,"&Help (F1)");
    return menu;
}
static void invokeTool(HWND win,int id){
    if(id<0)return;
    if(setup&&id>=800&&id<=801){SetFocus(entry);if(id==800)SendMessageA(entry,EM_UNDO,0,0);return;}
    if(setup==ENGRAVE_LAYOUT&&(id<500||id>=700)){
        finishSetup(win,1);if(setup)return;
    }
    if(id==811||id==812){
        POINT pt;GetCursorPos(&pt);
        int choice=TrackPopupMenu(id==811?dyn:arts,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,NULL);
        if(choice)SendMessageA(win,WM_COMMAND,choice,0);
    }else if(id==810){
        SetWindowTextA(entry,"TUP 3:2");SetFocus(entry);SendMessageA(entry,EM_SETSEL,4,-1);
    }else{
        if(!setup)SetFocus(win);
        SendMessageA(win,WM_COMMAND,id,0);
    }
}
static LRESULT CALLBACK proc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    RECT client;GetClientRect(win,&client);
    switch(msg){
    case WM_INITMENU:
        EnableMenuItem((HMENU)wp,3,MF_BYPOSITION|(setup?MF_GRAYED:MF_ENABLED));
        EnableMenuItem((HMENU)wp,4,MF_BYPOSITION|(setup?MF_GRAYED:MF_ENABLED));
        EnableMenuItem((HMENU)wp,5,MF_BYPOSITION|(setup?MF_GRAYED:MF_ENABLED));
        EnableMenuItem((HMENU)wp,6,MF_BYPOSITION|(workspace()==4?MF_ENABLED:MF_GRAYED));
        EnableMenuItem(edit,VK_TAB,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(edit,501,s.preview?MF_GRAYED:MF_ENABLED);
        for(int i=705;i<=707;i++)EnableMenuItem(edit,i,s.preview?MF_GRAYED:MF_ENABLED);
        EnableMenuItem(range,770,s.preview?MF_GRAYED:MF_ENABLED);
        return 0;
    case WM_SYSCOLORCHANGE:
        if(entry)updateImages(win);InvalidateRect(win,NULL,FALSE);return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize.x=690;
        ((MINMAXINFO*)lp)->ptMinTrackSize.y=440;return 0;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:{
        int mx=(short)LOWORD(lp),my=(short)HIWORD(lp);
        if(mx>=client.right-DOCK||my<TOPBAR||my>=client.bottom-48)return 0;
        if(!setup){
            SetFocus(win);
            int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
            signStaff=-1;
            if(!selecting&&!(wp&MK_SHIFT)&&hitSign(x,y)){SetCapture(win);}
            else if(!selecting&&!(wp&MK_SHIFT)&&hitMark(x,y)){
                if(msg==WM_LBUTTONDBLCLK&&marks[selected].kind==WORDS)textDialog(win);
                else if(s.preview){markDrag=1;SetCapture(win);}
            }
            else if(!selecting&&!(wp&MK_SHIFT)&&s.preview&&hitBeam(x,y)){
                selected=-1;noteFocus=0;dragging=1;SetCapture(win);
            }else{
                selected=editA=-1;noteFocus=s.preview;
                if(pickNote(x,y,wp&MK_SHIFT,msg==WM_LBUTTONDBLCLK)&&msg==WM_LBUTTONDOWN){
                    rangeDrag=1;rangeX=x;SetCapture(win);
                }
            }
            InvalidateRect(win,NULL,FALSE);
        }
        return 0;
    }
    case WM_MBUTTONDOWN:
        if(!setup&&s.preview&&!dragging&&!markDrag&&!signDragging){
            SetFocus(win);SetCapture(win);panning=1;follow=0;
            panOrigin=(POINT){(short)LOWORD(lp),(short)HIWORD(lp)};
            startPan=panX;startScroll=scrollY;
        }
        return 0;
    case WM_MBUTTONUP:
        if(panning){panning=0;ReleaseCapture();}
        return 0;
    case WM_MOUSEMOVE:
        if(signDragging&&signStaff>=0){
            signPreview=limitSign(signOrigin+dragDelta(signStaff,(short)LOWORD(lp)-signStart));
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
            adjustBeam(originL,originR,MulDiv(dragDelta(editA,(short)HIWORD(lp)-originY),1,2));
            InvalidateRect(win,NULL,FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if(signDragging&&signStaff>=0){
            signDragging=0;
            storeSign(signOrigin+dragDelta(signStaff,(short)LOWORD(lp)-signStart));
            ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(dragging&&s.preview&&editA>=0){
            adjustBeam(originL,originR,MulDiv(dragDelta(editA,(short)HIWORD(lp)-originY),1,2));
            dragging=0;commitBeamPosition();ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(markDrag&&selected>=0){
            marks[selected]=mouseMark;
            moveOnGrid(dragUnits(mouseMark.a,(short)LOWORD(lp)-mouseStart.x),
                dragUnits(mouseMark.a,(short)HIWORD(lp)-mouseStart.y),wp&MK_SHIFT);
            beforeMark=marks[selected];InvalidateRect(win,NULL,FALSE);
        }
        if(dragging||markDrag||rangeDrag)ReleaseCapture();
        markDrag=dragging=0;return 0;
    case WM_CAPTURECHANGED:
        if(signDragging){signDragging=0;InvalidateRect(win,NULL,FALSE);}
        if(dragging){editL=originL;editR=originR;InvalidateRect(win,NULL,FALSE);}
        rangeDrag=panning=markDrag=dragging=0;return 0;
    case WM_MOUSEWHEEL:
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
            zoom=max(8,min(20,zoom+GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA));
            follow=1;InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(LOWORD(wp)&MK_SHIFT)panX-=GET_WHEEL_DELTA_WPARAM(wp)*80/WHEEL_DELTA;
        else scrollY-=GET_WHEEL_DELTA_WPARAM(wp)*80/WHEEL_DELTA;follow=0;
        InvalidateRect(win,NULL,FALSE);return 0;
    case WM_SIZE:
        follow=1;
        if(entry)MoveWindow(entry,144,HIWORD(lp)-46,170,24,TRUE);
        return 0;
    case WM_COMMAND:
        if(!lp&&wp!=UNDO_EDIT&&wp!=REDO_EDIT&&wp!=VK_SPACE&&wp!=VK_F8)signStaff=-1;
        if(lp){
            int id=LOWORD(wp);
            if((HWND)lp==entry&&HIWORD(wp)==EN_CHANGE&&setup)EnableWindow(findButton(800)->control,!!SendMessageA(entry,EM_CANUNDO,0,0));
            if(HIWORD(wp)==BN_CLICKED){
                if(id>=MODE_BASE&&id<MODE_BASE+3)switchWorkspace(win,VK_F2+id-MODE_BASE);
                else if(findButton(id-TOOL_BASE)){
                    SetFocus(setup?entry:win);
                    invokeTool(win,id-TOOL_BASE);
                }
                InvalidateRect(win,NULL,FALSE);
            }
            return 0;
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
        if(wp==724||wp==725||(wp>=730&&wp<752)){
            if(!setup){
                if(wp==724)textDialog(win);
                else if(wp==725)markCommand("DEL","DEL");
                else markCommand(markActions[wp-730],markActions[wp-730]);
                SetFocus(win);InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(wp>=520&&wp<=526){
            static const char *cmds[]={"GRA","GRS","GRA OFF","GRA DEL","CUE","CUE ON","CUE OFF"};
            if(!setup){markCommand(cmds[wp-520],NULL);SetFocus(win);InvalidateRect(win,NULL,FALSE);}
            return 0;
        }
        if(wp==513){houseDialog(win);return 0;}
        if(wp==510||wp==511){projectDialog(win,wp==511);return 0;}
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
                if(s.preview&&batchHistory[slot])restore(wp==REDO_EDIT);
                else key(wp,0);
            }
            InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(wp>=600&&wp<616){
            if(s.preview&&!setup&&wp!=608&&wp!=609&&wp!=612&&wp!=613&&wp!=605&&wp!=611&&wp!=601)switchWorkspace(win,VK_F2);
            if(!setup&&(wp==607||wp==610))return 0;
            editSetup(win);
            SetWindowTextA(entry,commands[wp-600]);submit(win);return 0;
        }
        if(setup&&(wp==501||wp==VK_BACK||wp==VK_TAB||wp==VK_DELETE||wp==VK_SPACE))return 0;
        if(wp==500)return SendMessageA(win,WM_CLOSE,0,0);
        if(wp==501){key('R',1);InvalidateRect(win,NULL,FALSE);return 0;}
        return SendMessageA(win,WM_KEYDOWN,wp,0);
    case WM_SYSKEYDOWN:
        if(wp==VK_F10&&!(lp&(1L<<29)))return SendMessageA(win,WM_KEYDOWN,wp,lp);
        break;
    case WM_SYSKEYUP:
        if(wp==VK_F10)return 0;
        break;
    case WM_KEYDOWN:
        if(signDragging){if(wp==VK_ESCAPE)ReleaseCapture();return 0;}
        if(signKey(wp,GetKeyState(VK_SHIFT)<0)){InvalidateRect(win,NULL,FALSE);return 0;}
        if(wp!=VK_SHIFT&&wp!=VK_CONTROL&&wp!=VK_SPACE&&wp!=VK_F8&&wp!='Z')signStaff=-1;
        if(wp==VK_F8){
            if(!(lp&(1L<<30))){
                showPalette=!showPalette;
                CheckMenuItem(GetSubMenu(GetMenu(win),1),VK_F8,showPalette?MF_CHECKED:MF_UNCHECKED);
                InvalidateRect(win,NULL,FALSE);
            }
            return 0;
        }
        if(dragging&&wp==VK_ESCAPE){editBeamKey(VK_ESCAPE,0);ReleaseCapture();InvalidateRect(win,NULL,FALSE);return 0;}
        if(wp>=VK_F2&&wp<=VK_F4){if(!(lp&(1L<<30)))switchWorkspace(win,wp);return 0;}
        if(wp=='N'&&GetKeyState(VK_CONTROL)<0)return SendMessageA(win,WM_COMMAND,512,0);        if(s.preview&&!setup&&GetKeyState(VK_CONTROL)<0&&
           (wp==VK_ADD||wp==VK_SUBTRACT||wp==VK_OEM_PLUS||wp==VK_OEM_MINUS||wp=='0')){
            RECT r;GetClientRect(win,&r);
            int step=(wp==VK_ADD||wp==VK_OEM_PLUS)?1:-1;
            zoomAt(win,wp=='0'?style.zoom:zoom+step*max(1,zoom/6),(r.right-DOCK)/2,(r.bottom-48+TOPBAR)/2);
            return 0;
        }
        if((wp=='S'||wp=='O')&&GetKeyState(VK_CONTROL)<0){
            if(!(lp&(1L<<30)))projectDialog(win,wp=='S');
            return 0;
        }
        if(!setup){
            int shift=GetKeyState(VK_SHIFT)<0;
            if(s.preview&&shift&&(wp==VK_LEFT||wp==VK_RIGHT)&&selected<0&&editA<0)noteFocus=1;
            if(wp==VK_DELETE&&ranged()){
                applyRange(s.preview?DROP_MARKS:DROP_EVENTS);InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp==VK_ESCAPE&&ranged()){cancelSpan();InvalidateRect(win,NULL,FALSE);return 0;}
            if(wp==VK_F7){
                int start=selected<0?(shift?0:nmarks-1):selected;
                for(int i=1;i<=nmarks;i++){
                    int j=(start+nmarks+(shift?-i:i))%nmarks;
                    if(markVisible[j]){selectMark(j);break;}
                }
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp=='X'){if(!(lp&(1L<<30)))flipObject();InvalidateRect(win,NULL,FALSE);return 0;}
            if(wp==VK_BACK&&GetKeyState(VK_CONTROL)<0){
                if(!s.preview&&s.notes[s.staff][s.t].n>1)key(VK_DELETE,1);
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(wp=='S'&&shift){beginRange(SLUR);InvalidateRect(win,NULL,FALSE);return 0;}
            if(s.preview&&noteFocus&&!shift&&(wp==VK_UP||wp==VK_DOWN)){
                s.pitch=max(center(s.staff)-12,min(center(s.staff)+12,s.pitch+(wp==VK_UP?1:-1)));
                InvalidateRect(win,NULL,FALSE);return 0;
            }
            if(markKey(wp,shift)){InvalidateRect(win,NULL,FALSE);return 0;}
            if(wp==VK_F6&&s.preview){noteFocus=!noteFocus;editA=-1;cancelSpan();InvalidateRect(win,NULL,FALSE);return 0;}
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
        if(!setup&&wp=='Z'&&GetKeyState(VK_CONTROL)<0)
            return SendMessageA(win,WM_COMMAND,GetKeyState(VK_SHIFT)<0?REDO_EDIT:UNDO_EDIT,0);
        if(!setup&&selecting&&wp==VK_RETURN){
            finishRange();InvalidateRect(win,NULL,FALSE);return 0;
        }
        if(!setup&&(wp==VK_OEM_2||wp==VK_DIVIDE||wp=='S'||wp=='I')){
            SetFocus(entry);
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
        if(wp==VK_F5){
            if(!setup)editSetup(win);
            else if(stage==COMMAND&&!GetWindowTextLengthA(entry))finishSetup(win,1);
            else submit(win);
            return 0;
        }

        if(wp==VK_F1&&setup){
            MessageBoxA(win,"F2 Setup    F3 Input    F4 Engrave    F10 Mary    Ctrl+N New\nEnter SYS 2 10 0 or follow the prompts. Up recalls the last command.\n"
            "SYS    Staves, left and right margin in sp\nSBL    Toggle systemic barline\n"
            "CLF    TR or BA for each staff\nKSG    Sharps 1 to 7, flats -1 to -7, none 0\n"
            "TSG    Meter such as 6/8 or COMMON\nBRK    Top, bottom, BRACE or BRACKET\n"
            "GAP A 12    Space below A     GAP 12    All gaps\nEDGE B 2 4    Extra margins on B     EDGE ALL 2 4    System margins\nBRK POP    Remove outermost addition     BRK NONE    Clear groups\nBAR    Number of bars\nRAS A 3 or RAS B 1.5mm    Staff size\nKSC A2 -3    TSC *2 3/4    Changes at bar 2\nPLT 90    Plate width in sp\nBLC A B    Connect barlines    BLC NONE    Clear\nINP    Start input\nEsc    Cancel prompt, then setup",
            "System setup",MB_OK);return 0;
        }

        if(wp==VK_F1){
            MessageBoxA(win,"A-G or Up/Down    Choose pitch\n[ and ]    Change octave\n"
                "1 to 8    Enter 128th through whole note (6 = quarter)\n"
                "0 natural    - flat    = sharp    Esc clears pending sign\nTab    Begin or finish a chord\nR    Rest     Shift+R    Repeat\n"
                "Left/Right    Navigate     Shift+Up/Down    Switch staff\n"
                "Del    Clear event     Shift+Del    Remove chord member\n"
                "Backspace    Delete previous     Ctrl+Z    Undo     Ctrl+Shift+Z    Redo\n. after duration    Add up to four dots     Space    Lineup and Justify\nShift+B    Beam range    UNB    Unbeam    SU SD SO    Stems\nCLF TR or CLF BA    Clef at caret\nSET    Setup     /    Command field     Ctrl+wheel    Zoom\n"
                "Shift+Left/Right or drag notes in either direction    Range menu for bulk edits\nTXT    Mixed fonts    CRE / DIM    Hairpins    DYN mf    Dynamics\n"
                "GRA / GRS    Grace / slashed grace    Esc ends    CUE ON / OFF    Cue entry\nTUP 3:2   Triplet    Ctrl+Up/Down   Edit pitch\nSLR / FSL / TIE    TIE joins all common pitches    X flips    SU / SD / SO    Stems\nTab    Curve handles    Shift    Mirror shoulders    Ctrl+wheel    Zoom    Middle drag    Pan\nF6    Note focus    F7    Next mark    F8    Palette    F9    Accidental\nCtrl+S    Save as    Ctrl+O    Open\nEngrave: Left/Right beam, Tab handle, Up/Down move, Release to apply\nF2 Setup    F3 Input    F4 Engrave    F10 Mary    Ctrl+N New\nF5    Edit system or preview layout     PgUp/PgDn    Scroll",
                "Ursus keyboard commands",MB_OK);return 0;
        }
        if(wp==VK_F10){
            if(lp&(1L<<30))return 0;
            if((hasMusic()||(setup==NEW_SYSTEM&&s.notes[0][0].dur))&&MessageBoxA(win,"Replace the current draft?","Ursus",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
            if(setup)finishSetup(win,0);
            example();
        }else key(wp>=VK_NUMPAD1&&wp<=VK_NUMPAD8?wp-VK_NUMPAD0+'0':wp,GetKeyState(VK_SHIFT)<0);
        InvalidateRect(win,NULL,FALSE);return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps;RECT r;
        syncControls(win,client.right);
        HDC out=BeginPaint(win,&ps);
        GetClientRect(win,&r);
        dc=CreateCompatibleDC(out);
        HBITMAP b=CreateCompatibleBitmap(out,r.right,r.bottom);
        HGDIOBJ old=SelectObject(dc,b);
        SetBkMode(dc,TRANSPARENT);scoreView(r.right,r.bottom);
        paintOK=!glyphErrors && GetPixel(dc,systemX,(r.bottom-48+TOPBAR)/2)==INK && GetPixel(dc,5,60)==PAPER;
        chrome(r.right,r.bottom);
        BitBlt(out,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
        SelectObject(dc,old);DeleteObject(b);DeleteDC(dc);EndPaint(win,&ps);return 0;
    }
    case WM_CLOSE:
        if(setup)finishSetup(win,0);
        if(hasMusic()&&MessageBoxA(win,"Close this draft? Unsaved changes will be lost.","Ursus",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
        DestroyWindow(win);return 0;
    case WM_DESTROY:
        for(int i=0;i<COUNT_OF(buttons);i++)if(buttons[i].stock)DestroyIcon(buttons[i].stock);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcA(win,msg,wp,lp);
}
#define CHECK(c) if(!(c))return __LINE__
static void line(HWND win,const char *cmd){
    SetWindowTextA(entry,cmd);submit(win);
}
static int test(HWND win){
    example();
    Event *a=s.notes[0],*b=s.notes[1];
    CHECK(a[0].p[0]==30&&a[512].p[0]==29&&a[1024].p[0]==28&&a[1536].p[0]==29);
    CHECK(a[2048].n==2&&a[2560].p[1]==30&&a[3072].p[0]==28&&a[3584].n==0&&a[3584].dur==512);
    CHECK(b[0].p[0]==21&&b[1024].p[0]==18&&b[2048].p[0]==21&&b[3072].dur==1024&&tail(1)==END);
    key(VK_UP,1);
    for(int i=0;i<3;i++)key(VK_LEFT,0);
    CHECK(s.t==2560);
    key(VK_DELETE,0);key('7',0);CHECK(!a[2560].dur);
    key('5',0);CHECK(s.t==2816&&capacity(0,2816)==256);
    layout(200,950);CHECK(barX[0]!=barX[1]);
    key(VK_SPACE,0);layout(200,950);CHECK(barX[0]==barX[1]&&xpos[0][3072]==xpos[1][3072]);
    key(VK_F3,0);CHECK(a[2816].dur==256&&!a[2816].n);
    key(VK_ESCAPE,0);CHECK(!a[2816].dur);
    key(UNDO_EDIT,0);key(VK_TAB,0);key('E',0);key('6',0);key('G',0);key('6',0);key(VK_TAB,0);
    CHECK(s.t==3072&&a[2560].n==2&&!s.aligned);
    CHECK(a[2560].p[0]==30&&a[2560].p[1]==32);
    example();key(VK_LEFT,0);key(VK_DELETE,0);key('R',0);key('6',0);key('R',0);key('6',0);
    layout(200,950);CHECK(barX[0]!=barX[1]);
    key(VK_SPACE,0);layout(200,950);CHECK(barX[0]==barX[1]);
    key(VK_F3,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(paintOK);
    CHECK(braceSize(79)==0&&braceSize(80)==1&&braceSize(159)==1&&braceSize(160)==2);
    CHECK(braceSize(239)==2&&braceSize(240)==3&&braceSize(320)==3);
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
    key(VK_ESCAPE,0);CHECK(!s.preview&&tail(2)==0&&tail(1)==4096);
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
    key(VK_ESCAPE,0);editSetup(win);line(win,"TSC A2 2/4");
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
    CHECK(a[512].n==2&&chordShift(a+512,1,1)==1);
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
    nudgeMark(2,3,0);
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
    markKey(VK_ESCAPE,0);CHECK(marks[1].side==-1);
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
    SendMessageA(win,WM_KEYDOWN,VK_F3,0);CHECK(workspace()==2&&a[0].dur);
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
    SendMessageA(findButton('6')->control,BM_CLICK,0,0);CHECK(a[0].dur==512);
    SendMessageA(modes[2],BM_CLICK,0,0);
    CHECK(s.preview&&workspace()==4);
    SendMessageA(modes[0],BM_CLICK,0,0);
    CHECK(workspace()==1&&a[0].dur);switchWorkspace(win,VK_F3);
    reset();SendMessageA(win,WM_KEYDOWN,VK_F10,0);
    CHECK(cfg.count==2&&a[2048].n==2&&workspace()==2);
    CHECK(OLD_ONSET==48);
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
    CHECK(signColumns(a,ca)==3&&signColumns(a+512,cb)==3);
    for(int j=0;j<4;j++)CHECK(ca[j]==cb[3-j]);
    CHECK(ca[0]==1&&ca[3]==1);
    zoom=10;preview();InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(signCount==8);
    int stable=xpos[0][512];POINT pos=signHits[1].center;
    LPARAM at=MAKELPARAM(pos.x,pos.y),moved=MAKELPARAM(pos.x-zoom,pos.y+3*zoom);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,at);CHECK(signDragging&&signMember==1);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,moved);
    SendMessageA(win,WM_LBUTTONUP,0,moved);
    SendMessageA(win,WM_KEYDOWN,VK_SPACE,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(a->signX[1]==-40&&draft.notes[0][0].signX[1]==-40&&!a->signX[0]);
    CHECK(signHits[1].center.x==pos.x-zoom&&signHits[1].center.y==pos.y&&xpos[0][512]==stable);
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
    CHECK(marks[5].delta[0].x==10&&marks[5].delta[0].y==-10);
    cfg=initial;reset();s.staff=0;
    for(int i=0;i<2;i++){
        key(VK_TAB,0);
        for(int j=0;j<3;j++){s.pitch=pitches[j];key('6',0);}
        key(VK_TAB,0);
    }
    s.t=512;anchor=0;line(win,"TIE");CHECK(nmarks==3&&marks[1].side==1);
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
    for(int j=0;j<6;j++){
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
    CHECK(hsRead(hs,&changed)<0&&style.plate==original.v[1]);
    int badStyle;
    CHECK(GetTempFileNameW(folder,L"sty",0,path)&&writeStyleFile(path,&changed));
    CHECK(readStyleFile(path,&reloaded,&badStyle));
    for(int j=0;j<FIELD_COUNT;j++)CHECK(changed.v[j]==reloaded.v[j]);
    hsFill(hs,&reloaded,path);
    SendMessageW(hs,WM_COMMAND,HS_APPLY,0);
    CHECK(style.reference==rastral[5]&&style.plate==1234&&!style.french&&penStyle.belly==28&&penStyle.tip==5);
    CHECK(!lstrcmpW(path,activeStylePath)&&IsWindow(hs));
    SetDlgItemTextW(hs,HS_INPUT+1,L"65.5");DestroyWindow(hs);CHECK(style.plate==1234);
    CHECK(WritePrivateProfileStringW(L"Engraving",L"StemLength",L"wrong",path));
    CHECK(!readStyleFile(path,&reloaded,&badStyle)&&badStyle==8&&style.plate==1234);
    CHECK(DeleteFileW(path));installStyle(&original,originalPath);
    return 0;
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
    WNDCLASSA wc={0};MSG m;
    wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName="UrsusInput";
    initTools();wc.hIcon=appIcon;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.style=CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS;
    if(!RegisterClassA(&wc))return 1;
    settings();zoom=style.zoom;
    ui=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
    if(!loadMusic()){
        if(lstrlenA(cmd)<6||lstrcmpA(cmd+lstrlenA(cmd)-6,"--test"))MessageBoxA(NULL,"Install EB-Vivace, Finale Maestro, Bravura or Leland, then reopen Ursus.","Music font required",MB_ICONERROR);
        return 3;
    }
    cfg=initial;reset();
    HWND win=CreateWindowA(wc.lpszClassName,"Ursus - Setup",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,min(1210,GetSystemMetrics(SM_CXSCREEN)),min(770,GetSystemMetrics(SM_CYSCREEN)-44),NULL,menus(),inst,NULL);
    if(!win)return 2;
    RECT r;GetClientRect(win,&r);
    entry=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|ES_AUTOHSCROLL,
        144,r.bottom-46,170,24,win,NULL,inst,NULL);
    if(!entry||!createControls(win,inst))return 4;
    HICON small=loadCustom("Application",16);
    if(!small)small=(HICON)LoadImageA(inst,MAKEINTRESOURCEA(1),IMAGE_ICON,16,16,0);
    if(small)SendMessageA(win,WM_SETICON,ICON_SMALL,(LPARAM)small);
    SendMessageA(entry,WM_SETFONT,(WPARAM)ui,TRUE);
    SendMessageA(entry,EM_SETLIMITTEXT,240,0);
    if(lstrlenA(cmd)>=6&&!lstrcmpA(cmd+lstrlenA(cmd)-6,"--test"))return test(win);
    ShowWindow(win,show);beginSetup(win);UpdateWindow(win);
    while(GetMessageA(&m,NULL,0,0)>0){
        toolHover(win,&m);
        if((m.message==WM_SYSKEYDOWN||m.message==WM_SYSKEYUP)&&m.wParam==VK_F10&&!(m.lParam&(1L<<29))){
            if(m.message==WM_SYSKEYDOWN)SendMessageA(win,WM_KEYDOWN,VK_F10,m.lParam);
            continue;
        }
        if(setup&&m.message==WM_MOUSEWHEEL){SendMessageA(win,WM_MOUSEWHEEL,m.wParam,m.lParam);continue;}
        if(m.hwnd==entry&&m.message==WM_KEYDOWN){
            if((m.wParam=='O'||m.wParam=='S'||m.wParam=='N')&&GetKeyState(VK_CONTROL)<0){
                SendMessageA(win,WM_KEYDOWN,m.wParam,m.lParam);continue;
            }
            if(!setup&&m.wParam==VK_ESCAPE){SetWindowTextA(entry,"");SetFocus(win);continue;}
            if(m.wParam==VK_UP&&stage==COMMAND&&*lastCommand){
                SetWindowTextA(entry,lastCommand);SendMessageA(entry,EM_SETSEL,0,-1);continue;
            }
            if(m.wParam==VK_RETURN){submit(win);continue;}
            if(m.wParam==VK_ESCAPE){
                if(stage==COMMAND)finishSetup(win,0);
                else beginSetup(win);
                continue;
            }
            if((m.wParam>=VK_F1&&m.wParam<=VK_F5)||m.wParam==VK_F8||m.wParam==VK_F10||m.wParam==VK_PRIOR||m.wParam==VK_NEXT){
                SendMessageA(win,WM_KEYDOWN,m.wParam,0);continue;
            }
        }
        if(m.hwnd==entry)TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
