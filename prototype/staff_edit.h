/* One hit per printed component. Group selection takes the union of
   these boxes. Hidden components remain reachable by keyboard. */
typedef struct {StaffRef ref;int tick,hidden;RECT rect;} StaffHit;
static StaffHit staffHits[8192];
static int staffCount;
static POINT staffDown;
static StaffOffset staffOrigin,staffPreview;
static int staffActive(void){return staffChoice.kind&&s.preview&&!setup&&!assembly;}
static StaffOffset staffLive(StaffRef r){
    if(setup==NEW_SYSTEM){StaffOffset zero={0};return zero;}
    if(staffDrag&&sameStaffRef(staffChoice,r))return staffPreview;
    return staffValue(&staffEdits,r);
}
static StaffRef wholeStaffRef(StaffRef r){r.part=0;return r;}
static const char *staffPartName(StaffRef r){
    if(r.kind==SC_BAR)return "Barline";
    if(r.kind==SC_LINES)return "Staff lines";
    if(r.kind==SC_BRACE)return "Staff group";
    if(r.kind==SC_SYSTEM)return "System line";
    if(r.kind==SC_TIME)return r.part==1?"Numerator":r.part==2?"Denominator":"Time signature";
    if(r.kind==SC_KEY)return r.part?"Key accidental":"Key signature";
    return r.kind==SC_HEAD?"Initial clef":r.kind==SC_LAST?"Courtesy clef":"Clef change";
}
static void staffDescription(char *b){
    StaffOffset q=staffLive(staffChoice);
    wsprintfA(b,"%s   Staff %s   X %s%d.%03d   Y %s%d.%03d sp%s",staffPartName(staffChoice),
        staffName(staffChoice.a),q.x<0?"-":"",magnitude(q.x)/40,magnitude(q.x)%40*25,
        q.y<0?"-":"",magnitude(q.y)/40,magnitude(q.y)%40*25,q.hidden?"   Hidden":"");
}
static InkClip staffClip;
static void staffEnd(int state){endClip(staffClip);ghost=0;RestoreDC(dc,state);}
static int staffBegin(StaffRef ref,int tick,int x,int y,int width,int top,int bottom){
    StaffOffset group=staffLive(wholeStaffRef(ref)),part={0};
    if(ref.part)part=staffLive(ref);
    int dx=group.x+part.x,dy=group.y+part.y,hidden=group.hidden||part.hidden;
    int state=SaveDC(dc);
    if(!state)return 0;
    OffsetViewportOrgEx(dc,deviceScale(dx,4),deviceScale(dy,4),NULL);
    if(s.preview&&!setup&&!assembly&&!printingScore&&!vectorMode&&staffCount<8192){
        StaffHit *h=staffHits+staffCount++;
        h->ref=ref;h->tick=tick;h->hidden=hidden;
        SetRect(&h->rect,x,y-top,x+width,y+bottom);
        LPtoDP(dc,(POINT *)&h->rect,2);
        InflateRect(&h->rect,1,1);
    }
    if(hidden&&!shadows()){RestoreDC(dc,state);return 0;}
    staffClip=clipInk(ref.kind==SC_BAR||ref.kind==SC_SYSTEM?MASK_BAR:ref.kind>=SC_LINES?MASK_STAFF:MASK_SIGNATURE,group.exempt||part.exempt);
    ghost=hidden;staffInkDX=dx;
    return state;
}
static void staffGlyph(StaffRef ref,int tick,int x,int y,WCHAR code,int center,int scale){
    int w=advance(code),k=code-0xe000;
    if(center)x-=w/2;
    int top=MulDiv(inkAbove[k],scale,200),bottom=MulDiv(inkBelow[k],scale,200);
    if(top+bottom<4){top=12;bottom=12;}
    int state=staffBegin(ref,tick,x,y,w,top,bottom);
    if(!state)return;
    glyph(x,y,code,INK);staffEnd(state);
}
static int staffBox(StaffRef r,RECT *out){
    int found=0;
    for(int i=0;i<staffCount;i++){
        StaffRef q=staffHits[i].ref;
        if(!r.part)q.part=0;
        if(!sameStaffRef(r,q))continue;
        if(!found)*out=staffHits[i].rect;
        else UnionRect(out,out,&staffHits[i].rect);
        found=1;
    }
    return found;
}
static void staffHandles(int w,int h){
    RECT r;
    if(!staffActive()||!staffBox(staffChoice,&r))return;
    crosshair((POINT){(r.left+r.right)/2,(r.top+r.bottom)/2},w,h);
    FrameRect(dc,&r,GetSysColorBrush(COLOR_HIGHLIGHT));
}
static void chooseStaff(StaffRef r,int tick){
    selected=signStaff=editA=-1;noteFocus=0;cancelSpan();
    s.staff=r.a;s.t=tick;staffChoice=r;
    notice="Arrows move   Tab parts   Home resets   H visibility   Alt+Enter properties";
}
static int staffHit(int x,int y,int part,int drag){
    if(!s.preview||setup||assembly)return 0;
    int best=-1,cost=0;
    for(int i=0;i<staffCount;i++){
        StaffHit *h=staffHits+i;RECT r=h->rect;
        if((h->hidden&&!shadows())||!PtInRect(&r,(POINT){x,y}))continue;
        int d=magnitude(2*x-r.left-r.right)+magnitude(2*y-r.top-r.bottom);
        if(best<0||d<cost){cost=d;best=i;}
    }
    if(best<0)return 0;
    StaffHit h=staffHits[best];
    chooseStaff(part?h.ref:wholeStaffRef(h.ref),h.tick);
    staffOrigin=staffPreview=staffLive(staffChoice);
    staffDown=(POINT){x,y};staffDrag=drag&&h.ref.kind!=SC_SYSTEM;return 1;
}
static int storeComponent(int x,int y,int hide,int exempt){
    if(!staffActive()||magnitude(x)>3200||magnitude(y)>3200)return 0;
    int i=staffIndex(&staffEdits,staffChoice);
    StaffOffset q=staffValue(&staffEdits,staffChoice);
    if(q.x==x&&q.y==y&&q.hidden==hide&&q.exempt==exempt)return 1;
    if(i<0&&staffEdits.count==512){notice="Staff edit limit reached.";return 0;}
    if(!saveBatch(staffChoice.a))return 0;
    if(!x&&!y&&!hide&&!exempt){
        if(i>=0)staffEdits.item[i]=staffEdits.item[--staffEdits.count];
    }else{
        if(i<0)i=staffEdits.count++;
        q.x=x;q.y=y;q.hidden=hide;q.exempt=exempt;staffEdits.item[i]=q;
    }
    return 1;
}
static int storeStaff(int x,int y,int hide){
    return storeComponent(x,y,hide,staffValue(&staffEdits,staffChoice).exempt);
}
static void staffMotion(int x,int y,int commit){
    staffPreview.x=limitSign(staffOrigin.x+dragDelta(staffChoice.a,x-staffDown.x));
    staffPreview.y=limitSign(staffOrigin.y+dragDelta(staffChoice.a,y-staffDown.y));
    if(commit){
        staffDrag=0;
        storeStaff(staffPreview.x,staffPreview.y,staffOrigin.hidden);
    }
}
static int staffKey(int k,int shift){
    if(!staffActive())return 0;
    StaffOffset q=staffLive(staffChoice);
    int step=grid?grid:4;
    if(k==VK_TAB){
        StaffRef group=wholeStaffRef(staffChoice),parts[17];parts[0]=group;
        int n=1,j=0;
        for(int i=0;i<staffCount&&n<17;i++){
            StaffRef p=staffHits[i].ref;
            if(!p.part||!sameStaffRef(wholeStaffRef(p),group))continue;
            if(p.part==staffChoice.part)j=n;
            parts[n++]=p;
        }
        staffChoice=parts[(j+n+(shift?-1:1))%n];return 1;
    }
    if(k==VK_ESCAPE||k==VK_RETURN){dropStaffChoice();noteFocus=1;notice="";return 1;}
    if((staffChoice.kind==SC_LINES||staffChoice.kind==SC_SYSTEM)&&k!='H'&&k!=VK_DELETE)return 0;
    if(k==VK_HOME)q.x=q.y=0;
    else if(k==VK_LEFT)q.x-=step;
    else if(k==VK_RIGHT)q.x+=step;
    else if(k==VK_UP)q.y-=step;
    else if(k==VK_DOWN)q.y+=step;
    else if(k==VK_DELETE)q.hidden=1;
    else if(k=='H')q.hidden=!q.hidden;
    else return 0;
    storeStaff(q.x,q.y,q.hidden);return 1;
}
