/* Two-column property grid. The model is rebuilt from selection on paint.
   Only the active cell owns an editor, so repaint cannot overwrite typing. */
enum { P_STAFF=1,P_CLEF,P_RAS,P_LINES,P_GAP,P_X,P_Y,P_CUE,P_HIDE,P_STEM,P_SIGN,P_LENGTH,
    P_WEIGHT,P_CLEAR,P_SLASH,P_EXEMPT,P_WIDTH,P_HEIGHT,P_PATTERN,P_DASH,P_SPACE,
    P_START,P_END,P_FIT,P_DASHHOOK,P_OPEN,P_DIRECTION,P_REACH,P_GROUP_HIDE,P_GROUP_CUE,
    P_GROUP_EXEMPT,P_TUPLE,P_TUPLE_FREE,P_TUPLE_X,P_TUPLE_Y,P_SIGN_FREE,P_SHIFT_X,P_SHIFT_Y,P_DOT_X,P_COLUMN,P_PICKED=48,P_PICKED_SIGN,P_DEST=50,P_PART=60,P_TARGET=100 };
typedef struct {int id,value;const char *name,*choices;void (*dialog)(HWND);} Cell;
static int setupStaff,gridFocus,gridRow;
static Cell cells[48];
static int cellCount,cellTop,cellPage,editing=-1,selectionKind=-1,inspectorBusy;
static HWND cellText,cellChoice,staffList;
static Properties current;
static const char boolList[]="No|Yes";
static const char *maskNames[]={"Staff & braces","Barlines","Clefs / signatures","Notes","Rests","Accidentals",
    "Beams","Tuplets","Slurs / ties","Lines / wedges","Symbols","Text / dynamics"};
