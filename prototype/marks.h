#define MAXMARK 512
enum {SLUR=1,FLAT,TIE,ART,DYNAMIC,WORDS,ORNAMENT,CRESC,DIMIN,ARP,GLI,POR,LIN,SPACER,STAFFLABEL};
enum {SOLID,DASHED,DOTTED,WAVY};
typedef struct {int pattern,dash,gap,startHook,endHook;} LineStyle;
static int linear(int kind){return kind>=ARP&&kind<=LIN;}
static LineStyle lineDefaults(int kind){return (LineStyle){kind==GLI||kind==ARP?WAVY:SOLID,30,16,0,0};}
static int validLine(LineStyle q){
    return (unsigned)q.pattern<=WAVY&&q.dash>=2&&q.dash<=800&&q.gap>=2&&q.gap<=800&&
           q.startHook>=-800&&q.startHook<=800&&q.endHook>=-800&&q.endHook<=800;
}
#define RUNS 24
typedef struct {int start,twips,flags;WCHAR family[LF_FACESIZE];} TextRun;
typedef struct {int count;WCHAR chars[256];TextRun run[RUNS];} RichLabel;
#define MAX_PAGE_TEXT 64
typedef struct {int page,x,y,center;RichLabel rich;} PageText;
typedef struct {int count;PageText item[MAX_PAGE_TEXT];} PageTexts;
static PageTexts pageTexts;
static int validRich(const RichLabel *q){
    if(q->count<0||q->count>RUNS||q->chars[255])return 0;
    int n=lstrlenW(q->chars);
    for(int j=0;j<q->count;j++){
        const TextRun *r=q->run+j;
        if(r->start<0||r->start>=n||r->family[LF_FACESIZE-1]||r->twips<20||r->twips>10000||
           (j?r->start<=q->run[j-1].start:r->start!=0))return 0;
    }
    return 1;
}
static int validPageTexts(const PageTexts *p){
    if((unsigned)p->count>MAX_PAGE_TEXT)return 0;
    for(int j=0;j<p->count;j++){
        const PageText *t=p->item+j;
        if((unsigned)t->page>=MAX_SLICES||(unsigned)t->x>150000||(unsigned)t->y>150000||
           (unsigned)t->center>1||!t->rich.count||!validRich(&t->rich))return 0;
    }
    return 1;
}

typedef struct {
    int kind,a,t,end,pitch,side,code;
    POINT delta[5];
    char text[112];
    RichLabel rich;
    int cue,hidden;
    LineStyle line;
    int edge; /* -1 from previous, +1 to next. Both ticks stay on the real event. */
} Mark;
#define OLD_MARK_SIZE ((unsigned)FIELD_OFFSET(Mark,rich))
static int wedge(int kind){return kind==CRESC||kind==DIMIN;}
static Mark marks[MAXMARK];
static int nmarks,selected=-1,handle,markDrag,rangeKind,rangePitch,noteFocus;
static BYTE marked[MAXMARK];
static void clearMarked(void){ZeroMemory(marked,sizeof marked);}
static int markedCount(void){
    if(selected<0||!marked[selected])return selected>=0;
    int n=0;for(int i=0;i<nmarks;i++)n+=marked[i]!=0;return n;
}
static int isMarked(int i){return selected>=0&&(selected==i||(marked[selected]&&marked[i]));}

