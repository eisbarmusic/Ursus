/* Page export uses the same line coordinates and placement offsets as Assembly.
   A standalone slice has a small border for braces and above-staff marks. */
static int outputMusic(HDC dest,int single,int printing,int dx,int dy){
    HDC oldDC=dc;int oldZoom=zoom,wasAssembly=assembly,wasPreview=s.preview;
    int oldSign=signStaff,oldEdit=editA,oldFocus=noteFocus,oldGrace=graceMode,oldCue=cueMode;
    const char *oldNotice=notice;
    int state=SaveDC(dest);dc=dest;printingScore=printing;SetBkMode(dc,TRANSPARENT);
    if(!printing)zoom=100;
    if(!assembly&&!wasPreview)preview();
    signStaff=editA=-1;assembly=1;noteFocus=0;
    if(single){
        const Positions *positions=wasAssembly?loadForPage(sliceIndex):NULL;
        renderSlice=!printing;
        if(printing&&wasAssembly){dx=MulDiv(dx,PAGE_SCALE,sliceSpace());dy=MulDiv(dy,PAGE_SCALE,sliceSpace());}
        if(printing&&!wasAssembly)renderSlice=1;
        int height=systemRows(&cfg,1,NULL);
        if(!printing)startVector(vectorMode,MulDiv(plateWidth()+200,deviceRef(),100),MulDiv(height+240,deviceRef(),100));
        paintSystem(printing?dx:100,printing?dy:120,0,positions);renderSlice=0;
    }else{
        if(!printing)startVector(vectorMode,paper.width,paper.height);
        for(int i=0;i<sliceCount;i++)if(pageOf[i]==assemblyPage)renderPacked(i,dx,dy);
        renderPageText(dx,dy,0);
    }
    if(!printing)finishVector();
    RestoreDC(dest,state);dc=oldDC;printingScore=0;zoom=oldZoom;assembly=wasAssembly;
    if(!wasAssembly&&!wasPreview)CopyMemory(&s,&draft,sizeof s);
    signStaff=oldSign;editA=oldEdit;noteFocus=oldFocus;graceMode=oldGrace;cueMode=oldCue;notice=oldNotice;
    return printing||!vectorError;
}
static int exportScore(const WCHAR *path,int format,int single){
    if(setup||(!assembly&&!single)||lstrlenW(path)>=MAX_PATH-5)return 0;
    WCHAR tmp[MAX_PATH];lstrcpyW(tmp,path);lstrcatW(tmp,L".tmp");
    vectorFile=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(vectorFile==INVALID_HANDLE_VALUE)return 0;
    HDC dest=CreateCompatibleDC(NULL);int ok=0;
    if(dest){
        vectorMode=format;
        ok=outputMusic(dest,single,0,physical(paper.left),physical(paper.top))&&FlushFileBuffers(vectorFile);
        DeleteDC(dest);vectorMode=0;
    }
    CloseHandle(vectorFile);
    if(ok)ok=MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(tmp);
    return ok;
}
static void exportDialog(HWND win,int single){
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *Picker)(LPOPENFILENAMEW);
    Picker pick=lib?(Picker)GetProcAddress(lib,"GetSaveFileNameW"):NULL;
    WCHAR path[MAX_PATH]={0};
    OPENFILENAMEW dlg={0};dlg.lStructSize=OPENFILENAME_SIZE_VERSION_400W;
    dlg.hwndOwner=win;dlg.lpstrFile=path;dlg.nMaxFile=MAX_PATH;
    dlg.lpstrTitle=single?L"Export selected slice":L"Export current page";
    dlg.lpstrFilter=L"PDF (*.pdf)\0*.pdf\0SVG (*.svg)\0*.svg\0Encapsulated PostScript (*.eps)\0*.eps\0";
    dlg.lpstrDefExt=L"pdf";dlg.nFilterIndex=1;dlg.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT|OFN_EXPLORER;
    if(!pick)MessageBoxA(win,"Cannot open the export dialog.","Export",MB_ICONERROR);
    else if(pick(&dlg)){
        int n=lstrlenW(path),format=0;
        const WCHAR *ext[]={L".pdf",L".svg",L".eps"};
        for(int i=0;i<3;i++)if(n>=4&&!lstrcmpiW(path+n-4,ext[i]))format=i+1;
        if(!format)MessageBoxA(win,"Choose a .pdf, .svg or .eps extension.","Export",MB_ICONERROR);
        else if(!exportScore(path,format,single))MessageBoxA(win,"Unable to write the file. Check the path and the installed fonts.","Export",MB_ICONERROR);
        InvalidateRect(win,NULL,FALSE);
    }
    if(lib)FreeLibrary(lib);
}
static void printScore(HWND win,int single){
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *PrintPicker)(LPPRINTDLGW);
    PrintPicker pick=lib?(PrintPicker)GetProcAddress(lib,"PrintDlgW"):NULL;
    PRINTDLGW d={0};d.lStructSize=sizeof d;d.hwndOwner=win;d.nCopies=1;
    d.Flags=PD_RETURNDC|PD_NOPAGENUMS|PD_NOSELECTION|PD_USEDEVMODECOPIESANDCOLLATE;
    if(!pick)MessageBoxA(win,"Windows print dialog unavailable.","Print",MB_ICONERROR);
    else if(pick(&d)&&d.hDC){
        HDC dest=d.hDC;int prev=zoom;
        int dpi=GetDeviceCaps(dest,LOGPIXELSX);
        zoom=max(1,MulDiv(dpi,deviceRef(),25400));
        int x=physical(paper.left)-MulDiv(GetDeviceCaps(dest,PHYSICALOFFSETX),10,zoom);
        int y=physical(paper.top)-MulDiv(GetDeviceCaps(dest,PHYSICALOFFSETY),10,zoom);
        DOCINFOW doc={sizeof doc,single?L"Ursus slice":L"Ursus page"};
        int started=StartDocW(dest,&doc)>0;
        int ok=started&&StartPage(dest)>0&&outputMusic(dest,single,1,x,y)&&EndPage(dest)>0;
        if(ok)ok=EndDoc(dest)>0;else if(started)AbortDoc(dest);
        zoom=prev;DeleteDC(dest);
        if(!ok)MessageBoxA(win,"The print job could not be completed.","Print",MB_ICONERROR);
        InvalidateRect(win,NULL,FALSE);
    }
    if(d.hDevMode)GlobalFree(d.hDevMode);if(d.hDevNames)GlobalFree(d.hDevNames);
    if(lib)FreeLibrary(lib);
}




