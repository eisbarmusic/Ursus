/* Fixed device-size chrome. All engraving coordinates stay in staff spaces. */
#define TOPBAR 30
static int showPalette=1;
#define DOCK (showPalette?109:0)
#define BLUE RGB(35,87,137)
#define ACCENT RGB(173,62,37)
#define PANEL GetSysColor(COLOR_BTNFACE)
#define DARK GetSysColor(COLOR_BTNTEXT)
#define COUNT_OF(a) ((int)(sizeof(a)/sizeof(*(a))))
static int workspace(void){return setup&&setup!=ENGRAVE_LAYOUT?1:s.preview?4:2;}
static HFONT smallFont,numFont,dynFont;
static int hot=-1;
static const char *spaces[]={"Setup","Input","Engrave"};
typedef struct {int id;const char *name,*caption,*shortcut;HWND control;HICON stock;HICON image;int visible;} ToolButton;
static ToolButton buttons[]={
    {510,"open","Open project","Ctrl+O"},
    {511,"save","Save project as","Ctrl+S"},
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
    {722,"tie","Tie","TIE"},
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
    {812,"ornaments","Ornaments","More"},
    {765,"guides","Toggle crosshairs","Grid"},
};
typedef struct {const char *title;int modes;int ids[9];} ToolGroup;
static const ToolGroup groups[]={
    {"Common",0,{510,511,800,801}},
    {"System",1,{600,606,613,612}},
    {"Staff heads",1,{602,603,604,605}},
    {"Staff layout",1,{601,611,608,609}},
    {"Changes",1,{614,615}},
    {"Duration",2,{56,55,54,53,52,51,50,49}},
    {"Pitch & rhythm",2,{189,48,187,190,82,9,501,810}},
    {"Clef & spacing",2,{705,706,707,32}},
    {"Beams & stems",6,{700,701,702,703,704,723}},
    {"Lines & curves",4,{720,721,722,724,730,731,811,725}},
    {"Articulations",4,{732,733,734,735,736,737,738,812}},
    {"Layout",4,{608,609,32,765}},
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
    smallFont=interfaceFont(12,400,"Tahoma",0);
    numFont=interfaceFont(17,700,"Times New Roman",0);
    dynFont=interfaceFont(21,700,"Times New Roman",1);
    appIcon=loadCustom("Application",32);
    if(!appIcon)appIcon=LoadIconA(GetModuleHandleA(NULL),MAKEINTRESOURCEA(1));
    for(int i=0;i<COUNT_OF(buttons);i++)buttons[i].image=loadCustom(buttons[i].name,24);
}
static void stripe(int x,int y,int u,int v,COLORREF c){
    HPEN pen=CreatePen(PS_SOLID,1,c);HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,x,y,NULL);LineTo(dc,u,v);SetPixelV(dc,u,v,c);SelectObject(dc,old);DeleteObject(pen);
}
static void miniNote(int x,int y,int up,int open){
    box(x-2,y-2,5,4,DARK);box(x-3,y-1,7,2,DARK);
    if(open)box(x-1,y-1,3,2,PANEL);
    if(up)box(x+(up>0?2:-3),up>0?y-14:y,1,15,DARK);
}
static void miniGlyph(WCHAR sym,int height,int x,int y){
    HFONT f=interfaceFont(height,400,face,0);
    HGDIOBJ old=SelectObject(dc,f);
    SetTextAlign(dc,TA_CENTER|TA_BASELINE);SetTextColor(dc,DARK);
    TextOutW(dc,x,y,&sym,1);SetTextAlign(dc,TA_LEFT|TA_TOP);
    SelectObject(dc,old);DeleteObject(f);
}
static void arrow(int x,int y,int d,int vertical,COLORREF c){
    for(int j=0;j<4;j++){
        if(vertical)box(x-j,y-d*j,2*j+1,1,c);
        else box(x-d*j,y-j,1,2*j+1,c);
    }
}
static void toolArt(ToolButton *button,int x,int y){
    if(button->image){DrawIconEx(dc,x,y,button->image,24,24,0,NULL,DI_NORMAL);return;}
    int state=SaveDC(dc);SetViewportOrgEx(dc,x,y,NULL);
    int id=button->id;
    if(id>=49&&id<=56){
        int flags=max(0,54-id);
        miniNote(flags?8:11,id==56?12:19,id==56?0:1,id>=55);
        for(int i=0;i<flags;i++){
            int z=5+3*i;stripe(11,z,17,z+3,DARK);stripe(11,z+1,17,z+4,DARK);box(17,z+3,1,3,DARK);
        }
    }else if(id>=732&&id<=738){
        static const WCHAR glyphs[]={0xe4a0,0xe4a2,0xe4a4,0xe4a6,0xe4ac,0xe4c0,0xe566};
        miniGlyph(glyphs[id-732],32,12,14);
    }else switch(id){
    case 510:
        box(2,6,19,15,DARK);box(3,4,8,4,DARK);box(4,5,6,3,RGB(243,201,97));
        box(3,7,17,12,RGB(243,201,97));
        for(int i=0;i<10;i++){box(4+(9-i)/3,10+i,17,1,DARK);if(i)box(5+(9-i)/3,10+i,15,1,RGB(255,219,133));}break;
    case 511:
        box(3,3,18,18,DARK);box(4,4,16,16,BLUE);box(7,4,10,6,PANEL);box(13,4,2,5,DARK);
        box(6,12,12,8,PAPER);box(8,14,8,1,BLUE);box(8,17,8,1,BLUE);break;
    case 800:case 801:{
        int d=id==800?1:-1,x0=id==800?3:20;arrow(x0,8,-d,0,BLUE);
        for(int i=0;i<3;i++){stripe(x0+d*3,7+i,x0+14*d,7+i,BLUE);stripe(x0+d*14,7+i,x0+d*17,11+i,BLUE);}
        box(x0+17*d-1,12,3,6,BLUE);box(x0+17*d-1,18,2,2,BLUE);break;}
    case 600:case 601:case 606:case 611:case 608:case 609:case 605:{
        for(int i=0;i<5;i++){box(4,2+i*2,18,1,DARK);box(4,14+i*2,18,1,DARK);}
        if(id==605){box(1,1,2,22,BLUE);box(2,1,4,2,BLUE);box(2,21,4,2,BLUE);}
        if(id==600||id==601)box(4,2,id==601?3:1,21,BLUE);
        if(id==606||id==611){box(12,2,2,id==611?21:9,BLUE);box(12,14,2,9,BLUE);box(21,2,1,21,DARK);}
        if(id==608){box(9,5,7,15,PANEL);box(12,5,1,15,ACCENT);arrow(12,5,-1,1,ACCENT);arrow(12,19,1,1,ACCENT);}
        if(id==609){box(3,1,2,22,ACCENT);box(20,1,2,22,ACCENT);box(6,11,13,2,BLUE);arrow(5,12,-1,0,BLUE);arrow(19,12,1,0,BLUE);}break;}
    case 602:case 705:case 707:miniGlyph(0xe050,13,12,16);if(id==707){stripe(3,21,20,3,ACCENT);stripe(4,21,21,3,ACCENT);}break;
    case 706:miniGlyph(0xe062,23,12,8);break;
    case 603:case 614:miniGlyph(0xe262,22,7,14);miniGlyph(0xe262,22,16,9);break;
    case 604:case 615:miniGlyph(id==604?0xe084:0xe083,20,12,7);miniGlyph(0xe084,20,12,17);break;
    case 612:box(4,2,16,20,DARK);box(5,3,14,18,PAPER);for(int j=0;j<5;j++)box(7,8+j*2,10,1,BLUE);break;
    case 613:for(int j=0;j<5;j++)box(10,4+j*4,12,1,DARK);box(5,3,1,18,BLUE);arrow(5,3,-1,1,BLUE);arrow(5,21,1,1,BLUE);break;
    case 189:case 187:case 48:miniGlyph(id==189?0xe260:id==187?0xe262:0xe261,27,12,13);break;
    case 190:miniNote(8,18,1,0);box(16,16,4,4,BLUE);break;
    case 82:miniGlyph(0xe4e5,24,12,12);break;
    case 9:for(int j=0;j<3;j++)miniNote(10,19-j*5,j==0,0);break;
    case 501:miniNote(5,18,1,0);miniNote(18,18,1,0);box(9,11,6,1,BLUE);arrow(15,11,1,0,BLUE);break;
    case 810:label(8,0,numFont,BLUE,"3");for(int j=0;j<3;j++)miniNote(4+j*8,19,0,0);break;
    case 700:case 701:miniNote(4,19,1,0);miniNote(18,19,1,0);
        if(id==700)box(6,4,15,4,DARK);else{box(6,4,5,4,DARK);box(16,4,5,4,DARK);stripe(8,14,16,1,ACCENT);}break;
    case 702:case 703:case 704:case 723:
        miniNote(7,id==703?5:19,id==703?-1:1,0);box(18,3,1,18,BLUE);
        if(id!=703)arrow(18,2,-1,1,BLUE);if(id!=702)arrow(18,21,1,1,BLUE);
        if(id==704)label(1,0,smallFont,BLUE,"A");break;
    case 32:box(2,3,1,18,DARK);box(21,3,1,18,DARK);box(4,12,16,1,BLUE);arrow(4,12,-1,0,BLUE);arrow(19,12,1,0,BLUE);break;
    case 720:case 721:case 722:{
        miniNote(4,16,0,0);miniNote(19,16,0,0);
        POINT p[]={{3,12},{6,1},{17,1},{21,12}};
        if(id==721){p[1].x=3;p[2].x=3;p[1].y=p[2].y=5;}
        if(id==722){p[0]=(POINT){6,18};p[1]=(POINT){9,22};p[2]=(POINT){15,22};p[3]=(POINT){18,18};}
        HPEN pen=CreatePen(PS_SOLID,2,BLUE);HGDIOBJ prev=SelectObject(dc,pen);
        if(id==721){Arc(dc,3,5,13,19,8,5,3,12);stripe(8,5,16,5,BLUE);Arc(dc,11,5,21,19,21,12,16,5);}
        else PolyBezier(dc,p,4);
        SelectObject(dc,prev);DeleteObject(pen);break;}
    case 724:label(4,1,dynFont,DARK,"T");break;
    case 725:for(int j=-1;j<=1;j++){stripe(5+j,5,19+j,19,ACCENT);stripe(5+j,19,19+j,5,ACCENT);}break;
    case 730:case 731:stripe(id==730?2:22,12,id==730?22:2,6,DARK);stripe(id==730?2:22,12,id==730?22:2,18,DARK);break;
    case 811:label(0,0,dynFont,DARK,"mf");break;
    case 812:miniGlyph(0xe567,26,11,11);break;
    case 765:box(1,12,22,1,ACCENT);box(12,1,1,22,ACCENT);box(10,10,5,5,BLUE);break;
    }
    if(id==614||id==615||id==812||id==811)arrow(20,23,1,1,ACCENT);
    RestoreDC(dc,state);
}
/* The window manager paints and tracks the actual controls. Only the
   24-pixel button artwork is supplied by the score editor. */
