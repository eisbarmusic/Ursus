/* Layout owns the packed slices. The score buffers serve as scratch while
   painting a page. Never serialize that scratch as the selected slice. */
static int editorZoom,assemblyZoom,pageX,pageY,dragSlice=-1,dragY,dragOffset;
static RECT sliceBox[MAX_SLICES],textBox[MAX_PAGE_TEXT];
static int pageTextIndex=-1,pageOverride=-1,dragText=-1;
static POINT textStart;
static PageText textOrigin;

static int selectedY(int i){return nominalY[i]+placements[i].shift;}
static const char *pageMessage;
static int gapAbove(int i){return selectedY(i)-selectedY(i-1)-systemHeight[i-1];}
static int inPageRange(int i){
    return rangeSlice>=0&&i>=min(sliceIndex,rangeSlice)&&i<=max(sliceIndex,rangeSlice);
}
/* Layout owns separate history. Painting unpacks slices into the
   notation editor and must never participate in these transactions. */
typedef struct {Slot slot[MAX_SLICES];Placement place[MAX_SLICES];int count,index,view;PageTexts texts;} PageState;
static PageState pageHistory[32];
static Slot heldSlices[MAX_SLICES];
static int heldCount;
/* Layout paints by unpacking each system into the editor. Preserve the
   source cursor separately and follow the same slot through reordering. */
static int editorSlot,editorStaff,editorTick,editorPitch;
static void holdSlices(void){
    heldCount=sliceCount;CopyMemory(heldSlices,slices,sizeof slices);
}
static void releaseSlices(void){
    for(int i=0;i<heldCount;i++){
        int found=0;
        for(int j=0;j<sliceCount;j++)if(heldSlices[i].data==slices[j].data)found=1;
        if(!found){GlobalFree(heldSlices[i].data);if(heldSlices[i].positions)GlobalFree(heldSlices[i].positions);}
    }
    heldCount=0;
}
static void capturePage(PageState *q){
    CopyMemory(q->slot,slices,sizeof slices);CopyMemory(q->place,placements,sizeof placements);
    q->count=sliceCount;q->index=sliceIndex;q->view=pageOverride;q->texts=pageTexts;
}
static int pageHead;
static void rememberPage(void){
    capturePage(pageHistory+pageHead);
    pageHead=(pageHead+1)%32;pagePast=min(pagePast+1,32);pageFuture=0;
}
static int distributeSystems(void){
    if(!canDistribute()){pageMessage="Select two systems with at least one between them on this page.";return 0;}
    int lo=min(rangeSlice,sliceIndex),hi=max(rangeSlice,sliceIndex);
    int freeSpace=selectedY(hi)-selectedY(lo);
    for(int i=lo;i<hi;i++)freeSpace-=systemHeight[i];
    if(freeSpace<0){pageMessage="Too little room between the selected systems.";return 0;}
    int shifts[MAX_SLICES],y=selectedY(lo),changed=0;
    for(int i=lo+1;i<hi;i++){
        y+=systemHeight[i-1];
        /* Round cumulative gaps so the last system never drifts. */
        int pos=y+MulDiv(freeSpace,i-lo,hi-lo);
        shifts[i]=pos-nominalY[i];
        if(magnitude(shifts[i])>MAX_SHIFT){pageMessage="Distribution exceeds the offset limit.";return 0;}
        if(pos!=selectedY(i))changed=1;
    }
    if(changed){
        rememberPage();
        for(int i=lo+1;i<hi;i++)placements[i].shift=shifts[i];
    }
    pageMessage=changed?"Gaps distributed":"Gaps already even";return 1;
}
static void formatSlice(char *s1,int i){
    static SystemSpec spec;const SystemSpec *p=&cfg;
    if(assembly||i!=sliceIndex){readSpec(slices[i].data,&spec);p=&spec;}
    if(assembly)wsprintfA(s1,"%d.  p.%d   %d bar%s",i+1,pageOf[i]+1,p->bars,p->bars==1?"":"s");
    else wsprintfA(s1,"Slice %d       %d staff rows       %d bar%s",i+1,p->count,p->bars,p->bars==1?"":"s");
}
static void fillSlices(HWND boxList){
    SendMessageA(boxList,WM_SETREDRAW,FALSE,0);
    SendMessageA(boxList,LB_RESETCONTENT,0,0);
    for(int j=0;j<sliceCount;j++){
        char name[96];formatSlice(name,j);SendMessageA(boxList,LB_ADDSTRING,0,(LPARAM)name);
    }
    SendMessageA(boxList,LB_SETCURSEL,sliceIndex,0);
    SendMessageA(boxList,WM_SETREDRAW,TRUE,0);InvalidateRect(boxList,NULL,TRUE);
}
static void paginate(int count,const SystemSpec *pending){
    int usable=pageSpan();pageCount=0;
    static SystemSpec tmp;
    for(int i=0;i<count;i++){
        if(pending&&i==count-1){systemHeight[i]=MulDiv(systemRows(pending,1,NULL),specSpace(pending),10);continue;}
        Project *p=slices[i].data;
        readSpec(p,&tmp);
        systemHeight[i]=MulDiv(systemRows(&tmp,1,NULL),specSpace(&tmp),10);
    }
    for(int start=0;start<count;){
        int end=start+1,sum=systemHeight[start];
        while(end<count&&!placements[end].breakBefore&&sum+systemHeight[end]+17500*(end-start)<=usable)
            sum+=systemHeight[end++];
        int y=0;
        for(int j=start;j<end;j++){
            nominalY[j]=y+(j==start?0:MulDiv(usable-sum,j-start,end-start-1));
            pageOf[j]=pageCount;y+=systemHeight[j];
        }
        pageCount++;start=end;
    }
}
/* The last system of a two-system page starts at the bottom margin.
   After NXT it may be in the middle. Keep hand-placed systems at their
   page coordinates and let untouched systems follow equal spacing. */
