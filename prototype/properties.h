/* A modal native panel. Changes are staged until Apply. */
enum {PROP=830,ALIGN_TEXT,REPEAT_PASSAGE,GROUP_BEAMS,END_TUPLET,RESET_OFFSET,LOCAL_MARK};
static int textInRange(Mark *m){
    return m->kind==WORDS&&m->a==s.staff&&m->t>=min(anchor,s.t)&&m->t<=max(anchor,s.t);
}
static int moveLabels(int align,int dx,int dy){
    if(!ranged()||!s.preview){notice="Select a text range in Engrave.";return 0;}
    int first=-1;
    for(int i=0;i<nmarks;i++)if(textInRange(marks+i)&&(first<0||marks[i].t<marks[first].t))first=i;
    if(first<0){notice="No text in range.";return 0;}
    int base=marks[first].side*200+marks[first].delta[0].y;
    if(!dx&&!dy&&!align)return 1;
    for(int i=0;i<nmarks;i++)if(textInRange(marks+i)){
        Mark *m=marks+i;
        if(magnitude(m->delta[0].x+dx)>50000||magnitude((align?base-m->side*200:m->delta[0].y)+dy)>50000)return 0;
    }
    if(!saveBatch(s.staff))return 0;
    for(int i=0;i<nmarks;i++)if(textInRange(marks+i)){
        Mark *m=marks+i;
        m->delta[0].x+=dx;
        m->delta[0].y=(align?base-m->side*200:m->delta[0].y)+dy;
    }
    notice=align?"Text aligned to first label":"Text moved";return 1;
}
static void localMark(int reverse){
    int a=selected>=0?marks[selected].a:s.staff,t=selected>=0?marks[selected].t:s.t;
    static int ids[MAXMARK+8192];
    int n=0,current=-1;
    for(int i=0;i<nmarks;i++){
        if(!(markVisible[i]||marks[i].hidden)||marks[i].a!=a||marks[i].t>t||marks[i].end<t)continue;
        if(selected==i)current=n;
        ids[n++]=i;
    }
    if(s.preview&&!assembly){
        int end=endOf(a);
        /* Courtesy objects share the last onset's keyboard cycle. */
        if(t==end)while(t>0&&!s.notes[a][--t].dur){}
        for(int i=0;i<staffCount;i++){
            StaffHit *h=staffHits+i;
            if(h->ref.a!=a||(h->tick!=t&&!(h->tick==end&&t+s.notes[a][t].dur==end)))continue;
            StaffRef group=wholeStaffRef(h->ref);
            if(i&&sameStaffRef(group,wholeStaffRef(staffHits[i-1].ref)))continue;
            if(staffActive()&&sameStaffRef(group,wholeStaffRef(staffChoice)))current=n;
            ids[n++]=-1-i;
        }
    }
    if(!n){notice="No mark at this onset.";return;}
    int id=ids[current<0?(reverse?n-1:0):(current+n+(reverse?-1:1))%n];
    if(id>=0)selectMark(id);
    else chooseStaff(wholeStaffRef(staffHits[-1-id].ref),t);
}
static int readOffset(const char *v,int *out){
    int sign=1,n=0,k=0,unit=1000;
    if(*v=='-'||*v=='+'){if(*v=='-')sign=-1;v++;}
    while(*v>='0'&&*v<='9'){if(n>1000)return 0;n=n*10+*v++-'0';k++;}
    if(*v=='.'){v++;while(*v>='0'&&*v<='9'&&unit>1){n=n*10+*v++-'0';unit/=10;k++;}}
    if(!k||*v||n>1000000||n*unit%25)return 0;
    *out=sign*n*unit/25;return magnitude(*out)<=50000;
}
enum {PT_MARK,PT_BEAM,PT_SIGN,PT_TEXTS,PT_NOTE,PT_STAFF};
typedef struct {int type,a,t,x,y,side,cue,g,slash,kind,opening,hidden,member,pitch,value,dots;LineStyle line;unsigned lineFlags;char desc[512],dynamic[112];} Properties;
static int readTarget(Properties *p){
    ZeroMemory(p,sizeof *p);p->a=s.staff;p->t=s.t;
    if(staffActive()){
        StaffOffset q=staffLive(staffChoice);
        p->type=PT_STAFF;p->x=q.x;p->y=q.y;p->hidden=q.hidden;
        staffDescription(p->desc);return 1;
    }
    statusLine(p->desc,sizeof p->desc);
    if(ranged()){
        int events,labels;rangeCounts(&events,&labels);
        if(!labels||!s.preview){notice="Select labels in Engrave for a group move.";return 0;}
        p->type=PT_TEXTS;wsprintfA(p->desc,"Move %d text labels on staff %s",labels,staffName(s.staff));
    }else if(signStaff>=0){
        p->type=PT_SIGN;p->a=signStaff;p->t=signTimeIndex;
        p->x=signOffset(p->a,p->t,signMember);
    }else if(selected>=0){
        Mark *m=marks+selected;
        p->a=m->a;p->t=m->t;p->kind=m->kind;p->side=m->side;p->cue=m->cue;p->hidden=m->hidden;
        if(linear(m->kind)){p->line=resolvedLine(m);p->lineFlags=m->lineFlags;}
        if(m->kind==DYNAMIC||linear(m->kind))lstrcpyA(p->dynamic,m->text);
        POINT off=m->delta[handle==5?0:handle];
        if(!handle&&m->kind<=TIE)off=(POINT){0,0};
        p->x=off.x;p->y=off.y;p->opening=wedge(m->kind)&&m->code?m->code*2:48;
    }else if(editA>=0){
        p->type=PT_BEAM;p->a=editA;p->t=editT;p->x=editL*2;p->y=editR*2;
        p->side=s.notes[editA][editT].stem;
        if(editGrace){
            int dir=s.notes[p->a][p->t].small[editGrace-1].stem;
            p->g=editGrace;p->side=dir==2?-1:dir;
        }
    }else{
        Event *ev=&s.notes[s.staff][s.t];
        if(graceAt()){
            int j=graceAt()-1,owner=graceOwner(ev,j);
            Grace q=ev->grace[j];GraceEdit d=ev->small[j];
            int dir=ev->small[owner<0?j:owner].stem;
            p->type=PT_NOTE;p->g=j+1;p->side=dir==2?-1:dir;
            p->slash=q.slash;p->dots=d.dots;p->hidden=ev->graceNeglect&(1<<j)?NEGLECT:d.hidden;p->x=d.x;p->y=d.tip;p->cue=q.cue;p->pitch=q.pitch;p->value=8-q.level;
            wsprintfA(p->desc,"Grace %d of %d    %s",j+1,ev->countGrace,q.slash?"Slashed":"Unslashed");
            return 1;
        }
        if(!ev->dur||(s.preview&&!draft.notes[s.staff][s.t].dur)){notice="Select an entered event or an object.";return 0;}
        p->type=PT_NOTE;p->x=ev->xOffset;p->hidden=ev->hidden;if(!ev->n)p->y=ev->restSteps*20;else if(s.preview&&freeStem(p->a,p->t))p->y=ev->stemY;p->cue=ev->cue;p->member=-1;
        for(int i=0;i<ev->n;i++)if(ev->p[i]==s.pitch||ev->n==1){p->member=i;p->pitch=ev->p[i];}
        p->dots=ev->dots;
        for(int k=1;k<=8;k++)if((16<<(k-1))*(2*(1<<p->dots)-1)/(1<<p->dots)==written(ev))p->value=k;
        int owner=beamOwner(s.staff,s.t);p->side=s.notes[s.staff][owner>=0?owner:s.t].stem;
        char pos[40];address(pos);
        wsprintfA(p->desc,"%s   %s   %d pitches   %d/2048 whole   %d dots",pos,ev->n?"Note / chord":"Rest",ev->n,written(ev),ev->dots);
    }
    char *q=p->desc;while(*q&&*q!='|')q++;*q=0;return 1;
}
static int applyTarget(Properties p,int x,int y,int side,int cue,int kind,int opening,int mirror,Properties *edit){
    if(p.g){
        Event *host=&s.notes[p.a][p.t];int j=p.g-1,owner=graceOwner(host,j);
        if(j>=host->countGrace||magnitude(x)>120||magnitude(y)>120)return 0;
        if(p.type==PT_BEAM&&(owner!=j||x%2||y%2))return 0;
        if(p.type==PT_NOTE&&(edit->value<1||edit->value>8||edit->pitch<0||edit->pitch>MAXPITCH||
            (edit->value>5&&owner>=0)||(edit->value==8&&edit->slash)))return 0;
        if(!saveBatch(p.a))return 0;
        host->small[owner<0?j:owner].stem=side<0?2:side;
        if(p.type==PT_BEAM){
            host->small[j].tip=editL=x/2;host->small[host->small[j].end].tip=editR=y/2;
        }else{
            if(edit->slash!=p.slash&&owner>=0){
                for(int i=owner;i<=host->small[owner].end;i++)host->grace[i].slash=edit->slash;
            }else host->grace[j].slash=edit->slash;
            host->small[j].dots=edit->dots;if(!edit->dots)host->dotX[j+1]=0;host->small[j].hidden=!!edit->hidden;
            host->graceNeglect=(host->graceNeglect&~(1<<j))|((edit->hidden==NEGLECT)<<j);
            host->small[j].x=x;host->small[j].tip=y;host->grace[j].cue=cue;
            host->grace[j].pitch=s.pitch=edit->pitch;host->grace[j].level=8-edit->value;
        }
        syncGrace();return 1;
    }
    if(p.type==PT_STAFF)return storeStaff(x,y,edit->hidden);
    if(p.type==PT_NOTE&&magnitude(x)>3200)return 0;
    if(p.type==PT_NOTE&&s.preview&&freeStem(p.a,p.t)&&magnitude(y)>320)return 0;
    if(linear(kind)&&!validLine(edit->line))return 0;
    if(p.type==PT_NOTE&&!s.notes[p.a][p.t].n&&(y%20||magnitude(y)>1280))return 0;
    if(p.type==PT_TEXTS)return moveLabels(0,x,y);
    if(p.type==PT_SIGN){if(magnitude(x)>3200)return 0;storeSign(x);return 1;}
    if(p.type==PT_BEAM&&(magnitude(x)>160||magnitude(y)>160||x%2||y%2))return 0;
    if(p.type==PT_MARK&&wedge(kind)&&(opening<2||opening>320||opening%2))return 0;
    if(!linear(kind)&&x==p.x&&y==p.y&&side==p.side&&cue==p.cue&&kind==p.kind&&opening==p.opening&&
       edit->hidden==p.hidden&&!lstrcmpA(edit->dynamic,p.dynamic)&&edit->pitch==p.pitch&&edit->value==p.value&&edit->dots==p.dots)return 1;
    if(!saveBatch(p.a))return 0;
    if(p.type==PT_MARK){
        Mark *m=marks+selected;
        nudgeMark(x-p.x,y-p.y,mirror);
        if(linear(kind)){
            if(p.line.dash!=edit->line.dash)m->inherit&=~AUTO_FIRST;
            if(p.line.gap!=edit->line.gap)m->inherit&=~AUTO_SECOND;
            m->line=edit->line;m->lineFlags=edit->lineFlags;}
        if(side!=m->side)mirrorMark(m);
        m->cue=cue;m->kind=kind;m->hidden=edit->hidden;
        if(kind==DYNAMIC||linear(kind))lstrcpyA(m->text,edit->dynamic);
        if(wedge(kind))m->code=opening/2;
    }else{
        int owner=beamOwner(p.a,p.t);if(owner<0)owner=p.t;
        Event *e=&s.notes[p.a][owner];
        if(p.type==PT_BEAM){e->adjustL=editL=x/2;e->adjustR=editR=y/2;}
        else{
            Event *at=&s.notes[p.a][p.t];at->cue=cue;at->xOffset=x;at->hidden=edit->hidden;if(!at->n){at->restSteps=y/20;}
            if(s.preview&&freeStem(p.a,p.t)){
                Event next=*at;next.stem=side;
                int up=stemUp(p.a,&next,nearPitch(at,0)+nearPitch(at,1)<2*pitchCenter(p.a,p.t));
                at->stemY=stemOffset(stemLength(at),up,y);
            }
            if(!s.preview&&p.member>=0&&p.pitch!=edit->pitch)s.pitch=at->p[p.member]=edit->pitch;
            if(!s.preview&&(edit->value!=p.value||edit->dots!=p.dots)){
                at->dots=edit->dots;if(!edit->dots)at->dotX[0]=0;
                at->dur=at->written=(16<<(edit->value-1))*(2*(1<<at->dots)-1)/(1<<at->dots);
                s.aligned=0;
            }
        }
        e->stem=side;
        if(s.preview){draft.notes[p.a][owner]=*e;draft.notes[p.a][p.t]=s.notes[p.a][p.t];}
    }
    return 1;
}
static HWND field(HWND w,int id,const char *cls,const char *caption,int x,int y,int width,int flags){
    int entryField=!lstrcmpA(cls,"EDIT");
    HWND c=CreateWindowExA(entryField?WS_EX_CLIENTEDGE:0,cls,caption,WS_CHILD|WS_VISIBLE|flags|(id?WS_TABSTOP:0),
        x,y,width,id?23:18,w,(HMENU)(UINT_PTR)id,GetModuleHandleA(NULL),NULL);
    SendMessageA(c,WM_SETFONT,(WPARAM)ui,TRUE);
    if(entryField)SendMessageA(c,EM_SETLIMITTEXT,12,0);
    return c;
}
static void numberRow(HWND w,int id,const char *caption,int y,int value,int enabled){
    char v[24];formatSP(v,value);field(w,0,"STATIC",caption,12,y+3,130,0);
    EnableWindow(field(w,id,"EDIT",v,148,y,84,ES_AUTOHSCROLL),enabled);
}
static int fieldValue(HWND w,int id,int *value){
    char v[24];GetDlgItemTextA(w,id,v,sizeof v);return readOffset(v,value);
}
static INT_PTR CALLBACK propertiesProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    static Properties p;
    if(msg==WM_INITDIALOG){
        p=*(Properties *)lp;
        SetWindowTextA(w,"Ursus - Properties");
        SetWindowPos(w,NULL,0,0,440,linear(p.kind)?426:294,SWP_NOZORDER|SWP_NOMOVE);
        field(w,0,"STATIC",p.desc,12,10,404,SS_NOPREFIX|SS_ENDELLIPSIS);
        int beam=p.type==PT_BEAM,mark=p.type==PT_MARK;
        int relative=p.type==PT_TEXTS||(mark&&!handle&&p.kind<=TIE);
        int rest=p.type==PT_NOTE&&!p.g&&!s.notes[p.a][p.t].n;
        int tip=s.preview&&p.type==PT_NOTE&&(p.g?graceOwner(&s.notes[p.a][p.t],p.g-1)<0:freeStem(p.a,p.t));
        int enabled=s.preview&&p.type!=PT_NOTE;
        numberRow(w,10,beam?"Left offset (sp)":relative?"Move X (sp)":"X offset (sp)",38,p.x,enabled||(p.type==PT_NOTE&&s.preview));
        numberRow(w,11,beam?"Right offset (sp)":tip?"Stem tip Y (sp)":relative?"Move Y (sp)":"Y offset (sp)",68,p.y,(enabled&&p.type!=PT_SIGN)||tip||(rest&&s.preview));
        field(w,0,"STATIC",rest?"Rest Y in 0.5 sp steps":tip?"Stem Y +/-8 sp, down +":beam?"0.05 sp steps, +/-4 sp":p.type==PT_SIGN?"Y locked, X +/-80 sp":relative?"Relative to current position":"Positive Y moves down",246,41,172,0);
        if(p.type==PT_STAFF){
            field(w,30,"BUTTON","Hidden",12,103,112,BS_AUTOCHECKBOX);
            CheckDlgButton(w,30,!!p.hidden);
        }
        if(mark||beam||p.type==PT_NOTE){
            field(w,0,"STATIC",mark?"Placement":"Stem direction",12,103,128,0);
            const char *labels[]={"Automatic",mark?"Above":"Up",mark?"Below":"Down"};
            for(int i=mark;i<3;i++){
                int side=i==0?0:(i==1?-1:1)*(mark?1:-1);
                field(w,20+i,"BUTTON",labels[i],148+89*i,98,86,BS_AUTORADIOBUTTON|((i==mark)?WS_GROUP:0));
                if(side==p.side)CheckDlgButton(w,20+i,BST_CHECKED);
            }
            if(!beam){
                field(w,23,"BUTTON","Cue size",12,129,112,BS_AUTOCHECKBOX|WS_GROUP);
                CheckDlgButton(w,23,p.cue);
            }
            if(p.g&&p.type==PT_NOTE){
                field(w,36,"BUTTON","Slashed",148,129,130,BS_AUTOCHECKBOX);
                CheckDlgButton(w,36,p.slash);
            }
            if(mark||p.type==PT_NOTE){
                field(w,30,"BUTTON","Hidden",315,129,94,BS_AUTOCHECKBOX);CheckDlgButton(w,30,!!p.hidden);
            }
            if(mark&&p.kind==DYNAMIC){
                field(w,0,"STATIC","Dynamic",12,165,118,0);
                HWND dyn=field(w,31,"EDIT",p.dynamic,148,161,142,ES_AUTOHSCROLL);
                SendMessageA(dyn,EM_SETLIMITTEXT,111,0);
            }
            if(mark&&p.kind==WORDS)field(w,32,"BUTTON","Edit text...",148,161,115,BS_PUSHBUTTON);
            if(p.type==PT_NOTE){
                Event *ev=&s.notes[p.a][p.t];
                char pitch[16]="";if(p.member>=0)wsprintfA(pitch,"%c%d","CDEFGAB"[p.pitch%7],p.pitch/7);
                field(w,0,"STATIC","Pitch",12,165,43,0);
                EnableWindow(field(w,33,"EDIT",pitch,58,161,50,0),!s.preview&&p.member>=0);
                field(w,0,"STATIC","Value (1-8)",124,165,75,0);
                int canEdit=p.g?!s.preview:!ev->barRest&&!s.preview&&p.value&&!ev->actual&&beamOwner(p.a,p.t)<0;
                EnableWindow(field(w,34,"EDIT","",200,161,48,0),canEdit);SetDlgItemInt(w,34,p.value,FALSE);
                field(w,0,"STATIC","Dots",265,165,50,0);
                EnableWindow(field(w,35,"EDIT","",315,161,48,0),canEdit);SetDlgItemInt(w,35,p.dots,FALSE);
            }
            if(mark&&wedge(p.kind)){
                numberRow(w,24,"Aperture (sp)",161,p.opening,s.preview);
                field(w,25,"BUTTON","Diminuendo",148,129,150,BS_AUTOCHECKBOX);
                CheckDlgButton(w,25,p.kind==DIMIN);
            }
            if(mark&&(p.kind==SLUR||p.kind==FLAT)){
                field(w,26,"BUTTON","Flat slur",148,129,114,BS_AUTOCHECKBOX);
                CheckDlgButton(w,26,p.kind==FLAT);
            }
            if(mark&&p.kind<=TIE&&(handle==2||handle==3))
                field(w,27,"BUTTON","Mirror shoulder",12,161,183,BS_AUTOCHECKBOX);
        }
        if(p.type==PT_TEXTS)field(w,28,"BUTTON","Align to first label",12,104,200,BS_AUTOCHECKBOX);
        int bottom=209;
        if(linear(p.kind)){
            bottom=342;
            const char *choices[]={"Solid","Dashed","Dotted","Wavy"};
            for(int j=0;j<4;j++){
                field(w,40+j,"BUTTON",choices[j],12+j*99,158,96,BS_AUTORADIOBUTTON|(j?0:WS_GROUP));
                if(p.line.pattern==j)CheckDlgButton(w,40+j,BST_CHECKED);
            }
            field(w,0,"STATIC","Label",12,193,62,0);
            HWND labelBox=field(w,44,"EDIT",p.dynamic,78,189,325,ES_AUTOHSCROLL|WS_GROUP);
            SendMessageA(labelBox,EM_SETLIMITTEXT,111,0);
            int nums[]={p.line.dash,p.line.gap,p.line.startHook,p.line.endHook};
            const char *headers[]={"Dash (sp)","Gap (sp)","Start hook","End hook"};
            for(int j=0;j<4;j++){
                char val[32];formatSP(val,nums[j]);
                field(w,0,"STATIC",headers[j],12+j*100,222,98,0);
                field(w,45+j,"EDIT",val,12+j*100,242,90,ES_AUTOHSCROLL);
            }
            field(w,0,"STATIC","Hooks in sp. Zero omits a hook. Negative reverses it.",12,272,402,0);
            field(w,49,"BUTTON","Dashed hooks",12,298,142,BS_AUTOCHECKBOX|WS_GROUP);
            field(w,50,"BUTTON","Fit dash gaps to hooks",168,298,236,BS_AUTOCHECKBOX);
            CheckDlgButton(w,49,!!(p.lineFlags&DASH_HOOKS));
            CheckDlgButton(w,50,!(p.lineFlags&FIXED_GAP));
        }
        if(enabled||(s.preview&&p.type==PT_NOTE))field(w,29,"BUTTON","Zero fields",12,bottom,100,BS_PUSHBUTTON);
        field(w,IDOK,"BUTTON","Apply",213,bottom,96,BS_DEFPUSHBUTTON);
        field(w,IDCANCEL,"BUTTON","Cancel",319,bottom,96,BS_PUSHBUTTON);
        SetFocus(GetDlgItem(w,enabled?10:IDOK));return FALSE;
    }
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    if(LOWORD(wp)==29){SetDlgItemTextA(w,10,"0");SetDlgItemTextA(w,11,"0");return TRUE;}
    if(LOWORD(wp)==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(LOWORD(wp)!=IDOK&&LOWORD(wp)!=32)return FALSE;
    Properties edit=p;
    if(linear(p.kind)){
        for(int j=0;j<4;j++)if(IsDlgButtonChecked(w,40+j))edit.line.pattern=j;
        GetDlgItemTextA(w,44,edit.dynamic,sizeof edit.dynamic);
        edit.lineFlags=(p.lineFlags&OTTAVA)|(IsDlgButtonChecked(w,49)?DASH_HOOKS:0)|
            (IsDlgButtonChecked(w,50)?0:FIXED_GAP);
        if(!fieldValue(w,45,&edit.line.dash)||!fieldValue(w,46,&edit.line.gap)||
           !fieldValue(w,47,&edit.line.startHook)||!fieldValue(w,48,&edit.line.endHook)||!validLine(edit.line)){
            MessageBoxA(w,"Dash and gap must be 0.05 to 20 sp. Hooks may be -20 to 20 sp.","Line",MB_OK);return TRUE;
        }
    }
    if(GetDlgItem(w,36))edit.slash=IsDlgButtonChecked(w,36);
    if(GetDlgItem(w,30))edit.hidden=IsDlgButtonChecked(w,30)?(p.hidden?p.hidden:1):0;
    if(GetDlgItem(w,31)){
        GetDlgItemTextA(w,31,edit.dynamic,112);CharUpperBuffA(edit.dynamic,lstrlenA(edit.dynamic));
        if(!validDynamic(edit.dynamic)){MessageBoxA(w,"Use dynamic letters p, m, f, s, z, r and n.","Dynamic",MB_OK);return TRUE;}
    }
    if(p.type==PT_NOTE&&!s.preview){
        Event *ev=&s.notes[p.a][p.t];
        if(p.member>=0){
            char v[16]={0};GetDlgItemTextA(w,33,v,16);CharUpperBuffA(v,lstrlenA(v));
            edit.pitch=(v[1]-'0')*7+(*v-'A'+5)%7;
            if(lstrlenA(v)!=2||*v<'A'||*v>'G'||v[1]<'0'||v[1]>'9'||edit.pitch>MAXPITCH||
                (!p.g&&p.pitch!=edit.pitch&&hasPitch(ev,edit.pitch))){
                MessageBoxA(w,"Enter an available staff pitch such as E4.","Pitch",MB_OK);return TRUE;
            }
        }
        if(IsWindowEnabled(GetDlgItem(w,34))){
            char v[16];GetDlgItemTextA(w,34,v,16);edit.value=decimal(v);GetDlgItemTextA(w,35,v,16);edit.dots=decimal(v);
            if(edit.value<1||edit.value>8||edit.dots<0||edit.dots>4||
               (!p.g&&(16<<(edit.value-1))*(2*(1<<edit.dots)-1)/(1<<edit.dots)>capacity(p.a,p.t))){
                MessageBoxA(w,"Use duration 1-8 and 0-4 dots within the available space.","Duration",MB_OK);return TRUE;
            }
        }
    }
    int x,y,opening=p.opening,side=p.side,kind=p.kind;
    if(GetDlgItem(w,21))side=(IsDlgButtonChecked(w,21)?-1:IsDlgButtonChecked(w,22)?1:0)*(p.type==PT_MARK?1:-1);
    if(GetDlgItem(w,26))kind=IsDlgButtonChecked(w,26)?FLAT:SLUR;
    if(GetDlgItem(w,25))kind=IsDlgButtonChecked(w,25)?DIMIN:CRESC;
    if(!fieldValue(w,10,&x)||!fieldValue(w,11,&y)||(GetDlgItem(w,24)&&!fieldValue(w,24,&opening))||
       !(p.type==PT_TEXTS?moveLabels(IsDlgButtonChecked(w,28),x,y):
         applyTarget(p,x,y,side,IsDlgButtonChecked(w,23),kind,opening,IsDlgButtonChecked(w,27),&edit))){
        MessageBoxA(w,"Check the offsets. Use 0.5 sp for rest Y, 0.05 for beams and hairpin aperture, 0.025 elsewhere.","Properties",MB_OK);return TRUE;
    }
    EndDialog(w,LOWORD(wp)==32?2:1);return TRUE;
}
static void properties(HWND owner){
    Properties p;
    if(!setup&&readTarget(&p)){
        struct {DLGTEMPLATE dlg;WORD menu,cls,title;} form={0};
        form.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
        form.dlg.cx=235;form.dlg.cy=155;
        if(DialogBoxIndirectParamA(GetModuleHandleA(NULL),&form.dlg,owner,propertiesProc,(LPARAM)&p)==2)textDialog(owner);
    }
    SetFocus(setup?entry:owner);InvalidateRect(owner,NULL,FALSE);
}






