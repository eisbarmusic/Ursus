/* Modal native dialog. Hidden page controls retain uncommitted text. */
enum {HS_LIST=301,HS_OPEN,HS_SAVE,HS_RESET,HS_APPLY,HS_NAME,HS_HELP,HS_GROUP,HS_INPUT=400,HS_LABEL=500,HS_UNIT=600,HS_FONT=700,HS_FONT_LABEL};
static const WCHAR *sections[]={L"Staff and plate",L"Spacing",L"Stems and beams",L"Slurs and taper",L"Ties",L"Grace and cue",L"Text",L"Brackets",L"Lines and tape"};
static const WCHAR *hints[]={
 L"Ledger thickness is relative to staff lines. Protrusion applies per side, allowing for accidentals.",
 L"Balance evens short runs. Crossing offset applies to thirds and wider intervals.",
 L"French beaming stops inner stems at the nearest beam. The grid takes priority over beam snapping.",
 L"Tip and center thickness control the shared S-shaped taper of slurs and ties. Lift affects slurs only.",
 L"Inset moves both ends inward. Stem gap sets the minimum clearance where a tie tip faces a stem.",
 L"Beam thickness is a percentage of normal. Cue graces multiply both percentages. The gap is between notehead edges.",
 L"Point sizes apply to newly entered text and templates. Existing text keeps its own formatting.",
 L"Overlap moves the hooks inward. Extra gap moves the bracket outward. Subbracket gap is measured between shafts.",
 L"Lengths in staff spaces. Enter Auto in the inspector to restore the style value."
};
static WCHAR draftPath[MAX_PATH];
static int filling,modified,stylePage;
static HWND hsItem(HWND w,int id,const WCHAR *cls,const WCHAR *text,DWORD flags,int x,int y,int cx,int cy){
    HWND h=CreateWindowExW((flags&WS_BORDER)?WS_EX_CLIENTEDGE:0,cls,text,
        WS_CHILD|WS_VISIBLE|(flags&~WS_BORDER),x,y,cx,cy,w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(h,WM_SETFONT,(WPARAM)ui,FALSE);return h;
}
static void hsName(HWND w){
    const WCHAR *p=draftPath;
    for(const WCHAR *q=p;*q;q++)if(*q=='\\')p=q+1;
    WCHAR buf[MAX_PATH+32];
    wsprintfW(buf,L"%s%s",*p?p:L"Built-in defaults",modified?L"  *":L"");
    SetDlgItemTextW(w,HS_NAME,buf);
}
static void hsPage(HWND w,int page){
    if(page<0||page>=9)return;
    stylePage=page;
    SendDlgItemMessageW(w,HS_LIST,LB_SETCURSEL,page,0);
    SetDlgItemTextW(w,HS_GROUP,sections[page]);
    SetDlgItemTextW(w,HS_HELP,hints[page]);
    MoveWindow(GetDlgItem(w,HS_HELP),168,(page<=2||page==8)?236:220,334,(page<=1||page==2)?36:48,TRUE);
    ShowWindow(GetDlgItem(w,HS_FONT),page==6?SW_SHOWNA:SW_HIDE);
    ShowWindow(GetDlgItem(w,HS_FONT_LABEL),page==6?SW_SHOWNA:SW_HIDE);
    for(int i=0;i<FIELD_COUNT;i++)for(int j=HS_INPUT;j<=HS_UNIT;j+=100){
        HWND h=GetDlgItem(w,j+i);
        if(h)ShowWindow(h,fields[i].page==page?SW_SHOWNA:SW_HIDE);
    }
    InvalidateRect(w,NULL,TRUE);
}
static void hsFill(HWND w,const StyleValues *v,const WCHAR *path){
    filling=1;
    SetDlgItemTextW(w,HS_FONT,v->family);
    for(int i=0;i<FIELD_COUNT;i++){
        int n=v->v[i],id=HS_INPUT+i;
        if(fields[i].kind==HS_CHECK)CheckDlgButton(w,id,n);
        else if(fields[i].kind==HS_RAS)SendDlgItemMessageW(w,id,CB_SETCURSEL,n,0);
        else{WCHAR b[32];fieldString(i,n,b);SetDlgItemTextW(w,id,b);}
    }
    lstrcpynW(draftPath,path,MAX_PATH);modified=filling=0;hsName(w);
}
static int hsRead(HWND w,StyleValues *v){
    for(int i=0;i<FIELD_COUNT;i++){
        int id=HS_INPUT+i;
        if(fields[i].kind==HS_CHECK)v->v[i]=IsDlgButtonChecked(w,id)==BST_CHECKED;
        else if(fields[i].kind==HS_RAS){
            v->v[i]=(int)SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);
            if(v->v[i]<0)return i;
        }else{
            WCHAR b[32];GetDlgItemTextW(w,id,b,32);
            if(!fieldNumber(i,b,v->v+i))return i;
        }
    }
    GetDlgItemTextW(w,HS_FONT,v->family,LF_FACESIZE);
    if(!*v->family)return FIELD_COUNT;
    return badPair(v);
}
static int hsValidate(HWND w,StyleValues *v){
    int i=hsRead(w,v);if(i<0)return 1;
    if(i==FIELD_COUNT){hsPage(w,6);MessageBoxW(w,L"Enter a default font family.",L"House Style",MB_OK);return 0;}
    hsPage(w,fields[i].page);
    WCHAR message[200],lo[32],hi[32],b[32];int n;
    fieldString(i,fields[i].minVal,lo);fieldString(i,fields[i].maxVal,hi);
    GetDlgItemTextW(w,HS_INPUT+i,b,32);
    wsprintfW(message,L"%s must be between %s and %s. Use up to %d decimal places.",fields[i].label,lo,hi,max(0,fields[i].kind));
    if(fieldNumber(i,b,&n)){
        if(i==6)lstrcpyW(message,L"The minimum gap cannot exceed the normal gap.");
        if(i==13)lstrcpyW(message,L"The tips cannot be thicker than the center.");
    }
    MessageBoxW(w,message,L"House Style",MB_ICONWARNING);
    SendMessageW(w,WM_NEXTDLGCTL,(WPARAM)GetDlgItem(w,HS_INPUT+i),TRUE);
    return 0;
}
static int hsDiscard(HWND w){
    return !modified||MessageBoxW(w,L"Replace the edited settings in this dialog?",L"House Style",MB_YESNO|MB_DEFBUTTON2)==IDYES;
}
static void hsFile(HWND w,int saveFile){
    StyleValues v;
    if(saveFile&&!hsValidate(w,&v))return;
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *StylePicker)(LPOPENFILENAMEW);
    StylePicker pick=lib?(StylePicker)GetProcAddress(lib,saveFile?"GetSaveFileNameW":"GetOpenFileNameW"):NULL;
    WCHAR path[MAX_PATH]={0};
    OPENFILENAMEW d={0};d.lStructSize=OPENFILENAME_SIZE_VERSION_400W;
    d.hwndOwner=w;d.lpstrFile=path;d.nMaxFile=MAX_PATH;
    d.lpstrTitle=saveFile?L"Save House Style As":L"Open House Style";
    d.lpstrFilter=L"Ursus house style (*.ini)\0*.ini\0";d.lpstrDefExt=L"ini";
    d.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(saveFile?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!pick)MessageBoxW(w,L"File dialog unavailable.",L"House Style",MB_ICONERROR);
    else if(pick(&d)){
        int bad;
        if(saveFile){
            if(writeStyleFile(path,&v))hsFill(w,&v,path);
            else MessageBoxW(w,L"Could not save this style. Try another folder or name.",L"House Style",MB_ICONERROR);
        }else if(!readStyleFile(path,&v,&bad)){
            WCHAR msg[180];
            if(bad>=0)wsprintfW(msg,L"Invalid value or conflicting setting for %s.",fields[bad].key);
            else lstrcpyW(msg,L"No recognized engraving settings were found.");
            MessageBoxW(w,msg,L"House Style",MB_ICONWARNING);
        }else if(hsDiscard(w))hsFill(w,&v,path);
    }
    if(lib)FreeLibrary(lib);
}
static void hsBuild(HWND w){
    RECT r={0,0,528,330},parent;HWND owner=GetParent(w);
    GetWindowRect(owner,&parent);
    AdjustWindowRectEx(&r,GetWindowLongW(w,GWL_STYLE),FALSE,GetWindowLongW(w,GWL_EXSTYLE));
    int width=r.right-r.left,height=r.bottom-r.top;
    SetWindowPos(w,NULL,max(0,(parent.left+parent.right-width)/2),max(0,(parent.top+parent.bottom-height)/2),width,height,SWP_NOZORDER);
    hsItem(w,HS_NAME,L"STATIC",L"",SS_ENDELLIPSIS|SS_NOPREFIX,12,15,310,18);
    hsItem(w,HS_OPEN,L"BUTTON",L"&Open...",WS_TABSTOP,334,9,83,24);
    hsItem(w,HS_SAVE,L"BUTTON",L"&Save As...",WS_TABSTOP,423,9,94,24);
    HWND list=hsItem(w,HS_LIST,L"LISTBOX",L"",WS_TABSTOP|WS_BORDER|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,12,46,132,230);
    for(int i=0;i<9;i++)SendMessageW(list,LB_ADDSTRING,0,(LPARAM)sections[i]);
    hsItem(w,HS_GROUP,L"BUTTON",L"",BS_GROUPBOX,154,40,363,236);
    hsItem(w,HS_HELP,L"STATIC",L"",0,168,236,334,36);
    int rows[9]={0};
    for(int i=0;i<FIELD_COUNT;i++){
        const StyleField *f=fields+i;
        int y=((f->page<=2||f->page==8)?56:62)+((f->page<=2||f->page==8)?22:31)*rows[f->page]++;
        if(f->kind==HS_CHECK){
            hsItem(w,HS_INPUT+i,L"BUTTON",f->label,WS_TABSTOP|BS_AUTOCHECKBOX,169,y,332,22);
            continue;
        }
        hsItem(w,HS_LABEL+i,L"STATIC",f->label,0,169,y+4,150,18);
        if(f->kind==HS_RAS){
            HWND h=hsItem(w,HS_INPUT+i,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,322,y,180,200);
            for(int j=0;j<9;j++){
                WCHAR b[50];wsprintfW(b,L"%d    (%d.%03d mm/sp)",j,rastral[j]/1000,rastral[j]%1000);
                SendMessageW(h,CB_ADDSTRING,0,(LPARAM)b);
            }
        }else{
            HWND h=hsItem(w,HS_INPUT+i,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_RIGHT|ES_AUTOHSCROLL,322,y,62,22);
            SendMessageW(h,EM_SETLIMITTEXT,16,0);
            WCHAR b[60],lo[32],hi[32];fieldString(i,f->minVal,lo);fieldString(i,f->maxVal,hi);
            wsprintfW(b,L"%s   (%s - %s)",f->page==6?L"pt":f->kind==HS_INT?L"%":L"sp",lo,hi);
            hsItem(w,HS_UNIT+i,L"STATIC",b,0,390,y+4,124,18);
        }
    }
    hsItem(w,-1,L"STATIC",L"",SS_ETCHEDHORZ,12,286,505,2);
    hsItem(w,HS_FONT_LABEL,L"STATIC",L"Default font",0,169,159,150,18);
    HWND font=hsItem(w,HS_FONT,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,322,155,180,22);
    SendMessageW(font,EM_SETLIMITTEXT,LF_FACESIZE-1,0);
    hsItem(w,HS_RESET,L"BUTTON",L"&Defaults",WS_TABSTOP,12,296,90,24);
    hsItem(w,IDOK,L"BUTTON",L"OK",WS_TABSTOP|BS_DEFPUSHBUTTON,268,296,79,24);
    hsItem(w,IDCANCEL,L"BUTTON",L"Cancel",WS_TABSTOP,353,296,79,24);
    hsItem(w,HS_APPLY,L"BUTTON",L"&Apply",WS_TABSTOP,438,296,79,24);
    StyleValues v;styleValues(&v,0);hsFill(w,&v,activeStylePath);modified=activeModified;hsName(w);hsPage(w,stylePage);
    SendMessageW(w,DM_SETDEFID,IDOK,0);SetFocus(list);
}
static INT_PTR CALLBACK hsProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){SetWindowTextW(w,L"Ursus - House Style");hsBuild(w);return FALSE;}
    if(msg==WM_CLOSE){EndDialog(w,IDCANCEL);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    int id=LOWORD(wp),code=HIWORD(wp);
    if(id==HS_LIST&&code==LBN_SELCHANGE)hsPage(w,(int)SendMessageW((HWND)lp,LB_GETCURSEL,0,0));
    else if((id>=HS_INPUT&&id<HS_INPUT+FIELD_COUNT)||id==HS_FONT){
        if(!filling&&(code==EN_CHANGE||code==BN_CLICKED||code==CBN_SELCHANGE)){modified=1;hsName(w);}
    }else if(id==IDCANCEL)EndDialog(w,IDCANCEL);
    else if(id==HS_OPEN||id==HS_SAVE)hsFile(w,id==HS_SAVE);
    else if(id==HS_RESET&&hsDiscard(w)){
        StyleValues v;styleValues(&v,1);hsFill(w,&v,L"");
    }else if(id==IDOK||id==HS_APPLY){
        StyleValues v;if(!hsValidate(w,&v))return TRUE;
        installStyle(&v,draftPath);activeModified=modified;
        HWND owner=GetParent(w);
        InvalidateRect(owner,NULL,FALSE);UpdateWindow(owner);
        if(id==IDOK)EndDialog(w,IDOK);
        else SetDlgItemTextW(w,HS_HELP,L"Applied to this session. Save As creates a reusable style file.");
    }else return FALSE;
    return TRUE;
}
static const struct {DLGTEMPLATE d;WORD menu,cls,title;} hsTemplate={
    {WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER,0,0,0,0,300,180},0,0,0
};
static void houseDialog(HWND owner){
    if(DialogBoxIndirectParamW(GetModuleHandleW(NULL),&hsTemplate.d,owner,hsProc,0)==-1)
        MessageBoxW(owner,L"Could not create the House Style dialog.",L"Ursus",MB_ICONERROR);
}



