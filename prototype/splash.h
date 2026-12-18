#define URSUS_VERSION "R0 alpha 0.1.26 local"
#define ABOUT_URSUS 840
static HWND splash;
/* The UI never waits for a file, mixer or audio driver. */
static DWORD WINAPI startupSound(void *unused){
    WCHAR path[MAX_PATH],lib[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    while(n&&path[n-1]!=L'\\')n--;
    if(!n||n>MAX_PATH-16)return 0;
    lstrcpyW(path+n,L"Ursus.ini");
    if(!GetPrivateProfileIntW(L"Audio",L"StartupSound",1,path))return 0;
    lstrcpyW(path+n,L"Startup.wav");
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return 0;
    UINT len=GetSystemDirectoryW(lib,MAX_PATH);
    if(!len||len>MAX_PATH-16)return 0;
    lstrcatW(lib,L"\\winmm.dll");
    HMODULE dll=LoadLibraryW(lib);
    if(dll){
        typedef BOOL (WINAPI *Play)(LPCWSTR,HMODULE,DWORD);
        Play play=(Play)GetProcAddress(dll,"PlaySoundW");
        if(play)play(path,NULL,0x20000|0x2|0x10); /* FILENAME, NODEFAULT, NOSTOP */
        FreeLibrary(dll);
    }
    return 0;
}
static LRESULT CALLBACK splashProc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_PAINT){
        PAINTSTRUCT ps;
        HDC dst=BeginPaint(win,&ps),src=CreateCompatibleDC(dst);
        HBITMAP bitmap=LoadBitmapA(GetModuleHandleA(NULL),MAKEINTRESOURCEA(100));
        HGDIOBJ old=SelectObject(src,bitmap);
        BitBlt(dst,0,0,320,360,src,0,0,SRCCOPY);

        SelectObject(src,old);DeleteDC(src);DeleteObject(bitmap);
        SetBkMode(dst,TRANSPARENT);SetTextColor(dst,RGB(255,255,255));
        /* Copyright ink in the 320 x 360 artwork occupies y=331..340.
           Match cap height independently of the face's internal leading. */
        MAT2 unit={{0,1},{0,0},{0,0},{0,1}};
        int best=1000;HFONT font=NULL;
        for(int size=12;size<=18;size++){
            HFONT f=CreateFontA(-size,6,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FIXED_PITCH|FF_MODERN,"Consolas");
            if(!f)continue;
            old=SelectObject(dst,f);GLYPHMETRICS gm;SIZE extent={0};
            GetTextExtentPoint32A(dst,URSUS_VERSION,lstrlenA(URSUS_VERSION),&extent);
            int score=GetGlyphOutlineA(dst,'H',GGO_METRICS,&gm,0,NULL,&unit)==GDI_ERROR?
                20+magnitude(size-14):magnitude((int)gm.gmBlackBoxY-10);
            score+=max(0,extent.cx-131)*10;
            SelectObject(dst,old);
            if(score<best){if(font)DeleteObject(font);font=f;best=score;}
            else DeleteObject(f);
        }
        if(font){
            old=SelectObject(dst,font);
            UINT align=SetTextAlign(dst,TA_RIGHT|TA_BASELINE);
            TextOutA(dst,294,341,URSUS_VERSION,lstrlenA(URSUS_VERSION));
            SetTextAlign(dst,align);SelectObject(dst,old);DeleteObject(font);
        }
        EndPaint(win,&ps);return 0;
    }
    if(msg==WM_TIMER||msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN){DestroyWindow(win);return 0;}
    if(msg==WM_DESTROY)splash=NULL;
    return DefWindowProcA(win,msg,wp,lp);
}
static void showSplash(HWND owner,int timed){
    WNDCLASSA wc={0};
    wc.lpfnWndProc=splashProc;wc.hInstance=GetModuleHandleA(NULL);
    wc.lpszClassName="UrsusSplash";wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    RegisterClassA(&wc);
    if(splash)DestroyWindow(splash);
    RECT r;GetWindowRect(owner,&r);
    splash=CreateWindowExA(WS_EX_TOOLWINDOW,wc.lpszClassName,"Ursus " URSUS_VERSION,WS_POPUP,
        (r.left+r.right-320)/2,(r.top+r.bottom-360)/2,320,360,owner,NULL,wc.hInstance,NULL);
    if(!splash)return;
    ShowWindow(splash,SW_SHOWNOACTIVATE);UpdateWindow(splash);
    if(timed){
        HANDLE h=CreateThread(NULL,0,startupSound,NULL,0,NULL);
        if(h)CloseHandle(h);
    }
    if(timed&&!SetTimer(splash,1,1900,NULL))DestroyWindow(splash);
}