static void reflowAppend(const SystemSpec *next){
    int n=sliceCount-1,oldY[MAX_SLICES];
    paginate(n,NULL);
    for(int i=0;i<n;i++)oldY[i]=nominalY[i];
    paginate(n+1,next);
    for(int i=0;i<n;i++)if(placements[i].shift){
        int shift=placements[i].shift+oldY[i]-nominalY[i];
        placements[i].shift=magnitude(shift)<=MAX_SHIFT?shift:0;
    }
}
/* Repair only completely off-sheet systems, once on entering Layout.
   Repainting must never change an offset or counteract Undo. */
static void recoverOffPage(void){
    int changed=0;
    for(int i=0;i<sliceCount;i++){
        int top=10*paper.top+selectedY(i);
        if(!placements[i].shift||(top+systemHeight[i]>0&&top<10*paper.height))continue;
        if(!changed)rememberPage();
        placements[i].shift=0;changed=1;
    }
    if(changed)pageMessage="Off-page systems reset   Ctrl+Z to undo";
}
static void preparePages(void){
    paginate(sliceCount,NULL);
    for(int j=0;j<pageTexts.count;j++)pageCount=max(pageCount,pageTexts.item[j].page+1);
    if(pageOverride>=pageCount)pageOverride=-1;
    assemblyPage=pageOverride>=0?pageOverride:pageOf[sliceIndex];
    if(rangeSlice>=sliceCount||(rangeSlice>=0&&pageOf[rangeSlice]!=assemblyPage))rangeSlice=-1;
    if(listDirty&&sliceList){fillSlices(sliceList);listDirty=0;}
}
static void restorePage(HWND win,int redo){
    if(redo?!pageFuture:!pagePast)return;
    if(!redo)pageHead=(pageHead+31)%32;
    static PageState old;PageState *q=pageHistory+pageHead;
    Project *active=slices[sliceIndex].data;
    capturePage(&old);
    int changedOrder=sliceCount!=q->count;
    for(int i=0;!changedOrder&&i<sliceCount;i++)if(slices[i].data!=q->slot[i].data)changedOrder=1;
    sliceCount=q->count;sliceIndex=q->index;pageOverride=q->view;pageTexts=q->texts;pageTextIndex=-1;
    CopyMemory(slices,q->slot,sizeof slices);CopyMemory(placements,q->place,sizeof placements);
    *q=old;
    /* Undoing removal restores the deleted selection, not the
       neighbour selected by the removal. Reorders follow identity. */
    if(sliceCount<=old.count)
        for(int i=0;i<sliceCount;i++)if(slices[i].data==active){sliceIndex=i;break;}
    if(changedOrder)rangeSlice=-1;
    if(redo){pageHead=(pageHead+1)%32;pagePast++;pageFuture--;}
    else{pagePast--;pageFuture++;}
    pageMessage=redo?"Redo":"Undo";listDirty=1;preparePages();InvalidateRect(win,NULL,FALSE);
}
static int arrangeSlice(int target,int remove){
    int i=sliceIndex;
    if(!assembly||pageOf[i]!=assemblyPage||target<0||target>=sliceCount||(!remove&&target==i))return 0;
    if(remove&&sliceCount==1){pageMessage="Keep at least one slice.";return 0;}
    rememberPage();
    Slot slot=slices[i];Placement place=placements[i];
    if(remove){
        for(int j=i;j+1<sliceCount;j++){slices[j]=slices[j+1];placements[j]=placements[j+1];}
        sliceCount--;ZeroMemory(slices+sliceCount,sizeof(Slot));ZeroMemory(placements+sliceCount,sizeof(Placement));
        sliceIndex=min(i,sliceCount-1);
    }else{
        int step=target>i?1:-1;
        for(int j=i;j!=target;j+=step){slices[j]=slices[j+step];placements[j]=placements[j+step];}
        slices[target]=slot;placements[target]=place;sliceIndex=target;
    }
    rangeSlice=-1;pageOverride=pageTextIndex=-1;listDirty=1;preparePages();
    pageMessage=remove?"Slice removed   Ctrl+Z to undo":"Slice reordered   Ctrl+Z to undo";
    return 1;
}
static const Positions *loadForPage(int i){
    unpackSlice(slices[i].data);
    const Positions *painting=slices[i].positions;
    if(painting&&(painting->width!=plateWidth()||painting->reference!=sliceSpace()))painting=NULL;
    fillPreview(!painting);return painting;
}
static void renderPacked(int i,int x,int top){
    const Positions *positions=loadForPage(i);
    pageOriginX=MulDiv(x,zoom,10);
    pageOriginY=MulDiv(top,zoom,10)+MulDiv(selectedY(i),zoom,PAGE_SCALE);
    paintSystem(0,0,0,positions);
    pageOriginX=pageOriginY=0;
}
/* Screen-only dimensions. Map the exact staff-line coordinates to
   device space before drawing the fixed-size lettering and arrows. */
