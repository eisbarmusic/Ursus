/* Gather the selected ink during one normal score redraw. All unions are
   in device space until the final conversion to slice coordinates. */
static int measureKey(unsigned key){
    if(!key)return 0;
    int a=(key>>21)&63,t=(key>>6)&32767,g=key&63;
    unsigned mask=1u<<((key>>28)-1);
    if(selected>=0)return (key&0x8000000u)&&isMarked(measureMark);
    if(staffActive())return 0;
    if(signStaff>=0)return key==objectKey(MASK_SIGN,signStaff,signTimeIndex,signMember);
    if(tupleStaff>=0)return key==objectKey(MASK_TUPLET,tupleStaff,tupleTick,tupleInner);
    if(editA>=0)return key==objectKey(MASK_BEAM,editA,editT,editGrace);
    int l=anchor<0?s.t:min(anchor,s.t),r=anchor<0?s.t:max(anchor,s.t);
    if(a!=s.staff||t<l||t>r||!(mask&(MASK_NOTE|MASK_REST|MASK_SIGN)))return 0;
    if(mask==MASK_SIGN)g=g<MAXNOTES?0:g-MAXNOTES+1;
    int first=anchor<0?graceAt():anchorGrace,last=graceAt();
    if(l==r)return g>=min(first,last)&&g<=max(first,last);
    return 1;
}
static int boxUnits(int px){return MulDiv(px,40*deviceRef(),zoom*sliceSpace());}
static int boxLimit(int x){return min(50000,max(-50000,x));}
static void includePoint(RECT *r,POINT p,int pad){
    RECT q={p.x-pad,p.y-pad,p.x+pad+1,p.y+pad+1};UnionRect(r,r,&q);
}
static RECT selectionBounds(HWND win){
    SetRectEmpty(&measuredInk);
    measuringInk=1;InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);measuringInk=0;
    RECT r=measuredInk;
    if(selected>=0){
        for(int i=0;i<nmarks;i++)if(isMarked(i)&&markVisible[i]){
            UnionRect(&r,&r,&bounds[i]);
            int k=marks[i].kind;
            if(k<=TIE||linear(k)||wedge(k)){
                for(int j=0;j<=40;j++)includePoint(&r,trace[i][j],1);
            }else if(IsRectEmpty(&bounds[i]))includePoint(&r,grips[i][0],zoom);
        }
    }else if(staffActive())staffBox(staffChoice,&r);
    else if(signStaff>=0){
        for(int i=0;i<signCount;i++){
            SignHit q=signHits[i];
            if(q.a==signStaff&&q.t==signTimeIndex&&q.j==signMember)UnionRect(&r,&r,&q.bounds);
        }
    }else if(tupleStaff>=0){
        for(int i=0;i<tupleCount;i++){
            TupleHit q=tupleHits[i];
            if(q.a==tupleStaff&&q.t==tupleTick&&q.inner==tupleInner&&(!tuplePart||tuplePart==q.part))
                UnionRect(&r,&r,&q.r);
        }
    }else if(editA>=0){
        for(int i=0;i<hitCount;i++)if(hits[i].a==editA&&hits[i].t==editT&&hits[i].g==editGrace)
            for(int j=0;j<2;j++)includePoint(&r,hits[i].p[j],max(1,zoom/4));
    }
    return r;
}
static void createTape(HWND win){
    if(!s.preview||setup||assembly||nmarks>=MAXMARK){notice="Choose an object in Engrave with room for a tape.";return;}
    RECT r=selectionBounds(win?win:GetParent(entry));
    int a=s.staff,t=max(0,min(s.t,endOf(a)-1));
    if(!saveBatch(a))return;
    Mark *m=marks+nmarks;ZeroMemory(m,sizeof *m);
    m->kind=TAPE;m->side=1;m->a=a;m->t=m->end=t;m->targets=MASK_ALL;
    m->inherit=AUTO_FIRST|AUTO_SECOND;m->delta[1]=(POINT){120,60};
    m->delta[0].x=boxLimit(4*(xpos[a][t]-lines[a][0]));
    if(!IsRectEmpty(&r)){
        InflateRect(&r,max(1,zoom/8),max(1,zoom/8));
        m->delta[0]=(POINT){boxLimit(boxUnits(r.left-systemX)),boxLimit(boxUnits(r.top-hitY[a]))};
        m->delta[1]=(POINT){min(50000,max(1,boxUnits(r.right-r.left))),min(50000,max(1,boxUnits(r.bottom-r.top)))};
        m->inherit=0;
    }
    if(grid){
        POINT p=m->delta[0],size=tapeSize(m);
        int x=gridFloor(p.x),y=gridFloor(p.y);
        m->delta[0]=(POINT){x,y};
        if(!m->inherit)m->delta[1]=(POINT){min(50000,-gridFloor(-p.x-size.x)-x),min(50000,-gridFloor(-p.y-size.y)-y)};
    }
    boxEdge=0;tupleStaff=signStaff=-1;selectMark(nmarks++);
    notice="Tape   Drag green edges or interior   Tab selects edge   Arrows adjust";
}

