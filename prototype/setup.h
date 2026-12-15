static void textDialog(HWND owner);
/* Setup edits a copy of the layout. The music remains untouched until acceptance. */
static int savedScroll,topIndex,target;
static HWND entry;
static int whichBar,whichStaff;
static SystemSpec saved,pending;
static char lastCommand[256];
static char prompt[100],feedback[140];
static int stage,indexStaff;
static const char *commands[]={"SYS","SBL","CLF","KSG","TSG","BRK","BAR","INP","GAP","EDGE","DONE","BLC","PLT","RAS","KSC","TSC"};
enum { COMMAND,COUNT,LEFT_SP,RIGHT_SP,CLEF,KEYSIG,METER,TOP,BOTTOM,TYPE,BARS,GAP,GAP_VALUE,EDGE,EDGE_LEFT,EDGE_RIGHT,JOIN_TOP,JOIN_BOTTOM,PLATE,RSTAFF,RSIZE,KLOC,TLOC };
static void ask(int step,const char *hint){
    stage=step;
    lstrcpyA(prompt,hint);
    feedback[0]=0;
}
static void ready(void){ask(COMMAND,setup==ENGRAVE_LAYOUT?"Engrave layout":setup==EDIT_SYSTEM?"Edit system":"New system");}
static void openSetup(HWND win,int mode){
    if(!setup){
        cancelSpan();saved=cfg;savedScroll=scrollY;setup=mode;
        if(mode==NEW_SYSTEM){cfg=initial;scrollY=0;}
    }
    ready();
    SetWindowTextA(entry,"");ShowWindow(entry,SW_SHOW);SetFocus(entry);
    InvalidateRect(win,NULL,FALSE);
}
static void beginSetup(HWND win){openSetup(win,NEW_SYSTEM);}
static void editSetup(HWND win){openSetup(win,s.preview?ENGRAVE_LAYOUT:EDIT_SYSTEM);}
static int hasMusic(void){
    for(int a=0;a<cfg.count;a++)if(tail(a)||s.notes[a][0].countGrace)return 1;
    return 0;
}
static int sameChanges(void){
    unsigned char *p=(unsigned char *)saved.change,*q=(unsigned char *)cfg.change;
    for(int i=0;i<sizeof cfg.change;i++)if(p[i]!=q[i])return 0;
    return 1;
}
static void finishSetup(HWND win,int apply){
    int mode=setup;
    if(mode==NEW_SYSTEM&&apply){
        SystemSpec next=cfg;
        cfg=saved;setup=0;
        int cancel=hasMusic()&&MessageBoxA(win,"Replace the current music with the new system?",
            "Ursus",MB_YESNO|MB_DEFBUTTON2)!=IDYES;
        cfg=next;setup=mode;
        if(cancel){SetFocus(entry);return;}
        reset();
    }else if(!apply){cfg=saved;scrollY=savedScroll;}
    else{
        for(int a=0;a<cfg.count;a++)for(int b=1;b<=cfg.bars;b++)if(barStart(&saved,a,b)!=barStart(&cfg,a,b))past=future=0;
        if(saved.keySig!=cfg.keySig||saved.common!=cfg.common||!sameChanges())past=future=0;
        if(saved.count!=cfg.count||saved.bars!=cfg.bars||saved.num!=cfg.num||saved.den!=cfg.den)
            past=future=0;
        if(s.staff>=cfg.count){s.staff=cfg.count-1;s.t=tail(s.staff);s.pitch=center(s.staff);}
        if(s.t>END)s.t=END;
        if(saved.bass[s.staff]!=cfg.bass[s.staff])s.pitch=center(s.staff);
        if(mode==ENGRAVE_LAYOUT)s.aligned=1;
        notice="Layout applied   /   F5 to edit again";
    }
    setup=0;follow=1;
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
        if(whole>500)return -1;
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
    wsprintfA(prompt,"Staff %c   TR / BA",'A'+indexStaff);
}
static const char *answer(HWND win,char *v){
    int n=decimal(v);
    if(stage==PLATE||stage==LEFT_SP||stage==RIGHT_SP||stage==EDGE_LEFT||stage==EDGE_RIGHT||stage==GAP||stage==GAP_VALUE)n=readSp(v);
    int staff=(*v&&v[1]==0)?*v-'A':-1;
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
            if(!setup&&s.preview)key(VK_ESCAPE,0);
            return NULL;
        }
        pending=cfg;whichBar=0;
        if(!lstrcmpA(v,"RAS")){ask(RSTAFF,"Staff / ALL");return NULL;}
        if(!lstrcmpA(v,"KSC")||!lstrcmpA(v,"TSC")){
            if(setup==ENGRAVE_LAYOUT)return "Use SET for signature changes.";
            ask(*v=='K'?KLOC:TLOC,"Bar A2 or *2");return NULL;
        }
        if(!lstrcmpA(v,"PLT")){ask(PLATE,"Plate width sp");return NULL;}
        if(!lstrcmpA(v,"BLC")){
            ask(JOIN_TOP,"Top / ALL / NONE");return NULL;
        }
        if(!lstrcmpA(v,"SYS")){ask(COUNT,"Staves 1-26");return NULL;}
        if(!lstrcmpA(v,"SBL"))pending.line=!cfg.line;
        else if(!lstrcmpA(v,"CLF")){indexStaff=0;clefPrompt();return NULL;}
        else if(!lstrcmpA(v,"KSG")){ask(KEYSIG,"Key   -7 to +7");return NULL;}
        else if(!lstrcmpA(v,"TSG")){ask(METER,"Meter or COMMON");return NULL;}
        else if(!lstrcmpA(v,"GAP")){ask(GAP,"Staff or gap sp");return NULL;}
        else if(!lstrcmpA(v,"EDGE")){ask(EDGE,"Staff or ALL");return NULL;}
        else if(!lstrcmpA(v,"BAR")){ask(BARS,"Bars 1-6");return NULL;}
        else if(!lstrcmpA(v,"BRK")){
            if(cfg.count<2)return "Define at least two staves with SYS first.";
            ask(TOP,"Top / POP / NONE");return NULL;
        }else if(!lstrcmpA(v,"IN")||!*v){finishSetup(win,1);return NULL;}
        else return "Choose SYS, SBL, CLF, KSG, TSG, BRK, BAR, GAP, BLC or INP.";
    }else if(stage==RSTAFF){
        if(!lstrcmpA(v,"ALL"))whichStaff=-1;
        else if(staff>=0&&staff<cfg.count)whichStaff=staff;
        else return "Choose a staff or ALL.";
        ask(RSIZE,"0-8 or 1.75mm");return NULL;
    }else if(stage==RSIZE){
        int size=parseSize(v);
        if(!size)return "Enter 0-8 or 0.5mm to 3.5mm per sp.";
        for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a)pending.ras[a]=size;
    }else if(stage==KLOC||stage==TLOC){
        if(!*v)return "Enter A2 or *2.";
        whichStaff=*v=='*'?-1:*v-'A';
        whichBar=decimal(v+1)-1;
        if((*v!='*'&&whichStaff<0)||whichStaff>=cfg.count||whichBar<1||whichBar>=cfg.bars)
            return "Use an existing bar after bar 1. Set BAR first.";
        if(stage==KLOC)ask(KEYSIG,"Key / NONE");else ask(METER,"Meter / NONE");
        return NULL;
    }else if(whichBar&&(stage==KEYSIG||stage==METER)&&!lstrcmpA(v,"NONE")){
        for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a){
            Signature *q=&pending.change[a][whichBar];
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
        if(n<1||n>STAVES)return "Use 1 to 26 staves.";
        pending.count=n;
        for(int i=n-1;i<STAVES;i++)pending.join[i]=0;
        int keep=0;
        for(int j=0;j<cfg.group;j++)if(cfg.layers[j].bottom<n)pending.layers[keep++]=cfg.layers[j];
        pending.group=keep;
        ask(LEFT_SP,"Left sp 0-12");return NULL;
    }else if(stage==LEFT_SP||stage==RIGHT_SP){
        if(n<0||n>SP(12))return "Enter a distance from 0 to 12 sp.";
        if(stage==LEFT_SP){pending.left=n;ask(RIGHT_SP,"Right sp 0-12");return NULL;}
        pending.right=n;
    }else if(stage==CLEF){
        if(lstrcmpA(v,"TR")&&lstrcmpA(v,"BA"))return "TR for treble or BA for bass.";
        pending.bass[indexStaff]=!lstrcmpA(v,"BA");
        if(++indexStaff<cfg.count){clefPrompt();return NULL;}
    }else if(stage==KEYSIG){
        int sign=*v=='-'?-1:1;
        n=decimal(v+(*v=='+'||*v=='-'));
        if(n<0||n>7)return "Use negative numbers for flats, positive for sharps, 0 for none.";
        if(!whichBar){pending.keySig=n*sign;for(int i=0;i<cfg.count;i++)pending.change[i][0].hidden&=~2;}
        else for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a)
            pending.change[a][whichBar].key=8+n*sign;
    }else if(stage==METER){
        if(!whichBar)for(int i=0;i<cfg.count;i++)pending.change[i][0].hidden&=~1;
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
        if(whichBar){
            for(int a=0;a<cfg.count;a++)if(whichStaff<0||whichStaff==a){
                Signature *q=&pending.change[a][whichBar];
                q->hidden=0;q->num=pending.num;q->den=pending.den;q->common=pending.common;
            }
            pending.num=cfg.num;pending.den=cfg.den;pending.common=cfg.common;
        }
    }else if(stage==TOP){
        if(!lstrcmpA(v,"NONE"))pending.group=0;
        else if(!lstrcmpA(v,"POP")){if(pending.group)pending.group--;}
        else{
            if(pending.group>=GROUPS)return "Remove a group with BRK POP first.";
            if(staff<0||staff>=cfg.count-1)return "Choose a staff above the bottom staff.";
            topIndex=staff;ask(BOTTOM,"Bottom staff");return NULL;
        }
    }else if(stage==BOTTOM){
        if(staff<=topIndex||staff>=cfg.count)return "Choose a lower staff.";
        pending.layers[pending.group].top=topIndex;pending.layers[pending.group].bottom=staff;ask(TYPE,"BRACE / BRACKET");return NULL;
    }else if(stage==TYPE){
        if(lstrcmpA(v,"BRACE")&&lstrcmpA(v,"BRACKET"))return "Enter BRACE or BRACKET.";
        pending.layers[pending.group++].kind=!lstrcmpA(v,"BRACE")?1:2;
    }else if(stage==EDGE){
        if(!lstrcmpA(v,"ALL"))target=-1;
        else if(staff>=0&&staff<cfg.count)target=staff;
        else return "Enter ALL or a staff letter.";
        ask(EDGE_LEFT,"Left inset sp");return NULL;
    }else if(stage==EDGE_LEFT||stage==EDGE_RIGHT){
        if(n<0||n>SP(12))return "Enter 0 to 12 sp.";
        if(stage==EDGE_LEFT){
            if(target<0)pending.left=n;else pending.leftInset[target]=n;
            ask(EDGE_RIGHT,"Right inset sp");return NULL;
        }
        if(target<0)pending.right=n;else pending.rightInset[target]=n;
    }else if(stage==GAP||stage==GAP_VALUE){
        if(stage==GAP&&staff>=0&&staff<26){
            if(staff>=cfg.count-1)return "Use the upper staff of a pair.";
            target=staff;ask(GAP_VALUE,"Gap sp / AUTO");return NULL;
        }
        if(!lstrcmpA(v,"AUTO"))n=0;
        else if(n<SP(1)||n>SP(28))return "Use 1 to 28 sp or AUTO.";
        if(stage==GAP){
            pending.gap=n;ZeroMemory(pending.gaps,sizeof pending.gaps);
        }else pending.gaps[target]=n;
    }else if(stage==BARS){
        if(n<1||n>6)return "Enter 1 to 6 bars.";
        pending.bars=n;
    }
    for(int a=0;a<pending.count;a++)if(barStart(&pending,a,pending.bars)>LIMIT)
        return "System exceeds eight whole notes. Reduce bars or meter.";
    if(setup==EDIT_SYSTEM){
        for(int a=0;a<saved.count;a++)for(int i=0;i<barStart(&saved,a,saved.bars);i++){
            int d=s.notes[a][i].dur;
            if(!d&&s.notes[a][i].countGrace)d=1;
            if(d&&(a>=pending.count||i+d>barStart(&pending,a,barAt(&pending,a,i)+1)))
                return "That change would remove music or split an event.";
        }
    }
    cfg=pending;
    ready();
    return NULL;
}
static void houseDialog(HWND owner);
static void submit(HWND win){
    char value[256];
    GetWindowTextA(entry,value,sizeof value);
    char verbatim[256];lstrcpyA(verbatim,value);
    CharUpperBuffA(value,lstrlenA(value));
    if(!lstrcmpA(value,"HST")){SetWindowTextA(entry,"");houseDialog(win);if(!setup)SetFocus(win);return;}
    if(!setup){
        if(!lstrcmpA(value,"TXT")){SetWindowTextA(entry,"");textDialog(win);return;}
        if(markCommand(value,verbatim)||(!s.preview&&inputCommand(value))){
            SetWindowTextA(entry,"");SetFocus(win);InvalidateRect(win,NULL,FALSE);return;
        }
        if(!lstrcmpA(value,"INP")||!lstrcmpA(value,"IN")||!*value){
            if(s.preview&&*value)key(VK_ESCAPE,0);
            SetWindowTextA(entry,"");SetFocus(win);InvalidateRect(win,NULL,FALSE);return;
        }
        if(!lstrcmpA(value,"SET")&&s.preview)key(VK_ESCAPE,0);
        editSetup(win);
        if(!lstrcmpA(value,"SET"))return;
    }
    char original[256];lstrcpyA(original,value);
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
        if(!err&&*p&&stage==COMMAND){cfg=before;err="Extra argument. Use one command per line.";}
    }while(*p&&!err);
    if(err){
        if(startingStage==COMMAND&&stage!=COMMAND)ready();
        lstrcpyA(feedback,err);SendMessageA(entry,EM_SETSEL,0,-1);
    }else{
        if(startingStage==COMMAND&&*original&&setup)lstrcpyA(lastCommand,original);
        SetWindowTextA(entry,"");
    }
    InvalidateRect(win,NULL,FALSE);
}
