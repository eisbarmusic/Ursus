/* F1 is a lookup and insertion tool. Execution always goes through submit. */
typedef struct {int modes;const char *syntax,*action,*hint;} GuideItem;
static const GuideItem guide[]={
    {15,"SET","Setup","F2"},
    {15,"INP","Input","F3"},
    {15,"ENG","Engrave","F4"},
    {15,"LAY","Layout","F5 or ASM"},
    {15,"HST","House Style","File menu"},
    {15,"HIS","Command history","F12"},
    {15,"KBD","Toggle keyboard monitor",""},
    {15,"PAG","Page setup",""},
    {15,"PAG <format>","Set paper format","Named paper size"},
    {15,"PAG <width> <height>","Custom paper size","Publication units"},
    {15,"MGN <left> <top> <right> <bottom>","Page margins","Left, top, right, bottom"},
    {15,"UNT <unit>","Publication units","mm, cm, in, pt or pc"},
    {15,"SLC","Slice list",""},
    {15,"SLC <slice number>","Go to slice","Enter a slice number"},
    {15,"NXT","Append slice from previous",""},
    {15,"PRE","Previous slice","Ctrl+PgUp"},
    {15,"NXS","Next slice","Ctrl+PgDn"},
    {1,"SYS <staves> <left margin> <right margin>","System staves and margins","Count, left and right in spaces"},
    {1,"BAR <bar count>","Bar count","Up to 16 whole notes, or 8 above 26 staves"},
    {1,"CLF <clefs in staff order>","Initial clefs","One per staff. TR BA AL TE PE"},
    {1,"KSG <signed accidental count>","Key signature","Flats negative, sharps positive"},
    {1,"TSG <meter>","Time signature","Meter or COMMON"},
    {1,"SBL","Toggle systemic barline",""},
    {1,"BLC <top staff> <bottom staff>","Join barlines","Top and bottom staff or ALL or NONE"},
    {1,"BLN <bar> <barline type>","Barline type","Position and type"},
    {1,"VIS <location> <signature> <visibility>","Signature visibility",""},
    {1,"BRK <top staff> <bottom staff> <type>","Group staves","BRK, BRC, BRC1 to BRC4 or SBK"},
    {1,"BRK NONE","Clear groups","Remove all brackets and braces"},
    {1,"VOI NONE","Split all voice pairs",""},
    {1,"BRK POP","Remove last bracket",""},
    {1,"BRC <top staff> <bottom staff> <size>","Brace size","BRC1 to BRC4, 1 to 4 or AUTO"},
    {1,"VOI <upper staff> <lower staff>","Pair voices","Adjacent staves"},
    {1,"VOI <upper staff> OFF","Split voices",""},
    {1,"KSC <staff and bar> <key>","Change key at bar","* for all staves"},
    {1,"TSC <staff and bar> <meter>","Change meter at bar",""},
    {1,"CLC <staff and bar> <clef>","Courtesy clef",""},
    {1,"GAP <gap>","All staff gaps","Spaces"},
    {1,"GAP <staff> <gap>","Gap below staff","Staff and spaces"},
    {1,"EDGE <staff> <left inset> <right inset>","Staff margins","Staff or ALL, left and right"},
    {1,"RAS <staff> <size>","Staff size",""},
    {1,"PLT <plate width>","Plate width","Spaces"},
    {1,"TOP <inset>","Top staff inset","Spaces or AUTO"},
    {1,"DONE","Finish system edit",""},
    {7,"LBL <staff>","Staff label","Add a second staff for a group"},
    {2,"CLF NEXT <clef>","Courtesy clef at system end","TR BA AL TE PE or NONE"},
    {2,"CLF <clef>","Change clef","TR BA AL TE PE or NONE"},
    {2,"CHD","Chord entry","Tab"},
    {2,"HR","Hidden rest entry","Then enter duration"},
    {2,"MBR","Centered bar rest",""},
    {2,"GRA","Grace note entry","Pitch then duration"},
    {2,"GRS","Slashed grace note entry",""},
    {2,"GRA OFF","End grace entry","Esc"},
    {2,"GRA DEL","Remove last grace note",""},
    {2,"CUE ON","Begin cue note entry",""},
    {2,"CUE OFF","End cue note entry",""},
    {6,"CUE","Toggle cue size","Note or selection"},
    {2,"TUP <duration key> <notes> <in time of>","Tuplet entry","Duration key, count, in time of"},
    {2,"TUP OFF","End tuplet entry",""},
    {2,"TUP DEL","Delete tuplet",""},
    {6,"TUB <action>","Tuplet bracket","SHOW HIDE LEFT RIGHT UP DOWN RESET"},
    {6,"TUN <action>","Tuplet number","SHOW HIDE LEFT RIGHT UP DOWN RESET"},
    {6,"TUB IN <action>","Nested tuplet bracket","SHOW HIDE LEFT RIGHT UP DOWN RESET"},
    {6,"TUN IN <action>","Nested tuplet number","SHOW HIDE LEFT RIGHT UP DOWN RESET"},
    {6,"BEM","Beam notes or rests, also grace groups","Shift+B"},
    {6,"UNB","Remove beam",""},
    {6,"BSB","Break secondary beams","Optional level"},
    {6,"BSB <level>","Break inner beams","Number of inner levels to break before this note"},
    {6,"BSB 0","Reconnect beams",""},
    {6,"BEM PREV","Beam from previous system","BEM then Home"},
    {6,"BEM NEXT","Beam to next system","BEM then End"},
    {6,"GRP <notes per group>","Beam passage in groups",""},
    {6,"SU","Stem up",""},
    {6,"SD","Stem down",""},
    {6,"SO","Automatic stem direction",""},
    {6,"TRM <strokes>","Single note tremolo","1 to 4 strokes or 0 to remove"},
    {6,"TR2 <strokes>","Two note tremolo","Equal unbeamed values, 1 to 4 strokes or 0 to remove"},
    {4,"SEL <members>","Select chord heads","Count from lowest in each selected chord"},
    {4,"SEL ALL","Leave head selection","Esc also exits head selection"},
    {4,"XST <staff>","Display on staff","Keep source voice and duration"},
    {4,"XST <staff> NOTE","Move focused pitch","Click a chord member first"},
    {4,"XST <staff> <members>","Split chord","Numbers from bottom, separated by spaces"},
    {4,"XST UP","Cross-staff above",""},
    {4,"XST DOWN","Cross-staff below",""},
    {4,"XST HOME","Return to home staff",""},
    {6,"SLR","Slur","Shift+S"},
    {6,"FSL","Flat slur",""},
    {6,"TIE","Tie","Shift+T"},
    {4,"SYM","Center curve shoulders","Select a visible slur or tie"},
    {6,"MRK","Point mark chooser",""},
    {6,"CRE","Crescendo hairpin",""},
    {6,"DIM","Diminuendo hairpin",""},
    {6,"DYN <dynamic>","Dynamic",""},
    {6,"TXT","Text editor",""},
    {6,"TXT <text>","Insert plain text",""},
    {6,"ARP","Arpeggio",""},
    {6,"GLI <label>","Glissando",""},
    {6,"POR <label>","Portamento",""},
    {6,"LIN <label>","Line with label","Alt+Enter for dashed hooks and gap fitting"},
    {6,"OTT <label>","Ottava line","8va, 8ba, 8vb, 15ma, 15ba, 15mb, 22ma, 22ba, 22mb or a number"},
    {6,"OTT <number> ABOVE","Octave line above","8, 15 or 22"},
    {6,"OTT <number> BELOW","Octave line below","8, 15 or 22"},
    {6,"CPY","Copy selection","Ctrl+C"},
    {6,"PST","Paste selection","Ctrl+V"},
    {6,"PST <destination staff>","Paste to staff",""},
    {2,"RPT <repetitions>","Repeat passage",""},
    {2,"DEV","Delete events in range",""},
    {6,"DEL","Delete marks or focused grace note",""},
    {6,"FLP","Flip selection","X"},
    {6,"FST","Flip stems in range",""},
    {6,"FLM","Flip marks in range",""},
    {4,"TAPE","Mask a rectangle in Engrave","Drag and edit properties"},
    {6,"HID","Hide / show","H keeps spacing"},
    {6,"HNG","Hide and Neglect","Shift+H removes spacing influence"},
    {6,"PRP","Properties","Alt+Enter"},
    {6,"SPC","Line up and justify","Space"},
    {4,"COL","Toggle spacing handles","Ctrl+J"},
    {4,"COL <spaces>","Set rhythmic column X",""},
    {4,"XOF <spaces>","Set selected event X",""},
    {6,"RSP","Respace with offsets",""},
    {6,"SPR <width>","Spacer before onset","Spaces or 0 to remove"},
    {4,"ALN","Align text to first label",""},
    {4,"EXT","Toggle staff guides",""},
    {8,"PTX","Edit page text","Double-click text"},
    {8,"PTX CENTER <vertical position>","New centered page text","Or enter x and y"},
    {8,"PTX <x> <y>","New page text","Measured from the page origin"},
    {8,"PXC","Center selected page text",""},
    {8,"PTD","Delete selected page text",""},
    {8,"PBK","Toggle page break","B"},
    {8,"DST","Distribute systems","D after selecting endpoints on one page"},
    {8,"YOF <vertical offset>","Vertical slice offset",""},
    {8,"RST","Reset slice offset","Home"},
    {8,"SLU","Move slice earlier",""},
    {8,"SLN","Move slice later",""},
    {8,"SLM <destination slice>","Move slice to position",""},
    {8,"SLD","Remove selected slice","Ctrl+Z to undo"},
    {6,"SLR PREV","Slur from previous system",""},
    {6,"SLR NEXT","Slur to next system",""},
    {6,"FSL PREV","Flat slur from previous system",""},
    {6,"FSL NEXT","Flat slur to next system",""},
    {6,"TIE PREV","Tie from previous system",""},
    {6,"TIE NEXT","Tie to next system",""},
    {6,"CRE PREV","Crescendo from previous system",""},
    {6,"CRE NEXT","Crescendo to next system",""},
    {6,"DIM PREV","Diminuendo from previous system",""},
    {6,"DIM NEXT","Diminuendo to next system",""},
    {6,"GLI PREV","Glissando from previous system",""},
    {6,"GLI NEXT","Glissando to next system",""},
    {6,"POR PREV","Portamento from previous system",""},
    {6,"POR NEXT","Portamento to next system",""},
    {6,"LIN PREV","Line from previous system",""},
    {6,"LIN NEXT","Line to next system",""},
};
/* These are references only. Keystrokes must never be pasted as commands. */
static const GuideItem gestures[]={
    {15,"Ctrl+N","New draft","File menu"},
    {15,"Ctrl+O","Open project","File menu"},
    {15,"Ctrl+S","Save project","File menu"},
    {15,"Ctrl+Shift+S","Save project as","File menu"},
    {14,"Ctrl+P","Print","Page in Layout, selected slice elsewhere"},
    {14,"File menu","Export","Page in Layout or slice in Input and Engrave"},
    {15,"F8","Toggle tool palette","Click group headings to collapse or expand"},
    {15,"Up / Down","Recall command history","In the command field"},
    {14,"/","Focus command field","Type a command and press Enter"},
    {14,"Ctrl+Z","Undo","Layout has its own placement history"},
    {14,"Ctrl+Shift+Z","Redo","Ctrl+Y also works on the canvas"},
    {7,"Shift+F5","Edit current system","Finish the current prompt first"},
    {2,"A to G","Choose pitch","Up and Down also change pitch"},
    {2,"[ or ]","Change octave","Choose pitch before duration"},
    {2,"1 to 8","Note duration","8 whole, 7 half, 6 quarter, 5 eighth, 4 sixteenth"},
    {2,"R","Rest","Then choose duration"},
    {2,"Shift+R","Repeat event","Input"},
    {2,"0","Natural accidental","Before duration"},
    {2,"-","Flat accidental","Before duration"},
    {2,"=","Sharp accidental","Before duration"},
    {2,"Period","Add rhythm dot","After duration"},
    {2,"Shift+Del","Remove chord member","Input"},
    {4,"Alt+Up / Alt+Down","Move display staff","Step from each head's current staff"},
    {4,"Alt+Home","Restore display staff","Return selected heads to their source"},
    {4,"Double-click head","Select individual pitch","Shift extends in chord, Ctrl toggles across chords"},
    {6,"Shift+Up/Down","Switch staff","On the score"},
    {6,"Shift+Left/Right","Extend selection","Or drag across notes"},
    {6,"F7","Cycle marks","Ctrl+F7 for local marks"},
    {4,"F6","Switch notes and beams","Engrave"},
    {4,"Drag ruler tick","Move rhythmic column","COL view. Left or Right to nudge. Home resets."},
    {4,"Drag staff letter tab","Move one voice event","COL view. Tab cycles voices. Esc closes."},
    {4,"Shift+Left/Right","Previous or next column","In the spacing ruler"},
    {4,"Ctrl+Tab","Cycle note parts","Heads, accidentals, dots, whole event. Shift reverses."},
    {4,"Shift+F9","Select augmentation dots","Left and Right nudge. Home resets."},
    {4,"Click a dot","Select augmentation dots","Drag or use Left/Right. Home resets. Esc exits."},
    {4,"F9","Select accidental","Tab cycles. Left and Right nudge. Home resets."},
    {4,"Ctrl+Left/Right","Move onset","Home resets"},
    {4,"Ctrl+Up/Down","Adjust stem tip","Ctrl+Home resets"},
    {4,"Tab","Cycle editing handles","On a beam or slur"},
    {12,"Ctrl+wheel","Zoom","Middle drag to pan"},
    {8,"PgUp / PgDn","Change page","Ctrl for previous or next slice"},
    {8,"Shift+click","Extend system selection","On the same page"},
    {8,"Enter","Edit selected page text","With a slice selected, return to Engrave"},
    {8,"Up / Down","Move system or page text","Hold Shift for a larger step"},
};
#define FIRST_GESTURE (COUNT_OF(guide)+COUNT_OF(symbols))
#define GUIDE_COUNT (FIRST_GESTURE+COUNT_OF(gestures))
static GuideItem guideItem(int i){
    if(i>=FIRST_GESTURE)return gestures[i-FIRST_GESTURE];
    if(i<COUNT_OF(guide))return guide[i];
    i-=COUNT_OF(guide);
    return (GuideItem){6,symbols[i].name,pointNames[i],symbols[i].kind!=STIMME?"Point mark":
        symbols[i].code==STIMME_END?"Closing bracket at last onset":"One onset or a range with closing bracket"};
}
static const char *guideMode(int modes){
    switch(modes){
        case 1:return "Setup";
        case 2:return "Input";
        case 4:return "Engrave";
        case 8:return "Layout";
        case 6:return "Input / Engrave";
        case 12:return "Engrave / Layout";
        case 14:return "Input / Engrave / Layout";
        case 7:return "Setup / Input / Engrave";
        default:return "All workspaces";
    }
}
static int guideMatches(GuideItem q,const char *query){
    char words[384],term[96];
    wsprintfA(words,"%s %s %s %s",q.syntax,q.action,q.hint,guideMode(q.modes));
    CharUpperBuffA(words,lstrlenA(words));
    lstrcpynA(term,query,sizeof term);CharUpperBuffA(term,lstrlenA(term));
    for(char *p=term;*p;){
        while(*p==' ')p++;
        char *start=p;
        while(*p&&*p!=' ')p++;
        int len=p-start,found=0;
        if(!len)break;
        for(char *w=words;*w;w++){
            int k=0;while(k<len&&w[k]==start[k])k++;
            if(k==len){found=1;break;}
        }
        if(!found)return 0;
    }
    return 1;
}
static void shortcutNotes(HWND win){
    if(assembly){MessageBoxA(win,"Left / Right   Select slice\nShift+click or Shift+Left/Right   Extend on this page\nD or DST   Distribute gaps between fixed systems\nCtrl+Z / Ctrl+Shift+Z   Undo / redo placement\nUp / Down   Nudge   Shift for large step\nUNT mm / cm / in / pt / pc    YOF -2mm   Slice offset\nHome   Reset\nB   Toggle page break before slice\nPgUp / PgDn   Change page\nCtrl+wheel   Zoom   Ctrl+0   Fit\nEnter   Engrave selected slice","Layout",MB_OK);return;}
        if(setup){
            MessageBoxA(win,"F2 Setup    F3 Input    F4 Engrave    F5 Layout    Ctrl+N New\nEnter SYS 2 10 0 or follow the prompts. Up recalls the last command.\n"
            "SYS    Staves, left and right margin in sp\nSBL    Toggle systemic barline\n"
            "CLF    TR treble / BA bass / AL alto / TE tenor / PE percussion\nCLC ANEXT BA    Courtesy clef    KSC *NEXT 0    TSC *NEXT 3/4\nKSG    Sharps 1 to 7, flats -1 to -7, none 0\n"
            "TSG    Meter such as 6/8 or COMMON\nBRK    Top, bottom, then BRK / BRC / BRC1-4 / SBK\nLBL    Staff or group, e.g. LBL A B\n"
            "VOI A B   Pair voices    VOI A OFF   Split    PAG A4   Page size    MGN 18 20 18 20   Margins in mm\nGAP A 12    Space below A     GAP 12    All gaps\nEDGE B 2 4    Extra margins on B     EDGE ALL 2 4    System margins\nBRK POP    Remove outermost addition     BRK NONE    Clear groups\nBAR    Number of bars\nRAS A 3 or RAS B 1.5mm    Staff size\nKSC A2 -3    TSC *2 3/4    Changes at bar 2\nPLT 90    Plate width in sp\nBLC A B    Connect barlines    BLC NONE    Clear\nBLN LAST END    End repeat    BLN 2 DOUBLE    Double barline\nVIS *1 TIME HIDE    Hide meter    KEEP reserves room\nINP    Start input\nEsc    Cancel prompt, then setup",
            "System setup",MB_OK);return;
        }

        {
            MessageBoxA(win,"A-G or Up/Down    Choose pitch\n[ and ]    Change octave\n"
                "1 to 8    Enter 128th through whole note (6 = quarter)\n"
                "0 natural    - flat    = sharp    Esc clears pending sign\nTab    Begin or finish a chord\nR    Rest     Shift+R    Repeat\n"
                "Left/Right    Navigate     Shift+Up/Down    Switch staff\n"
                "Del    Clear event     Shift+Del    Remove chord member\n"
                "Backspace    Delete previous     Ctrl+Z    Undo     Ctrl+Shift+Z    Redo\n. after duration    Add up to four dots     Space    Lineup and Justify\nShift+B    Beam range    UNB    Unbeam    SU SD SO    Stems\nCLF TR / BA / AL / TE / PE / NONE    Clef at caret or courtesy at system end\nCLF NEXT BA    Courtesy bass clef from anywhere\nSET    Setup     /    Command field     Ctrl+wheel    Zoom\n"
                "Shift+Left/Right or drag notes in either direction    Range menu for bulk edits\nTXT    Mixed fonts    CRE / DIM    Hairpins    DYN mf    Dynamics\n"
                "COL   Spacing ruler    SPR 1.5   Spacer before onset    SPR 0   Remove    BRC A B 1-4/AUTO   Brace glyph\nMBR   Centered bar rest    RSP   Respace    Ctrl+Left/Right   Shift onset\nARP   Arpeggio    GLI / POR / LIN   Select a span, then Alt+Enter for Properties\nHR then duration   Hidden rest    H   Hide/show rest or mark    EXT   Staff guides\nSLC 2   Switch slice    Ctrl+PgUp/PgDn   Browse slices\nGRA / GRS    Grace / slashed grace    Esc ends    CUE ON / OFF    Cue entry\nTUP 5 3 2   Eighth triplet    Ctrl+Up/Down   Edit pitch\nShift+S slur   FSL flat slur   Shift+T tie   Home from previous / End to next\nSYM centers shoulders horizontally    SLR PREV / TIE NEXT    X flips\nTab    Curve handles    Shift    Mirror shoulders    Ctrl+wheel    Zoom    Middle drag    Pan\nAlt+Enter    Properties    Ctrl+F7    Marks at onset\nALN    Align text    GRP 3    Beam groups    RPT 1    Repeat range    NXT    Next system\nF6    Notes / beams    F7    Next mark    F8    Palette    F9    Accidental\nCtrl+S    Save    Ctrl+Shift+S    Save As    Ctrl+O    Open\nEngrave: Ctrl+Up/Down stem tip, Ctrl+Home reset\nLeft/Right beam, Tab handle, Up/Down move, Release to apply\nF2 Setup    F3 Input    F4 Engrave    F5 Layout    Ctrl+N New\nF12    History    Up/Down in command strip    Recall\nShift+F5    Edit system or layout     PgUp/PgDn    Scroll",
                "Ursus keyboard commands",MB_OK);return;
        }
}