static int arpInset(Event *e){
    int cols[MAXNOTES],n=signColumns(e,cols);
    int d=16+n*(10+style.normalGap);
    for(int i=0;i<e->n;i++)if(cols[i])d=max(d,16+cols[i]*(10+style.normalGap)-e->signX[i]/4);
    return d;
}
static int spacerAt(int a,int t){
    int width=0;
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;
        if(m->kind==SPACER&&m->a==a&&m->t==t)width=max(width,m->code);
    }
    return width;
}
static void captureSpacing(void){
    staffFrozen=staffEdits;
    for(int a=0;a<cfg.count;a++)for(int t=0;t<endOf(a);t++){
        Event *e=&s.notes[a][t];
        Clearance *q=&manual[a][t];q->left=q->right=q->tuck=0;
        if(!e->dur||e->hidden)continue;
        int left=0,right=0,cols[MAXNOTES],count=signColumns(e,cols),outer=0;
        for(int i=0;i<e->n;i++)if(e->accidental[i]){
            int colWidth=4*(9+style.normalGap);
            int reach=(cols[i]-count)*colWidth-e->signX[i];
            if(!outer||reach>left)left=reach;
            outer=1;right=max(right,e->signX[i]-cols[i]*colWidth-48);
        }
        if(left<0){q->tuck=min(9+style.tightGap,-left/4);left=0;}
        q->left=max(0,(left-e->xOffset+3)/4);
        q->right=max(0,(right+e->xOffset+3)/4);
    }
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;
        /* Text and spans follow their anchors. Their graphical offsets
           never feed back into spacing. Arpeggios need local clearance. */
        if(m->hidden||m->kind==SPACER||m->kind==STAFFLABEL||m->kind==WORDS||m->kind<=TIE||wedge(m->kind)||m->kind==GLI||
           m->kind==POR||m->kind==LIN)continue;
        int t=m->t;
        Event *e=&s.notes[m->a][t];
        if(!e->dur)continue;
        int x=e->xOffset+m->delta[0].x;
        if(m->kind==ARP){
            int cols[MAXNOTES];
            int reach=arpInset(e)-signColumns(e,cols)*(10+style.normalGap)-2;
            x+=m->side*4*reach;
        }
        Clearance *q=&manual[m->a][t];
        q->left=max(q->left,(-x+3)/4);q->right=max(q->right,(x+3)/4);
    }
}
static void resetMarks(void){
    nmarks=markDrag=rangeKind=noteFocus=0;selected=-1;clearMarked();
}
static int wholeGrip(int kind){return kind<=TIE?5:0;}
static void selectMark(int i){
    dropStaffChoice();
    clearMarked();if(i>=0)marked[i]=1;selected=i;handle=i>=0?wholeGrip(marks[i].kind):0;editA=-1;noteFocus=0;cancelSpan();
    if(i>=0){notice=s.preview?"Mark selected    Del removes    Tab handles    Arrows move    X flips    Esc deselects":"Mark selected    Del removes    F4 to adjust in Engrave";}
}