#define TOOL_BASE 1000
#define MODE_BASE 2000
#define BUTTON_SIZE 24
#define PITCH_X 25
static HWND modes[3];
static int shownMode,shownWidth,shownPalette;
static int groupY[COUNT_OF(groups)];
static void updateImages(HWND win){
    HDC screen=GetDC(win),previous=dc;
    dc=CreateCompatibleDC(screen);
    SetBkMode(dc,TRANSPARENT);
    for(int i=0;i<COUNT_OF(buttons);i++){
        ToolButton *b=buttons+i;
        if(b->image){
            SendMessageA(b->control,BM_SETIMAGE,IMAGE_ICON,(LPARAM)b->image);
            continue;
        }
        HBITMAP bmp=CreateCompatibleBitmap(screen,24,24);
        HGDIOBJ old=SelectObject(dc,bmp);
        box(0,0,24,24,PANEL);toolArt(b,0,0);
        /* Native icon masks retain the silhouette on disabled buttons. */
        HDC mono=CreateCompatibleDC(screen);
        HBITMAP mask=CreateBitmap(24,24,1,1,NULL);
        HGDIOBJ oldMask=SelectObject(mono,mask);
        SetBkColor(dc,PANEL);BitBlt(mono,0,0,24,24,dc,0,0,SRCCOPY);
        SetBkColor(dc,RGB(0,0,0));SetTextColor(dc,RGB(255,255,255));
        BitBlt(dc,0,0,24,24,mono,0,0,SRCAND);
        SelectObject(mono,oldMask);DeleteDC(mono);SelectObject(dc,old);
        ICONINFO info={TRUE,0,0,mask,bmp};
        HICON icon=CreateIconIndirect(&info);
        SendMessageA(b->control,BM_SETIMAGE,IMAGE_ICON,(LPARAM)icon);
        if(b->stock)DestroyIcon(b->stock);
        b->stock=icon;DeleteObject(mask);DeleteObject(bmp);
    }
    DeleteDC(dc);dc=previous;ReleaseDC(win,screen);
}
static int createControls(HWND win,HINSTANCE inst){
    static const char *names[]={"Setup   F2","Input   F3","Engrave   F4"};
    for(int i=0;i<3;i++){
        modes[i]=CreateWindowA("BUTTON",names[i],WS_CHILD|WS_VISIBLE|BS_RADIOBUTTON|BS_PUSHLIKE,
            121+89*i,3,88,24,win,(HMENU)(UINT_PTR)(MODE_BASE+i),inst,NULL);
        if(!modes[i])return 0;
        SendMessageA(modes[i],WM_SETFONT,(WPARAM)ui,FALSE);
    }
    for(int i=0;i<COUNT_OF(buttons);i++){
        ToolButton *b=buttons+i;
        int id=b->id;
        int check=id==9||id==82||id==765||id==700;
        b->control=CreateWindowA("BUTTON",b->caption,WS_CHILD|BS_ICON|
            (check?BS_PUSHLIKE|BS_CHECKBOX:BS_PUSHBUTTON),0,0,BUTTON_SIZE,BUTTON_SIZE,
            win,(HMENU)(UINT_PTR)(TOOL_BASE+id),inst,NULL);
        if(!b->control)return 0;
    }
    updateImages(win);
    return 1;
}
static void placeTool(int id,int x,int y){
    ToolButton *b=findButton(id);
    SetWindowPos(b->control,NULL,x,y,BUTTON_SIZE,BUTTON_SIZE,SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    b->visible=1;
}
static void setChecked(HWND control,int on){
    if(SendMessageA(control,BM_GETCHECK,0,0)!=(UINT)on)SendMessageA(control,BM_SETCHECK,on,0);
}
static void syncControls(HWND win,int w){
    int mode=workspace(),tab=mode==1?0:mode==2?1:2;
    if(mode!=shownMode||shownWidth!=w||shownPalette!=showPalette){
        shownPalette=showPalette;
        hot=-1;
        for(int i=0;i<COUNT_OF(buttons);i++)buttons[i].visible=0;
        for(int i=0;i<4;i++)placeTool(groups[0].ids[i],4+i*PITCH_X+(i>=2?6:0),3);
        int y=TOPBAR+5;
        for(int i=1;showPalette&&i<COUNT_OF(groups);i++){
            const ToolGroup *g=groups+i;
            if(!(g->modes&mode))continue;
            groupY[i]=y;y+=15;
            int j=0;
            while(g->ids[j]){
                placeTool(g->ids[j],w-DOCK+5+(j%4)*PITCH_X,y+(j/4)*PITCH_X);
                j++;
            }
            y+=((j+3)/4)*PITCH_X+6;
        }
        for(int i=0;i<COUNT_OF(buttons);i++)
            if(!buttons[i].visible)ShowWindow(buttons[i].control,SW_HIDE);
        if(mode!=shownMode){
            char text[80];wsprintfA(text,"Ursus - %s",spaces[tab]);SetWindowTextA(win,text);
        }
        shownWidth=w;shownMode=mode;
    }
    for(int i=0;i<3;i++)setChecked(modes[i],tab==i);
    setChecked(findButton(9)->control,!!s.chord);
    setChecked(findButton(82)->control,!!s.rest);
    setChecked(findButton(700)->control,selecting==1);
    setChecked(findButton(765)->control,!!guides);
    EnableWindow(findButton(801)->control,!setup&&future>0);
    EnableWindow(findButton(800)->control,setup?!!SendMessageA(entry,EM_CANUNDO,0,0):past>0);
}
static void toolHover(HWND win,MSG *m){
    if(m->message!=WM_MOUSEMOVE&&m->message!=WM_MOUSELEAVE)return;
    int id=m->message==WM_MOUSEMOVE?GetDlgCtrlID(m->hwnd)-TOOL_BASE:-1;
    if(!findButton(id))id=-1;
    if(id==hot)return;
    hot=id;
    if(id>=0){
        TRACKMOUSEEVENT watch={sizeof watch,TME_LEAVE,m->hwnd,0};
        TrackMouseEvent(&watch);
    }
    RECT status;GetClientRect(win,&status);status.top=status.bottom-23;
    InvalidateRect(win,&status,FALSE);
}
static void chrome(int w,int h){
    int mode=workspace(),x=w-DOCK;
    COLORREF text=GetSysColor(COLOR_BTNTEXT);
    RECT toolbar={0,0,w,TOPBAR},palette={x,TOPBAR,w,h-48};
    FillRect(dc,&toolbar,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&toolbar,EDGE_RAISED,BF_BOTTOM|BF_TOP);
    for(int i=0;i<2;i++){
        RECT line={i?114:55,4,i?116:57,26};
        DrawEdge(dc,&line,EDGE_ETCHED,BF_LEFT);
    }
    char summary[64];
    wsprintfA(summary,"%d %s, %d %s",cfg.count,cfg.count==1?"staff":"staves",cfg.bars,cfg.bars==1?"bar":"bars");
    SIZE measure;GetTextExtentPoint32A(dc,summary,lstrlenA(summary),&measure);
    label(w-measure.cx-10,8,ui,text,summary);
    FillRect(dc,&palette,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&palette,EDGE_RAISED,BF_LEFT);
    for(int i=1;showPalette&&i<COUNT_OF(groups);i++){
        const ToolGroup *g=groups+i;
        if(!(g->modes&mode))continue;
        int y=groupY[i];SIZE sz;
        label(x+5,y,ui,text,g->title);
        GetTextExtentPoint32A(dc,g->title,lstrlenA(g->title),&sz);
        RECT line={x+9+sz.cx,y+6,w-5,y+8};DrawEdge(dc,&line,EDGE_ETCHED,BF_TOP);
    }
    ToolButton *hover=findButton(hot);
    if(hover){
        char hint[128];wsprintfA(hint,"%s    (%s)",hover->caption,hover->shortcut);
        box(0,h-22,w,22,PANEL);label(10,h-20,ui,text,hint);
    }
}
static void switchWorkspace(HWND win,int k){
    signStaff=-1;
    int mode=workspace();
    if(setup&&stage!=COMMAND){lstrcpyA(feedback,"Finish the current prompt or press Esc first.");SetFocus(entry);InvalidateRect(win,NULL,FALSE);return;}
    if(k==VK_F2&&mode==1){SetFocus(entry);return;}
    if(setup){finishSetup(win,1);if(setup)return;}
    if(s.preview&&editA>=0)editBeamKey(VK_RETURN,0);
    cancelSpan();selected=editA=-1;noteFocus=0;
    if(k!=VK_F4&&s.preview)key(VK_ESCAPE,0);
    if(k==VK_F2)editSetup(win);
    else{
        if(k==VK_F4&&!s.preview)preview();
        SetWindowTextA(entry,"");SetFocus(win);
        notice=k==VK_F3?"Input    A-G for pitch    1-8 for duration    Tab for chords":"Engrave    Select a note or mark    F6 for note navigation    F7 for marks";
    }
    follow=1;hot=-1;InvalidateRect(win,NULL,FALSE);
}