static void openStyle(HWND win){
    houseDialog(win);
    if(assembly)preparePages();
    SetFocus(setup?entry:win);InvalidateRect(win,NULL,FALSE);
}
enum {SEARCH_BOX=41,RESULT_LIST,LOCAL_ONLY,GUIDE_HINT,SHORTCUTS};
static int guideSelection(HWND w){
    HWND list=GetDlgItem(w,RESULT_LIST);
    int row=SendMessageA(list,LB_GETCURSEL,0,0);
    return row<0?-1:(int)SendMessageA(list,LB_GETITEMDATA,row,0);
}
static int guideModeNow(void){return setup?1:workspace();}
static int guideDetails(HWND w){
    int i=guideSelection(w),ok=0;
    char info[256]="No matches. Try another word or clear the workspace filter.";
    if(i>=0){
        GuideItem q=guideItem(i);
        ok=stage==COMMAND&&(q.modes&guideModeNow());
        wsprintfA(info,"%s    %s",guideMode(q.modes),q.hint);
        if(stage!=COMMAND)lstrcpyA(info,"Finish the current prompt or press Esc before inserting a command.");
        else if(!ok)wsprintfA(info,"Available in %s. Use F2 Setup, F3 Input, F4 Engrave or F5 Layout.",guideMode(q.modes));
    }
    SetDlgItemTextA(w,GUIDE_HINT,info);
    SetDlgItemTextA(w,IDOK,i>=FIRST_GESTURE?"&Close index":"&Insert command");
    EnableWindow(GetDlgItem(w,IDOK),ok);
    return ok?i:-1;
}
static void guideFilter(HWND w){
    char query[96];GetDlgItemTextA(w,SEARCH_BOX,query,sizeof query);
    HWND list=GetDlgItem(w,RESULT_LIST);int local=IsDlgButtonChecked(w,LOCAL_ONLY);
    SendMessageA(list,WM_SETREDRAW,FALSE,0);
    SendMessageA(list,LB_RESETCONTENT,0,0);
    int pick=0,best=-1;
    for(int i=0;i<GUIDE_COUNT;i++){
        GuideItem q=guideItem(i);
        int here=!!(guideModeNow()&q.modes);
        if((local&&!here)||!guideMatches(q,query))continue;
        char row[256];wsprintfA(row,"%s\t%s",q.action,q.syntax);
        int j=SendMessageA(list,LB_ADDSTRING,0,(LPARAM)row);
        if(j<0)break;
        SendMessageA(list,LB_SETITEMDATA,j,i);
        int rank=here+2*(!lstrcmpiA(query,q.syntax)||!lstrcmpiA(query,q.action));
        if(rank>best){best=rank;pick=j;}
    }
    SendMessageA(list,LB_SETCURSEL,pick,0);
    SendMessageA(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,NULL,TRUE);
    guideDetails(w);
}
static INT_PTR CALLBACK guideProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        SetWindowTextA(w,"Ursus - Command index");
        RECT r;GetClientRect(w,&r);int right=r.right-12,bottom=r.bottom-36;
        field(w,0,"STATIC","&Find an action, command or shortcut",12,9,310,0);
        HWND search=field(w,SEARCH_BOX,"EDIT","",12,30,right-186,ES_AUTOHSCROLL);
        SendMessageA(search,EM_SETLIMITTEXT,95,0);
        field(w,LOCAL_ONLY,"BUTTON","This &workspace only",right-164,30,164,BS_AUTOCHECKBOX);
        HWND list=field(w,RESULT_LIST,"LISTBOX","",12,62,right-12,
            WS_BORDER|WS_VSCROLL|LBS_NOTIFY|LBS_USETABSTOPS|WS_HSCROLL|LBS_NOINTEGRALHEIGHT);
        MoveWindow(list,12,62,right-12,bottom-117,TRUE);
        SendMessageA(list,LB_SETHORIZONTALEXTENT,640,0);
        int tabs[]={125};SendMessageA(list,LB_SETTABSTOPS,1,(LPARAM)tabs);
        CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE,12,bottom-49,right-12,40,w,
            (HMENU)(UINT_PTR)GUIDE_HINT,GetModuleHandleA(NULL),NULL);
        SendDlgItemMessageA(w,GUIDE_HINT,WM_SETFONT,(WPARAM)ui,TRUE);
        field(w,SHORTCUTS,"BUTTON","&Keyboard notes",12,bottom,128,BS_PUSHBUTTON);
        field(w,IDOK,"BUTTON","&Insert command",right-241,bottom,136,BS_DEFPUSHBUTTON);
        field(w,IDCANCEL,"BUTTON","Cancel",right-96,bottom,96,BS_PUSHBUTTON);
        guideFilter(w);SetFocus(search);return FALSE;
    }
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    switch(LOWORD(wp)){
        case SEARCH_BOX:if(HIWORD(wp)==EN_CHANGE&&GetDlgItem(w,IDOK))guideFilter(w);break;
        case LOCAL_ONLY:if(HIWORD(wp)==BN_CLICKED)guideFilter(w);break;
        case SHORTCUTS:shortcutNotes(w);break;
        case RESULT_LIST:
            if(HIWORD(wp)!=LBN_DBLCLK){guideDetails(w);break;}
            /* fall through */
        case IDOK:{
            int i=guideDetails(w);if(i>=0)EndDialog(w,i>=FIRST_GESTURE?0:i+1);break;
        }
        case IDCANCEL:EndDialog(w,0);break;
        default:return FALSE;
    }
    return TRUE;
}
static const struct {DLGTEMPLATE d;WORD menu,cls,title;} guideTemplate={
    {WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER,0,0,0,0,354,220},0,0,0
};
static void insertSyntax(const char *v){
    int start=0,end=lstrlenA(v);
    while(v[start]&&v[start]!='<')start++;
    if(v[start])while(end>start&&v[end-1]!='>')end--;
    recall=-1;SetWindowTextA(entry,v);SetFocus(entry);
    SendMessageA(entry,EM_SETSEL,start,end);
}
static void commandGuide(HWND win){
    int i=DialogBoxIndirectParamA(GetModuleHandleA(NULL),&guideTemplate.d,win,guideProc,0);
    if(i>0&&i<=FIRST_GESTURE)insertSyntax(guideItem(i-1).syntax);
    if(i<0)MessageBoxA(win,"Could not open the command index.","Ursus",MB_ICONERROR);
}
static int unfilledArgument(const char *v){
    for(int i=0;i<COUNT_OF(guide);i++)if(!lstrcmpA(v,guide[i].syntax)){
        for(;*v;v++)if(*v=='<')return 1;
    }
    return 0;
}