/* Use staff positions throughout a beam, even when a clef changes. */
static int groupStemsUp(int a,int t){
    Event *e=&s.notes[a][t];
    int last=e->beamEnd?e->beamEnd:t,hi=-100,lo=100;
    for(int i=t;i<=last;i++)for(int j=0;j<s.notes[a][i].n;j++){
        int p=s.notes[a][i].p[j]-pitchCenter(a,i);hi=max(hi,p);lo=min(lo,p);
    }
    return stemUp(a,e,hi+lo<0);
}
static int stemPointsUp(int a,int t){
    int owner=beamOwner(a,t);
    return groupStemsUp(a,owner>=0?owner:t);
}
#include "batch.h"
typedef struct {int tick;Event event;} ClipEvent;
static ClipEvent clipEvents[LIMIT+1];
static Mark clipMarks[MAXMARK];
static int clipEventCount,clipMarkCount,clipStaff,clipTick,clipLength;
static int clipOnset(int t){
    for(int j=0;j<clipEventCount;j++)if(clipEvents[j].tick==t&&clipEvents[j].event.dur)return 1;
    return 0;
}
static void copySelection(void){
    int a=s.staff,l=s.t,r=s.t,hasMarks=selected>=0,skipped=0;
    Score *src=s.preview?&draft:&s;
    if(hasMarks){
        a=STAVES;l=LIMIT;
        for(int i=0;i<nmarks;i++)if(isMarked(i)){a=min(a,marks[i].a);l=min(l,marks[i].t);}
    }else{
        if(ranged()){l=min(anchor,s.t);r=max(anchor,s.t);}
        r=min(r,endOf(a)-1);
        if(l>r||(!ranged()&&!src->notes[a][l].dur)){notice="Choose a written event, span or mark to copy.";return;}
        if(spanEdge){notice="Copy real onsets, not system edges.";return;}
        for(int t=l;t<=r;t++){
            Event *e=&src->notes[a][t];
            if(e->actual&&((e->index&&t-tupletTime(e->index,e->written,e->actual,e->normal)<l)||
                (e->index+1<e->actual&&t+tupletTime(e->actual-1,e->written,e->actual,e->normal)-tupletTime(e->index,e->written,e->actual,e->normal)>r))){
                notice="Select the complete tuplet before copying.";return;
            }
        }
    }
    clipEventCount=clipMarkCount=clipLength=0;clipStaff=a;clipTick=l;
    if(!hasMarks)for(int t=l;t<=r;t++){
        Event e=src->notes[a][t];if(!e.dur&&!e.clef&&!e.countGrace)continue;
        if(e.beamEnd){if(e.beamEnd>r){e.beamEnd=e.adjustL=e.adjustR=0;}else e.beamEnd-=l;}
        clipEvents[clipEventCount++]=(ClipEvent){t-l,e};
        clipLength=max(clipLength,t-l+max(1,e.dur));
    }
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;
        if(hasMarks?isMarked(i):m->a==a&&m->t>=l&&m->t<=r){
            if(!hasMarks&&m->kind==STAFFLABEL)continue;
            if(!hasMarks&&(m->edge||m->end>r||!clipOnset(m->t-l)||!clipOnset(m->end-l))){skipped++;continue;}
            clipMarks[clipMarkCount++]=*m;
        }
    }
    notice=skipped?"Copied; incomplete spanning marks omitted":"Copied selection";
}
static int pasteSelection(void){
    int a=s.staff,t=s.t;
    if(selected>=0){a=marks[selected].a;t=marks[selected].t;}
    Score *src=s.preview?&draft:&s;
    if(!clipEventCount&&!clipMarkCount){notice="Clipboard is empty.";return 0;}
    if(s.preview&&clipEventCount){notice="Return to Input to paste musical events.";return 0;}
    if(nmarks+clipMarkCount>MAXMARK){notice="Not enough mark slots.";return 0;}
    if(clipEventCount){
        if(t+clipLength>endOf(a)){notice="Passage extends beyond the system.";return 0;}
        int p=previous(a,t);
        if(p>=0&&p+src->notes[a][p].dur>t){notice="Paste overlaps an existing event.";return 0;}
        for(int u=t;u<t+clipLength;u++){
            Event *e=&src->notes[a][u];
            if(e->dur||e->clef||e->countGrace){notice="Choose empty rhythmic space to paste.";return 0;}
        }
        for(int j=0;j<clipEventCount;j++){
            int u=t+clipEvents[j].tick;Event *e=&clipEvents[j].event;
            int b=barAt(&cfg,a,u),end=barStart(&cfg,a,b+1);
            if(u+e->dur>end||(e->barRest&&(u!=barStart(&cfg,a,b)||u+e->dur!=end))){
                notice="Passage does not fit destination bar boundaries.";return 0;
            }
        }
    }
    for(int j=0;j<clipMarkCount;j++){
        Mark *m=clipMarks+j;int dest=a+m->a-clipStaff,l=t+m->t-clipTick,r=t+m->end-clipTick;
        if(m->kind==STAFFLABEL){if(dest<0||m->code+a-clipStaff>=cfg.count){notice="Staff label group does not fit.";return 0;}continue;}
        if(dest<0||dest>=cfg.count||l<0||r>=endOf(dest)){notice="Mark lies outside destination staff or system.";return 0;}
        if(clipEventCount&&dest==a){if(!clipOnset(l-t)||!clipOnset(r-t)){notice="Copied mark lacks an onset.";return 0;}}
        else if(!src->notes[dest][l].dur||!src->notes[dest][r].dur){notice="Paste marks onto corresponding written onsets.";return 0;}
        if(m->kind==TIE&&!clipEventCount){
            int left=0,right=0;Event *ev=&src->notes[dest][l],*er=&src->notes[dest][r];
            for(int k=0;k<ev->n;k++)if(ev->p[k]==m->pitch)left=1;
            for(int k=0;k<er->n;k++)if(er->p[k]==m->pitch)right=1;
            if(!left||!right){notice="Ties need matching pitches at destination.";return 0;}
        }
    }
    if(!saveBatch(a))return 0;
    for(int j=0;j<clipEventCount;j++){
        ClipEvent *c=clipEvents+j;Event e=c->event;
        if(e.beamEnd)e.beamEnd+=t;
        src->notes[a][t+c->tick]=e;
    }
    int first=nmarks;
    for(int j=0;j<clipMarkCount;j++){
        Mark m=clipMarks[j];m.a+=a-clipStaff;m.t+=t-clipTick;m.end+=t-clipTick;
        if(m.kind==STAFFLABEL){m.t=m.end=0;m.code+=a-clipStaff;}
        marks[nmarks++]=m;
    }
    clearMarked();selected=-1;cancelSpan();s.chord=s.rest=s.pendingSign=0;s.staff=a;
    if(clipEventCount){s.t=t+clipLength;s.aligned=0;}
    else{selectMark(first);for(int i=first;i<nmarks;i++)marked[i]=1;}
    notice="Pasted   Ctrl+Z to undo";return 1;
}