static void row(int id,const char *name,int value,const char *choices){
    if(cellCount<COUNT_OF(cells))cells[cellCount++]=(Cell){id,value,name,choices,NULL};
}
#include "targets.h"
static const char *collectRows(void){
    cellCount=0;
    int a=s.staff;
    if(setup){
        a=setupStaff=min(setupStaff,max(0,cfg.count-1));
        if(stage!=COMMAND||!cfg.count)return "Finish command";
        row(P_CLEF,"Opening clef",cfg.bass[a],"Treble|Bass|Alto|Tenor|Percussion");
        int idx=0;for(int j=0;j<9;j++)if(cfg.ras[a]==rastral[j])idx=j+1;
        row(P_RAS,"Staff size",cfg.ras[a]&&!idx?10:idx,"House Style|Rastral 0|Rastral 1|Rastral 2|Rastral 3|Rastral 4|Rastral 5|Rastral 6|Rastral 7|Rastral 8|Custom");
        row(P_LINES,"Staff lines",5-cfg.omittedLines[a],"0|1|2|3|4|5");
        if(a+1<cfg.count)row(P_GAP,"Gap below",4*cfg.gaps[a],NULL);
        return "Staves";
    }
    if(chordStaff==a&&!selecting&&s.preview){
        static char choices[STAVES*4+12];
        int dest=-1,sign=-1;
        for(int t=0;t<endOf(a);t++)if(selectedMembers(a,t)){
            Event *e=&s.notes[a][t];
            for(int j=0;j<e->n;j++)if(selectedMembers(a,t)&(1u<<j)){
                int d=a+memberDelta(e,j),v=(e->signVisibility>>(2*j))&3;
                dest=dest<0||dest==d?d:cfg.count;
                if(e->accidental[j])sign=sign<0||sign==v?v:4;
            }
        }
        choices[0]=0;
        for(int i=0;i<cfg.count;i++){if(i)lstrcatA(choices,"|");lstrcatA(choices,staffName(i));}
        if(dest==cfg.count)lstrcatA(choices,"|Mixed");
        if(dest>=0)row(P_PICKED,"Display staff",dest,choices);
        if(sign>=0)row(P_PICKED_SIGN,"Accidentals",sign,sign==4?"Inherit|Hidden|Visible|Neglected|Mixed":"Inherit|Hidden|Visible|Neglected");
        return "Selected heads";
    }
    if(tupleStaff>=0){
        Event *t=&s.notes[tupleStaff][tupleTick];
        row(P_TUPLE_X,"X offset",tupleOffset(t,tupleInner,2*tuplePart),NULL);
        row(P_TUPLE_Y,"Y offset",tupleOffset(t,tupleInner,2*tuplePart+1),NULL);
        if(tupleInner==2){
            row(P_PART+INK_TREM,"Tremolo",(t->partVisibility>>(2*INK_TREM))&3,"Inherit|Hidden|Visible");return "Tremolo";
        }
        row(P_TUPLE_FREE,"Tape exempt",(t->tupleExempt>>tupleInner)&1,boolList);
        row(P_TUPLE,"Hidden",(t->tupletHidden>>tupleInner)&1,boolList);
        return "Tuplet";
    }
    if(markedCount()>1||ranged()){
        if(graceRange()||spanEdge)return "Select one group";
        int count=0,hidden=-1,cue=-1,exempt=-1,hasTape=0;
        for(int i=0;i<(selected>=0?nmarks:0);i++)if(isMarked(i)){
            Mark *m=&marks[i];if(m->kind==TAPE)hasTape=1;if(!count){hidden=m->hidden;cue=m->cue;exempt=m->exempt;}
            if(m->hidden!=hidden)hidden=3;if(m->cue!=cue||m->kind==TAPE)cue=2;
            if(m->exempt!=exempt||m->kind==TAPE)exempt=2;
            count++;
        }
        if(selected<0&&anchor>=0)for(int t=min(anchor,s.t);t<=max(anchor,s.t)&&t<endOf(a);t++){
            Event *e=&s.notes[a][t];if(!e->dur||!draft.notes[a][t].dur)continue;
            if(!count){hidden=e->hidden;cue=e->cue;exempt=e->exempt;}
            if(hidden!=e->hidden)hidden=3;if(cue!=e->cue)cue=2;if(exempt!=e->exempt)exempt=2;
            count++;
        }
        if(count){
            row(P_GROUP_HIDE,"Visibility",hidden,"Visible|Hidden|Neglected|Mixed");
            if(!hasTape)row(P_GROUP_CUE,"Cue size",cue,"No|Yes|Mixed");
            if(!hasTape)row(P_GROUP_EXEMPT,"Tape exempt",exempt,"No|Yes|Mixed");
            if(selected>=0){
                row(P_SHIFT_X,"Move by X",0,NULL);row(P_SHIFT_Y,"Move by Y",0,NULL);
            }
        }
        return selected>=0?"Selected marks":"Selected events";
    }
    const char *old=notice;int ok=readTarget(&current);notice=old;
    if(!ok)return "No selection";
    Properties p=current;Event *e=&s.notes[p.a][p.t];
    int note=p.type==PT_NOTE,beam=p.type==PT_BEAM,mark=p.type==PT_MARK;
    int rest=note&&!p.g&&!e->n,tape=mark&&p.kind==TAPE;
    int freeTip=note&&!rest&&(p.g?graceOwner(e,p.g-1)<0:freeStem(p.a,p.t));
    if(p.type==PT_STAFF&&(staffChoice.kind==SC_LINES||staffChoice.kind==SC_SYSTEM)){
        row(P_HIDE,"Visibility",p.hidden,beam?"Visible|Hidden":"Visible|Hidden|Neglected");
        row(P_EXEMPT,"Tape exempt",staffLive(staffChoice).exempt,boolList);
        return staffPartName(staffChoice);
    }
    if(note&&s.preview&&!p.g&&!e->barRest&&e->hidden!=NEGLECT)
        row(P_COLUMN,"Column X",columnOffset(p.t),NULL);
    row(P_X,beam?"Left end":"X offset",p.x,NULL);
    if(note&&s.preview&&p.dots)row(P_DOT_X,"Dot X offset",e->dotX[p.g],NULL);
    if((!note&&p.type!=PT_SIGN)||rest||freeTip)row(P_Y,beam?"Right end":freeTip?"Stem tip":"Y offset",p.y,NULL);
    if(p.type==PT_SIGN){
        row(P_SIGN_FREE,"Tape exempt",(e->signExempt>>signMember)&1,boolList);
        row(P_SIGN,"Visibility",(e->signVisibility>>(2*signMember))&3,"Inherit|Hidden|Visible|Neglected");return "Accidental";
    }
    if(note&&!rest&&cfg.count>1){
        static char choices[STAVES*4+1],labels[MAXNOTES][24];
        choices[0]=0;
        for(int i=0;i<cfg.count;i++){if(i)lstrcatA(choices,"|");lstrcatA(choices,staffName(i));}
        if(p.g)row(P_DEST,"Display staff",p.a+e->small[p.g-1].cross,choices);
        else for(int j=0;j<e->n;j++){
            int rank=chordRank(e,j);
            wsprintfA(labels[j],"Note %d staff",rank);
            row(P_DEST+j,e->n==1?"Display staff":labels[j],p.a+memberDelta(e,j),choices);
        }
    }
    if(beam)p.hidden=p.g?(e->graceBeamHidden>>(p.g-1))&1:e->beamHidden;
    row(P_HIDE,"Visibility",p.hidden,beam?"Visible|Hidden":"Visible|Hidden|Neglected");
    if(p.type==PT_STAFF){row(P_EXEMPT,"Tape exempt",staffLive(staffChoice).exempt,boolList);return staffPartName(staffChoice);}
    if(!tape){
        row(P_EXEMPT,"Tape exempt",mark?marks[selected].exempt:beam?e->beamExempt:p.g?(e->graceExempt>>(p.g-1))&1:e->exempt,boolList);
        if(note||mark)row(P_CUE,"Cue size",p.cue,boolList);
    }
    if(beam||freeTip)row(P_STEM,"Stem",p.side+1,"Down|Auto|Up");
    if(freeTip&&!p.g)row(P_LENGTH,"Stem length",4*e->stemOverride,NULL);
    if(note&&!rest&&!p.g){
        static const char *names[]={"Head","Stem","Flag","Dots","Ledgers","Tremolo"};
        for(int j=0;j<6;j++){
            if((j==INK_FLAG&&(!freeTip||written(e)>=WHOLE/4))||(j==INK_STEM&&written(e)>=WHOLE)||
               (j==INK_DOTS&&!e->dots)||(j==INK_TREM&&!e->trem))continue;
            row(P_PART+j,names[j],(e->partVisibility>>(2*j))&3,"Inherit|Hidden|Visible");
        }
    }
    if(note&&p.g)row(P_SLASH,"Slash",p.slash,boolList);
    if(beam&&!p.g){
        row(P_WEIGHT,"Thickness",4*e->weightOverride,NULL);
        row(P_CLEAR,"Rest gap",e->restClearance?4*(e->restClearance-1):-1,NULL);
        if(e->beamEdge)row(P_REACH,"Edge X",e->beamReach,NULL);
    }
    if(tape){
        Mark *m=marks+selected;
        POINT sz=tapeSize(m);row(P_WIDTH,"Width",sz.x,NULL);row(P_HEIGHT,"Height",sz.y,NULL);
        row(P_TARGET,"Coverage",0,NULL);
        cells[cellCount-1].dialog=coverageDialog;
        return "Tape";
    }
    if(mark){
        row(P_DIRECTION,"Placement",p.side>0,"Above|Below");
        if(wedge(p.kind))row(P_OPEN,"Opening",p.opening,NULL);
        if(linear(p.kind)){
            row(P_PATTERN,"Pattern",p.line.pattern,"Solid|Dashed|Dotted|Wavy|Trill");
            row(P_DASH,"Dash",p.line.dash,NULL);row(P_SPACE,"Gap",p.line.gap,NULL);
            row(P_START,"Start hook",p.line.startHook,NULL);row(P_END,"End hook",p.line.endHook,NULL);
            row(P_FIT,"Fit gaps",!(p.lineFlags&FIXED_GAP),boolList);
            row(P_DASHHOOK,"Dash hooks",!!(p.lineFlags&DASH_HOOKS),boolList);
        }
    }
    return beam?"Beam":mark?"Mark":p.g?"Grace note":rest?"Rest":"Note / chord";
}

