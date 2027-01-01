/* Keep the palette restricted to standalone symbols with known placement. */
static const char *pointGroups[]={"All point marks","Articulations","Ornaments","Bowing and strings","Fermatas","Breaths and pauses","Winds and brass","Voice"};
static const char *pointNames[]={"Accent","Staccato","Tenuto","Staccatissimo","Marcato","Fermata",
    "Trill","Turn","Mordent","Inverted turn","Down bow","Up bow","Harmonic","Mute on","Mute off",
    "Staccatissimo wedge","Staccatissimo stroke","Marcato-staccato","Tenuto-staccato",
    "Short fermata","Long fermata","Very long fermata","Slashed turn","Turn up","Short trill",
    "Accent Staccato",
    "Tenuto Accent",
    "Stress",
    "Unstress",
    "Laissez Vibrer",
    "Marcato Tenuto",
    "Fermata Very Short",
    "Fermata Long Henze",
    "Fermata Short Henze",
    "Breath Mark Comma",
    "Breath Mark Tick",
    "Breath Mark Upbow",
    "Caesura",
    "Caesura Thick",
    "Caesura Short",
    "Caesura Curved",
    "Breath Mark Salzedo",
    "Curlew Sign",
    "Caesura Single Stroke",
    "Turn Up S",
    "Tremblement",
    "Haydn",
    "Port De Voix V",
    "Right Facing Half Circle",
    "Left Facing Half Circle",
    "Right Facing Hook",
    "Left Facing Hook",
    "Comma",
    "Shake3",
    "Shake Muffat1",
    "Schleifer",
    "Pince Couperin",
    "Tremblement Couperin",
    "Jazz Turn",
    "Mute Closed",
    "Mute Half Closed",
    "Mute Open",
    "Harmon Mute Closed",
    "Valve Trill",
    "Double Tongue",
    "Triple Tongue",
    "Flat Embouchure",
    "Sharp Embouchure",
    "Relaxed Embouchure",
    "Less Relaxed Embouchure",
    "Tight Embouchure",
    "Less Tight Embouchure",
    "Very Tight Embouchure",
    "Weak Air Pressure",
    "Strong Air Pressure",
    "Reed Position Normal",
    "Reed Position Out",
    "Reed Position In",
    "Mouthpiece Pop",
    "Rim Only",
    "Half Harmonic",
    "Bow Behind Bridge",
    "Bow On Bridge",
    "Bow On Tailpiece",
    "Overpressure Down Bow",
    "Overpressure Up Bow",
    "Overpressure Possibile Down Bow",
    "Overpressure Possibile Up Bow",
    "Overpressure No Direction",
    "Jete",
    "Fouette",
    "Thumb Position",
    "Change Bow Direction",
    "Bow Behind Bridge One String",
    "Bow Behind Bridge Two Strings",
    "Bow Behind Bridge Three Strings",
    "Bow Behind Bridge Four Strings",
    "Snap Pizzicato",
    "Buzz Pizzicato",
    "Left Hand Pizzicato",
    "With Fingernails",
    "Fingernail Flick",
    "Damp",
    "Damp All",
    "Plectrum",
    "Mouth Closed",
    "Mouth Slightly Open",
    "Mouth Open",
    "Mouth Wide Open",
    "Mouth Pursed",
    "Sprechgesang",
    "Sussurando",
    "Nasal Voice",
    "Tongue Click Stockhausen",
    "Finger Click Stockhausen",
    "Tongue Finger Click Stockhausen",
    "Halb Gesungen",
    "Hauptstimme","Nebenstimme","End of Stimme"};