static void flipObject(void){
    if(ranged()){applyRange(FLIP_RANGE);return;}
    if(selected>=0){if(saveBatch(marks[selected].a))for(int i=0;i<nmarks;i++)if(isMarked(i))mirrorMark(marks+i);return;}
    int a=editA>=0?editA:s.staff,t=editA>=0?editT:s.t;
    int owner=beamOwner(a,t);
    if(owner>=0)t=owner;
    Event *e=&s.notes[a][t];
    if(!e->n){notice="Choose a note, beam or mark.";return;}
    int up=stemPointsUp(a,t);
    if(!saveBatch(a))return;e->stem=up?-1:1;
    e->stemY=-e->stemY;e->adjustL=-e->adjustL;e->adjustR=-e->adjustR;
    if(s.preview)draft.notes[a][t]=*e;
    s.staff=a;s.t=t;editA=-1;notice="Stem direction flipped";
}
static int hasPitch(Event *e,int p){
    for(int j=0;j<e->n;j++)if(e->p[j]==p)return 1;
    return 0;
}
static int addMark(int kind,int a,int t,int end,int code,const char *text){
    if(nmarks>=MAXMARK||t>=endOf(a)||!s.notes[a][t].dur){
        notice="Choose an onset with room for another mark.";return 0;
    }
    Mark *m=&marks[nmarks];ZeroMemory(m,sizeof *m);
    m->kind=kind;m->a=a;m->t=t;m->end=end;m->code=code;
    m->pitch=rangePitch;
    m->side=(kind==TIE||kind==DYNAMIC||wedge(kind))?1:-1;
    if((kind==SLUR||kind==FLAT)&&stemPointsUp(a,t)&&stemPointsUp(a,end))m->side=1;
    if(voice(a)&&(kind==SLUR||kind==FLAT||kind==ART||kind==ORNAMENT))m->side=-voice(a);
    if(linear(kind))m->line=lineDefaults(kind);
    if(text)lstrcpynA(m->text,text,sizeof m->text);
    if(kind==WORDS&&text&&*text){
        RichLabel *q=&m->rich;
        if(MultiByteToWideChar(CP_ACP,0,m->text,-1,q->chars,256)){
            q->count=1;q->run[0].twips=textSize*20;lstrcpyW(q->run[0].family,textFamily);
        }
    }

    return nmarks++;
}
/* A written accidental carries through the bar for this octave. An
   unmarked destination inherits the tied pitch across a barline. */
