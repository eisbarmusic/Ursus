/* Tuplet geometry and input share local fortieths of a staff space. */
typedef struct {RECT r;int a,t,inner,part;} TupleHit;
static TupleHit tupleHits[8192];
static int tupleCount,tremLimit;
static int tremLimits[8192];
static void tremHandle(int a,int t,int part,int x,int y,int limit){
    if(!s.preview||setup||assembly||vectorMode||printingScore||tupleCount>=8192)return;
    tremLimits[tupleCount]=limit;
    tupleHits[tupleCount++]=(TupleHit){{x-6,y-6,x+7,y+7},a,t,2,part};
    if(tupleStaff==a&&tupleTick==t&&tupleInner==2){
        int state=deviceSpace();
        box(x-3,y-3,7,7,part==tuplePart?RGB(0,85,225):RGB(95,165,255));
        RestoreDC(dc,state);
    }
}
static int tupleWhole;
static POINT tupleMouse;
static Event tupleOriginal;
static int tupleOffset(Event *e,int inner,int k){
    if(inner==2)return e->tremDelta[k];
    if(inner)return e->innerOffset[k];
    int base=k==0?e->numberX:k==1?e->numberY:k==2?e->bracketX:e->bracketY;
    return 4*base+e->fine[k];
}
static void tupleSet(Event *e,int k,int value){
    value=max(-480,min(480,value));
    if(tupleInner==2)e->tremDelta[k]=value;
    else if(tupleInner)e->innerOffset[k]=value;
    else{
        signed char *base=k==0?&e->numberX:k==1?&e->numberY:k==2?&e->bracketX:&e->bracketY;
        *base=value/4;e->fine[k]=value%4;
    }
}
static void tupleRegion(int a,int t,int inner,int part,int x,int y,int w,int h){
    if(!s.preview||setup||assembly||vectorMode||printingScore||tupleCount>=8192||w<=0)return;
    RECT r={x,y,x+w,y+h};LPtoDP(dc,(POINT *)&r,2);
    InflateRect(&r,part?3:1,part?3:1);
    tupleHits[tupleCount++]=(TupleHit){r,a,t,inner,part};
}
static void tuplePaint(int a,int t,int inner,int last,int l,int r,Event *e,int below){
    int sel=!assembly&&!setup&&s.preview&&!vectorMode&&!printingScore&&tupleStaff==a&&tupleTick==t&&tupleInner==inner;
    COLORREF blue=RGB(0,100,225),ink=sel&&(tupleWhole||tuplePart)?blue:INK;
    int nx=tupleOffset(e,inner,0),ny=tupleOffset(e,inner,1);
    int bx=tupleOffset(e,inner,2),by=tupleOffset(e,inner,3);
    int hide=inner?e->innerHide:e->hideNumber,mode=inner?e->innerMode:e->bracketMode;
    mode&=~TUP_FLIP;
    int state=SaveDC(dc);ScaleWindowExtEx(dc,4,1,4,1,NULL);
    l=l*4+bx;r=r*4+bx;
    if(mode==2||(!mode&&e->beamEnd!=last)){
        int gap=!hide&&nx+28>l&&nx-28<r&&magnitude(by-ny)<=28;
        int end=gap?min(r,nx-28):r,start=gap?max(l,nx+28):r;
        int thin=max(4,MulDiv(40,sliceSpace(),zoom*staffSpace(a)));
        if(vectorMode||printingScore||assembly)thin=4;
        int hook=below?by+thin-24:by;
        box(l,hook,thin,24,ink);box(r,hook,thin,24,ink);
        box(l,by,end-l,thin,ink);box(start,by,r-start,thin,ink);
        tupleRegion(a,t,inner,1,l,hook,4,24);tupleRegion(a,t,inner,1,r,hook,4,24);
        tupleRegion(a,t,inner,1,l,by,end-l,4);tupleRegion(a,t,inner,1,start,by,r-start,4);
    }
    POINT p={nx,ny};LPtoDP(dc,&p,1);
    if(!hide)tupleRegion(a,t,inner,0,nx-24,ny-28,48,56);
    RestoreDC(dc,state);
    if(!hide){
        SetViewportOrgEx(dc,p.x,p.y,NULL);
        centered(0,0,0xe880+(inner?e->slot.n:e->actual),sel&&(tupleWhole||!tuplePart)?blue:INK);
    }
}
static int tuplePick(HWND win,int x,int y,int element){
    POINT p={x,y};
    for(int part=0;part<=1;part++)for(int i=tupleCount-1;i>=0;i--){
        TupleHit h=tupleHits[i];
        if(h.part!=part||!PtInRect(&h.r,p)||(h.inner==2?s.notes[h.a][h.t].trem>=0:!s.notes[h.a][h.t].actual))continue;
        selected=editA=-1;clearMarked();cancelSpan();noteFocus=0;
        tupleStaff=s.staff=h.a;tupleTick=s.t=h.t;tuplePart=part;tupleInner=h.inner;
        tupleWhole=h.inner!=2&&!element;
        tupleMouse=p;tupleOriginal=s.notes[h.a][h.t];tupleDrag=1;SetCapture(win);
        if(h.inner==2)tremLimit=tremLimits[i];
        notice=tupleWhole?"Tuplet   Drag together, double-click number or bracket to edit separately":h.inner==2?"TR2   Tab switches ends, Shift mirrors, Home resets":part?"Tuplet bracket   X flips, Arrows move, Home resets, Delete hides":"Tuplet number   Arrows move, Home resets, Delete hides";
        InvalidateRect(win,NULL,FALSE);return 1;
    }
    return 0;
}
static void tupleMove(Event *e,Event *base,int dx,int dy,int snap,int mirror){
    for(int i=0;i<2;i++){
        int k=tuplePart*2+i,d=i?dy:dx,v=tupleOffset(base,tupleInner,k);
        int value=d&&snap?snapUnit(v+d,grid):v+d;
        if(tupleInner!=2&&tupleWhole){
            int b=tupleOffset(base,tupleInner,k^2);
            int shift=max(-480-min(v,b),min(480-max(v,b),value-v));
            tupleSet(e,k^2,b+shift);value=v+shift;
        }
        if(tupleInner==2){
            int other=k^2,b=base->tremDelta[other];
            if(!i){
                int sign=tuplePart?-1:1;
                int room=tremLimit-sign*(v-b);
                int move=max(mirror?max(-sign*v,sign*b):-sign*v,min(room/(mirror?2:1),sign*(value-v)));
                value=v+sign*move;
            }
            if(mirror)tupleSet(e,other,b+(i?1:-1)*(value-v));
        }
        tupleSet(e,k,value);
    }
}
static int tupleInput(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    int a=tupleStaff,t=tupleTick;
    if(a<0)return 0;
    Event *e=&s.notes[a][t];
    if(tupleDrag){
        if(msg==WM_KEYDOWN){if(wp==VK_ESCAPE)ReleaseCapture();return 1;}
        if(msg!=WM_MOUSEMOVE&&msg!=WM_LBUTTONUP&&msg!=WM_CAPTURECHANGED)return 0;
        *e=tupleOriginal;
        if(msg!=WM_CAPTURECHANGED)
            tupleMove(e,&tupleOriginal,dragUnits(a,(short)LOWORD(lp)-tupleMouse.x),dragUnits(a,(short)HIWORD(lp)-tupleMouse.y),1,wp&MK_SHIFT);
        if(msg!=WM_MOUSEMOVE){
            int k=2*tuplePart;
            if(tupleOffset(e,tupleInner,k)!=tupleOffset(&tupleOriginal,tupleInner,k)||
               tupleOffset(e,tupleInner,k+1)!=tupleOffset(&tupleOriginal,tupleInner,k+1)){
                if(saveBatch(a))draft.notes[a][t]=*e;else *e=tupleOriginal;
            }
            tupleDrag=0;if(msg==WM_LBUTTONUP)ReleaseCapture();
        }
    }else{
        if(msg==WM_COMMAND||msg==WM_LBUTTONDOWN||!s.preview||assembly||setup||(tupleInner==2?e->trem>=0:!e->actual)){tupleStaff=-1;return 0;}
        if(msg!=WM_KEYDOWN||wp==VK_SHIFT||wp==VK_CONTROL)return 0;
        int d=grid?grid:4;
        if(GetKeyState(VK_CONTROL)<0){tupleStaff=-1;return 0;}
        if(wp==VK_ESCAPE||wp==VK_RETURN)tupleStaff=-1;
        else if(wp==VK_TAB){tupleWhole=0;tuplePart=!tuplePart;}
        else if(wp=='X'&&tupleInner!=2&&(tupleWhole||tuplePart)){
            if((lp&(1L<<30))||!saveBatch(a))return 1;
            if(tupleInner)e->innerMode^=TUP_FLIP;else e->bracketMode^=TUP_FLIP;
            draft.notes[a][t]=*e;
        }
        else if(wp==VK_HOME||wp==VK_DELETE||(wp=='H'&&tupleInner!=2)||(wp>=VK_LEFT&&wp<=VK_DOWN)){
            if(!saveBatch(a))return 1;
            if(wp==VK_HOME){
                for(int j=0;j<4;j++)if((tupleWhole&&tupleInner!=2)||j/2==tuplePart)tupleSet(e,j,0);
            }
            else if(wp==VK_DELETE||wp=='H'){
                if(tupleInner==2){e->trem=0;ZeroMemory(e->tremDelta,sizeof e->tremDelta);tupleStaff=-1;}
                else{
                if(tupleWhole){
                    unsigned char *br=tupleInner?&e->innerMode:&e->bracketMode;
                    unsigned char *num=tupleInner?&e->innerHide:&e->hideNumber;
                    int show=(*br&3)==1&&*num;
                    *br=(*br&TUP_FLIP)|(show?2:1);*num=!show;
                }else{
                unsigned char *mode=tupleInner?(tuplePart?&e->innerMode:&e->innerHide):(tuplePart?&e->bracketMode:&e->hideNumber);
                *mode=(*mode&TUP_FLIP)|(((*mode&3)==1)?(tuplePart?2:0):1); }}
            }else tupleMove(e,e,d*((wp==VK_RIGHT)-(wp==VK_LEFT)),d*((wp==VK_DOWN)-(wp==VK_UP)),0,GetKeyState(VK_SHIFT)<0);
            draft.notes[a][t]=*e;
        }else{tupleStaff=-1;return 0;}
    }
    InvalidateRect(win,NULL,FALSE);return 1;
}
