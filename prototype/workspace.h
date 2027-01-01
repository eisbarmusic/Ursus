/* Fixed device-size chrome. All engraving coordinates stay in staff spaces. */
#define STRIP 40
#define TOPBAR 30
static int showPalette=1;
#define DOCK (showPalette?172:0)
#define LEFT_PANEL DOCK
static int inspectorWidth;
#define RIGHT_PANEL (assembly?154:inspectorWidth)
static HWND zoomTools[3];
static int zoomFit;
#define BLUE RGB(35,87,137)
#define ACCENT RGB(173,62,37)
#define PANEL GetSysColor(COLOR_BTNFACE)
#define DARK GetSysColor(COLOR_BTNTEXT)
#define COUNT_OF(a) ((int)(sizeof(a)/sizeof(*(a))))
static int workspace(void){return assembly?8:setup&&setup!=ENGRAVE_LAYOUT?1:s.preview?4:2;}
static HFONT paletteFont;
static int hot=-1;
enum {DISTRIBUTE=891,LAYOUT_EDIT=892,MARY_SAMPLE=893};
static int rangeSlice=-1,pagePast,pageFuture;
static int canDistribute(void){
    return assembly&&pageOf[sliceIndex]==assemblyPage&&rangeSlice>=0&&rangeSlice<sliceCount&&pageOf[rangeSlice]==pageOf[sliceIndex]&&magnitude(rangeSlice-sliceIndex)>1;
}
typedef struct {int id;const char *name,*caption,*shortcut;HWND control;int visible,checked;} ToolButton;
static ToolButton buttons[]={
    {510,"open","Open project","Ctrl+O"},
    {511,"save","Save project","Ctrl+S"},
    {800,"undo","Undo","Ctrl+Z"},
    {801,"redo","Redo","Ctrl+Shift+Z"},
    {600,"system","System and margins","SYS"},
    {606,"bars","Number of bars","BAR"},
    {613,"rastral","Staff size","RAS"},
    {612,"plate","Plate width","PLT"},
    {602,"clefs","Initial clefs","CLF"},
    {603,"key","Key signature","KSG"},
    {604,"meter","Time signature","TSG"},
    {605,"bracket","Brace or bracket","BRK"},
    {601,"system-barline","Systemic barline","SBL"},
    {611,"barlines","Connect barlines","BLC"},
    {608,"gap","Staff gap","GAP"},
    {609,"edges","Staff edges","EDGE"},
    {614,"key-change","Key change","KSC"},
    {615,"meter-change","Meter change","TSC"},
    {56,"duration-1","Whole note","8"},
    {55,"duration-2","1/2 note","7"},
    {54,"duration-4","1/4 note","6"},
    {53,"duration-8","1/8 note","5"},
    {52,"duration-16","1/16 note","4"},
    {51,"duration-32","1/32 note","3"},
    {50,"duration-64","1/64 note","2"},
    {49,"duration-128","1/128 note","1"},
    {189,"flat","Flat","-"},
    {48,"natural","Natural","0"},
    {187,"sharp","Sharp","="},
    {190,"dot","Rhythm dot","."},
    {82,"rest","Rest","R"},
    {9,"chord","Chord mode","Tab"},
    {501,"repeat","Repeat event","Shift+R"},
    {810,"tuplet","Tuplet ratio","TUP"},
    {705,"treble","Treble change","CLF TR"},
    {706,"bass","Bass change","CLF BA"},
    {707,"remove-clef","Remove clef","CLF NONE"},
    {32,"space","Line up and justify","Space"},
    {700,"beam","Beam range","Shift+B"},
    {701,"unbeam","Remove beam","UNB"},
    {702,"stem-up","Force stems up","SU"},
    {703,"stem-down","Force stems down","SD"},
    {704,"stem-auto","Automatic stems","SO"},
    {723,"flip","Flip selection","X"},
    {720,"slur","Slur","Shift+S"},
    {721,"flat-slur","Flat slur","FSL"},
    {722,"tie","Tie","Shift+T"},
    {724,"text","Text editor","TXT"},
    {730,"crescendo","Crescendo","CRE"},
    {731,"diminuendo","Diminuendo","DIM"},
    {811,"dynamic","Choose dynamic","DYN"},
    {725,"delete-mark","Delete mark","DEL"},
    {732,"accent","Accent","ACC"},
    {733,"staccato","Staccato","STA"},
    {734,"tenuto","Tenuto","TEN"},
    {735,"staccatissimo","Staccatissimo","STI"},
    {736,"marcato","Marcato","MAR"},
    {737,"fermata","Fermata","FER"},
    {738,"trill","Trill","TR"},
    {930,"point","Add point mark","MRK"},
    {931,"articulations","Articulations","..."},
    {932,"ornaments","Ornaments","..."},
    {933,"bowing","Bowing / strings","..."},
    {934,"holds","Fermatas","..."},
    {618,"voices","Voices","VOI"},
    {514,"append","Append","NXT"},
    {515,"previous","Previous","PRE"},
    {516,"next","Next","NXS"},
    {DISTRIBUTE,"distribute","Distribute","DST"},
    {860,"slices","Slice list","SLC"},
    {620,"top","Top inset","TOP"},
    {619,"page","Page size","PAG"},
    {517,"hidden-rest","Hidden rest","HR"},
    {518,"hide","Hide / show","HID"},
    {519,"neglect","Hide and Neglect","HNG"},
    {766,"extensions","Guides","EXT"},
    {616,"rule","Barline type","BLN"},
    {617,"visibility","Visibility","VIS"},
    {984,"haupt","Hauptstimme","HPT"},{985,"neben","Nebenstimme","NBN"},
    {986,"stimme-end","End bracket","STE"},
    {982,"tape","Tape","TAPE"},
    {830,"properties","Properties","PRP"},
    {831,"align","Align text","ALN"},
    {832,"passage","Repeat range","RPT"},
    {833,"group","Beam groups","GRP"},
    {850,"bar-rest","Bar rest","MBR"},
    {983,"columns","Columns","COL"},
    {851,"respace","Respace","RSP"},
    {852,"arpeggio","Arpeggio","ARP"},
    {853,"gliss","Glissando","GLI"},
    {854,"port","Portamento","POR"},
    {855,"linear","Line","LIN"},{856,"ottava","Ottava","OTT"},
    {910,"copy","Copy","CPY"},{911,"paste","Paste","PST"},
    {912,"remove-slice","Remove","SLD"},{913,"earlier","Earlier","SLU"},
    {914,"later","Later","SLN"},{915,"staff-label","Staff label","LBL"},
    {916,"page-text","Page text","PTX"},{917,"center-text","Center text","PXC"},
    {918,"delete-text","Delete text","PTD"},{919,"move-slice","Move to...","SLM"},
    {920,"page-break","Page break","PBK"},{921,"reset-slice","Reset Y","RST"},
    {922,"new-title","New title","PTX"},{923,"spacer","Spacer","SPR"},
    {924,"brace-size","Brace size","BRC"},{925,"key-monitor","Key monitor","KBD"},
    {513,"style","House Style","HST"},{870,"page-export","Export page",""},{872,"page-print","Print page",""},
    {765,"guides","Toggle crosshairs",""},
    {520,"grace","Grace","GRA"},{521,"slash","Slashed","GRS"},
    {522,"end-grace","End grace","GRA OFF"},{523,"drop-grace","Drop last","GRA DEL"},
    {524,"cue","Cue size","CUE"},{525,"cue-on","Cue entry","CUE ON"},{526,"cue-off","End cue","CUE OFF"},
    {940,"break","Split beam","BSB"},{941,"join","Rejoin","BSB 0"},
    {951,"cross-up","Staff above","XST UP"},{952,"cross-down","Staff below","XST DOWN"},
    {953,"cross-home","Home staff","XST HOME"},
};
typedef struct {const char *title;int modes;int ids[9];} ToolGroup;
static const ToolGroup groups[]={
    {"Common",0,{510,511,800,801}},
    {"Page and system",1,{619,612,600,606,620}},
    {"Slices",1,{860,514,515,516}},
    {"Staff heads",1,{602,603,604,605,924,915,513}},
    {"Staff layout",1,{613,618,608,609,601,611}},
    {"Changes",1,{614,615,616,617}},
    {"Duration",2,{56,55,54,53,52,51,50,49}},
    {"Pitch & rhythm",2,{189,48,187,190,82,9,501,810}},
    {"Rests",2,{517,850}},
    {"Clef changes",2,{705,706,707}},
    {"Grace and cue entry",2,{520,521,522,523,525,526}},
    {"Selection",6,{910,911,830,723,518,519,524}},
    {"Passage",2,{832,32}},
    {"Beams and stems",6,{700,701,833,702,703,704,940,941}},
    {"Cross-staff",6,{951,952,953}},
    {"Point marks",6,{930,931,932,933,934}},
    {"Voice indications",6,{984,985,986}},
    {"Phrasing",4,{720,721,722}},
    {"Expression",4,{811,730,731}},
    {"Lines",6,{852,853,854,855,856}},
    {"Text",6,{724}},
    {"Mark editing",4,{831,725,982}},
    {"Sequence",8,{913,914,919,912}},
    {"Placement",8,{DISTRIBUTE,920,921,619}},
    {"Page text",8,{922,916,917,918}},
    {"Output",8,{870,872}},
    {"Spacing",4,{983,851,923,608,609,620}},
    {"Guides",4,{765,766}},
    {"Preferences",6,{513,925}},
};
static ToolButton *findButton(int id){
    for(int i=0;i<COUNT_OF(buttons);i++)if(buttons[i].id==id)return buttons+i;
    return NULL;
}
static HICON loadCustom(const char *name,int size){
    WCHAR path[MAX_PATH];int n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(n>=MAX_PATH)return NULL;
    while(n&&path[n-1]!=L'\\')n--;
    if(n>MAX_PATH-64)return NULL;
    lstrcpyW(path+n,L"Icons\\");n+=6;
    MultiByteToWideChar(CP_ACP,0,name,-1,path+n,MAX_PATH-n);
    lstrcatW(path,L".ico");
    return (HICON)LoadImageW(NULL,path,IMAGE_ICON,size,size,LR_LOADFROMFILE);
}
static HFONT interfaceFont(int height,int weight,const char *name,int italic){
    return CreateFontA(-height,0,0,0,weight,italic,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,0,name);
}
static HICON appIcon;
static void initTools(void){
    paletteFont=interfaceFont(12,400,"Courier New",0);
    appIcon=LoadIconA(GetModuleHandleA(NULL),MAKEINTRESOURCEA(1));
    if(!appIcon)appIcon=loadCustom("Application",32);
}
#define TOOL_BASE 1000
#define MODE_BASE 2000
#define BUTTON_SIZE 24
#define PITCH_X 25
static HWND modes[4];
static int shownMode,shownWidth,shownPalette;
static int groupY[COUNT_OF(groups)],folded[COUNT_OF(groups)];
#define ROW 20
static HWND paletteScroll;
static int firstRow[9],shownHeight,shownRow,scrollWidth;
static int paletteLabel(char *out,ToolButton *b){
    const char *name=b->caption,*code=b->shortcut;
    switch(b->id){
    case 519:name="Neglect";break;
    case 933:name="Strings";break;
    case 951:name="Above";break;
    case 952:name="Below";break;
    case 953:name="Home";break;
    case 600:name="System";break;
    case 606:name="Bars";break;
    case 604:name="Meter";break;
    case 605:name="Bracket";break;
    case 601:name="System line";break;
    case 611:name="Connect";break;
    case 705:name="Treble";break;
    case 706:name="Bass";break;
    case 707:name="No clef";break;
    case 501:name="Repeat";break;
    case 32:name="Space";code="SPC";break;
    case 700:code="BEM";break;
    case 702:name="Stems up";break;
    case 703:name="Stems down";break;
    case 704:name="Auto stems";break;
    case 723:name="Flip";code="FLP";break;
    case 720:code="SLR";break;
    case 722:code="TIE";break;
    case 811:name="Dynamic";break;
    case 765:name="Crosshairs";code="";break;
    case 812:code="...";break;
    }
    lstrcpyA(out,name);
    int i=lstrlenA(name);
    if(*code)out[i++]=' ';
    while(i<17-lstrlenA(code))out[i++]=' ';
    lstrcpyA(out+i,code);return i;
}
static int createControls(HWND win,HINSTANCE inst){
    paletteScroll=CreateWindowA("SCROLLBAR","",WS_CHILD|SBS_VERT,0,0,1,1,win,NULL,inst,NULL);
    if(!paletteScroll)return 0;
    static const char *names[]={"Setup   F2","Input   F3","Engrave   F4","Layout F5"};
    sliceList=CreateWindowExA(WS_EX_CLIENTEDGE,"LISTBOX","",WS_CHILD|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,
         0,0,1,1,win,(HMENU)861,inst,NULL);
    if(!sliceList)return 0;
    SendMessageA(sliceList,WM_SETFONT,(WPARAM)ui,0);
    for(int i=0;i<4;i++){
        modes[i]=CreateWindowA("BUTTON",names[i],WS_CHILD|WS_VISIBLE|BS_RADIOBUTTON|BS_PUSHLIKE,
            121+89*i,3,88,24,win,(HMENU)(UINT_PTR)(MODE_BASE+i),inst,NULL);
        if(!modes[i])return 0;
        SendMessageA(modes[i],WM_SETFONT,(WPARAM)ui,FALSE);
    }
    for(int i=0;i<COUNT_OF(buttons);i++){
        ToolButton *b=buttons+i;
        int id=b->id;
        char caption[64];
        if(i<4){caption[0]="OSUR"[i];caption[1]=0;}
        else paletteLabel(caption,b);
        b->control=CreateWindowA("BUTTON",caption,WS_CHILD|(i<4?BS_PUSHBUTTON|BS_CENTER:BS_OWNERDRAW),0,0,BUTTON_SIZE,BUTTON_SIZE,
            win,(HMENU)(UINT_PTR)(TOOL_BASE+id),inst,NULL);
        if(!b->control)return 0;
        SendMessageA(b->control,WM_SETFONT,(WPARAM)(i<4?ui:paletteFont),FALSE);
    }
    for(int i=0;i<3;i++){
        zoomTools[i]=CreateWindowA("BUTTON",i==0?"-":i==1?"100%":"+",
            WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,0,0,1,1,win,(HMENU)(UINT_PTR)(2100+i),inst,NULL);
        if(!zoomTools[i])return 0;
        SendMessageA(zoomTools[i],WM_SETFONT,(WPARAM)ui,FALSE);
    }
    return 1;
}
static void placeTool(int id,int x,int y){
    ToolButton *b=findButton(id);
    SetWindowPos(b->control,NULL,x,y,y<TOPBAR?BUTTON_SIZE:DOCK-scrollWidth-19,y<TOPBAR?BUTTON_SIZE:ROW-1,SWP_NOCOPYBITS|SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    /* A row may occupy another button's previous rectangle. Never blit its pixels. */
    InvalidateRect(b->control,NULL,TRUE);
    b->visible=1;
}
/* Retain native focus, enable state, accessibility names and BN_CLICKED.
   Each command owns its row, including the complete background. */
static int drawCommandRow(const DRAWITEMSTRUCT *d){
    if(!d||d->CtlType!=ODT_BUTTON)return 0;
    ToolButton *b=findButton((int)d->CtlID-TOOL_BASE);
    if(!b||b->control!=d->hwndItem)return 0;
    int st=SaveDC(d->hDC),active=b->checked||(d->itemState&ODS_SELECTED);
    int disabled=d->itemState&ODS_DISABLED;
    int bg=active?COLOR_HIGHLIGHT:hot==b->id?COLOR_WINDOW:COLOR_BTNFACE;
    int fg=disabled?COLOR_GRAYTEXT:active?COLOR_HIGHLIGHTTEXT:COLOR_BTNTEXT;
    FillRect(d->hDC,&d->rcItem,GetSysColorBrush(bg));
    SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,GetSysColor(fg));
    char title[64];int split=paletteLabel(title,b);
    RECT r=d->rcItem;r.left+=3;r.right-=2;
    SelectObject(d->hDC,paletteFont);
    if(split&&title[split]){
        SIZE extent;GetTextExtentPoint32A(d->hDC,title+split,lstrlenA(title+split),&extent);
        DrawTextA(d->hDC,title+split,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_RIGHT|DT_NOPREFIX);
        title[split-1]=0;r.right-=extent.cx+5;
    }
    DrawTextA(d->hDC,title,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    if(d->itemState&ODS_FOCUS)DrawFocusRect(d->hDC,&d->rcItem);
    RestoreDC(d->hDC,st);return 1;
}
static void setChecked(HWND control,int on){
    ToolButton *b=findButton(GetDlgCtrlID(control)-TOOL_BASE);
    if(b&&b->control==control){
        if(b->checked!=!!on){b->checked=!!on;InvalidateRect(control,NULL,FALSE);}
        return;
    }
    if(SendMessageA(control,BM_GETCHECK,0,0)!=(UINT)on)SendMessageA(control,BM_SETCHECK,on,0);
}
static void syncControls(HWND win,int w){
    int mode=workspace(),tab=mode==1?0:mode==2?1:mode==4?2:3;
    RECT r;GetClientRect(win,&r);
    inspectorWidth=!assembly&&(setup?setup!=ENGRAVE_LAYOUT:s.preview)&&w-DOCK>=440?204:0;
    int height=r.bottom-TOPBAR-STRIP-6,page=max(1,height/ROW);
    if(pathChanged||mode!=shownMode){
        const WCHAR *leaf=projectPath;
        for(const WCHAR *p=projectPath;*p;p++)if(*p=='\\'||*p=='/')leaf=p+1;
        static const WCHAR *titles[]={L"Setup",L"Input",L"Engrave",L"Layout"};
        WCHAR title[MAX_PATH+40];
        wsprintfW(title,L"Ursus - %s - %s",titles[tab],*leaf?leaf:L"Untitled");
        SetWindowTextW(win,title);pathChanged=0;
    }
    if(mode!=shownMode||shownWidth!=w||shownPalette!=showPalette||shownHeight!=height||shownRow!=firstRow[mode]){
        int trail=w-110,tabWidth=max(32,min(89,(trail-121)/4));
        for(int i=0;i<4;i++){
            static const char *compact[]={"F2","F3","F4","F5"},*full[]={"Setup   F2","Input   F3","Engrave   F4","Layout F5"};
            SetWindowTextA(modes[i],tabWidth<82?compact[i]:full[i]);
            MoveWindow(modes[i],121+i*tabWidth,3,tabWidth-1,24,TRUE);
        }
        for(int i=0;i<3;i++)MoveWindow(zoomTools[i],trail+(i==2?81:i*25),3,i==1?55:24,24,TRUE);
        if(assembly)SetWindowPos(sliceList,NULL,w-RIGHT_PANEL+4,TOPBAR+25,RIGHT_PANEL-8,max(30,height-26),SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
        else ShowWindow(sliceList,SW_HIDE);
        int rows=0;
        for(int i=1;i<COUNT_OF(groups);i++)if(groups[i].modes&mode){
            rows++;if(!folded[i])for(int j=0;groups[i].ids[j];j++)rows++;
        }
        shownHeight=height;
        shownRow=firstRow[mode]=min(firstRow[mode],max(0,rows-page));
        scrollWidth=showPalette&&page<rows?GetSystemMetrics(SM_CXVSCROLL):0;
        if(scrollWidth){
            SCROLLINFO info={sizeof info,SIF_RANGE|SIF_PAGE|SIF_POS,0,rows-1,page,shownRow};
            SetScrollInfo(paletteScroll,SB_CTL,&info,TRUE);
            SetWindowPos(paletteScroll,NULL,DOCK-scrollWidth,TOPBAR+3,scrollWidth,height,SWP_NOZORDER|SWP_SHOWWINDOW|SWP_NOACTIVATE);
        }else ShowWindow(paletteScroll,SW_HIDE);
        shownPalette=showPalette;
        hot=-1;
        for(int i=0;i<COUNT_OF(buttons);i++)buttons[i].visible=0;
        for(int i=0;i<4;i++)placeTool(groups[0].ids[i],4+i*PITCH_X+(i>=2?6:0),3);

        int row=-shownRow;
        for(int i=1;showPalette&&i<COUNT_OF(groups);i++){
            const ToolGroup *g=groups+i;
            if(!(g->modes&mode))continue;
            groupY[i]=row>=0&&row<page?TOPBAR+6+row*ROW:-1;
            row++;if(folded[i])continue;
            for(int j=0;g->ids[j];j++,row++)
                if(row>=0&&row<page)placeTool(g->ids[j],15,TOPBAR+3+row*ROW);
        }
        for(int i=0;i<COUNT_OF(buttons);i++)
            if(!buttons[i].visible)ShowWindow(buttons[i].control,SW_HIDE);
        shownWidth=w;shownMode=mode;
    }
    for(int i=0;i<4;i++)setChecked(modes[i],tab==i);
    setChecked(findButton(520)->control,graceMode==1);
    setChecked(findButton(521)->control,graceMode==2);
    setChecked(findButton(525)->control,!!cueMode);
    setChecked(findButton(9)->control,!!s.chord);
    setChecked(findButton(82)->control,!!s.rest);
    setChecked(findButton(700)->control,selecting==1);
    setChecked(findButton(766)->control,extensions);
    setChecked(findButton(983)->control,columnMode);
    setChecked(findButton(765)->control,!!guides);
    if(assembly)EnableWindow(findButton(DISTRIBUTE)->control,canDistribute());
    EnableWindow(findButton(801)->control,assembly?pageFuture>0:!setup&&future>0);
    EnableWindow(findButton(800)->control,setup?!!SendMessageA(entry,EM_CANUNDO,0,0):assembly?pagePast>0:past>0);
}
static void scrollPalette(HWND win,WPARAM wp){
    if(!scrollWidth)return;
    SCROLLINFO info={sizeof info,SIF_ALL};
    if(!GetScrollInfo(paletteScroll,SB_CTL,&info))return;
    int pos=info.nPos;
    switch(LOWORD(wp)){
    case SB_TOP:pos=0;break;
    case SB_BOTTOM:pos=info.nMax;break;
    case SB_LINEUP:pos--;break;
    case SB_LINEDOWN:pos++;break;
    case SB_PAGEUP:pos-=(int)info.nPage;break;
    case SB_PAGEDOWN:pos+=(int)info.nPage;break;
    case SB_THUMBTRACK:case SB_THUMBPOSITION:pos=HIWORD(wp);break;
    default:return;
    }
    firstRow[workspace()]=max(0,min(pos,info.nMax+1-(int)info.nPage));
    InvalidateRect(win,NULL,FALSE);UpdateWindow(win);
}
static void toolHover(HWND win,MSG *m){
    if(m->message!=WM_MOUSEMOVE&&m->message!=WM_MOUSELEAVE)return;
    int id=m->message==WM_MOUSEMOVE?GetDlgCtrlID(m->hwnd)-TOOL_BASE:-1;
    if(!findButton(id))id=-1;
    if(id==hot)return;
    ToolButton *old=findButton(hot);
    if(old)InvalidateRect(old->control,NULL,FALSE);
    hot=id;
    if(id>=0){
        InvalidateRect(findButton(id)->control,NULL,FALSE);
        TRACKMOUSEEVENT watch={sizeof watch,TME_LEAVE,m->hwnd,0};
        TrackMouseEvent(&watch);
    }
    RECT status;GetClientRect(win,&status);status.top=status.bottom-23;
    InvalidateRect(win,&status,FALSE);
}
static void chrome(int w,int h){
    int mode=workspace(),x=0;
    COLORREF text=GetSysColor(COLOR_BTNTEXT);
    RECT toolbar={0,0,w,TOPBAR},palette={x,TOPBAR,DOCK,h-STRIP};
    FillRect(dc,&toolbar,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&toolbar,EDGE_RAISED,BF_BOTTOM|BF_TOP);
    for(int i=0;i<2;i++){
        RECT line={i?114:55,4,i?116:57,26};
        DrawEdge(dc,&line,EDGE_ETCHED,BF_LEFT);
    }
    char summary[64];
    int rows=cfg.count;for(int a=0;a<cfg.count;a++)if(merged(a))rows--;
    wsprintfA(summary,"Slice %d/%d    %d %s, %d %s",appending?sliceCount+1:sliceIndex+1,sliceCount+appending,rows,rows==1?"staff":"staves",cfg.bars,cfg.bars==1?"bar":"bars");
    if(assembly)wsprintfA(summary,"Page %d/%d    Slice %d/%d",assemblyPage+1,pageCount,sliceIndex+1,sliceCount);
    SIZE measure;GetTextExtentPoint32A(dc,summary,lstrlenA(summary),&measure);
    if(w-measure.cx-120>480)label(w-measure.cx-120,8,ui,text,summary);
    static int shownZoom;
    if(shownZoom!=zoom){char z[16];wsprintfA(z,"%d%%",zoom*10);SetWindowTextA(zoomTools[1],z);shownZoom=zoom;}
    FillRect(dc,&palette,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&palette,EDGE_RAISED,BF_RIGHT);
    if(assembly){
        RECT panel={w-RIGHT_PANEL,TOPBAR,w,h-STRIP};
        FillRect(dc,&panel,GetSysColorBrush(COLOR_BTNFACE));DrawEdge(dc,&panel,EDGE_RAISED,BF_RIGHT);
        wsprintfA(summary,"Slices    Page %d/%d",assemblyPage+1,pageCount);
        label(w-RIGHT_PANEL+6,TOPBAR+5,ui,text,summary);
    }
    for(int i=1;showPalette&&i<COUNT_OF(groups);i++){
        const ToolGroup *g=groups+i;
        if(!(g->modes&mode))continue;
        int y=groupY[i];if(y<0)continue;
        label(x+5,y,ui,text,folded[i]?"+":"-");label(x+17,y,ui,text,g->title);
    }
}
static void switchWorkspace(HWND win,int k){
    if(columnDrag&&GetCapture()==win)ReleaseCapture();
    columnMode=columnDrag=0;
    if(k==VK_F5)k=VK_F11;
    if(assembly){
        if(k==VK_F11)return;
        assemblyMode(win,0);
    }
    dotA=signStaff=-1;
    int mode=workspace();
    if(setup&&stage!=COMMAND){lstrcpyA(feedback,"Finish the current prompt or press Esc first.");SetFocus(entry);InvalidateRect(win,NULL,FALSE);return;}
    if(k==VK_F2&&mode==1){SetFocus(entry);return;}
    if(setup){finishSetup(win,1);if(setup)return;}
    if(s.preview&&editA>=0)editBeamKey(VK_RETURN,0);
    if(k==VK_F11){
        cancelSpan();focusGrace=0;tupleStaff=selected=editA=-1;dropStaffChoice();
        assemblyMode(win,1);return;
    }
    cancelSpan();selected=editA=-1;noteFocus=1;
    if(k!=VK_F4&&s.preview)key(VK_F3,0);
    if(k==VK_F2)editSetup(win);
    else{
        if(k==VK_F4&&!s.preview)preview();
        SetWindowTextA(entry,"");SetFocus(win);
        notice=k==VK_F3?"Input    A-G for pitch    1-8 for duration    Tab for chords":"Engrave    Select a note or mark    F6 for beam navigation    F7 for marks";
    }
    follow=1;hot=-1;InvalidateRect(win,NULL,FALSE);
}