#define DIMENSION_GUTTER 88
static void gapDimension(int i,int x,int y){
    int gap=gapAbove(i);
    POINT tips[2]={{x,y},{x,y}};
    LPtoDP(dc,tips,2);
    tips[0].y+=MulDiv(selectedY(i-1)+systemHeight[i-1],zoom,PAGE_SCALE);
    tips[1].y+=MulDiv(selectedY(i),zoom,PAGE_SCALE);
    int state=deviceSpace();
    int a=tips[0].y,b=tips[1].y,mid=(a+b)/2;
    int axis=max(LEFT_PANEL+DIMENSION_GUTTER-8,tips[0].x-max(16,zoom*3));
    COLORREF ink=gap<0?RED:inPageRange(i)&&inPageRange(i-1)?TEAL:GUIDE_INK;
    int outside=b-a<16;
    for(int j=0;j<2;j++){
        int py=tips[j].y,dir=(j?-1:1)*(outside?-1:1);
        box(axis-4,py,max(10,tips[0].x-axis+1),1,ink);
        for(int k=0;k<6;k++)box(axis-k/2,py+dir*k,1+2*(k/2),1,ink);
    }
    int extra=outside?9:0;
    box(axis,min(a,b)-extra,1,magnitude(b-a)+1+2*extra,ink);
    char text[32];unitText(text,gap,layoutUnit,1);
    SelectObject(dc,ui);SetTextColor(dc,ink);
    /* Keep pale lettering readable on both the page and gray desktop. */
    if(ink==GUIDE_INK){SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(62,77,94));}
    RECT rect={axis-DIMENSION_GUTTER+8,mid-11,axis-8,mid+11};
    DrawTextA(dc,text,-1,&rect,DT_RIGHT|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    RestoreDC(dc,state);
}
static int pageWarning;
static void renderPageText(int marginX,int marginY,int screen){
    int state=SaveDC(dc);
    SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,10,10,NULL);SetViewportExtEx(dc,zoom,zoom,NULL);
    int ox=marginX-physical(paper.left),oy=marginY-physical(paper.top);
    for(int i=0;i<pageTexts.count;i++){
        PageText *q=pageTexts.item+i;RECT *r=textBox+i;
        SetRectEmpty(r);if(q->page!=assemblyPage||((q->center&2)&&!shadows()))continue;
        ghost=!!(q->center&2);
        int x=ox+physical((q->center&1)?paper.width/2:q->x),y=oy+physical(q->y);
        drawRichCentered(&q->rich,-1,x,y,r,(q->center&1)?0:-1);ghost=0;
        if(screen&&i==pageTextIndex){
            int st=deviceSpace();
            RECT frame=*r;InflateRect(&frame,3,3);FrameRect(dc,&frame,GetSysColorBrush(COLOR_HIGHLIGHT));RestoreDC(dc,st);
        }
    }
    RestoreDC(dc,state);
}
static int editPageText(HWND win,int index,int x,int y,int center){
    if(index<0&&pageTexts.count>=MAX_PAGE_TEXT){pageMessage="Page text limit reached.";return 0;}
    static Mark temp;ZeroMemory(&temp,sizeof temp);
    if(index>=0)temp.rich=pageTexts.item[index].rich;
    if(!editRichDialog(win,index<0?NULL:&temp))return 0;
    rememberPage();
    if(index<0){index=pageTexts.count++;PageText *q=pageTexts.item+index;ZeroMemory(q,sizeof *q);q->page=assemblyPage;q->x=x;q->y=y;q->center=center;}
    pageTexts.item[index].rich=working;pageTextIndex=index;rangeSlice=-1;
    pageMessage="Page text applied   Ctrl+Z to undo";InvalidateRect(win,NULL,FALSE);return 1;
}
static void removePageText(HWND win){
    if(pageTextIndex<0)return;
    rememberPage();int i=pageTextIndex;
    for(;i+1<pageTexts.count;i++)pageTexts.item[i]=pageTexts.item[i+1];
    pageTexts.count--;pageTextIndex=-1;preparePages();InvalidateRect(win,NULL,FALSE);
}
static int pageTextMove(int x,int y,int commit){
    if(pageTextIndex<0)return 0;
    PageText *q=pageTexts.item+pageTextIndex;
    int start=(q->center&1)?paper.width/2-MulDiv(textBox[pageTextIndex].right-textBox[pageTextIndex].left,PAGE_SCALE,20*max(1,zoom)):q->x;
    int nx=start,ny=q->y;
    nx=max(0,min(paper.width,nx+x));ny=max(0,min(paper.height,ny+y));
    if((!x||nx==start)&&ny==q->y)return 0;
    if(commit)rememberPage();
    if(x){q->center&=2;q->x=nx;}q->y=ny;return 1;
}

