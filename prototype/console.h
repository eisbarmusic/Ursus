/* The command row owns typing. The canvas owns notation shortcuts. */
static HFONT consoleFont;
static int commandX,cmdWidth,cmdHeight,logHeight;
static void formatSP(char *dst,int v){
    int n=magnitude(v)*25;
    wsprintfA(dst,"%s%d.%03d",v<0?"-":"",n/1000,n%1000);
    int j=lstrlenA(dst);while(j&&dst[j-1]=='0')dst[--j]=0;
    if(j&&dst[j-1]=='.')dst[j-1]=0;
}
static void spanLabel(char *p,int a,int l,int r){
    addressAt(p,a,min(l,r));
    if(l!=r){lstrcatA(p," - ");addressAt(p+lstrlenA(p),a,max(l,r));}
}
static void commandPrompt(char *out){
    if(!setup||stage==COMMAND)lstrcpyA(out,"Command (F1) >");
    else{
        char code[36];lstrcpynA(code,sequence,36);CharUpperBuffA(code,lstrlenA(code));
        wsprintfA(out,"%s  %s >",code,prompt);
    }
}
static void arrangeConsole(HWND win,int w,int h){
    if(!entry||!cmdLog)return;
    char p[180];commandPrompt(p);
    HDC c=GetDC(win);HGDIOBJ prev=SelectObject(c,consoleFont);
    SIZE z;GetTextExtentPoint32A(c,p,lstrlenA(p),&z);SelectObject(c,prev);ReleaseDC(win,c);
    int left=z.cx+14,lh=logOpen?min(114,max(52,(h-STRIP-TOPBAR)/3)):0;
    if(commandX!=left||cmdWidth!=w||cmdHeight!=h||lh!=logHeight){
        commandX=left;cmdWidth=w;cmdHeight=h;logHeight=lh;
        MoveWindow(entry,left,h-STRIP+4,max(50,w-left-6),16,TRUE);
        MoveWindow(cmdLog,LEFT_PANEL,h-STRIP-lh,max(80,w-LEFT_PANEL-RIGHT_PANEL),lh,TRUE);
    }
}
static void toggleLog(HWND win){
    RECT r;GetClientRect(win,&r);logOpen=!logOpen;cmdWidth=0;
    arrangeConsole(win,r.right,r.bottom);
    ShowWindow(cmdLog,logOpen?SW_SHOWNA:SW_HIDE);
    if(logOpen)SendMessageA(cmdLog,LB_SETTOPINDEX,max(0,(int)SendMessageA(cmdLog,LB_GETCOUNT,0,0)-6),0);
    else if(GetFocus()==cmdLog)SetFocus(setup?entry:win);
    CheckMenuItem(GetSubMenu(GetMenu(win),1),VK_F12,MF_BYCOMMAND|(logOpen?MF_CHECKED:MF_UNCHECKED));
    InvalidateRect(win,NULL,FALSE);
}
static void statusLine(char *b,int width){
    if(*commandError){lstrcpyA(b,commandError);return;}
    if(keyMonitor){lstrcpyA(b,keyReport);return;}
    if(assembly){assemblyStatus(b);return;}
    if(setup){
        const char *mode=setup==ENGRAVE_LAYOUT?"LAYOUT":"SETUP";
        if(*feedback){wsprintfA(b,"%s   %s",mode,feedback);return;}
        wsprintfA(b,"%s   %d %s   %d bar%s   %d/%d   Key %d   Margins %d.%d / %d.%d sp   Plate %d.%d sp",
            mode,cfg.count,cfg.count==1?"staff":"staves",cfg.bars,cfg.bars==1?"":"s",cfg.num,cfg.den,cfg.keySig,
            cfg.left/10,cfg.left%10,cfg.right/10,cfg.right%10,plateWidth()/10,plateWidth()%10);
        char pw[24],ph[24];mmString(pw,paper.width);mmString(ph,paper.height);
        wsprintfA(b+lstrlenA(b),"   Page %s x %s mm",pw,ph);
        if(width>850)wsprintfA(b+lstrlenA(b),"   %d.%03d mm/sp   F1 Commands",sliceSpace()/1000,sliceSpace()%1000);
        return;
    }
    char pos[96],x[24],y[24],spacing[24];address(pos);
    const char *mode=s.preview?"ENGRAVE":"INPUT";
    if(staffActive()){staffDescription(b);}
    else if(signStaff>=0&&s.preview){
        int d=signDragging?signPreview:signOffset(signStaff,signTimeIndex,signMember);
        formatSP(x,d);wsprintfA(b,"%s   %s   %s %d   X %s sp   Y locked   Tab cycles",mode,pos,
            signMember>=MAXNOTES?"Grace accidental":"Accidental",signMember>=MAXNOTES?signMember-MAXNOTES+1:signMember+1,x);
    }else if(selected>=0&&selected<nmarks){
        if(markedCount()>1){wsprintfA(b,"%s   %d marks selected   Ctrl+C copies   Del removes",mode,markedCount());return;}
        Mark *m=marks+selected;
        const char *names[]={"","Slur","Flat slur","Tie","Articulation","Dynamic","Text","Ornament","Crescendo","Diminuendo","Arpeggio","Glissando","Portamento","Line","Spacer","Staff label","Tape"};
        const char *parts[]={"Shoulders","Start","Left shoulder","Right shoulder","End","Whole"};
        const char *part=m->kind<=TIE?parts[handle]:ottava(m)&&handle==3?"Label":
            ottava(m)&&handle==4?"Line":handle==1?"Start":handle==2?"End":"Whole";
        int j=handle==5?0:handle;
        POINT d=m->delta[j];
        spanLabel(pos,m->a,m->t,m->end);
        const char *name=ottava(m)?"Ottava":m->kind==STIMME?
            (m->code==HAUPT?"Hauptstimme":m->code==NEBEN?"Nebenstimme":"End of Stimme"):
            (unsigned)m->kind<COUNT_OF(names)?names[m->kind]:"Mark";
        wsprintfA(b,"%s   %s   %s   %s",mode,pos,name,m->hidden?"Hidden":part);
        if(m->kind==SPACER){formatSP(x,4*m->code);wsprintfA(b+lstrlenA(b),"   %s sp   SPR width to resize   Del removes",x);return;}
        if(m->kind<=TIE&&!handle){
            formatSP(x,m->delta[2].y);formatSP(y,m->delta[3].y);
            wsprintfA(b+lstrlenA(b),"   L/R Y %s / %s sp",x,y);
        }else{
            formatSP(x,d.x);formatSP(y,d.y);wsprintfA(b+lstrlenA(b),"   X %s  Y %s sp",x,y);
        }
    }else if(editA>=0&&s.preview){
        if(editGrace)wsprintfA(pos,"Grace %d-%d",editGrace,s.notes[editA][editT].small[editGrace-1].end+1);
        else spanLabel(pos,editA,editT,s.notes[editA][editT].beamEnd);
        formatSP(x,2*editL);formatSP(y,2*editR);
        wsprintfA(b,"%s   %s   Beam   %s   L/R %s / %s sp",mode,pos,editSide==1?"Left":editSide==2?"Right":"Whole",x,y);
    }else if(anchor>=0&&graceRange()){
        char first[64],last[64];addressAt(first,s.staff,anchor);addressAt(last,s.staff,s.t);
        if(anchorGrace)wsprintfA(first+lstrlenA(first)," grace %d",anchorGrace);
        if(graceAt())wsprintfA(last+lstrlenA(last)," grace %d",graceAt());
        wsprintfA(b,"%s   %s to %s   %s",mode,first,last,selecting?"Enter to apply":"Shift+B beam   Shift+S slur");
    }else if(anchor>=0){
        spanLabel(pos,s.staff,anchor,s.t);
        if(spanEdge){
            addressAt(pos,s.staff,anchor);
            wsprintfA(b,"%s   %s   %s   %s",mode,pos,spanEdge<0?"From previous system":"To next system",
                selecting?"Enter to apply":"Shift+S slur   Shift+T tie   FSL flat slur");
        }else if(selecting)wsprintfA(b,"%s   %s   Choose end, then Enter",mode,pos);
        else{
            int events,labels,count=rangeCounts(&events,&labels);
            wsprintfA(b,"%s   %s   %d events   %d marks   %d text   Del: %s",mode,pos,events,count,labels,s.preview?"marks":"events");
        }
    }else{
        if(graceAt()){
            Event *e=&s.notes[s.staff][s.t];int g=graceAt();
            wsprintfA(b,"%s   %s   Grace %d/%d%s   Left/Right move   Shift+Left/Right select",mode,pos,g,e->countGrace,
                e->grace[g-1].cue?"   Cue":"");
            return;
        }
        wsprintfA(b,"%s   %s   %c%d",mode,pos,"CDEFGAB"[s.pitch%7],s.pitch/7);
        if(voice(s.staff))lstrcatA(b,voice(s.staff)>0?"   Upper":"   Lower");
        if(!s.preview){
            if(s.chord)lstrcatA(b,"   Chord");
            if(s.rest)lstrcatA(b,s.rest==2?"   Hidden rest":"   Rest");
            if(graceMode)lstrcatA(b,graceMode==2?"   Slashed grace":"   Grace");
            if(cueMode)lstrcatA(b,"   Cue");
            if(s.pendingSign){
                const char *acc[]={"   Flat","   Natural","   Sharp","   Double sharp","   Double flat"};
                lstrcatA(b,acc[s.pendingSign-0xe260]);
            }
            if(tupletN)wsprintfA(b+lstrlenA(b),"   %d:%d",tupletN,tupletD);
            if(s.dots)lstrcatA(b,&"...."[4-s.dots]);
            lstrcatA(b,s.aligned?"   Aligned":"   Independent");
        }else{
            if(noteFocus&&freeStem(s.staff,s.t)){
                formatSP(y,s.notes[s.staff][s.t].stemY);
                wsprintfA(b+lstrlenA(b),"   Stem Y %s sp",y);
            }
            int physical=MulDiv(plateWidth(),sliceSpace(),1000);
            wsprintfA(b+lstrlenA(b),"   %s   Plate %d.%d sp / %d.%d mm",
                noteFocus?"Notes":"Beams",plateWidth()/10,plateWidth()%10,physical/10,physical%10);
        }
    }
    if(s.preview){
        formatSP(spacing,grid);
        if(grid)wsprintfA(b+lstrlenA(b),"   Grid %s sp",spacing);
        else lstrcatA(b,"   Grid off");
    }
    if(overflow)lstrcatA(b,"   Overfull");
    else if(crowding)lstrcatA(b,"   Crowded");
    if(notice&&*notice&&lstrlenA(b)<300){
        int n=lstrlenA(b),length=lstrlenA(notice);
        if((n+7+length)*8>width){
            for(int i=1;i<length;i++)if(notice[i]==' '&&notice[i-1]==' '){length=i-1;break;}
        }
        if((n+10)*8<width){
            lstrcatA(b,"   |   ");lstrcpynA(b+lstrlenA(b),notice,min(length+1,160));
        }
    }
}
static void drawConsole(int w,int h){
    RECT strip={0,h-STRIP,w,h},row={0,h-STRIP+2,w,h-19};
    FillRect(dc,&strip,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&strip,EDGE_ETCHED,BF_TOP);
    FillRect(dc,&row,GetSysColorBrush(COLOR_WINDOW));
    char b[512];commandPrompt(b);
    label(7,h-STRIP+4,consoleFont,GetSysColor(COLOR_WINDOWTEXT),b);
    statusLine(b,w);
    ToolButton *hover=findButton(hot);
    if(hover)wsprintfA(b,"%s   %s",hover->caption,hover->shortcut);
    SetTextColor(dc,(*commandError||(setup&&*feedback))&&!hover?RED:GetSysColor(COLOR_BTNTEXT));
    RECT status={7,h-19,w-6,h};
    DrawTextA(dc,b,-1,&status,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
}
/* Native controls remain usable with an ordinary two-button mouse. */
static HWND hbar,vbar;
static int barW,barH;
static void placeScroll(HWND bar,int x,int y,int w,int h,int page,int limit,int pos){
    if(w<=0||h<=0){ShowWindow(bar,SW_HIDE);return;}
    SetWindowPos(bar,NULL,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    SCROLLINFO si={sizeof si,SIF_RANGE|SIF_PAGE|SIF_POS|SIF_DISABLENOSCROLL,0,limit+page-1,page,pos,0};
    SetScrollInfo(bar,SB_CTL,&si,TRUE);
}
static void scrollScore(HWND win,HWND bar,WPARAM request){
    SCROLLINFO si={sizeof si,SIF_ALL};
    GetScrollInfo(bar,SB_CTL,&si);
    int *p=bar==hbar?&panX:&scrollY,limit=bar==hbar?panMax:scrollMax;
    int page=max(10,(int)si.nPage-10);
    switch(LOWORD(request)){
        case SB_LINEUP:*p-=10;break;
        case SB_LINEDOWN:*p+=10;break;
        case SB_PAGEUP:*p-=page;break;
        case SB_PAGEDOWN:*p+=page;break;
        case SB_THUMBTRACK:case SB_THUMBPOSITION:
            *p=limit<=65535?HIWORD(request):si.nTrackPos;break;
        case SB_TOP:*p=0;break;
        case SB_BOTTOM:*p=limit;break;
        default:return;
    }
    *p=max(0,min(*p,limit));follow=0;InvalidateRect(win,NULL,FALSE);
}







