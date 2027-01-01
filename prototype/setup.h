static void textDialog(HWND owner);
static void staffLabelDialog(HWND owner,int a,int b);
/* Setup edits a copy of the layout. The music remains untouched until acceptance. */
static int savedScroll,topIndex,target;
static Mark setupMarks[MAXMARK];
static int setupCount,labelsChanged;
static HWND entry;
static int whichBar,whichStaff,initialOverride;
static SystemSpec saved,pending;
static char prompt[100],feedback[140];
static int keyMonitor;static char keyReport[180];
static int stage,indexStaff,changeBrace;
static const char *commands[]={"SYS","SBL","CLF","KSG","TSG","BRK","BAR","INP","GAP","EDGE","DONE","BLC","PLT","RAS","KSC","TSC","BLN","VIS","VOI","PAG","TOP","CLC","BRC"};
enum { COMMAND,COUNT,LEFT_SP,RIGHT_SP,CLEF,KEYSIG,METER,TOP,BOTTOM,TYPE,BARS,GAP,GAP_VALUE,EDGE,EDGE_LEFT,EDGE_RIGHT,JOIN_TOP,JOIN_BOTTOM,PLATE,RSTAFF,RSIZE,KLOC,TLOC,RULE_AT,RULE_KIND,VIS_AT,VIS_ITEM,VIS_MODE,VOICE_A,VOICE_B,PAGE_W,PAGE_H,PAGE_TOP,CLOC,COURTESY_CLEF };
static HWND cmdLog;
static int recall=-1,logOpen;
static char savedLine[256],sequence[256];
static void rememberLine(const char *str){
    recall=-1;
    if(!*str||!cmdLog)return;
    int n=SendMessageA(cmdLog,LB_GETCOUNT,0,0);
    if(n>0){
        char last[256];SendMessageA(cmdLog,LB_GETTEXT,n-1,(LPARAM)last);
        if(!lstrcmpA(str,last))return;
    }
    if(n>=100)SendMessageA(cmdLog,LB_DELETESTRING,0,0);
    int i=SendMessageA(cmdLog,LB_ADDSTRING,0,(LPARAM)str);
    int longest=0;
    for(int j=0;j<=i;j++)longest=max(longest,(int)SendMessageA(cmdLog,LB_GETTEXTLEN,j,0));
    HDC h=GetDC(cmdLog);HGDIOBJ old=SelectObject(h,(HFONT)SendMessageA(cmdLog,WM_GETFONT,0,0));
    TEXTMETRICA tm;GetTextMetricsA(h,&tm);SelectObject(h,old);ReleaseDC(cmdLog,h);
    SendMessageA(cmdLog,LB_SETHORIZONTALEXTENT,tm.tmAveCharWidth*(longest+1),0);
    SendMessageA(cmdLog,LB_SETCURSEL,i,0);
}
static void recallAt(int i){
    int n=SendMessageA(cmdLog,LB_GETCOUNT,0,0);
    if(!n||i<0||i>n)return;
    if(recall<0)GetWindowTextA(entry,savedLine,256);
    char buf[256];recall=i==n?-1:i;
    if(i<n)SendMessageA(cmdLog,LB_GETTEXT,i,(LPARAM)buf);
    SetWindowTextA(entry,i<n?buf:savedLine);
    SendMessageA(cmdLog,LB_SETCURSEL,i==n?-1:i,0);SendMessageA(entry,EM_SETSEL,0,-1);
}
static void historyStep(int up){
    int n=SendMessageA(cmdLog,LB_GETCOUNT,0,0);
    if(stage!=COMMAND||!n)return;
    if(up)recallAt(recall<0?n-1:max(0,recall-1));
    else if(recall>=0)recallAt(recall+1);
}
static void ask(int step,const char *hint){
    stage=step;
    lstrcpyA(prompt,hint);
    feedback[0]=0;
}
static void ready(void){ask(COMMAND,setup==ENGRAVE_LAYOUT?"Engrave layout":setup==EDIT_SYSTEM?"Edit system":"New system");}
static void openSetup(HWND win,int mode){
    if(!setup){
        setupCount=mode==NEW_SYSTEM?0:nmarks;labelsChanged=0;
        CopyMemory(setupMarks,marks,setupCount*sizeof(Mark));
        cancelSpan();savedPaper=paper;saved=cfg;savedScroll=scrollY;setup=mode;
        if(mode==NEW_SYSTEM){paper=defaultPaper;appending=0;cfg=initial;scrollY=0;}
    }
    ready();sequence[0]=0;recall=-1;
    SetWindowTextA(entry,"");ShowWindow(entry,SW_SHOW);SetFocus(entry);
    InvalidateRect(win,NULL,FALSE);
}
static void beginSetup(HWND win){openSetup(win,NEW_SYSTEM);}
static void editSetup(HWND win){openSetup(win,s.preview?ENGRAVE_LAYOUT:EDIT_SYSTEM);}
static void nextSystem(HWND win){
    if(setup)return;
    static SystemSpec source;source=cfg;
    beginSetup(win);paper=savedPaper;appending=1;cfg=source;cfg.left=0;
    for(int a=0;a<cfg.count;a++){
        int clef=source.bass[a];
        for(int t=barStart(&source,a,source.bars)-1;t>=0;t--)
            if(s.notes[a][t].clef){clef=s.notes[a][t].clef-1;break;}
        cfg.bass[a]=source.next[a].clef?source.next[a].clef-1:clef;
        ZeroMemory(&cfg.next[a],sizeof cfg.next[a]);
        ZeroMemory(cfg.rule[a],sizeof cfg.rule[a]);
        ZeroMemory(cfg.change[a],sizeof cfg.change[a]);
        cfg.change[a][0].hidden=1;
    }
    for(int a=0;a<cfg.count;a++){
        Signature q={source.num,source.den,source.common,source.keySig+8,1};
        for(int b=0;b<=source.bars;b++){
            Signature v=b==source.bars?source.next[a].sig:source.change[a][b];
            if(v.key)q.key=v.key;
            if(v.num){q.num=v.num;q.den=v.den;q.common=v.common;}
            if(b==source.bars&&v.num)q.hidden=v.hidden;
        }
        if(a==0){cfg.keySig=q.key-8;cfg.num=q.num;cfg.den=q.den;cfg.common=q.common;}
        if(q.key==cfg.keySig+8)q.key=0;
        if(q.num==cfg.num&&q.den==cfg.den&&q.common==cfg.common)q.num=q.den=q.common=0;
        cfg.change[a][0]=q;
    }
    for(int a=0;a<cfg.count;a++)if(barStart(&cfg,a,cfg.bars)>tickLimit(&cfg))cfg.bars=1;
    InvalidateRect(win,NULL,FALSE);
}
static int hasMusic(void){
    for(int a=0;a<cfg.count;a++)if(tail(a)||s.notes[a][0].countGrace)return 1;
    return 0;
}
static int sameChanges(void){
    unsigned char *p=(unsigned char *)saved.change,*q=(unsigned char *)cfg.change;
    for(int i=0;i<sizeof cfg.change;i++)if(p[i]!=q[i])return 0;
    return 1;
}
static void reflowAppend(const SystemSpec *next);
static void finishSetup(HWND win,int apply){
    int mode=setup;
    if(mode==NEW_SYSTEM&&apply){
        static SystemSpec next;next=cfg;
        cfg=saved;setup=0;
        int cancel=appending?!appendSlice():(hasMusic()||sliceCount>1)&&MessageBoxA(win,"Replace the entire project with a new draft?",
            "Ursus",MB_YESNO|MB_DEFBUTTON2)!=IDYES;
        cfg=next;setup=mode;
        if(cancel){if(appending)lstrcpyA(feedback,"Cannot append slice. Check memory or slice limit.");SetFocus(entry);return;}
        if(!appending)clearSlices();
        else reflowAppend(&cfg);
        reset();
    }else if(!apply){paper=savedPaper;cfg=saved;scrollY=savedScroll;}
    else{
        for(int a=0;a<cfg.count;a++)for(int b=1;b<=cfg.bars;b++)if(barStart(&saved,a,b)!=barStart(&cfg,a,b))past=future=0;
        for(int a=0;a<cfg.count;a++)if(saved.next[a].clef!=cfg.next[a].clef)past=future=0;
        if(saved.keySig!=cfg.keySig||saved.common!=cfg.common||!sameChanges())past=future=0;
        if(saved.count!=cfg.count||saved.bars!=cfg.bars||saved.num!=cfg.num||saved.den!=cfg.den)
            past=future=0;
        if(s.staff>=cfg.count){s.staff=cfg.count-1;s.t=tail(s.staff);s.pitch=center(s.staff);}
        if(s.t>END)s.t=END;
        if(saved.bass[s.staff]!=cfg.bass[s.staff])s.pitch=center(s.staff);
        if(mode==ENGRAVE_LAYOUT)s.aligned=1;
        notice="Layout applied   /   Shift+F5 to edit again";
    }
    if(apply&&labelsChanged){
        nmarks=setupCount;CopyMemory(marks,setupMarks,nmarks*sizeof(Mark));
        selected=-1;clearMarked();past=future=0;
    }
    labelsChanged=0;
    setup=appending=0;follow=1;listDirty=1;
    SetWindowTextA(entry,"");ready();SetFocus(win);
    InvalidateRect(win,NULL,FALSE);
}
static int decimal(const char *p){
    int n=0;
    if(!*p)return -1;
    while(*p){
        if(*p<'0'||*p>'9'||n>999)return -1;
        n=n*10+*p++-'0';
    }
    return n;
}
static int readSp(const char *p){
    int whole=0;
    if(!*p)return -1;
    while(*p>='0'&&*p<='9'){
        whole=whole*10+*p++-'0';
        if(whole>2000)return -1;
    }
    if(!*p)return whole*SP(1);
    if(*p!='.'||p[1]<'0'||p[1]>'9'||p[2])return -1;
    return whole*SP(1)+p[1]-'0';
}
static int parseSize(char *p){
    int n=decimal(p);
    if(n>=0&&n<=8)return rastral[n];
    int v=0,d=1000;
    while(*p>='0'&&*p<='9'){v=v*10+*p++-'0';if(v>4)return 0;}
    if(*p=='.'){
        p++;
        while(*p>='0'&&*p<='9'&&d>1){d/=10;v=v*10+*p++-'0';}
    }
    if(*p&&lstrcmpA(p,"MM"))return 0;
    v*=d;
    return v>=500&&v<=3500?v:0;
}
static void clefPrompt(void){
    ask(CLEF,"");
    wsprintfA(prompt,"Staff %s   TR / BA / AL / TE / PE",staffName(indexStaff));
}
static const char *answer(HWND win,char *v){
    int n=decimal(v);
    if(stage==PLATE||stage==LEFT_SP||stage==RIGHT_SP||stage==EDGE_LEFT||stage==EDGE_RIGHT||stage==GAP||stage==GAP_VALUE)n=readSp(v);
    int staff=staffNumber(v);
    if(!*v&&stage==COUNT)n=cfg.count;
    if(!*v&&stage==LEFT_SP)n=cfg.left;
    if(!*v&&stage==RIGHT_SP)n=cfg.right;
    if(stage==COMMAND){
        if(setup==ENGRAVE_LAYOUT&&(!lstrcmpA(v,"SYS")||!lstrcmpA(v,"CLF")||
           !lstrcmpA(v,"BAR")||!lstrcmpA(v,"TSG")||!lstrcmpA(v,"KSG")))
            return "Return to Input for structural changes. Use EDGE ALL for both margins.";
        if(!lstrcmpA(v,"DONE")){finishSetup(win,1);return NULL;}
        if(!lstrcmpA(v,"SET")){ready();return NULL;}
        if(!lstrcmpA(v,"INP")){
            finishSetup(win,1);
            if(!setup&&s.preview)key(VK_F3,0);
            return NULL;
        }
        pending=cfg;whichBar=0;initialOverride=0;
        if(!lstrcmpA(v,"VOI")){
            if(setup==ENGRAVE_LAYOUT)return "Return to Setup for voice pairing.";
            ask(VOICE_A,"Upper staff / NONE");return NULL;
        }
        if(!lstrcmpA(v,"TOP")){ask(PAGE_TOP,"Top staff inset sp / AUTO");return NULL;}
        if(!lstrcmpA(v,"PAG")){ask(PAGE_W,"Page width sp / OFF");return NULL;}
        if(!lstrcmpA(v,"BLN")){ask(RULE_AT,"After bar (*2, A2, LAST, 0)");return NULL;}
        if(!lstrcmpA(v,"VIS")){ask(VIS_AT,"Bar (*1 or A1)");return NULL;}
        if(!lstrcmpA(v,"RAS")){ask(RSTAFF,"Staff / ALL");return NULL;}
        if(!lstrcmpA(v,"KSC")||!lstrcmpA(v,"TSC")||!lstrcmpA(v,"CLC")){
            if(setup==ENGRAVE_LAYOUT)return "Use SET for signature changes.";
            ask(*v=='K'?KLOC:*v=='T'?TLOC:CLOC,"Bar A1 / *2 or ANEXT / *NEXT");return NULL;
        }
        if(!lstrcmpA(v,"PLT")){ask(PLATE,"Plate width sp");return NULL;}
        if(!lstrcmpA(v,"BLC")){
            ask(JOIN_TOP,"Top / ALL / NONE");return NULL;
        }
        if(!lstrcmpA(v,"SYS")){ask(COUNT,"Staves 1-52");return NULL;}
        if(!lstrcmpA(v,"SBL"))pending.line=!cfg.line;
        else if(!lstrcmpA(v,"CLF")){indexStaff=0;clefPrompt();return NULL;}
        else if(!lstrcmpA(v,"KSG")){ask(KEYSIG,"Key   -7 to +7");return NULL;}
        else if(!lstrcmpA(v,"TSG")){ask(METER,"Meter or COMMON");return NULL;}
        else if(!lstrcmpA(v,"GAP")){ask(GAP,"Staff or gap sp");return NULL;}
        else if(!lstrcmpA(v,"EDGE")){ask(EDGE,"Staff or ALL");return NULL;}
        else if(!lstrcmpA(v,"BAR")){ask(BARS,"Bar count");return NULL;}
        else if(!lstrcmpA(v,"BRK")||!lstrcmpA(v,"BRC")){
            changeBrace=v[2]=='C';
            if(cfg.count<2)return "Define at least two staves with SYS first.";
            ask(TOP,changeBrace?"Brace top staff":"Top / POP / NONE");return NULL;
        }else if(!lstrcmpA(v,"IN")||!*v){finishSetup(win,1);return NULL;}
        else return "Unknown Setup command. Press F1 for the command index.";
    }else if(stage==VOICE_A){
        if(!lstrcmpA(v,"NONE"))ZeroMemory(pending.pair,sizeof pending.pair);
        else{
            if(staff<0||staff+1>=cfg.count)return "Choose the upper staff of two adjacent rows.";
            topIndex=staff;ask(VOICE_B,"Lower staff / OFF");return NULL;
        }
    }else if(stage==VOICE_B){
        if(!lstrcmpA(v,"OFF"))pending.pair[topIndex]=0;
        else if(staff==topIndex+1)pending.pair[topIndex]=1;
        else return "Use the next staff below, or OFF.";
    }else if(stage==PAGE_TOP){

        n=readSp(v);
        if(!lstrcmpA(v,"AUTO"))pending.pageTop=0;
        else if(n<0||n>usableHeight())return "Enter an inset within the page.";
        else pending.pageTop=n+1;
    }else if(stage==PAGE_W||stage==PAGE_H){
        if(stage==PAGE_W&&!lstrcmpA(v,"OFF"))pending.pageHeight=0;
        else{
            n=readSp(v);if(n<300||n>5000)return "Use 30 to 500 sp.";
            if(stage==PAGE_W){pending.plate=n;ask(PAGE_H,"Page height sp");return NULL;}
            pending.pageHeight=n;if(pending.pageTop>n+1)pending.pageTop=0;
        }
    }else if(stage==RULE_AT||stage==VIS_AT){
        whichStaff=-1;
        if(!lstrcmpA(v,"LAST"))n=cfg.bars;
        else if(*v=='*'||(*v>='A'&&*v<='Z')){
            const char *suffix=v+1;
            if(*v!='*')whichStaff=staffPrefix(v,&suffix);
            if(whichStaff< -1)return "Choose an existing staff.";
            n=decimal(suffix);
        }
        if(whichStaff>=cfg.count||n<(stage==RULE_AT?0:1)||n>cfg.bars)return "Choose an existing staff and bar.";
        whichBar=n;
        if(stage==RULE_AT)ask(RULE_KIND,"SINGLE DOUBLE FINAL START END BOTH");
        else ask(VIS_ITEM,"KEY or TIME");
        return NULL;
    }else if(stage==RULE_KIND){
        int kind=0;while(kind<BL_TYPES&&lstrcmpA(v,ruleNames[kind]))kind++;
        if(kind==BL_TYPES||(!whichBar&&kind&&kind!=BL_START))return "Use a listed type. At 0 use START or SINGLE to clear.";
        for(int i=0;i<cfg.count;i++)if(whichStaff<0||i==whichStaff)pending.rule[i][whichBar]=kind;
    }else if(stage==VIS_ITEM){
        if(lstrcmpA(v,"KEY")&&lstrcmpA(v,"TIME"))return "Specify KEY or TIME.";
        target=*v=='K'?2:1;ask(VIS_MODE,"SHOW HIDE KEEP");return NULL;
    }else if(stage==VIS_MODE){
        if(lstrcmpA(v,"SHOW")&&lstrcmpA(v,"HIDE")&&lstrcmpA(v,"KEEP"))return "SHOW displays, HIDE collapses, KEEP hides and reserves space.";
        for(int i=0;i<cfg.count;i++)if(whichStaff<0||i==whichStaff){
            Signature *q=&pending.change[i][whichBar-1];
            q->hidden&=~(target*5);
            if(*v!='S')q->hidden|=target;
            if(*v=='K')q->hidden|=target*4;
        }
    }else if(stage==RSTAFF){
        if(!lstrcmpA(v,"ALL"))whichStaff=-1;
        else if(staff>=0&&staff<cfg.count)whichStaff=staff;
        else return "Choose a staff or ALL.";
        ask(RSIZE,"0-8, DEFAULT or 1.75mm");return NULL;
    }else if(stage==RSIZE){
        int size=parseSize(v);
        if(!size&&lstrcmpA(v,"DEFAULT"))return "Enter 0-8, DEFAULT or 0.5mm to 3.5mm per sp.";
        for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a)pending.ras[a]=size;
    }else if(stage==KLOC||stage==TLOC||stage==CLOC){
        if(!*v)return "Enter A2 or *2.";
        const char *suffix=v+1;
        whichStaff=*v=='*'?-1:staffPrefix(v,&suffix);
        whichBar=!lstrcmpA(suffix,"NEXT")?cfg.bars:decimal(suffix)-1;
        if((*v!='*'&&whichStaff<0)||whichStaff>=cfg.count||whichBar<0||whichBar>cfg.bars)
            return "Use bar 1 through n+1, or *NEXT.";
        if(stage==CLOC){
            if(whichBar!=cfg.bars)return "Use CLC ANEXT or *NEXT. For ordinary changes use CLF in Input.";
            ask(COURTESY_CLEF,"TR / BA / AL / TE / PE / NONE");return NULL;
        }
        if(stage==KLOC)ask(KEYSIG,"Key / NONE");else ask(METER,"Meter / NONE");
        initialOverride=whichBar==0;
        return NULL;
    }else if(stage==COURTESY_CLEF){
        int id=clefNumber(v);
        if(id<0)return "Use TR, BA, AL, TE, PE or NONE.";
        for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a)pending.next[a].clef=id;
    }else if((whichBar||initialOverride)&&(stage==KEYSIG||stage==METER)&&!lstrcmpA(v,"NONE")){
        for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a){
            Signature *q=whichBar==cfg.bars?&pending.next[a].sig:&pending.change[a][whichBar];
            if(stage==KEYSIG)q->key=0;else q->num=q->den=q->common=0;
        }
    }else if(stage==PLATE){
        if(n<SP(30)||n>SP(500))return "Plate width must be 30 to 500 sp.";
        pending.plate=n;
    }else if(stage==JOIN_TOP){
        if(!lstrcmpA(v,"ALL")||!lstrcmpA(v,"NONE")){
            for(int i=0;i+1<cfg.count;i++)pending.join[i]=*v=='A';
        }else{
            if(staff<0||staff>=cfg.count-1)return "Choose the upper staff of a range.";
            topIndex=staff;ask(JOIN_BOTTOM,"Bottom staff");return NULL;
        }
    }else if(stage==JOIN_BOTTOM){
        if(staff<=topIndex||staff>=cfg.count)return "Choose a lower staff.";
        for(int i=topIndex;i<staff;i++)pending.join[i]=1;
    }else if(stage==COUNT){
        if(n<1||n>STAVES)return "Use 1 to 52 staves.";
        pending.count=n;
        for(int i=n-1;i<STAVES;i++)pending.join[i]=pending.pair[i]=0;
        int keep=0;
        for(int j=0;j<cfg.group;j++){
            Group g=cfg.layers[j];if(g.bottom>=n)continue;
            if(g.kind==SUBBRACKET&&bracketParent(&pending,keep,g.top,g.bottom)<0)continue;
            pending.layers[keep++]=g;
        }
        pending.group=keep;
        ask(LEFT_SP,"Left margin sp");return NULL;
    }else if(stage==LEFT_SP||stage==RIGHT_SP){
        if(n<0||n>=usableWidth())return "Use a nonnegative margin within the page.";
        if(stage==LEFT_SP){pending.left=n;ask(RIGHT_SP,"Right margin sp");return NULL;}
        pending.right=n;
    }else if(stage==CLEF){
        int id=clefNumber(v);
        if(id<=0)return "Use TR, BA, AL, TE or PE.";
        pending.bass[indexStaff]=id-1;
        if(++indexStaff<cfg.count){clefPrompt();return NULL;}
    }else if(stage==KEYSIG){
        int sign=*v=='-'?-1:1;
        n=decimal(v+(*v=='+'||*v=='-'));
        if(n<0||n>7)return "Use negative numbers for flats, positive for sharps, 0 for none.";
        if(!whichBar&&!initialOverride){pending.keySig=n*sign;for(int i=0;i<cfg.count;i++){pending.change[i][0].hidden&=~10;pending.change[i][0].key=0;}}
        else for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a)
        {
            Signature *q=whichBar==cfg.bars?&pending.next[a].sig:&pending.change[a][whichBar];
            q->key=8+n*sign;q->hidden&=~10;
        }
    }else if(stage==METER){
        if(!whichBar&&!initialOverride)for(int i=0;i<cfg.count;i++){Signature *q=&pending.change[i][0];q->hidden&=~5;q->num=q->den=q->common=0;}
        pending.common=!lstrcmpA(v,"COMMON");
        if(pending.common)pending.num=pending.den=4;
        else{
            char *slash=v;
            while(*slash&&*slash!='/')slash++;
            if(!*slash)return "Enter a fraction such as 6/8 or COMMON.";
            *slash++=0;
            int num=decimal(v),den=decimal(slash);
            if(num<1||num>16||den<1||den>32||(den&(den-1)))return "Use 1-16 over 1, 2, 4, 8, 16 or 32.";
            pending.num=num;pending.den=den;
        }
        if(whichBar||initialOverride){
            for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a){
                Signature *q=whichBar==cfg.bars?&pending.next[a].sig:&pending.change[a][whichBar];
                q->hidden&=~5;q->num=pending.num;q->den=pending.den;q->common=pending.common;
            }
            pending.num=cfg.num;pending.den=cfg.den;pending.common=cfg.common;
        }
    }else if(stage==TOP){
        if(changeBrace&&(staff<0||staff>=cfg.count-1))return "Choose the brace top staff.";
        if(!lstrcmpA(v,"NONE"))pending.group=0;
        else if(!lstrcmpA(v,"POP")){if(pending.group)pending.group--;}
        else{
            if(!changeBrace&&pending.group>=GROUPS)return "Remove a group with BRK POP first.";
            if(staff<0||staff>=cfg.count-1)return "Choose a staff above the bottom staff.";
            topIndex=staff;ask(BOTTOM,"Bottom staff");return NULL;
        }
    }else if(stage==BOTTOM){
        if(staff<=topIndex||staff>=cfg.count)return "Choose a lower staff.";
        target=staff;
        ask(TYPE,changeBrace?"AUTO / 1 small / 2 regular / 3 large / 4 largest":"BRK / BRC / BRC1-4 / SBK");return NULL;
    }else if(stage==TYPE){
        if(changeBrace){
            int kind=!lstrcmpA(v,"AUTO")?1:n>=1&&n<=4?n+2:ursusGroupKind(v);
            if(kind==2||kind==SUBBRACKET)kind=0;
            if(!kind)return "Enter AUTO or 1 to 4.";
            int i=pending.group;
            while(i>0){Group *g=pending.layers+ --i;
                if(g->top==topIndex&&g->bottom==target&&g->kind!=2&&g->kind!=SUBBRACKET){g->kind=kind;kind=0;break;}
            }
            if(kind)return "No brace on this span. Create one with BRK.";
        }else{
            int j=ursusGroupKind(v)-1;
            if(j<0)return "Use BRK, BRC, BRC1 to BRC4 or SBK.";
            if(j+1==SUBBRACKET&&bracketParent(&pending,pending.group,topIndex,target)<0)
                return "Add a regular bracket spanning these staves first.";
            pending.layers[pending.group++]=(Group){topIndex,target,j+1};
        }
    }else if(stage==EDGE){
        if(!lstrcmpA(v,"ALL"))target=-1;
        else if(staff>=0&&staff<cfg.count)target=staff;
        else return "Enter ALL or a staff letter.";
        ask(EDGE_LEFT,"Left inset sp");return NULL;
    }else if(stage==EDGE_LEFT||stage==EDGE_RIGHT){
        if(n<0||n>=usableWidth())return "Use a nonnegative inset within the page.";
        if(stage==EDGE_LEFT){
            if(target<0)pending.left=n;else pending.leftInset[target]=n;
            ask(EDGE_RIGHT,"Right inset sp");return NULL;
        }
        if(target<0)pending.right=n;else pending.rightInset[target]=n;
    }else if(stage==GAP||stage==GAP_VALUE){
        if(stage==GAP&&staff>=0&&staff<STAVES){
            if(staff>=cfg.count-1)return "Use the upper staff of a pair.";
            target=staff;ask(GAP_VALUE,"Gap sp / AUTO");return NULL;
        }
        if(!lstrcmpA(v,"AUTO"))n=0;
        else if(n<SP(1)||n>SP(28))return "Use 1 to 28 sp or AUTO.";
        if(stage==GAP){
            pending.gap=n;ZeroMemory(pending.gaps,sizeof pending.gaps);
        }else pending.gaps[target]=n;
    }else if(stage==BARS){
        if(n<1||n>BAR_CAPACITY)return "Enter a positive bar count within the system duration.";
        pending.bars=n;
        for(int i=0;i<STAVES;i++)for(int b=n;b<cfg.bars;b++){
            pending.rule[i][b+1]=0;
            pending.change[i][b]=(Signature){0};
        }
    }
    for(int a=0;a<pending.count;a++)if(barStart(&pending,a,pending.bars)>tickLimit(&pending))
        return pending.count>STAVES/2?"Over 26 staves, use up to eight whole notes per system.":
            "System exceeds sixteen whole notes. Reduce bars or meter.";
    for(int a=0;a<pending.count;a++)if(pending.left+pending.right+pending.leftInset[a]+pending.rightInset[a]>=
        (pending.plate?min(pending.plate,sheetWidth(&pending)):sheetWidth(&pending)))return "Margins must leave a positive staff width.";
    for(int i=0;i<setupCount;i++)if(setupMarks[i].a>=pending.count||(setupMarks[i].kind==STAFFLABEL&&setupMarks[i].code>=pending.count))return "Remove affected marks or labels before removing their staves.";
    if(setup==EDIT_SYSTEM){
        for(int a=0;a<saved.count;a++){
          int stop=barStart(&saved,a,saved.bars);
          for(int i=0;i<stop;i++){
            int d=s.notes[a][i].dur;
            if(!d&&(s.notes[a][i].countGrace||s.notes[a][i].clef))d=1;
            if(s.notes[a][i].slot.unit&&a<pending.count&&slotStop(i,&s.notes[a][i])>barStart(&pending,a,barAt(&pending,a,i)+1))
                return "That change would split a tuplet.";
            if(s.notes[a][i].barRest&&a<pending.count&&
                (i!=barStart(&pending,a,barAt(&pending,a,i))||i+d!=barStart(&pending,a,barAt(&pending,a,i)+1)))
                return "Remove centered rests before changing their bar boundaries.";
            if(d&&(a>=pending.count||i+d>barStart(&pending,a,barAt(&pending,a,i)+1)))
                return "That change would remove music or split an event.";
          }
        }
        for(int i=0;i<setupCount;i++){
            Mark *m=setupMarks+i;
            if(m->end>=barStart(&pending,m->a,pending.bars))return "That change would remove a mark.";
        }
    }
    if(!validPairs(&pending))return "Pairs must be disjoint and share key and meter changes. Use * for all staves.";
    cfg=pending;
    ready();
    return NULL;
}
static void houseDialog(HWND owner);
static void properties(HWND win);
static int moveLabels(int align,int dx,int dy);
static void pointDialog(HWND win,int category);
static int unfilledArgument(const char *v);
static void commandGuide(HWND win);
static void switchWorkspace(HWND win,int k);
static void openStyle(HWND win);
static char commandError[140];
static int rejectLine(HWND win,const char *msg){
    lstrcpynA(commandError,msg,sizeof commandError);
    SetFocus(entry);SendMessageA(entry,EM_SETSEL,0,-1);InvalidateRect(win,NULL,FALSE);
    return 1;
}
/* Clean separators without changing the case or spacing of a text argument. */
static void cleanLine(char *v){
    char *p=v,*out=v;
    while(*p==' '||*p=='\t')p++;
    while(*p&&*p!=' '&&*p!='\t')*out++=*p++;
    const char *literal[]={"TXT","DYN","GLI","LIN","POR"};
    int keep=0;
    while(*p==' '||*p=='\t')p++;
    *out=0;
    for(unsigned i=0;i<sizeof literal/sizeof *literal;i++)if(!lstrcmpiA(v,literal[i]))keep=1;
    if(*p)*out++=' ';
    while(*p){
        if(!keep&&(*p==' '||*p=='\t')){
            while(*p==' '||*p=='\t')p++;
            if(*p)*out++=' ';
        }else *out++=*p++;
    }
    *out=0;
}
static int structuralCommand(const char *v){
    return !lstrcmpA(v,"SYS")||!lstrcmpA(v,"CLF")||!lstrcmpA(v,"BAR")||
        !lstrcmpA(v,"KSG")||!lstrcmpA(v,"TSG")||!lstrcmpA(v,"VOI")||
        !lstrcmpA(v,"KSC")||!lstrcmpA(v,"TSC")||!lstrcmpA(v,"CLC");
}
static void executeLine(HWND win){
    char value[256];
    GetWindowTextA(entry,value,sizeof value);
    commandError[0]=0;cleanLine(value);
    if(stage==COMMAND&&unfilledArgument(value)){
        rejectLine(win,"Replace the argument names in angle brackets before pressing Enter.");return;
    }
    char verbatim[256];lstrcpyA(verbatim,value);
    CharUpperBuffA(value,lstrlenA(value));
    if(stage==COMMAND){
        if(!lstrcmpA(value,"HELP")||!lstrcmpA(value,"?")){
            SetWindowTextA(entry,"");commandGuide(win);return;
        }
        if(!lstrcmpA(value,"HST")){SetWindowTextA(entry,"");openStyle(win);return;}
        if(!lstrcmpA(value,"HIS")||!lstrcmpA(value,"HISTORY")){
            SetWindowTextA(entry,"");SendMessageA(win,WM_COMMAND,VK_F12,0);return;
        }
        static const int workspaceKeys[]={0,VK_F2,VK_F3,VK_F4,VK_F5};
        int k=workspaceKeys[ursusWorkspace(value,setup)];
        if(k){SetWindowTextA(entry,"");switchWorkspace(win,k);if(!setup)SetFocus(win);return;}
    }
    if(stage==COMMAND&&!lstrcmpA(value,"KBD")){keyMonitor=!keyMonitor;lstrcpyA(keyReport,"KBD monitor enabled: press a key combination on the score.");SetWindowTextA(entry,"");if(!setup)SetFocus(win);InvalidateRect(win,NULL,FALSE);return;}
    if(stage==COMMAND&&pageAction(win,value))return;
    if(stage==COMMAND&&!setup&&!lstrcmpA(value,"SPC")){
        SetWindowTextA(entry,"");SetFocus(win);SendMessageA(win,WM_KEYDOWN,VK_SPACE,0);return;
    }
    if(setup&&stage==COMMAND&&value[0]=='L'&&value[1]=='B'&&value[2]=='L'&&(!value[3]||value[3]==' ')){
        const char *p=value+3;while(*p==' ')p++;
        if(!*p){SetWindowTextA(entry,"LBL ");SendMessageA(entry,EM_SETSEL,-1,-1);ask(COMMAND,"LBL A or LBL A B for a group");return;}
        int a=staffPrefix(p,&p),b=a;while(*p==' ')p++;if(*p)b=staffNumber(p);
        if(a<0||b<a||b>=cfg.count){lstrcpyA(feedback,"Use LBL A or LBL A B for a group.");return;}
        ready();SetWindowTextA(entry,"");staffLabelDialog(win,a,b);SetFocus(entry);InvalidateRect(win,NULL,FALSE);return;
    }
    if(!setup){
        if(!lstrcmpA(value,"MRK")){SetWindowTextA(entry,"");pointDialog(win,0);return;}
        if(!lstrcmpA(value,"RSP")||(!s.preview&&!lstrcmpA(value,"MBR"))){
            if(*value=='R')key(VK_SPACE,0);else barRest();
            SetWindowTextA(entry,"");SetFocus(win);InvalidateRect(win,NULL,FALSE);return;
        }
        if(projectCommand(win,value)){SetWindowTextA(entry,"");SetFocus(win);InvalidateRect(win,NULL,FALSE);return;}
        if(!lstrcmpA(value,"PRP")){SetWindowTextA(entry,"");properties(win);return;}
        if(!lstrcmpA(value,"ALN")){SetWindowTextA(entry,"");moveLabels(1,0,0);SetFocus(win);InvalidateRect(win,NULL,FALSE);return;}

        if(!lstrcmpA(value,"TXT")){SetWindowTextA(entry,"");textDialog(win);return;}
        if(lstrlenA(value)>4&&value[0]=='L'&&value[1]=='B'&&value[2]=='L'&&value[3]==' '){
            const char *rest;int a=staffPrefix(value+4,&rest),b=a;
            while(*rest==' ')rest++;
            if(*rest)b=staffNumber(rest);
            if(a<0||b<a||b>=cfg.count){notice="Use LBL A or LBL A B for a group.";InvalidateRect(win,NULL,FALSE);return;}
            SetWindowTextA(entry,"");staffLabelDialog(win,a,b);return;
        }
        if(markCommand(value,verbatim)||(!s.preview&&inputCommand(value))){
            SetWindowTextA(entry,"");SetFocus(win);InvalidateRect(win,NULL,FALSE);return;
        }
        if(!*value){SetWindowTextA(entry,"");SetFocus(win);return;}
        const char *known=NULL;
        for(int j=0;j<(int)(sizeof commands/sizeof *commands);j++){
            int n=lstrlenA(commands[j]);
            int m=0;while(m<n&&value[m]==commands[j][m])m++;
            if(m==n&&(!value[n]||value[n]==' ')){known=commands[j];break;}
        }
        if(!known){rejectLine(win,"Unknown command here. Press F1 for the command index.");return;}
        if(s.preview&&structuralCommand(known))switchWorkspace(win,VK_F2);
        else editSetup(win);
        SetWindowTextA(entry,verbatim);
    }
    int startingStage=stage;
    char *p=value;
    const char *err=NULL;
    do{
        while(*p==' ')p++;
        char *token=p;
        while(*p&&*p!=' ')p++;
        if(*p)*p++=0;
        while(*p==' ')p++;
        if(*p&&stage==COMMAND&&(!lstrcmpA(token,"INP")||!lstrcmpA(token,"SET")||!lstrcmpA(token,"IN")||!lstrcmpA(token,"DONE"))){
            err="This command takes no arguments.";break;
        }
        static SystemSpec before;before=cfg;
        err=answer(win,token);
        if(!err&&!*p&&startingStage==COMMAND&&stage==TYPE&&!changeBrace)err=answer(win,"");
        if(!err&&*p&&stage==COMMAND){cfg=before;err="Extra argument. Use one command per line.";}
    }while(*p&&!err);
    if(err){
        if(startingStage==COMMAND&&stage!=COMMAND)ready();
        lstrcpyA(feedback,err);SendMessageA(entry,EM_SETSEL,0,-1);
    }else{
        SetWindowTextA(entry,"");
    }
    InvalidateRect(win,NULL,FALSE);
}
static void submit(HWND win){
    char value[256];GetWindowTextA(entry,value,sizeof value);
    int start=stage==COMMAND;
    if(!*value&&!start){
        if(stage==COUNT)wsprintfA(value,"%d",cfg.count);
        if(stage==LEFT_SP||stage==RIGHT_SP){int inset=stage==LEFT_SP?cfg.left:cfg.right;wsprintfA(value,"%d.%d",inset/10,inset%10);}
    }
    if(start)sequence[0]=0;
    executeLine(win);
    recall=-1;
    if((setup&&*feedback)||GetWindowTextLengthA(entry))return;
    if(*value&&lstrlenA(sequence)+lstrlenA(value)+!!*sequence<=240){
        if(*sequence)lstrcatA(sequence," ");
        lstrcatA(sequence,value);
    }
    if(stage==COMMAND){rememberLine(sequence);sequence[0]=0;}
}