/* Edge order also defines keyboard traversal. */
static int boxDragging,boxIndex;
static POINT boxDown;
static Mark boxOriginal;
static int pickBoxEdge(RECT r,int x,int y){
    int d[]={0,magnitude(x-r.left),magnitude(x-r.right),magnitude(y-r.top),magnitude(y-r.bottom)};
    int best=0;
    for(int j=1;j<=4;j++)if(d[j]<=4&&(!best||d[j]<d[best]))best=j;
    return best;
}
static void resizeBox(Mark *m,int edge,int dx,int dy){
    POINT size=tapeSize(m);
    int x=m->delta[0].x+(edge==BOX_RIGHT?size.x:0);
    int y=m->delta[0].y+(edge==BOX_BOTTOM?size.y:0);
    dx=gridMove(x,dx)-x;dy=gridMove(y,dy)-y;
    if(!edge){m->delta[0].x=boxLimit(m->delta[0].x+dx);m->delta[0].y=boxLimit(m->delta[0].y+dy);return;}
    int vert=edge<=BOX_RIGHT,d=vert?dx:dy,n=vert?size.x:size.y;
    if(!d)return;
    LONG *origin=vert?&m->delta[0].x:&m->delta[0].y;
    if(edge==BOX_LEFT||edge==BOX_TOP){
        d=max(n-50000,min(n-(grid?grid:1),d));d=boxLimit(*origin+d)-*origin;*origin+=d;n-=d;
    }else n=max(grid?grid:1,min(50000,n+d));
    if(vert){m->delta[1].x=n;m->inherit&=~AUTO_FIRST;}
    else{m->delta[1].y=n;m->inherit&=~AUTO_SECOND;}
}
static void placeBox(Mark *m,Mark next){
    if(m->delta[0].x==next.delta[0].x&&m->delta[0].y==next.delta[0].y&&
       m->delta[1].x==next.delta[1].x&&m->delta[1].y==next.delta[1].y&&m->inherit==next.inherit)return;
    if(saveBatch(m->a))*m=next;
}
static int boxMessage(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
    if(boxDragging){
        Mark *m=marks+boxIndex;
        if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){
            *m=boxOriginal;boxDragging=0;
            if(GetCapture()==win)ReleaseCapture();
            InvalidateRect(win,NULL,FALSE);return msg!=WM_CAPTURECHANGED;
        }
        if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP){
            *m=boxOriginal;
            resizeBox(m,boxEdge,boxUnits(x-boxDown.x),boxUnits(y-boxDown.y));
            if(msg==WM_LBUTTONUP){
                Mark next=*m;*m=boxOriginal;boxDragging=0;placeBox(m,next);ReleaseCapture();
            }
            InvalidateRect(win,NULL,FALSE);return 1;
        }
        return msg==WM_KEYDOWN||msg==WM_MOUSEWHEEL||msg==WM_COMMAND;
    }
    if(selected<0||marks[selected].kind!=TAPE||!s.preview||assembly||setup||markedCount()>1){
        boxEdge=0;return 0;
    }
    if(msg==WM_LBUTTONDOWN&&!(wp&(MK_SHIFT|MK_CONTROL))&&markVisible[selected]){
        RECT r;GetClientRect(win,&r);
        if(x<LEFT_PANEL||x>=r.right-RIGHT_PANEL-barW||y<TOPBAR||y>=r.bottom-STRIP-logHeight-barH)return 0;
        RECT b=bounds[selected];boxEdge=pickBoxEdge(b,x,y);
        if(!boxEdge&&!PtInRect(&b,(POINT){x,y}))return 0;
        boxIndex=selected;boxOriginal=marks[selected];boxDown=(POINT){x,y};boxDragging=1;
        SetFocus(win);SetCapture(win);InvalidateRect(win,NULL,FALSE);return 1;
    }
    if(msg!=WM_KEYDOWN||GetKeyState(VK_CONTROL)<0)return 0;
    if(wp==VK_TAB)boxEdge=(boxEdge+(GetKeyState(VK_SHIFT)<0?4:1))%5;
    else if(wp==VK_ESCAPE&&boxEdge)boxEdge=0;
    else if(wp>=VK_LEFT&&wp<=VK_DOWN){
        int step=grid?grid*(GetKeyState(VK_SHIFT)<0?4:1):GetKeyState(VK_SHIFT)<0?10:1;
        Mark next=marks[selected];
        resizeBox(&next,boxEdge,step*((wp==VK_RIGHT)-(wp==VK_LEFT)),step*((wp==VK_DOWN)-(wp==VK_UP)));
        placeBox(marks+selected,next);
    }else return 0;
    InvalidateRect(win,NULL,FALSE);return 1;
}