static int sourceAlteration(int a,int t,int p){
    int b=barAt(&cfg,a,t),start=barStart(&cfg,a,b);
    for(int u=t;u>=start;u--){
        Event *e=&s.notes[a][u];
        for(int j=0;j<e->n;j++)if(e->p[j]==p&&e->accidental[j])
            return e->accidental[j]-0xe261==3?-2:e->accidental[j]-0xe261;
    }
    int key=initialKey(a);
    for(int u=1;u<=b;u++)if(cfg.change[a][u].key)key=cfg.change[a][u].key-8;
    static const int order[]={3,0,4,1,5,2,6};
    for(int j=0;j<7;j++)if(order[j]==(p%7+7)%7)return j<key?1:j>=7+key?-1:0;
    return 0;
}
static void tieChord(int a,int l,int r,int edge){
    Event *left=&s.notes[a][l],*right=&s.notes[a][r];
    int pitches[MAXNOTES],count=0,existing[MAXNOTES],needed=0;
    for(int i=0;i<right->n;i++){
        int p=right->p[i];
        if(!hasPitch(left,p))continue;
        if(right->accidental[i]&&sourceAlteration(a,l,p)!=sourceAlteration(a,r,p))continue;
        int j=0;while(j<count&&pitches[j]<p)j++;
        if(j<count&&pitches[j]==p)continue;
        for(int k=count;k>j;k--)pitches[k]=pitches[k-1];
        pitches[j]=p;count++;
    }
    if(!count){notice="No matching pitches. Choose another endpoint.";return;}
    for(int j=0;j<count;j++){
        existing[j]=-1;
        for(int i=0;i<nmarks;i++){
            Mark *m=marks+i;
            if(m->kind==TIE&&m->edge==edge&&m->a==a&&m->t==l&&m->end==r&&m->pitch==pitches[j])existing[j]=i;
        }
        if(existing[j]<0)needed++;
    }
    if(nmarks+needed>MAXMARK){notice="Not enough room for the entire tie group.";return;}
    if(needed&&!saveBatch(a))return;
    int down=count/2+((count&1)&&stemPointsUp(a,l)&&stemPointsUp(a,r));
    int focus=-1;
    for(int j=0;j<count;j++){
        int i=existing[j];
        if(i<0){
            i=addMark(TIE,a,l,r,0,NULL);
            marks[i].edge=edge;marks[i].pitch=pitches[j];marks[i].side=count==1&&voice(a)?-voice(a):j<down?1:-1;
        }
        if(focus<0||pitches[j]==rangePitch)focus=i;
    }
    selectMark(focus);
}
static int boundaryMark(const char *v);
static const char *continuations[]={"SLR PREV","SLR NEXT","FSL PREV","FSL NEXT","TIE PREV","TIE NEXT"};
static int applyCurveEdge(int kind){
    if(!spanEdge||anchor<0||kind<SLUR||kind>TIE)return 0;
    return boundaryMark(continuations[2*(kind-SLUR)+(spanEdge>0)]);
}
static char lineText[112];
static void finishRange(void){
    if(selecting==1){commitBeam();return;}
    if(selecting!=2||anchor<0)return;
    if(applyCurveEdge(rangeKind))return;
    int a=s.staff,l=min(anchor,s.t),r=max(anchor,s.t);
    if(rangeKind==FLAT||rangeKind==SLUR){
        while(l<r&&!s.notes[a][l].n)l++;
        while(r>l&&!s.notes[a][r].n)r--;
    }
    if(l==r||((wedge(rangeKind)||rangeKind==LIN)?(!s.notes[a][l].dur||!s.notes[a][r].dur):(!s.notes[a][l].n||!s.notes[a][r].n))){notice="Choose two pitched endpoints.";return;}
    if(rangeKind==TIE){tieChord(a,l,r,0);return;}
    if(!saveBatch(a))return;
    int old=nmarks;addMark(rangeKind,a,l,r,0,linear(rangeKind)?lineText:NULL);
    if(nmarks>old)selectMark(old);
}
static void beginRange(int kind){
    if(applyCurveEdge(kind))return;
    startFromTail();
    int a=s.staff;
    if((kind==FLAT||kind==SLUR)&&anchor>=0&&anchor!=s.t){rangeKind=kind;selecting=2;finishRange();return;}
    if((wedge(kind)||kind==LIN)?!s.notes[a][s.t].dur:!s.notes[a][s.t].n){notice="Choose a note first.";return;}
    rangeKind=kind;rangePitch=s.pitch;
    if(kind!=LIN&&!wedge(kind)&&!hasPitch(&s.notes[a][s.t],rangePitch))rangePitch=s.notes[a][s.t].p[0];
    selected=editA=-1;selecting=2;noteFocus=1;
    if(anchor>=0&&anchor!=s.t)finishRange();
    else{
        anchor=s.t;
        notice=kind<=TIE?"Enter or double-click the other note. Home from previous system, End to next.":
            "Choose the other endpoint and press Enter or double-click.";
    }
}
typedef struct {const char *name;int kind,code;} Symbol;
static const Symbol symbols[]={
 {"ACC",ART,0xe4a0},{"STA",ART,0xe4a2},{"TEN",ART,0xe4a4},{"STI",ART,0xe4a6},
 {"MAR",ART,0xe4ac},{"FER",ART,0xe4c0},{"TR",ORNAMENT,0xe566},{"TURN",ORNAMENT,0xe567},
 {"MOR",ORNAMENT,0xe56d},{"INV",ORNAMENT,0xe568}
};
static void removeMark(void){
    if(selected<0){notice="Click a mark or press F7 first.";return;}
    if(!saveBatch(marks[selected].a))return;
    int n=0;
    for(int i=0;i<nmarks;i++)if(!isMarked(i)){if(i!=n)marks[n]=marks[i];n++;}
    nmarks=n;selected=-1;clearMarked();markDrag=0;notice="Selected marks deleted";
}
static void cueSelection(void){
    if(selected>=0){
        if(saveBatch(marks[selected].a))marks[selected].cue=!marks[selected].cue;
        return;
    }
    int a=s.staff,l=ranged()?min(anchor,s.t):s.t,r=ranged()?max(anchor,s.t):s.t;
    if(!ranged()&&(!s.notes[a][l].dur||graceMode)&&!s.preview){
        cueMode=!cueMode;notice=cueMode?"Cue entry on":"Cue entry off";return;
    }
    while(l<=r&&!s.notes[a][l].dur)l++;
    if(l>r||!saveBatch(a))return;
    int small=!s.notes[a][l].cue;
    for(int t=l;t<=r;t++){
        Event *e=&s.notes[a][t];
        if(!e->dur)continue;
        e->cue=small;
        if(s.preview&&draft.notes[a][t].dur)draft.notes[a][t].cue=small;
    }
    cancelSpan();notice=small?"Cue size":"Full size";
}
#include "patterns.h"
static int validDynamic(const char *v){
    if(!*v)return 0;
    for(;*v;v++)if(*v!='P'&&*v!='M'&&*v!='F'&&*v!='S'&&*v!='Z'&&*v!='R'&&*v!='N')return 0;
    return 1;
}
static int boundaryMark(const char *v){
    static const char *names[]={"SLR","FSL","TIE","CRE","DIM","GLI","POR","LIN"};
    static const int kinds[]={SLUR,FLAT,TIE,CRESC,DIMIN,GLI,POR,LIN,SPACER,STAFFLABEL};
    if(lstrlenA(v)<5||v[3]!=' ')return 0;
    char name[4]={v[0],v[1],v[2],0};
    int i=0;while(i<8&&lstrcmpA(name,names[i]))i++;
    if(i==8)return 0;
    int kind=kinds[i],edge=0;
    const char *arg=v+4;
    if(!lstrcmpA(arg,"0")||!lstrcmpA(arg,"PREV"))edge=-1;
    else if(!lstrcmpA(arg,"NEXT"))edge=1;
    else return 0;
    if(anchor>=0&&(spanEdge||(selecting==2&&rangeKind==kind))){
        s.t=anchor;
        if(selecting==2)s.pitch=rangePitch;
    }
    startFromTail();
    int a=s.staff,t=s.t;
    Event *e=&s.notes[a][t];
    if(t>=endOf(a)||!e->dur||(!e->n&&!wedge(kind)&&kind!=LIN)){
        notice="Select a real note or chord for the system continuation.";return 1;
    }
    rangePitch=s.pitch;
    if(kind==TIE){tieChord(a,t,t,edge);return 1;}
    if(!saveBatch(a))return 1;
    int old=nmarks;
    addMark(kind,a,t,t,0,kind==GLI?"gliss.":kind==POR?"port.":NULL);
    if(nmarks>old){marks[old].edge=edge;selectMark(old);}
    return 1;
}
static int readSp(const char *p);
static int markCommand(const char *v,const char *original){
    if(!lstrcmpA(v,"XST UP")||!lstrcmpA(v,"XST DOWN")||!lstrcmpA(v,"XST HOME")){
        int a=s.staff,d=v[4]=='U'?-1:v[4]=='D'?1:0,b=a+d;
        int l=ranged()?min(anchor,s.t):rangeStart(a,s.t),r=ranged()?max(anchor,s.t):l;
        if(!s.preview||l>=endOf(a)||r>=endOf(a)||!s.notes[a][l].n||!s.notes[a][r].n){
            notice="Engrave: select beamed notes on their home staff.";return 1;
        }
        if(d&&(b<0||b>=cfg.count||voice(a)||voice(b)||staffSpace(a)!=staffSpace(b))){
            notice="Choose adjacent unpaired staves of equal size.";return 1;
        }
        int owner=beamOwner(a,l);
        if(d&&(owner<0||s.notes[a][owner].beamEnd<r||!beamable(a,owner,s.notes[a][owner].beamEnd))){
            notice="Select within one beam.";return 1;
        }
        if(d)for(int i=owner;i<=s.notes[a][owner].beamEnd;i+=s.notes[a][i].dur){
            if((i<l||i>r)&&s.notes[a][i].cross==-d){notice="Return the other notes home first.";return 1;}
        }
        if(!saveBatch(a))return 1;
        for(int i=l;i<=r;i++)if(s.notes[a][i].n)s.notes[a][i].cross=draft.notes[a][i].cross=(signed char)d;
        cancelSpan();notice="Cross-staff placement updated.";return 1;
    }
    if(v[0]=='T'&&v[1]=='U'&&(v[2]=='N'||v[2]=='B')&&v[3]==' '){
        int a=s.staff,t=rangeStart(a,s.t),num=v[2]=='N';
        Event *e=&s.notes[a][t];
        if(!s.preview||!e->actual){notice="Engrave: select a tuplet member.";return 1;}
        t-=tupletTime(e->index,e->written,e->actual,e->normal);
        if(t<0||!s.notes[a][t].actual||s.notes[a][t].index){notice="Incomplete tuplet.";return 1;}
        e=&s.notes[a][t];
        const char *arg=v+4;
        signed char *x=num?&e->numberX:&e->bracketX,*y=num?&e->numberY:&e->bracketY;
        unsigned char *mode=num?&e->hideNumber:&e->bracketMode;
        int dx=(!lstrcmpA(arg,"RIGHT")-!lstrcmpA(arg,"LEFT"))*5;
        int dy=(!lstrcmpA(arg,"DOWN")-!lstrcmpA(arg,"UP"))*5;
        int reset=!lstrcmpA(arg,"RESET"),hide=!lstrcmpA(arg,"HIDE"),show=!lstrcmpA(arg,"SHOW");
        if(!(dx||dy||reset||hide||show)){notice="TUN / TUB   SHOW HIDE LEFT RIGHT UP DOWN RESET";return 1;}
        if(!saveBatch(a))return 1;
        if(reset)*x=*y=*mode=0;
        else if(hide||show)*mode=hide?1:num?0:2;
        else {*x=(signed char)max(-120,min(120,*x+dx));*y=(signed char)max(-120,min(120,*y+dy));}
        draft.notes[a][t]=*e;notice="Tuplet updated.";return 1;
    }
    if(!lstrcmpA(v,"CPY")){copySelection();return 1;}
    if(!lstrcmpA(v,"PST")){pasteSelection();return 1;}
    if(v[0]=='S'&&v[1]=='P'&&v[2]=='R'&&(!v[3]||v[3]==' ')){
        int width=v[3]?readSp(v+4):10;
        if(width<0||width>500){notice="SPR 0 to 50 sp, in tenths";return 1;}
        int a=s.staff,t=rangeStart(a,s.t);
        if(selected>=0&&marks[selected].kind==SPACER){a=marks[selected].a;t=marks[selected].t;}
        if(t>=endOf(a)||!s.notes[a][t].dur||(s.preview&&!draft.notes[a][t].dur)){
            notice="Choose a written note or rest first.";return 1;
        }
        int i=0;
        while(i<nmarks&&(marks[i].kind!=SPACER||marks[i].a!=a||marks[i].t!=t))i++;
        if(!width){
            if(i==nmarks){notice="No spacer here.";return 1;}
            selectMark(i);removeMark();return 1;
        }
        if(i==nmarks&&i>=MAXMARK){notice="Mark limit reached.";return 1;}
        if(!saveBatch(a))return 1;
        if(i==nmarks)addMark(SPACER,a,t,t,width,NULL);
        marks[i].code=width;selectMark(i);
        notice="Spacer before onset    SPR width to resize    SPR 0 to remove";return 1;
    }
    if(boundaryMark(v))return 1;
    static const char *verbs[]={"ARP","GLI","POR","LIN"};
    for(int j=0;j<4;j++)if(lstrlenA(v)>=3&&(!v[3]||v[3]==' ')&&v[0]==verbs[j][0]&&v[1]==verbs[j][1]&&v[2]==verbs[j][2]){
        int kind=ARP+j;
        lstrcpynA(lineText,v[3]&&original?original+4:kind==GLI?"gliss.":kind==POR?"port.":"",sizeof lineText);
        if(!lstrcmpA(lineText,"-"))lineText[0]=0;
        if(kind==ARP){
            startFromTail();
            if(!s.notes[s.staff][s.t].n){notice="Choose a pitched onset.";return 1;}
            if(saveBatch(s.staff)){
                int old=nmarks;addMark(ARP,s.staff,s.t,s.t,0,lineText);
                if(nmarks>old)selectMark(old);
            }
        }else beginRange(kind);
        return 1;
    }
    if(patternCommand(v))return 1;
    if(!lstrcmpA(v,"CUE")){cueSelection();return 1;}
    if(!lstrcmpA(v,"CUE ON")||!lstrcmpA(v,"CUE OFF")){
        if(s.preview)notice="Cue entry is in Input. Use CUE to resize a selection.";
        else{cueMode=v[5]=='N';notice=cueMode?"Cue entry on":"Cue entry off";}
        return 1;
    }
    if(!lstrcmpA(v,"GRA")||!lstrcmpA(v,"GRS")||!lstrcmpA(v,"GRA OFF")||!lstrcmpA(v,"GRA DEL")){
        if(s.preview){notice="Use Input to enter grace notes.";return 1;}
        if(!lstrcmpA(v,"GRA DEL")){
            Event *e=&s.notes[s.staff][s.t];
            if(e->countGrace){save();e->countGrace--;s.aligned=0;}
            else notice="No grace notes here.";
        }else{
            graceMode=v[3]?0:v[2]=='S'?2:1;s.rest=0;
            notice=graceMode?"Grace entry    Enter pitch and value    Esc ends    Backspace removes":"Measured entry";
        }
        return 1;
    }
    if(ranged()){
        static const char *commands[]={"DEV","DEL","FLP","FLM","SU","SD","SO","UNB","FST"};
        for(int j=0;j<9;j++)if(!lstrcmpA(v,commands[j])){applyRange(j);return 1;}
    }
    if(!lstrcmpA(v,"DEL")){removeMark();return 1;}
    if(!lstrcmpA(v,"CRE")||!lstrcmpA(v,"DIM")){beginRange(*v=='C'?CRESC:DIMIN);return 1;}
    if(!lstrcmpA(v,"FLP")){flipObject();return 1;}
    if(s.preview&&(!lstrcmpA(v,"SU")||!lstrcmpA(v,"SD")||!lstrcmpA(v,"SO")||
        !lstrcmpA(v,"BEM")||!lstrcmpA(v,"UNB"))){
        if(editA>=0){s.staff=editA;s.t=editT;editA=-1;}
        return inputCommand(v);
    }
    if(!lstrcmpA(v,"SLR")||!lstrcmpA(v,"FSL")||!lstrcmpA(v,"TIE")){
        beginRange(*v=='S'?SLUR:*v=='F'?FLAT:TIE);return 1;
    }
    int kind=0,code=0;
    const char *txt=NULL;
    for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)if(!lstrcmpA(symbols[i].name,v)){
        kind=symbols[i].kind;code=symbols[i].code;
    }
    if(lstrlenA(v)>4&&v[3]==' '){
        if(v[0]=='T'&&v[1]=='X'&&v[2]=='T'){kind=WORDS;txt=original+4;}
        if(v[0]=='D'&&v[1]=='Y'&&v[2]=='N'){
            if(!validDynamic(v+4)){
                notice="Use DYN pp, DYN mf or DYN sfz.";return 1;
            }
            kind=DYNAMIC;txt=v+4;
        }
    }
    if(!kind)return 0;
    int first=anchor<0?s.t:min(anchor,s.t),last=anchor<0?s.t:max(anchor,s.t),old=nmarks;
    if(!saveBatch(s.staff))return 1;
    for(int t=first;t<=last;t++)if(s.notes[s.staff][t].dur)
        addMark(kind,s.staff,t,t,code,txt);
    if(nmarks>old)selectMark(nmarks-1);else notice="Select an event first.";
    return 1;
}






