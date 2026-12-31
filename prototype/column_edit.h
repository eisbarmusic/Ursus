/* Engrave-only ruler. Positions come from the final score pass. Printing,
   exports, and hit testing for ordinary notation never see its ink. */
typedef struct {int x,y,a,t,part;} ColumnGrip;
static ColumnGrip columnHits[LIMIT+STAVES];
static int columnCount,columnStart,columnBase,columnDelta;
static int columnEvent(int a,int t);
static void revealColumn(HWND win){
    if(!columnEvent(s.staff,s.t))return;
    RECT r;GetClientRect(win,&r);
    int x=scoreX(columnPart?xpos[s.staff][s.t]:rhythmX[s.staff][s.t]);
    int dx=x-max(PLATE_LEFT+18,min(r.right-RIGHT_PANEL-36,x));
    panX=max(0,min(panMax,panX+MulDiv(dx,10,zoom)));
    follow=1;
}
static int columnEvent(int a,int t){
    if(a<0||a>=cfg.count||t<0||t>=endOf(a))return 0;
    Event *e=s.notes[a]+t;
    return e->dur&&!e->barRest&&!e->slot.vacant&&e->hidden!=NEGLECT;
}
static int setSpacingX(int a,int t,int part,int value){
    if(!s.preview||setup||assembly||!columnEvent(a,t)||value< -3200||value>3200)return 0;
    int prior=part?s.notes[a][t].xOffset:columnOffset(t);
    if(prior==value)return 1;
    value=snapUnit(value,grid);
    if(part){
        Event *src=draft.notes[a]+t;
        if(!src->dur)return 0;
        if(src->xOffset==value)return 1;
        if(!savePositionBatch(a))return 0;
        src->xOffset=s.notes[a][t].xOffset=value;
    }else{
        StaffRef ref={t,0,SC_COLUMN,0};
        int i=staffIndex(&staffEdits,ref);
        if(columnOffset(t)==value)return 1;
        if(i<0&&staffEdits.count>=COUNT_OF(staffEdits.item)){
            notice="Staff and column edit limit reached.";return 0;
        }
        if(!savePositionBatch(a))return 0;
        if(!value)staffEdits.item[i]=staffEdits.item[--staffEdits.count];
        else{
            if(i<0)i=staffEdits.count++;
            staffEdits.item[i]=(StaffOffset){ref,(short)value,0,0,0};
        }
    }
    return 1;
}
static int columnVoice(int t,int from,int part){
    for(int a=from;a<cfg.count;a++)
        if(columnEvent(a,t)&&(!part||draft.notes[a][t].dur))return a;
    return -1;
}
static void focusColumn(int a,int t,int part){
    selectMark(-1);clearMembers();signStaff=tupleStaff=-1;gridFocus=0;
    columnPart=part;s.staff=a;s.t=t;focusAt(0);noteFocus=1;
    if(s.notes[a][t].n)s.pitch=s.notes[a][t].p[0];
    notice=part?"Spacing   Event X":"Spacing   Column X";
}
static int adjacentColumn(int t,int d){
    int limit=0;
    for(int a=0;a<cfg.count;a++)limit=max(limit,endOf(a));
    for(t+=d;t>=0&&t<limit;t+=d){
        int a=columnVoice(t,0,0);
        if(a>=0){focusColumn(a,t,0);return 1;}
    }
    return 0;
}
static void toggleColumns(HWND win){
    if(setup||!s.preview||assembly){notice="Spacing columns are available in Engrave.";return;}
    if(columnMode){columnMode=columnDrag=0;if(GetCapture()==win)ReleaseCapture();notice="Engrave";}
    else{
        if(columnEvent(s.staff,s.t))focusColumn(s.staff,s.t,0);
        else if(!adjacentColumn(s.t-1,1)&&!adjacentColumn(s.t,-1)){
            notice="No rhythmic positions in this slice.";return;
        }
        columnCount=0;columnMode=1;revealColumn(win);
    }
    SetFocus(win);InvalidateRect(win,NULL,FALSE);
}
static int spacingCommand(HWND win,const char *v){
    UrsusSpacingCommand c=ursusSpacingCommand(v);
    if(c.op==URSUS_OTHER)return 0;
    if(c.op==URSUS_RULER){toggleColumns(win);return 1;}
    int event=c.op==URSUS_EVENT_X;
    if(c.op==URSUS_BAD_OFFSET)notice="Enter a signed offset from -80 to 80 sp.";
    else if(!columnEvent(s.staff,s.t)||!s.preview||setup||assembly||
            (event&&!draft.notes[s.staff][s.t].dur))
        notice="Select a timed event in Engrave.";
    else if(setSpacingX(s.staff,s.t,event,c.value))focusColumn(s.staff,s.t,event);
    return 1;
}
static void drawColumns(int right,int bottom){
    int st=SaveDC(dc),top=TOPBAR+2,mid=top+9,limit=0;
    IntersectClipRect(dc,LEFT_PANEL,top,right,bottom);
    columnCount=0;
    box(LEFT_PANEL,top,right-LEFT_PANEL,19,GetSysColor(COLOR_BTNFACE));
    box(LEFT_PANEL,top+18,right-LEFT_PANEL,1,GetSysColor(COLOR_BTNSHADOW));
    for(int a=0;a<cfg.count;a++)limit=max(limit,endOf(a));
    static unsigned char shifted[LIMIT];
    ZeroMemory(shifted,limit);
    for(int i=0;i<staffEdits.count;i++)if(staffEdits.item[i].ref.kind==SC_COLUMN)
        shifted[staffEdits.item[i].ref.at]=1;
    for(int t=0;t<limit;t++){
        int a=columnVoice(t,0,0);
        if(a<0)continue;
        int x=scoreX(rhythmX[a][t]),active=t==s.t;
        if(x<LEFT_PANEL-6||x>right+6)continue;
        columnHits[columnCount++]=(ColumnGrip){x,mid,a,t,0};
        int tall=t==barStart(&cfg,a,barAt(&cfg,a,t));
        COLORREF color=active?GetSysColor(COLOR_HIGHLIGHT):shifted[t]?TEAL:DIM;
        box(x-(active?1:0),top+(tall?1:6),active?3:1,tall?16:11,color);
        if(active||shifted[t])box(x-4,top+1,9,active&&!columnPart?6:3,color);
        if(active)for(int y=top+20;y<bottom;y+=6)box(x,y,1,2,color);
    }
    /* Only the active column has per-voice tabs. Source staff letters
       disambiguate coincident and routed voices. */
    for(int a=0;a<cfg.count;a++)if(columnEvent(a,s.t)&&draft.notes[a][s.t].dur){
        int x=scoreX(xpos[a][s.t]);
        /* Prefer a clear lane beyond ordinary stem tips. Share a tight
           gap with the neighbouring staff without crossing its tab. */
        int below=merged(a),other=below?a+1:a-1;
        int lane=scorePixels(scaled(a,60))+9;
        if(other>=0&&other<cfg.count){
            int distance=magnitude(hitY[other]-hitY[a]);
            if(below||merged(other))lane=min(lane,max(0,distance/2-9));
            else lane=min(lane,max(0,distance-scorePixels(scaled(other,20))-10));
        }
        int y=hitY[a]+(below?lane:-lane);
        int active=columnPart&&s.staff==a;
        if(x<LEFT_PANEL-10||x>right+10||y<top+25||y>=bottom)continue;
        columnHits[columnCount++]=(ColumnGrip){x,y,a,s.t,1};
        COLORREF c=active?GetSysColor(COLOR_HIGHLIGHT):TEAL;
        box(x-10,y-7,21,15,c);box(x,y+(merged(a)?-12:7),1,5,c);
        label(x-(a>=26?7:4),y-7,ui,RGB(255,255,255),staffName(a));
    }
    if(columnDrag){
        int x=scoreX(columnPart?xpos[s.staff][s.t]:rhythmX[s.staff][s.t]);
        x+=MulDiv(columnDelta,zoom*(columnPart?staffSpace(s.staff):sliceSpace()),40*deviceRef());
        box(x,top,1,bottom-top,TEAL);
        char value[48];formatSP(value,columnBase+columnDelta);
        int pos=max(LEFT_PANEL,min(x+5,right-76));
        box(pos,top,76,17,GetSysColor(COLOR_BTNFACE));
        label(pos+2,top+1,ui,TEAL,value);
    }
    RestoreDC(dc,st);
}
static int columnInput(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(columnDrag){
        if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){
            columnDrag=0;if(GetCapture()==win)ReleaseCapture();
        }else if(msg==WM_LBUTTONUP||msg==WM_MOUSEMOVE){
            int dx=(short)LOWORD(lp)-columnStart;
            int d=MulDiv(dx,40*deviceRef(),zoom*(columnPart?staffSpace(s.staff):sliceSpace()));
            d=gridMove(columnBase,d)-columnBase;
            columnDelta=max(-3200,min(3200,columnBase+d))-columnBase;
            if(msg==WM_LBUTTONUP){
                columnDrag=0;ReleaseCapture();
                setSpacingX(s.staff,s.t,columnPart,columnBase+columnDelta);
            }
        }else return msg==WM_KEYDOWN;
        InvalidateRect(win,NULL,FALSE);return 1;
    }
    if(!s.preview||setup||assembly)return 0;
    if((msg==WM_COMMAND&&LOWORD(wp)==983)||(msg==WM_KEYDOWN&&wp=='J'&&GetKeyState(VK_CONTROL)<0)){
        if(msg==WM_COMMAND||!(lp&(1L<<30)))toggleColumns(win);
        return 1;
    }
    if(!columnMode)return 0;
    if(msg==WM_KEYDOWN&&(wp==VK_F7||wp==VK_F9||
        (wp==VK_F6&&GetKeyState(VK_CONTROL)>=0)||(wp==VK_TAB&&GetKeyState(VK_CONTROL)<0))){
        columnMode=0;InvalidateRect(win,NULL,FALSE);return 0;
    }
    if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
        int x=(short)LOWORD(lp),y=(short)HIWORD(lp),dist=100,index=-1;
        if(x<LEFT_PANEL||y<TOPBAR)return 0;
        for(int i=0;i<columnCount;i++){
            ColumnGrip p=columnHits[i];
            int dx=magnitude(x-p.x),dy=magnitude(y-p.y);
            if(dy<=9&&dx<=(p.part?11:6)&&dx+dy<dist){dist=dx+dy;index=i;}
        }
        if(index<0){
            if(y<TOPBAR+21)return 1;
            columnMode=0;InvalidateRect(win,NULL,FALSE);return 0;
        }
        ColumnGrip p=columnHits[index];
        if(!columnEvent(p.a,p.t))return 1;
        focusColumn(p.a,p.t,p.part);SetFocus(win);
        columnBase=p.part?s.notes[p.a][p.t].xOffset:columnOffset(p.t);
        columnStart=x;columnDelta=0;columnDrag=1;SetCapture(win);
    }else if(msg==WM_KEYDOWN){
        if(wp==VK_ESCAPE){toggleColumns(win);return 1;}
        if(wp==VK_TAB&&GetKeyState(VK_CONTROL)>=0){
            int next=columnVoice(s.t,columnPart?s.staff+1:0,1);
            if(GetKeyState(VK_SHIFT)<0){
                next=(columnPart?s.staff:cfg.count)-1;
                while(next>=0&&(!columnEvent(next,s.t)||!draft.notes[next][s.t].dur))next--;
            }
            if(next<0)focusColumn(s.staff,s.t,0);else focusColumn(next,s.t,1);
        }else if(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_HOME){
            int d=wp==VK_LEFT?-1:1;
            if(wp!=VK_HOME&&GetKeyState(VK_SHIFT)<0)adjacentColumn(s.t,d);
            else{
                int event=columnPart||GetKeyState(VK_CONTROL)<0;
                int pos=event?s.notes[s.staff][s.t].xOffset:columnOffset(s.t);
                if(setSpacingX(s.staff,s.t,event,wp==VK_HOME?0:gridArrow(pos,d,4)))
                    focusColumn(s.staff,s.t,event);
            }
        }else return 0;
        revealColumn(win);
    }else return 0;
    InvalidateRect(win,NULL,FALSE);return 1;
}
