#define URSUS_VERSION "R0 alpha 0.1.26 local"
#define ABOUT_URSUS 840
static HWND splash;
static LRESULT CALLBACK splashProc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_PAINT){
        PAINTSTRUCT ps;
        HDC dst=BeginPaint(win,&ps),src=CreateCompatibleDC(dst);
        HBITMAP bitmap=LoadBitmapA(GetModuleHandleA(NULL),MAKEINTRESOURCEA(100));
        HGDIOBJ old=SelectObject(src,bitmap);
        BitBlt(dst,0,0,320,360,src,0,0,SRCCOPY);
        BitBlt(dst,44,235,86,20,src,132,235,SRCCOPY);
        SelectObject(src,old);DeleteDC(src);DeleteObject(bitmap);
        SetBkMode(dst,TRANSPARENT);SetTextColor(dst,RGB(255,255,255));
        old=SelectObject(dst,ui);
        {
            HFONT title=interfaceFont(17,700,"Times New Roman",0);
            SelectObject(dst,title);
            RECT r={48,235,274,257};
            DrawTextA(dst,URSUS_VERSION,-1,&r,DT_LEFT|DT_SINGLELINE);
            SelectObject(dst,ui);DeleteObject(title);
        }
        RECT footer={48,312,310,334};
        DrawTextW(dst,L"\x00A9 2026 by Eisb\x00E4r Music",-1,&footer,DT_LEFT|DT_SINGLELINE);
        SelectObject(dst,old);EndPaint(win,&ps);return 0;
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
    if(timed&&!SetTimer(splash,1,1900,NULL))DestroyWindow(splash);
}