static int setCell(int id,int v){
    if(setup){
        int a=setupStaff;
        if(stage!=COMMAND||setup==ENGRAVE_LAYOUT||a>=cfg.count)return 0;
        if(id==P_CLEF&&(v<0||v>4))return 0;
        if(id==P_RAS&&(v<0||v>9))return 0;
        if(id==P_GAP&&(v%4||(v&&(v<40||v>1120))))return 0;
        if(id==P_CLEF)cfg.bass[a]=v;
        if(id==P_LINES){
            if((unsigned)v>5)return 0;
            cfg.omittedLines[a]=5-v;
        }
        if(id==P_RAS)cfg.ras[a]=v?rastral[v-1]:0;
        if(id==P_GAP)cfg.gaps[a]=v/4;
        pending=cfg;return 1;
    }
    if(id==P_X&&current.type==PT_NOTE&&!current.g&&s.preview&&
       !s.notes[current.a][current.t].barRest&&s.notes[current.a][current.t].hidden!=NEGLECT)
        return setSpacingX(current.a,current.t,1,v);
    if(id==P_COLUMN)return current.type==PT_NOTE&&setSpacingX(current.a,current.t,0,v);
    if(id==P_DOT_X||id==P_REACH||id==P_SHIFT_X||id==P_SHIFT_Y)v=snapUnit(v,grid);
    if(id==P_DOT_X)return current.type==PT_NOTE&&setDotOffset(current.a,current.t,current.g,v);
    if(id==P_PICKED)return chordStaff==s.staff&&v>=0&&v<cfg.count&&routeSelection(v,0);
    if(id==P_PICKED_SIGN){
        int a=s.staff;
        if(chordStaff!=a||v<0||v>3||!saveBatch(a))return 0;
        for(int t=0;t<endOf(a);t++)if(selectedMembers(a,t)){
            Event *e=&s.notes[a][t];
            for(int j=0;j<e->n;j++)if(e->accidental[j]&&(selectedMembers(a,t)&(1u<<j)))
                e->signVisibility=(e->signVisibility&~(3u<<(2*j)))|((unsigned)v<<(2*j));
            draft.notes[a][t]=*e;
        }
        return 1;
    }
    if(id>=P_DEST&&id<P_DEST+MAXNOTES){
        Event *e=&s.notes[current.a][current.t];
        if(v<0||v>=cfg.count||current.type!=PT_NOTE||!saveBatch(current.a))return 0;
        if(current.g)e->small[current.g-1].cross=v-current.a;
        else routeMembers(e,v-current.a,1u<<(id-P_DEST));
        draft.notes[current.a][current.t]=*e;return 1;
    }
    if(id>=P_PART&&id<P_PART+6){
        int a=tupleStaff>=0?tupleStaff:current.a,t=tupleStaff>=0?tupleTick:current.t;
        if(!saveBatch(a))return 0;
        int shift=2*(id-P_PART);Event *e=&s.notes[a][t];
        e->partVisibility=(e->partVisibility&~(3u<<shift))|(v<<shift);draft.notes[a][t]=*e;return 1;
    }
    if(id==P_TUPLE||id==P_TUPLE_FREE||id==P_TUPLE_X||id==P_TUPLE_Y){
        if(tupleStaff<0||!saveBatch(tupleStaff))return 0;
        Event *e=&s.notes[tupleStaff][tupleTick];
        if(id==P_TUPLE_X||id==P_TUPLE_Y){
            Event orig=*e;
            int d=v-tupleOffset(e,tupleInner,2*tuplePart+(id==P_TUPLE_Y));
            tupleMove(e,&orig,id==P_TUPLE_X?d:0,id==P_TUPLE_Y?d:0,1,0);
        }else if(id==P_TUPLE_FREE)e->tupleExempt=(e->tupleExempt&~(1<<tupleInner))|(v<<tupleInner);
        else e->tupletHidden=(e->tupletHidden&~(1<<tupleInner))|(v<<tupleInner);
        draft.notes[tupleStaff][tupleTick]=*e;return 1;
    }
    if(id==P_SHIFT_X||id==P_SHIFT_Y){
        if(selected<0)return 0;
        int dx=id==P_SHIFT_X?v:0,dy=id==P_SHIFT_Y?v:0;
        for(int i=0;i<nmarks;i++)if(isMarked(i)){
            POINT p=marks[i].delta[0];
            if(magnitude(p.x+dx)>50000||magnitude(p.y+dy)>50000)return 0;
        }
        if(!saveBatch(marks[selected].a))return 0;
        for(int i=0;i<nmarks;i++)if(isMarked(i)){
            marks[i].delta[0].x+=dx;marks[i].delta[0].y+=dy;
        }
        return 1;
    }
    if(id>=P_GROUP_HIDE&&id<=P_GROUP_EXEMPT){
        if(v>(id==P_GROUP_HIDE?2:1)||!saveBatch(s.staff))return 0;
        if(selected>=0){
            for(int i=0;i<nmarks;i++)if(isMarked(i)){
                if(id==P_GROUP_HIDE)marks[i].hidden=v;
                else if(marks[i].kind!=TAPE){
                    if(id==P_GROUP_CUE)marks[i].cue=v;else marks[i].exempt=v;
                }
            }
        }else if(anchor>=0){
            for(int t=min(anchor,s.t);t<=max(anchor,s.t)&&t<END;t++){
                Event *e=&s.notes[s.staff][t];if(!e->dur||!draft.notes[s.staff][t].dur)continue;
                if(id==P_GROUP_HIDE)e->hidden=v;else if(id==P_GROUP_CUE)e->cue=v;else e->exempt=v;
                draft.notes[s.staff][t]=*e;
            }
        }
        return 1;
    }
    Properties p=current,q=p;
    Event *e=&s.notes[p.a][p.t];
    if(id==P_WIDTH||id==P_HEIGHT||id==P_DASH||id==P_SPACE){
        if(selected<0||(v&&v<1)||((id==P_DASH||id==P_SPACE)&&v&&(v<2||v>800)))return 0;
        if(!saveBatch(p.a))return 0;
        Mark *m=marks+selected;unsigned bit=id==P_WIDTH||id==P_DASH?AUTO_FIRST:AUTO_SECOND;
        if(!v){m->inherit|=bit;return 1;}
        if(grid&&(id==P_WIDTH||id==P_HEIGHT))v=max(grid,snapUnit(v,grid));
        m->inherit&=~bit;
        if(id==P_WIDTH)m->delta[1].x=v;else if(id==P_HEIGHT)m->delta[1].y=v;
        else if(id==P_DASH)m->line.dash=v;else m->line.gap=v;
        return 1;
    }
    if(id==P_EXEMPT&&p.type==PT_STAFF)return storeComponent(p.x,p.y,p.hidden,v);
    if(id>=P_TARGET||(id==P_EXEMPT&&p.type==PT_MARK)){
        if(selected<0||!saveBatch(p.a))return 0;
        Mark *m=marks+selected;
        if(id==P_EXEMPT)m->exempt=v;
        else {int n=0;
            for(int j=0;j<64&&m->exceptions[j];j++)if((m->exceptions[j]>>28)!=id-P_TARGET+1)m->exceptions[n++]=m->exceptions[j];
            while(n<64)m->exceptions[n++]=0;
            unsigned bit=1u<<(id-P_TARGET);m->targets=(m->targets&~bit)|(v?bit:0);}
        return 1;
    }
    if(id==P_SIGN_FREE||id==P_SIGN||id==P_LENGTH||id==P_REACH||id==P_WEIGHT||id==P_CLEAR||id==P_EXEMPT||(id==P_HIDE&&p.type==PT_BEAM)){
        if(id==P_LENGTH&&v&&(v%4||v<80||v>280))return 0;
        if(id==P_WEIGHT&&v&&(v%4||v<8||v>28))return 0;
        if(id==P_CLEAR&&v!=-1&&(v%4||v<0||v>200))return 0;
        if(id==P_REACH&&magnitude(v)>120)return 0;
        if(!saveBatch(p.a))return 0;
        if(id==P_SIGN_FREE)e->signExempt=(e->signExempt&~(1<<signMember))|(v<<signMember);
        if(id==P_SIGN)e->signVisibility=(e->signVisibility&~(3u<<(2*signMember)))|((unsigned)v<<(2*signMember));
        if(id==P_LENGTH)e->stemOverride=v/4;
        if(id==P_WEIGHT)e->weightOverride=v/4;
        if(id==P_REACH)e->beamReach=v;
        if(id==P_CLEAR)e->restClearance=v<0?0:v/4+1;
        if(id==P_HIDE){
            if(p.g)e->graceBeamHidden=(e->graceBeamHidden&~(1<<(p.g-1)))|(v<<(p.g-1));
            else e->beamHidden=v;
        }
        if(id==P_EXEMPT){
            if(p.type==PT_BEAM)e->beamExempt=v;
            else if(p.g)e->graceExempt=(e->graceExempt&~(1<<(p.g-1)))|(v<<(p.g-1));
            else e->exempt=v;
        }
        draft.notes[p.a][p.t]=*e;return 1;
    }
    switch(id){
    case P_X:q.x=v;break;case P_Y:q.y=v;break;
    case P_CUE:q.cue=v;break;case P_HIDE:q.hidden=v;break;
    case P_STEM:q.side=v-1;break;case P_DIRECTION:q.side=v?1:-1;break;
    case P_SLASH:q.slash=v;break;case P_OPEN:q.opening=v;break;
    case P_PATTERN:q.line.pattern=v;break;case P_DASH:q.line.dash=v;break;
    case P_SPACE:q.line.gap=v;break;case P_START:q.line.startHook=v;break;case P_END:q.line.endHook=v;break;
    case P_DASHHOOK:q.lineFlags=(p.lineFlags&~DASH_HOOKS)|(v?DASH_HOOKS:0);break;
    case P_FIT:q.lineFlags=(p.lineFlags&~FIXED_GAP)|(v?0:FIXED_GAP);break;
    default:return 0;
    }
    return applyTarget(p,q.x,q.y,q.side,q.cue,q.kind,q.opening,0,&q);
}
static void cellValue(Cell c,char *out){
    if(c.dialog){lstrcpyA(out,"...");return;}
    if(!c.choices){
        if((!c.value&&(c.id==P_LENGTH||c.id==P_WEIGHT||c.id==P_GAP))||(c.id==P_CLEAR&&c.value<0)){
            int n=c.id==P_LENGTH?style.stem:c.id==P_WEIGHT?style.beam:c.id==P_GAP?cfg.gap:beamRestGap;
            lstrcpyA(out,"Auto ");formatSP(out+5,n*4);
        }else if(selected>=0&&((marks[selected].inherit&1&&(c.id==P_WIDTH||c.id==P_DASH))||
                 (marks[selected].inherit&2&&(c.id==P_HEIGHT||c.id==P_SPACE)))){
            lstrcpyA(out,"Auto ");formatSP(out+5,c.value);
        }else formatSP(out,c.value);
        return;
    }
    const char *p=c.choices;
    for(int i=0;i<c.value&&*p;i++){while(*p&&*p!='|')p++;if(*p)p++;}
    while(*p&&*p!='|')*out++=*p++;*out=0;
}
static int gridY;
static void closeCell(HWND win,int apply){
    if(editing<0||inspectorBusy)return;
    inspectorBusy=1;
    Cell c=cells[editing];editing=-1;
    int ok=1,v=c.value;
    if(apply){
        if(c.choices)v=SendMessageA(cellChoice,CB_GETCURSEL,0,0);
        else{
            char buf[32];GetWindowTextA(cellText,buf,sizeof buf);
            if(!*buf||!lstrcmpiA(buf,"Auto"))v=c.id==P_CLEAR?-1:0;
            else ok=readOffset(buf,&v);
        }
        if(ok&&v!=c.value)ok=(!c.choices||v>=0)&&setCell(c.id,v);
        if(!ok)notice="Invalid property. Check the units and range. Enter Auto to reset.";
    }
    ShowWindow(cellChoice,SW_HIDE);ShowWindow(cellText,SW_HIDE);
    inspectorBusy=0;InvalidateRect(win,NULL,FALSE);
}
static void openCell(HWND win,int index){
    if(index<0||index>=cellCount)return;
    Cell c=cells[index];if(c.dialog){c.dialog(win);gridFocus=1;return;}char buf[64];cellValue(c,buf);editing=index;
    RECT r;GetClientRect(win,&r);
    HWND field=c.choices?cellChoice:cellText;
    if(c.choices){
        SendMessageA(field,CB_RESETCONTENT,0,0);
        int i=0;for(const char *p=c.choices;*p;i++){
            Cell opt=c;opt.value=i;cellValue(opt,buf);
            SendMessageA(field,CB_ADDSTRING,0,(LPARAM)buf);
            while(*p&&*p!='|')p++;if(*p)p++;
        }
        SendMessageA(field,CB_SETCURSEL,c.value,0);
    }else{
        SetWindowTextA(field,buf[0]=='A'?"Auto":buf);
        SendMessageA(field,EM_SETSEL,0,-1);
    }
    SetWindowPos(field,HWND_TOP,r.right-98,gridY+23*(index-cellTop),92,c.choices?240:23,SWP_SHOWWINDOW);
    SetFocus(field);
    if(c.choices)SendMessageA(field,CB_SHOWDROPDOWN,1,0);
}

