/* Use Rich Edit for editing only. Persist a bounded set of Unicode runs. */
#include <richedit.h>
static HWND editor;
static RichLabel working;
static int accepted;
static void drawRich(RichLabel *q,int a,int x,int y,RECT *bounds){
    int state=SaveDC(dc);
    SetTextAlign(dc,TA_LEFT|TA_BASELINE);SetTextColor(dc,INK);
    y+=5;SetRect(bounds,x,y-10,x,y+3);
    for(int i=0;i<q->count;i++){
        TextRun *r=&q->run[i];
        int n=(i+1<q->count?q->run[i+1].start:lstrlenW(q->chars))-r->start;
        int h=max(1,MulDiv(r->twips,254000,1440*staffSpace(a)));
        HFONT font=CreateFontW(-h,0,0,0,r->flags&1?700:400,r->flags&2,0,0,DEFAULT_CHARSET,0,0,0,0,r->family);
        HGDIOBJ prev=SelectObject(dc,font);
        TEXTMETRICW tm={0};SIZE sz={0};
        GetTextMetricsW(dc,&tm);
        GetTextExtentPoint32W(dc,q->chars+r->start,n,&sz);
        TextOutW(dc,x,y,q->chars+r->start,n);
        bounds->top=min(bounds->top,y-tm.tmAscent);bounds->bottom=max(bounds->bottom,y+tm.tmDescent);
        x+=sz.cx;bounds->right=x;
        SelectObject(dc,prev);DeleteObject(font);
    }
    LPtoDP(dc,(POINT *)bounds,2);RestoreDC(dc,state);
}
static void selectText(int start,int end){
    SendMessageW(editor,EM_SETSEL,start,end);
}
static void formatText(TextRun *r){
    CHARFORMATW fmt={0};fmt.cbSize=sizeof fmt;
    fmt.dwMask=CFM_FACE|CFM_SIZE|CFM_BOLD|CFM_ITALIC|CFM_CHARSET;
    fmt.dwEffects=r->flags;fmt.yHeight=r->twips;fmt.bCharSet=DEFAULT_CHARSET;
    lstrcpynW(fmt.szFaceName,r->family,LF_FACESIZE);
    SendMessageW(editor,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&fmt);
}
static void readFormat(TextRun *r){
    CHARFORMATW fmt={0};fmt.cbSize=sizeof fmt;
    SendMessageW(editor,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&fmt);
    r->flags=fmt.dwEffects&3;r->twips=fmt.yHeight>0?fmt.yHeight:200;
    lstrcpynW(r->family,fmt.szFaceName,LF_FACESIZE);
}
static int collectLabel(void){
    ZeroMemory(&working,sizeof working);
    int n=GetWindowTextW(editor,working.chars,256);
    if(!n)return 0;
    for(int i=0;i<n;i++){
        TextRun r={0};r.start=i;
        selectText(i,i+1);readFormat(&r);
        if(r.twips<20||r.twips>10000)return 0;
        if(working.count){
            TextRun *prev=working.run+working.count-1;
            if(prev->flags==r.flags&&prev->twips==r.twips&&!lstrcmpW(prev->family,r.family))continue;
        }
        if(working.count>=RUNS)return 0;
        working.run[working.count++]=r;
    }
    return 1;
}
static void chooseTextFont(HWND owner){
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *Choose)(LPCHOOSEFONTW);
    Choose pick=lib?(Choose)GetProcAddress(lib,"ChooseFontW"):NULL;
    TextRun r={0};readFormat(&r);
    LOGFONTW lf={0};lstrcpyW(lf.lfFaceName,r.family);
    HDC screen=GetDC(owner);
    lf.lfHeight=-MulDiv(r.twips,GetDeviceCaps(screen,LOGPIXELSY),1440);ReleaseDC(owner,screen);
    lf.lfWeight=r.flags&1?700:400;lf.lfItalic=!!(r.flags&2);lf.lfCharSet=DEFAULT_CHARSET;
    CHOOSEFONTW cf={0};cf.lStructSize=sizeof cf;cf.hwndOwner=owner;cf.lpLogFont=&lf;
    cf.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_LIMITSIZE;cf.nSizeMin=1;cf.nSizeMax=500;
    if(pick&&pick(&cf)){
        r.flags=(lf.lfWeight>=600)+2*!!lf.lfItalic;r.twips=2*cf.iPointSize;
        lstrcpyW(r.family,lf.lfFaceName);formatText(&r);
    }
    if(lib)FreeLibrary(lib);
    SetFocus(editor);
}
static void insertMusic(int id){
    static const WCHAR symbols[]={0xe260,0xe261,0xe262,0xe1d5,0xe1d7};
    WCHAR str[]={symbols[id],0};
    DWORD a=0,b=0;SendMessageW(editor,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
    TextRun prev={0},musicRun={0};readFormat(&prev);
    musicRun.twips=400;
    MultiByteToWideChar(CP_ACP,0,face,-1,musicRun.family,LF_FACESIZE);
    SendMessageW(editor,EM_REPLACESEL,TRUE,(LPARAM)str);
    selectText(a,a+1);formatText(&musicRun);selectText(a+1,a+1);formatText(&prev);SetFocus(editor);
}
static LRESULT CALLBACK textProc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_COMMAND){
        int id=LOWORD(wp);
        if(id==10){chooseTextFont(win);return 0;}
        if(id>=11&&id<=15){insertMusic(id-11);return 0;}
        if(id==IDOK||id==IDCANCEL){
            if(id==IDOK&&!collectLabel()){
                MessageBoxW(win,L"Enter text using up to 24 formatting runs and 1 to 500 pt.",L"Ursus",MB_OK);return 0;
            }
            accepted=id==IDOK;DestroyWindow(win);return 0;
        }
    }
    return DefWindowProcW(win,msg,wp,lp);
}
static HWND makeEditor(HWND win,Mark *m){
    static HMODULE mod;
    if(!mod)mod=LoadLibraryW(L"Msftedit.dll");
    if(!mod)return NULL;
    editor=CreateWindowExW(WS_EX_CLIENTEDGE,L"RICHEDIT50W",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|
        ES_AUTOHSCROLL|ES_NOHIDESEL,12,12,600,88,win,(HMENU)20,NULL,NULL);
    if(!editor)return NULL;
    SendMessageW(editor,EM_LIMITTEXT,255,0);
    TextRun def={0};def.twips=200;lstrcpyW(def.family,L"Times New Roman");
    formatText(&def);
    if(m&&m->rich.count){
        RichLabel *q=&m->rich;
        SetWindowTextW(editor,q->chars);
        for(int i=0;i<q->count;i++){
            selectText(q->run[i].start,i+1<q->count?q->run[i+1].start:-1);
            formatText(q->run+i);
        }
    }else if(m)SetWindowTextA(editor,m->text);
    selectText(0,-1);
    return editor;
}
static void textDialog(HWND owner){
    int index=selected>=0&&marks[selected].kind==WORDS?selected:-1;
    if(index<0&&(!s.notes[s.staff][s.t].dur||nmarks>=MAXMARK)){
        notice="Select a note or rest for the text.";InvalidateRect(owner,NULL,FALSE);return;
    }
    WNDCLASSW wc={0};wc.lpfnWndProc=textProc;wc.lpszClassName=L"UrsusText";
    wc.hInstance=GetModuleHandleW(NULL);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    wc.hCursor=LoadCursorA(NULL,IDC_ARROW);RegisterClassW(&wc);
    RECT rc;GetWindowRect(owner,&rc);
    HWND win=CreateWindowExW(WS_EX_DLGMODALFRAME,wc.lpszClassName,L"Ursus - Select text to format",
        WS_CAPTION|WS_SYSMENU|WS_POPUP,rc.left+40,rc.top+80,634,232,owner,NULL,wc.hInstance,NULL);
    if(!win||!makeEditor(win,index<0?NULL:marks+index)){
        if(win)DestroyWindow(win);
        MessageBoxA(owner,"Windows Rich Edit is unavailable.","Ursus",MB_ICONERROR);return;
    }
    static const WCHAR *names[]={L"Font and size...",L"Flat",L"Natural",L"Sharp",L"Quarter",L"Eighth",L"Apply",L"Cancel"};
    for(int j=0;j<8;j++){
        HWND btn=CreateWindowW(L"BUTTON",names[j],WS_CHILD|WS_VISIBLE|WS_TABSTOP|(j==6?BS_DEFPUSHBUTTON:0),
            j>=6?424+(j-6)*96:j?151+92*(j-1):12,j>=6?150:108,j?88:132,30,
            win,(HMENU)(UINT_PTR)(j==6?IDOK:j==7?IDCANCEL:10+j),wc.hInstance,NULL);
        SendMessageW(btn,WM_SETFONT,(WPARAM)ui,TRUE);
    }
    accepted=0;EnableWindow(owner,FALSE);ShowWindow(win,SW_SHOW);SetFocus(editor);
    MSG msg;
    while(IsWindow(win)&&GetMessageW(&msg,NULL,0,0)>0){
        if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_ESCAPE||msg.wParam==VK_RETURN)){
            SendMessageW(win,WM_COMMAND,msg.wParam==VK_ESCAPE?IDCANCEL:IDOK,0);continue;
        }
        if(!IsDialogMessageW(win,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    EnableWindow(owner,TRUE);SetActiveWindow(owner);SetFocus(owner);
    if(accepted&&saveBatch(index<0?s.staff:marks[index].a)){
        if(index<0)index=addMark(WORDS,s.staff,s.t,s.t,0,NULL);
        marks[index].rich=working;selectMark(index);
    }
    InvalidateRect(owner,NULL,FALSE);
}