static int pointGroup(int j){
    int c=symbols[j].code;
    if(symbols[j].kind==ORNAMENT)return 2;
    if(c>=0xe640)return 7;
    if(c>=0xe610)return 3;
    if(c>=0xe5d0)return 6;
    return c>=0xe4ce?5:c>=0xe4c0?4:1;
}
static int fontHasPoint(HDC h,WCHAR c){
    GlyphIndices fn=(GlyphIndices)GetProcAddress(GetModuleHandleA("gdi32.dll"),"GetGlyphIndicesW");
    if(fn){WORD id=0;return fn(h,&c,1,&id,1)==1&&id&&id!=0xffff;}
    MAT2 unit={{0,1},{0,0},{0,0},{0,1}};GLYPHMETRICS gm;
    return GetGlyphOutlineW(h,c,GGO_METRICS,&gm,0,NULL,&unit)!=GDI_ERROR&&gm.gmBlackBoxX;
}
static int pointChoice(HWND w){
    HWND list=GetDlgItem(w,11);
    int row=SendMessageA(list,LB_GETCURSEL,0,0);
    return row<0?-1:SendMessageA(list,LB_GETITEMDATA,row,0);
}
static void pointPreview(HWND w){
    int j=pointChoice(w);
    WCHAR glyphText[2]={j<0?0:(WCHAR)symbols[j].code,0};
    SetWindowTextW(GetDlgItem(w,12),glyphText);
    EnableWindow(GetDlgItem(w,IDOK),j>=0);
}
static void pointList(HWND w,int group){
    HWND list=GetDlgItem(w,11);
    SendMessageA(list,LB_RESETCONTENT,0,0);
    HDC h=GetDC(w);HGDIOBJ old=SelectObject(h,music);
    for(int j=0;j<COUNT_OF(symbols);j++){
        if((group&&pointGroup(j)!=group)||!fontHasPoint(h,symbols[j].code))continue;
        char name[96];wsprintfA(name,"%s   (%s)",pointNames[j],symbols[j].name);
        int row=SendMessageA(list,LB_ADDSTRING,0,(LPARAM)name);
        if(row>=0)SendMessageA(list,LB_SETITEMDATA,row,j);
    }
    SelectObject(h,old);ReleaseDC(w,h);
    SendMessageA(list,LB_SETCURSEL,0,0);pointPreview(w);
}
static INT_PTR CALLBACK pointProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        SetWindowTextA(w,"Add point mark");
        SetWindowPos(w,NULL,0,0,368,310,SWP_NOMOVE|SWP_NOZORDER);
        HWND group=field(w,10,"COMBOBOX","",10,10,330,CBS_DROPDOWNLIST|WS_VSCROLL);
        MoveWindow(group,10,10,330,160,TRUE);
        for(int i=0;i<COUNT_OF(pointGroups);i++)SendMessageA(group,CB_ADDSTRING,0,(LPARAM)pointGroups[i]);
        SendMessageA(group,CB_SETCURSEL,lp,0);
        HWND list=field(w,11,"LISTBOX","",10,40,230,LBS_NOTIFY|WS_BORDER|WS_VSCROLL|WS_HSCROLL|LBS_NOINTEGRALHEIGHT);
        MoveWindow(list,10,40,230,180,TRUE);
        SendMessageA(list,LB_SETHORIZONTALEXTENT,345,0);
        HWND previewBox=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_CENTER|SS_CENTERIMAGE|WS_BORDER,
            250,40,90,100,w,(HMENU)12,GetModuleHandleA(NULL),NULL);
        SendMessageW(previewBox,WM_SETFONT,(WPARAM)music,TRUE);
        field(w,IDOK,"BUTTON","Add",172,230,80,BS_DEFPUSHBUTTON);
        field(w,IDCANCEL,"BUTTON","Cancel",260,230,80,0);
        pointList(w,(int)lp);SetFocus(list);return FALSE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    int id=LOWORD(wp),action=HIWORD(wp);
    if(id==IDCANCEL)EndDialog(w,0);
    else if(id==10&&action==CBN_SELCHANGE)pointList(w,SendDlgItemMessageA(w,10,CB_GETCURSEL,0,0));
    else if(id==11&&action==LBN_SELCHANGE)pointPreview(w);
    else if(id==IDOK||(id==11&&action==LBN_DBLCLK)){
        int j=pointChoice(w);if(j>=0)EndDialog(w,j+1);
    }else return FALSE;
    return TRUE;
}
static void pointDialog(HWND win,int category){
    struct {DLGTEMPLATE dlg;WORD menu,cls,title;} form={0};
    form.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    form.dlg.cx=220;form.dlg.cy=170;
    int choice=DialogBoxIndirectParamA(GetModuleHandleA(NULL),&form.dlg,win,pointProc,category);
    if(choice>0&&choice<=COUNT_OF(symbols)){
        const char *cmd=symbols[choice-1].name;markCommand(cmd,cmd);
    }
    SetFocus(win);InvalidateRect(win,NULL,FALSE);
}