static void drawLayout(int x,int y){
    pageX=x;pageY=y;pageWarning=0;int prev=-1;
    for(int i=0;i<sliceCount;i++){
        SetRectEmpty(sliceBox+i);
        if(pageOf[i]!=assemblyPage)continue;
        int top=y+pageTicks(selectedY(i)),bottom=y+pageTicks(selectedY(i)+systemHeight[i]);
        int warn=top<y||bottom>y+usableHeight()||(prev>=0&&top<prev);
        prev=bottom;pageWarning|=warn;
        RECT *r=sliceBox+i;SetRect(r,x,top-18,x+usableWidth(),bottom+18);
        LPtoDP(dc,(POINT *)r,2);
        if(i==sliceIndex||i==rangeSlice||warn){
            COLORREF color=warn?RED:TEAL;
            int w=max(2,14/zoom);
            box(x-22,top,w,bottom-top+1,color);
            box(x-22,top,14,w,color);box(x-22,bottom,14,w,color);
        }
        renderPacked(i,x,y);pageWarning|=!!overflow||!!crowding;
    }
    for(int i=1;i<sliceCount;i++)if(pageOf[i]==assemblyPage&&pageOf[i-1]==assemblyPage)
        gapDimension(i,x,y);
    renderPageText(x,y,1);
}
static void assemblyStatus(char *b){
    if(pageTextIndex>=0&&pageTextIndex<pageTexts.count){
        PageText *q=pageTexts.item+pageTextIndex;char x[32],y[32];
        unitText(x,10*((q->center&1)?paper.width/2:q->x),layoutUnit,1);unitText(y,10*q->y,layoutUnit,1);
        wsprintfA(b,"LAYOUT   Page %d   Text   X %s   Y %s   %s   Double-click edits",assemblyPage+1,x,y,(q->center&1)?"Centered":"Left aligned");
        if(pageMessage){lstrcatA(b,"   ");lstrcatA(b,pageMessage);}return;
    }
    if(pageOf[sliceIndex]!=assemblyPage){wsprintfA(b,"LAYOUT   Page %d   PTX adds page text   PgUp / PgDn change page",assemblyPage+1);return;}

    char gap[24],off[24],w[24],h[24];unitText(w,paper.width*10,layoutUnit,0);unitText(h,paper.height*10,layoutUnit,1);
    int i=sliceIndex;unitText(off,placements[i].shift,layoutUnit,1);
    wsprintfA(b,"LAYOUT   %s x %s    Slice %d    Y offset %s",w,h,i+1,off);
    if(i&&pageOf[i]==pageOf[i-1]){
        unitText(gap,gapAbove(i),layoutUnit,1);
        wsprintfA(b+lstrlenA(b),"    Gap above %s",gap);
    }
    if(rangeSlice>=0)wsprintfA(b+lstrlenA(b),"   Systems %d-%d",min(i,rangeSlice)+1,max(i,rangeSlice)+1);
    if(pageMessage){lstrcatA(b,"   ");lstrcatA(b,pageMessage);}
    else lstrcatA(b,rangeSlice>=0?"   D distribute":"    B page break");
    if(pageWarning)lstrcatA(b,"   Check fit / overlap");
}
static void assemblyMode(HWND win,int enter){
    if(enter==assembly)return;
    rangeSlice=-1;pageTextIndex=pageOverride=dragText=-1;pageMessage=NULL;pageHead=pagePast=pageFuture=0;
    if(enter){
        if(!storeSlice()){notice="Unable to prepare Layout.";return;}
        editorSlot=sliceIndex;editorStaff=s.staff;editorTick=s.t;editorPitch=s.pitch;
        holdSlices();editorZoom=zoom;assemblyZoom=0;assembly=1;listDirty=1;
        clearEdits();cancelSpan();selected=signStaff=-1;noteFocus=0;
        preparePages();recoverOffPage();
    }else{
        int returning=editorSlot<heldCount&&heldSlices[editorSlot].data==slices[sliceIndex].data;
        releaseSlices();assembly=0;zoom=editorZoom;dragSlice=-1;
        unpackSlice(slices[sliceIndex].data);resetView();
        if(returning&&editorStaff>=0&&editorStaff<cfg.count&&editorTick>=0&&editorTick<=endOf(editorStaff)){
            s.staff=editorStaff;s.t=editorTick;s.pitch=editorPitch;
        }
    }
    panX=scrollY=0;cmdWidth=0;
    if(win){SetWindowTextA(entry,"");SetFocus(win);InvalidateRect(win,NULL,FALSE);}
}
static void selectSlice(HWND win,int i){
    if(assembly){
        rangeSlice=-1;pageTextIndex=pageOverride=-1;pageMessage=NULL;
        if(i>=0&&i<sliceCount){
            if(pageOf[sliceIndex]!=pageOf[i])panX=scrollY=0;
            sliceIndex=i;assemblyPage=pageOf[i];SendMessageA(sliceList,LB_SETCURSEL,i,0);
        }
        SetFocus(win);
    }else{
        int mode=setup;
        if(mode&&stage!=COMMAND){lstrcpyA(feedback,"Finish the current prompt first.");return;}
        if(i<0||i>=sliceCount){
            if(mode)lstrcpyA(feedback,"No slice in that direction.");
            else notice="Choose an existing slice number.";
        }else{
            if(mode){finishSetup(win,1);if(setup)return;}
            if(!goSlice(i))notice="Unable to switch slices.";
            if(mode)editSetup(win);else SetFocus(win);
        }
    }
    InvalidateRect(win,NULL,FALSE);
}
static void pickSystem(HWND win,int i,int extend){
    if(i<0||i>=sliceCount)return;
    int start=extend?(rangeSlice>=0?rangeSlice:sliceIndex):-1;
    if(start>=0&&pageOf[start]!=pageOf[i]){
        pageMessage="Select systems on one page.";SendMessageA(sliceList,LB_SETCURSEL,sliceIndex,0);
        SetFocus(win);InvalidateRect(win,NULL,FALSE);return;
    }
    selectSlice(win,i);if(start!=i)rangeSlice=start;
}
static void navigateSlice(HWND win,int op){
    if(stage!=COMMAND){lstrcpyA(feedback,"Finish the current prompt first.");return;}
    if(op==514){
        if(assembly)assemblyMode(win,0);
        if(setup){finishSetup(win,1);if(setup)return;}
        nextSystem(win);
    }else if(op==860)sliceDialog(win);
    else selectSlice(win,(appending?sliceCount:sliceIndex)+(op==515?-1:1));
}
static void shiftSlice(HWND win,int value){
    if(pageOf[sliceIndex]!=assemblyPage)return;
    value=min(MAX_SHIFT,max(-MAX_SHIFT,value));
    if(dragSlice<0&&value!=placements[sliceIndex].shift)rememberPage();
    pageMessage=NULL;placements[sliceIndex].shift=value;
    InvalidateRect(win,NULL,FALSE);
}
static void toggleBreak(HWND win){
    if(sliceIndex&&pageOf[sliceIndex]==assemblyPage){rememberPage();rangeSlice=-1;pageMessage=NULL;placements[sliceIndex].breakBefore^=1;listDirty=1;preparePages();InvalidateRect(win,NULL,FALSE);}
}
static void launchPanel(HWND win,DLGPROC proc){
    struct {DLGTEMPLATE d;WORD menu,cls,title;} f={0};
    f.d.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    f.d.cx=220;f.d.cy=178;
    DialogBoxIndirectParamA(GetModuleHandleA(NULL),&f.d,win,proc,0);
    SetFocus(setup?entry:win);InvalidateRect(win,NULL,FALSE);
}
static INT_PTR CALLBACK sliceProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        SetWindowTextA(w,"Ursus - Slices");
        SetWindowPos(w,NULL,0,0,340,344,SWP_NOMOVE|SWP_NOZORDER);
        HWND l=field(w,41,"LISTBOX","",12,12,296,LBS_NOTIFY|WS_VSCROLL|WS_BORDER);
        MoveWindow(l,12,12,296,242,TRUE);fillSlices(l);
        field(w,IDOK,"BUTTON","Go to slice",112,260,94,BS_DEFPUSHBUTTON);
        field(w,IDCANCEL,"BUTTON","Cancel",214,260,94,BS_PUSHBUTTON);
        SetFocus(l);return FALSE;
    }
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,0);return TRUE;}
    if(msg==WM_COMMAND&&(LOWORD(wp)==IDOK||HIWORD(wp)==LBN_DBLCLK)){
        int i=SendDlgItemMessageA(w,41,LB_GETCURSEL,0,0);HWND parent=GetParent(w);
        EndDialog(w,1);if(i>=0)selectSlice(parent,i);return TRUE;
    }
    return FALSE;
}
static void sliceDialog(HWND win){launchPanel(win,sliceProc);}
static int dialogUnit;
static void setMM(HWND w,int id,int value){char buf[24];unitText(buf,10*value,dialogUnit,0);SetDlgItemTextA(w,id,buf);}
static int getMM(HWND w,int id){char buf[24];GetDlgItemTextA(w,id,buf,24);return pageValue(buf,dialogUnit);}
static void applyPaper(Paper p){
    paper=p;listDirty=1;panX=scrollY=0;follow=1;
    if(assembly){rangeSlice=-1;pagePast=pageFuture=0;pageMessage=NULL;preparePages();}
}
static INT_PTR CALLBACK pageProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        dialogUnit=layoutUnit;SetWindowTextA(w,"Ursus - Page setup");
        SetWindowPos(w,NULL,0,0,382,335,SWP_NOMOVE|SWP_NOZORDER);
        field(w,0,"STATIC","Paper",14,17,75,0);
        HWND list=field(w,50,"COMBOBOX","",98,12,248,CBS_DROPDOWNLIST|WS_VSCROLL);
        MoveWindow(list,98,12,248,220,TRUE);
        int pick=NFORMATS;
        for(int i=0;i<NFORMATS;i++){
            SendMessageA(list,CB_ADDSTRING,0,(LPARAM)formats[i].label);
            if(paper.width==formats[i].w&&paper.height==formats[i].h)pick=i;
        }
        SendMessageA(list,CB_ADDSTRING,0,(LPARAM)"Custom");
        SendMessageA(list,CB_SETCURSEL,pick,0);
        const char *labels[]={"Width","Height","Left","Right","Top","Bottom"};
        int v[]={paper.width,paper.height,paper.left,paper.right,paper.top,paper.bottom};
        for(int i=0;i<6;i++){
            int x=14+174*(i%2),y=i<2?53:131+(i/2-1)*34;
            field(w,0,"STATIC",labels[i],x,y+4,68,0);
            field(w,51+i,"EDIT","",x+80,y,78,ES_AUTOHSCROLL);setMM(w,51+i,v[i]);
        }
        field(w,0,"STATIC","Layout units",14,99,130,0);
        HWND unit=field(w,58,"COMBOBOX","",154,94,104,CBS_DROPDOWNLIST|WS_VSCROLL);
        MoveWindow(unit,154,94,104,145,TRUE);
        for(int j=0;j<5;j++)SendMessageA(unit,CB_ADDSTRING,0,(LPARAM)units[j]);
        SendMessageA(unit,CB_SETCURSEL,dialogUnit,0);
        field(w,57,"BUTTON","Rotate",14,204,80,BS_PUSHBUTTON);
        field(w,0,"STATIC","Applies to all slices",107,209,240,0);
        field(w,IDOK,"BUTTON","Apply",158,245,90,BS_DEFPUSHBUTTON);
        field(w,IDCANCEL,"BUTTON","Cancel",256,245,90,BS_PUSHBUTTON);
        return TRUE;
    }
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)==58&&HIWORD(wp)==CBN_SELCHANGE){
        int v[6];for(int i=0;i<6;i++){
            v[i]=getMM(w,51+i);
            if(v[i]<0){
                SendDlgItemMessageA(w,58,CB_SETCURSEL,dialogUnit,0);
                SetFocus(GetDlgItem(w,51+i));MessageBeep(MB_ICONEXCLAMATION);return TRUE;
            }
        }
        dialogUnit=SendDlgItemMessageA(w,58,CB_GETCURSEL,0,0);
        for(int i=0;i<6;i++)setMM(w,51+i,v[i]);
    }else if(LOWORD(wp)==50&&HIWORD(wp)==CBN_SELCHANGE){
        int i=SendDlgItemMessageA(w,50,CB_GETCURSEL,0,0);
        if(i>=0&&i<NFORMATS){setMM(w,51,formats[i].w);setMM(w,52,formats[i].h);}
    }else if(LOWORD(wp)==57){
        int a=getMM(w,51),b=getMM(w,52);
        if(a>0&&b>0){setMM(w,51,b);setMM(w,52,a);SendDlgItemMessageA(w,50,CB_SETCURSEL,NFORMATS,0);}
    }else if(LOWORD(wp)==IDOK){
        Paper p={getMM(w,51),getMM(w,52),getMM(w,53),getMM(w,55),getMM(w,54),getMM(w,56)};
        if(!validPaper(p)){MessageBoxA(w,"Use positive dimensions up to 1500 mm and leave at least 50 mm inside the margins.","Page setup",MB_OK);return TRUE;}
        layoutUnit=dialogUnit;applyPaper(p);EndDialog(w,1);
    }else return FALSE;
    return TRUE;
}
static void pageDialog(HWND win){launchPanel(win,pageProc);}
static int pageAction(HWND win,const char *v){
    if(lstrlenA(v)>4&&v[0]=='U'&&v[1]=='N'&&v[2]=='T'&&v[3]==' '){
        int u=unitIndex(v+4);if(u<0)return rejectLine(win,"Use UNT mm, cm, in, pt or pc.");
        layoutUnit=u;pageMessage=NULL;
    }
    else if(!lstrcmpA(v,"NXT"))navigateSlice(win,514);
    else if(!lstrcmpA(v,"PRE"))navigateSlice(win,515);
    else if(!lstrcmpA(v,"NXS"))navigateSlice(win,516);
    else if(!lstrcmpA(v,"SLC"))navigateSlice(win,860);
    else if(v[0]=='S'&&v[1]=='L'&&v[2]=='C'&&v[3]==' '){
        int n=decimal(v+4);
        if(n<1||n>sliceCount)return rejectLine(win,"Use SLC followed by an existing slice number.");
        selectSlice(win,n-1);
    }
    else if(!lstrcmpA(v,"PAG"))pageDialog(win);
    else if(lstrlenA(v)>3&&v[3]==' '&&((v[0]=='P'&&v[1]=='A'&&v[2]=='G')||(v[0]=='M'&&v[1]=='G'&&v[2]=='N'))){
        char buf[256];lstrcpynA(buf,v+4,256);
        char *words[5],*p=buf;int count=0;
        while(*p&&count<5){
            while(*p==' ')p++;if(!*p)break;
            words[count++]=p;while(*p&&*p!=' ')p++;if(*p)*p++=0;
        }
        Paper next=paper;
        if(*v=='M'&&count==4){
            next.left=pageValue(words[0],layoutUnit);next.top=pageValue(words[1],layoutUnit);next.right=pageValue(words[2],layoutUnit);next.bottom=pageValue(words[3],layoutUnit);
        }else if(*v=='P'&&count==2){
            next.width=pageValue(words[0],layoutUnit);next.height=pageValue(words[1],layoutUnit);
        }else{
            next.width=0;
            if(*v=='P'&&count==1)for(int i=0;i<NFORMATS;i++)if(!lstrcmpA(words[0],formats[i].code)){
                next.width=formats[i].w;next.height=formats[i].h;
            }
        }
        if(!validPaper(next))return rejectLine(win,"Use PAG A4 or PAG width height. MGN takes left, top, right and bottom.");
        applyPaper(next);
    }else if(assembly){
        if(!lstrcmpA(v,"PTX")){
            editPageText(win,pageTextIndex,paper.width/2,paper.top/2,1);
        }else if(lstrlenA(v)>4&&v[0]=='P'&&v[1]=='T'&&v[2]=='X'&&v[3]==' '){
            char buf[256];lstrcpynA(buf,v+4,256);char *p=buf;while(*p&&*p!=' ')p++;
            if(*p)*p++=0;while(*p==' ')p++;
            int center=!lstrcmpA(buf,"CENTER"),x=center?paper.width/2:pageValue(buf,layoutUnit),y=pageValue(p,layoutUnit);
            if(x<0||y<0||x>paper.width||y>paper.height)return rejectLine(win,"Use PTX CENTER y or PTX x y within the page.");
            else editPageText(win,-1,x,y,center);
        }else if(!lstrcmpA(v,"PXC")){
            if(pageTextIndex>=0&&!(pageTexts.item[pageTextIndex].center&1)){rememberPage();pageTexts.item[pageTextIndex].center|=1;}
        }else if(!lstrcmpA(v,"PTD"))removePageText(win);
        else if(!lstrcmpA(v,"PBK"))toggleBreak(win);
        else if(!lstrcmpA(v,"SLD"))arrangeSlice(sliceIndex,1);
        else if(!lstrcmpA(v,"SLU"))arrangeSlice(sliceIndex-1,0);
        else if(!lstrcmpA(v,"SLN"))arrangeSlice(sliceIndex+1,0);
        else if(lstrlenA(v)>4&&v[0]=='S'&&v[1]=='L'&&v[2]=='M'&&v[3]==' '){
            int n=decimal(v+4);
            if(n<1||n>sliceCount)return rejectLine(win,"Use SLM followed by an existing slice number.");
            arrangeSlice(n-1,0);
        }
        else if(!lstrcmpA(v,"DST"))distributeSystems();
        else if(!lstrcmpA(v,"RST"))shiftSlice(win,0);
        else if(lstrlenA(v)>4&&v[0]=='Y'&&v[1]=='O'&&v[2]=='F'&&v[3]==' '){
            const char *p=v+4;int neg=*p=='-';if(neg||*p=='+')p++;
            int um=lengthUM(p,layoutUnit);
            if(um<0)return rejectLine(win,"Use YOF -2mm or YOF 6pt.");
            else shiftSlice(win,neg?-um:um);
        }
        else if(*v)return rejectLine(win,"Unknown Layout command. Press F1 for the command index.");
    }else return 0;
    SetWindowTextA(entry,"");if(setup){feedback[0]=0;SetFocus(entry);}else SetFocus(win);
    InvalidateRect(win,NULL,FALSE);return 1;
}
static int assemblyEvent(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
        if((short)LOWORD(lp)<LEFT_PANEL)return 1;
        POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};SetFocus(win);
        if(!(wp&MK_SHIFT))for(int i=pageTexts.count-1;i>=0;i--)if(pageTexts.item[i].page==assemblyPage&&PtInRect(textBox+i,pt)){
            pageTextIndex=i;rangeSlice=-1;pageMessage=NULL;
            if(msg==WM_LBUTTONDBLCLK)editPageText(win,i,0,0,0);
            else{dragText=i;textStart=pt;textOrigin=pageTexts.item[i];SetCapture(win);}
            InvalidateRect(win,NULL,FALSE);return 1;
        }
        pageTextIndex=-1;

        for(int i=0;i<sliceCount;i++)if(PtInRect(sliceBox+i,pt)){
            pickSystem(win,i,wp&MK_SHIFT);
            if(wp&MK_SHIFT)break;
            if(msg==WM_LBUTTONDBLCLK)switchWorkspace(win,VK_F4);
            else{dragSlice=i;dragOffset=placements[i].shift;dragY=pt.y;SetCapture(win);}
            break;
        }
        return 1;
    }
    if(msg==WM_CAPTURECHANGED&&dragText>=0){
        pageTexts.item[dragText]=textOrigin;dragText=-1;InvalidateRect(win,NULL,FALSE);return 1;
    }
    if((msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP)&&dragText>=0){
        int dx=snapUnit(MulDiv((short)LOWORD(lp)-textStart.x,PAGE_SCALE,zoom),pageStep(0));
        int dy=snapUnit(MulDiv((short)HIWORD(lp)-textStart.y,PAGE_SCALE,zoom),pageStep(0));
        pageTexts.item[dragText]=textOrigin;
        int changed=pageTextMove(MulDiv(dx,1,10),MulDiv(dy,1,10),msg==WM_LBUTTONUP);
        if(msg==WM_LBUTTONUP){dragText=-1;ReleaseCapture();if(changed)pageMessage="Page text moved";}
        InvalidateRect(win,NULL,FALSE);return 1;
    }
    if(msg==WM_CAPTURECHANGED&&dragSlice>=0){
        placements[dragSlice].shift=dragOffset;dragSlice=-1;InvalidateRect(win,NULL,FALSE);return 1;
    }
    if((msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP)&&dragSlice>=0){
        int d=MulDiv((short)HIWORD(lp)-dragY,PAGE_SCALE,zoom);
        shiftSlice(win,dragOffset+snapUnit(d,pageStep(0)));
        if(msg==WM_LBUTTONUP){
            int value=placements[dragSlice].shift;
            if(value!=dragOffset){
                placements[dragSlice].shift=dragOffset;rememberPage();placements[dragSlice].shift=value;
            }
            dragSlice=-1;ReleaseCapture();
        }
        return 1;
    }
    if(msg==WM_MOUSEWHEEL&&(LOWORD(wp)&MK_CONTROL)){
        assemblyZoom=max(1,min(48,zoom+GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA))-zoomFit;
        InvalidateRect(win,NULL,FALSE);return 1;
    }
    if(msg==WM_RBUTTONUP)return 1;
    if(msg!=WM_KEYDOWN)return 0;
    if(dragSlice>=0||dragText>=0){if(wp==VK_ESCAPE)ReleaseCapture();return 1;}
    int ctrl=GetKeyState(VK_CONTROL)<0;
    if(ctrl&&(wp=='Z'||wp=='Y'))restorePage(win,wp=='Y'||GetKeyState(VK_SHIFT)<0);
    else if(pageTextIndex>=0&&(wp>=VK_LEFT&&wp<=VK_DOWN)){
        int step=MulDiv(pageStep(GetKeyState(VK_SHIFT)<0),1,10);
        pageTextMove((wp==VK_RIGHT?step:wp==VK_LEFT?-step:0),(wp==VK_DOWN?step:wp==VK_UP?-step:0),1);InvalidateRect(win,NULL,FALSE);
    }else if(pageTextIndex>=0&&wp=='H'&&GetKeyState(VK_CONTROL)>=0){
        if(!(lp&(1L<<30))){rememberPage();pageTexts.item[pageTextIndex].center^=2;InvalidateRect(win,NULL,FALSE);}
    }else if(pageTextIndex>=0&&wp==VK_DELETE)removePageText(win);
    else if(pageTextIndex>=0&&wp==VK_RETURN)editPageText(win,pageTextIndex,0,0,0);
    else if(pageTextIndex>=0&&wp==VK_ESCAPE){pageTextIndex=-1;InvalidateRect(win,NULL,FALSE);}

    else if(wp=='D'&&!ctrl){distributeSystems();InvalidateRect(win,NULL,FALSE);}
    else if(wp==VK_ESCAPE&&rangeSlice>=0){rangeSlice=-1;pageMessage=NULL;InvalidateRect(win,NULL,FALSE);}
    else if(wp==VK_UP||wp==VK_DOWN){
        int d=pageStep(GetKeyState(VK_SHIFT)<0);
        shiftSlice(win,placements[sliceIndex].shift+(wp==VK_DOWN?d:-d));
    }else if(wp==VK_HOME)shiftSlice(win,0);
    else if(wp=='B'&&!ctrl&&!(lp&(1L<<30)))toggleBreak(win);
    else if(wp==VK_RETURN||wp==VK_ESCAPE)switchWorkspace(win,VK_F4);
    else if(wp==VK_LEFT||wp==VK_RIGHT)pickSystem(win,sliceIndex+(wp==VK_RIGHT?1:-1),GetKeyState(VK_SHIFT)<0);
    else if(wp==VK_PRIOR||wp==VK_NEXT){
        if(ctrl)navigateSlice(win,wp==VK_PRIOR?515:516);
        else{
            int page=assemblyPage+(wp==VK_NEXT?1:-1);
            if(page>=0&&page<pageCount){
                int i=0;while(i<sliceCount&&pageOf[i]!=page)i++;
                if(i<sliceCount)selectSlice(win,i);
                else{pageOverride=assemblyPage=page;rangeSlice=pageTextIndex=-1;panX=scrollY=0;InvalidateRect(win,NULL,FALSE);}
            }
        }
    }else if(ctrl&&wp=='0'){assemblyZoom=0;panX=scrollY=0;InvalidateRect(win,NULL,FALSE);}
    else if(wp==VK_OEM_2||wp==VK_DIVIDE)SetFocus(entry);
    else if(wp==VK_F8||(wp>=VK_F2&&wp<=VK_F5)||wp==VK_F11||wp==VK_F12||(ctrl&&(wp=='S'||wp=='O'||wp=='N')))return 0;
    return 1;
}