static int createInspector(HWND win,HINSTANCE inst){
    cellText=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|ES_AUTOHSCROLL,0,0,1,1,win,(HMENU)3500,inst,NULL);
    cellChoice=CreateWindowA("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,0,0,1,1,win,(HMENU)3501,inst,NULL);
    staffList=CreateWindowExA(WS_EX_CLIENTEDGE,"LISTBOX","",WS_CHILD|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL,
        0,0,1,1,win,(HMENU)3502,inst,NULL);
    if(!cellText||!cellChoice||!staffList)return 0;
    SendMessageA(cellText,EM_LIMITTEXT,16,0);
    SendMessageA(cellText,WM_SETFONT,(WPARAM)ui,0);SendMessageA(cellChoice,WM_SETFONT,(WPARAM)ui,0);
    SendMessageA(staffList,WM_SETFONT,(WPARAM)ui,0);return 1;
}
static void paintInspector(HWND win,int w,int h){
    if(!inspectorWidth||assembly||(!setup&&!s.preview)){
        if(editing>=0)closeCell(win,0);
        gridFocus=0;if(staffList)ShowWindow(staffList,SW_HIDE);return;
    }
    int x=w-inspectorWidth,y=TOPBAR+25,bottom=h-STRIP;
    RECT r={x,TOPBAR,w,bottom};FillRect(dc,&r,GetSysColorBrush(COLOR_BTNFACE));
    DrawEdge(dc,&r,EDGE_RAISED,BF_RIGHT);
    static const char *title;
    if(editing<0)title=collectRows();
    if(!title)return;
    if(!cellCount)gridFocus=0;
    int key=!setup?(cellCount?cells[0].id+cellCount*256:0):-2;
    if(selectionKind!=key){selectionKind=key;cellTop=gridRow=0;}
    label(x+7,TOPBAR+5,ui,DARK,title);
    if(setup){
        int ht=max(30,min(158,bottom-y-115));char buf[64],old[64];
        int reset=SendMessageA(staffList,LB_GETCOUNT,0,0)!=cfg.count;
        if(reset)SendMessageA(staffList,LB_RESETCONTENT,0,0);
        for(int a=0;a<cfg.count;a++){
            wsprintfA(buf,"%s     %s     %d/%d",staffName(a),clefs[cfg.bass[a]].name,
                cfg.change[a][0].num?cfg.change[a][0].num:cfg.num,cfg.change[a][0].num?cfg.change[a][0].den:cfg.den);
            if(!reset){SendMessageA(staffList,LB_GETTEXT,a,(LPARAM)old);if(!lstrcmpA(buf,old))continue;
                SendMessageA(staffList,LB_DELETESTRING,a,0);}
            SendMessageA(staffList,LB_INSERTSTRING,a,(LPARAM)buf);
        }
        if(SendMessageA(staffList,LB_GETCURSEL,0,0)!=setupStaff)SendMessageA(staffList,LB_SETCURSEL,setupStaff,0);
        SetWindowPos(staffList,NULL,x+4,y,inspectorWidth-8,ht,SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOCOPYBITS);
        y+=ht+6;
    }else ShowWindow(staffList,SW_HIDE);
    /* Same recessed client edge as the native staff and slice list boxes.
       BF_ADJUST gives us the inside for both painting and hit testing. */
    RECT grid={x+4,y,w-4,max(y+27,bottom-44)};
    DrawEdge(dc,&grid,EDGE_SUNKEN,BF_RECT|BF_ADJUST);
    FillRect(dc,&grid,GetSysColorBrush(COLOR_WINDOW));
    gridY=y=grid.top;cellPage=max(1,(grid.bottom-y)/23);cellTop=min(cellTop,max(0,cellCount-cellPage));
    for(int j=cellTop;j<cellCount&&j<cellTop+cellPage;j++,y+=23){
        Cell c=cells[j];char v[64];cellValue(c,v);
        RECT rowRect={grid.left,y,grid.right,y+23};
        int active=gridFocus&&j==gridRow;
        COLORREF fg=GetSysColor(active?COLOR_HIGHLIGHTTEXT:COLOR_WINDOWTEXT);
        FillRect(dc,&rowRect,GetSysColorBrush(active?COLOR_HIGHLIGHT:COLOR_WINDOW));
        box(grid.left,y+22,grid.right-grid.left,1,GetSysColor(COLOR_BTNFACE));
        box(w-99,y,1,23,GetSysColor(COLOR_BTNFACE));
        label(x+8,y+4,ui,fg,c.name);
        if(j!=editing){
            if(c.choices||c.dialog){
                RECT button={grid.right-19,y+2,grid.right-2,y+20};
                if(c.dialog){
                    DrawEdge(dc,&button,EDGE_RAISED,BF_RECT|BF_MIDDLE);
                    label(button.left+3,y+3,ui,GetSysColor(COLOR_BTNTEXT),"...");
                }else DrawFrameControl(dc,&button,DFC_SCROLL,DFCS_SCROLLCOMBOBOX);
            }
            if(!c.dialog){
                int clip=SaveDC(dc);
                IntersectClipRect(dc,w-98,y,grid.right-(c.choices?20:1),y+22);
                label(w-95,y+4,ui,fg,v);RestoreDC(dc,clip);
            }
        }
    }
    if(cellPage<cellCount)label(w-94,TOPBAR+5,ui,TEAL,"  ^      v");
    label(x+7,bottom-40,ui,DIM,"Lengths in sp   Enter applies");
    label(x+7,bottom-22,ui,DIM,"Auto resets style overrides");
}
static int inspectorMessage(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(!cellText||inspectorBusy)return 0;
    if(msg==WM_KILLFOCUS&&(HWND)wp!=cellText&&(HWND)wp!=cellChoice){
        gridFocus=0;InvalidateRect(win,NULL,FALSE);
    }
    if(editing>=0&&msg==WM_COMMAND&&!lp)closeCell(win,1);
    if(msg==WM_COMMAND&&lp){
        HWND src=(HWND)lp;
        if(src==cellText||src==cellChoice){
            if(HIWORD(wp)==CBN_SELENDOK&&src==cellChoice){
                closeCell(win,1);SetFocus(win);
            }else if((src==cellText&&HIWORD(wp)==EN_KILLFOCUS)||(src==cellChoice&&HIWORD(wp)==CBN_KILLFOCUS))closeCell(win,src==cellText);
            return 1;
        }
        if(src==staffList){
            if(HIWORD(wp)==LBN_SELCHANGE&&setup&&!assembly){
                int a=SendMessageA(staffList,LB_GETCURSEL,0,0);
                if(a>=0&&a<cfg.count){
                    setupStaff=a;gridFocus=0;InvalidateRect(win,NULL,FALSE);
                }
            }
            return 1;
        }
    }
    if(msg==WM_SIZE&&editing>=0)closeCell(win,0);
    if(!inspectorWidth||assembly||(!setup&&!s.preview))return 0;
    if(msg==WM_COMMAND&&(!lp||HIWORD(wp)==BN_CLICKED))gridFocus=0;
    if(msg==WM_KEYDOWN&&editing<0&&cellCount){
        if(wp==VK_F6&&GetKeyState(VK_CONTROL)<0){gridFocus=1;SetFocus(win);}
        else if(!gridFocus)return 0;
        else if(wp==VK_UP||wp==VK_DOWN)gridRow+=wp==VK_UP?-1:1;
        else if(wp==VK_HOME||wp==VK_END)gridRow=wp==VK_HOME?0:cellCount-1;
        else if(wp==VK_PRIOR||wp==VK_NEXT)gridRow+=wp==VK_PRIOR?-cellPage:cellPage;
        else if(wp==VK_RETURN||wp==VK_RIGHT||wp==VK_SPACE)openCell(win,gridRow);
        else if(wp==VK_ESCAPE||wp==VK_TAB){
            gridFocus=0;if(setup)SetFocus(wp==VK_TAB?staffList:entry);
        }else return 0;
        gridRow=max(0,min(cellCount-1,gridRow));
        cellTop=max(0,min(gridRow,max(cellTop,gridRow-cellPage+1)));
        InvalidateRect(win,NULL,FALSE);return 1;
    }
    if(msg==WM_MOUSEWHEEL||msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
        RECT r;GetClientRect(win,&r);POINT p={(short)LOWORD(lp),(short)HIWORD(lp)};
        if(msg==WM_MOUSEWHEEL)ScreenToClient(win,&p);
        if(p.x<r.right-inspectorWidth||p.y<TOPBAR||p.y>=r.bottom-STRIP){
            if(msg==WM_LBUTTONDOWN){gridFocus=0;if(editing>=0)closeCell(win,1);}
            return 0;
        }
        closeCell(win,1);
        if(msg==WM_MOUSEWHEEL||p.y<TOPBAR+26){
            int up=msg==WM_MOUSEWHEEL?(short)HIWORD(wp)>0:p.x<r.right-56;
            cellTop=max(0,min(max(0,cellCount-cellPage),cellTop+(up?-1:1)));
        }else if(p.y>=gridY&&p.y<gridY+cellPage*23){
            int i=cellTop+(p.y-gridY)/23;
            if(i<cellCount){
                SetFocus(win);gridRow=i;gridFocus=1;
                if(p.x>=r.right-99||msg==WM_LBUTTONDBLCLK)openCell(win,i);
            }
        }
        InvalidateRect(win,NULL,FALSE);return 1;
    }
    return 0;
}
