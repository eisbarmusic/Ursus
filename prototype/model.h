/* Sixteen ticks per 128th keep four dots exact. */
#define WHOLE 2048
/* Ticks fit the 15-bit ink identity. The shortest supported bar is 1/32. */
#define LIMIT (16*WHOLE)
#define BAR_CAPACITY (LIMIT/(WHOLE/32))
#define OLD_BARS 6
#define SP(n) ((int)((n)*10+0.5))
#define STAVES 52
#define GROUPS 104
#define LEGACY_STAVES 26
#define LEGACY_GROUPS 52
static const char *staffName(int a){
    static const char *names[]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","AA","AB","AC","AD","AE","AF","AG","AH","AI","AJ","AK","AL","AM","AN","AO","AP","AQ","AR","AS","AT","AU","AV","AW","AX","AY","AZ"};
    return a>=0&&a<STAVES?names[a]:"?";
}
static int staffPrefix(const char *p,const char **rest){
    int n=-2;
    if(p[0]>='A'&&p[0]<='Z'){
        n=p[0]-'A';p++;
        if(n==0&&p[0]>='A'&&p[0]<='Z'&&lstrcmpA(p,"NEXT")){n=26+p[0]-'A';p++;}
    }
    *rest=p;return n;
}
static int staffNumber(const char *p){const char *rest;int n=staffPrefix(p,&rest);return *rest?-1:n;}
typedef struct {unsigned char num,den,common,key,hidden;} Signature;
/* clef indices 0 and 1 preserve the original treble/bass flag.
   Event and courtesy values are one-based so zero means no change. */
enum {C_TR,C_BA,C_AL,C_TE,C_PE,C_COUNT};
static const struct {const char *name;int center,offset;WCHAR glyph;} clefs[]={
    {"TR",34,10,0xe050},{"BA",22,-10,0xe062},{"AL",28,0,0xe05c},
    {"TE",26,-10,0xe05c},{"PE",28,0,0xe069}
};
static int clefNumber(const char *name){
    for(int i=0;i<C_COUNT;i++)if(!lstrcmpA(name,clefs[i].name))return i+1;
    return !lstrcmpA(name,"NONE")?0:-1;
}
typedef struct {Signature sig;unsigned char clef;} Courtesy;
typedef struct {int top,bottom,kind;} Group;
typedef struct {
    int count,left,right,bars,num,den,common,keySig,bass[STAVES];
    int line,group,gap;
    Group layers[GROUPS];
    int gaps[STAVES],leftInset[STAVES],rightInset[STAVES];
    int join[STAVES],plate;
    int ras[STAVES];
    Signature change[STAVES][BAR_CAPACITY];
    /* Project v5 appends the opening boundary and the right edge of each bar. */
    unsigned char rule[STAVES][BAR_CAPACITY+1];
    int pageHeight,pageTop;
    int pair[STAVES]; /* true on the upper row of a two-row pair */
    Courtesy next[STAVES]; /* virtual bar n+1, never counted by barStart */
    unsigned char omittedLines[STAVES]; /* v26. Zero retains the five-line staff. */
} SystemSpec;
enum {SUBBRACKET=7};
/* A subgroup hooks onto the last enclosing regular bracket. */
static int bracketParent(const SystemSpec *c,int before,int top,int bottom){
    while(before>0){
        const Group *g=&c->layers[--before];
        if(g->kind==2&&g->top<=top&&g->bottom>=bottom)return before;
    }
    return -1;
}
static int validPairs(const SystemSpec *c){
    for(int a=0;a<STAVES;a++)if(c->pair[a]){
        if(c->pair[a]!=1||a+1>=c->count||c->pair[a+1])return 0;
        for(int b=0;b<c->bars;b++){
            Signature u=c->change[a][b],v=c->change[a+1][b];
            if(u.num!=v.num||u.den!=v.den||u.key!=v.key)return 0;
        }
    }
    return 1;
}
static const SystemSpec piano={2,SP(10),0,2,4,4,0,0,{0,1},1,1,0,{{0,1,1}}};
static const SystemSpec initial={1,0,0,1,4,4};
static SystemSpec cfg;
static int staffHalfSpan(int a){return (4-cfg.omittedLines[a])*5;}
static int initialKey(int a){return cfg.change[a][0].key?cfg.change[a][0].key-8:cfg.keySig;}
enum {BL_SINGLE,BL_DOUBLE,BL_FINAL,BL_START,BL_END,BL_BOTH,BL_TYPES};
static const char *ruleNames[]={"SINGLE","DOUBLE","FINAL","START","END","BOTH"};
/* Offsets in tenths of a reference space from the leftmost ink, dots included. */
typedef struct {int width,thin,thick,second,dotL,dotR;} Rule;
static const Rule rules[]={
    {1,0,-1,-1,-1,-1},{6,0,-1,5,-1,-1},{10,0,5,-1,-1,-1},
    {19,9,0,-1,-1,16},{19,9,14,-1,3,-1},{33,9,14,23,3,30}
};
static int saveBatch(int a);
enum {INPUT_MODE,NEW_SYSTEM,EDIT_SYSTEM,ENGRAVE_LAYOUT};
static int merged(int a);
#include "style.h"
#include "paper.h"
static int plateWidth(void){int width=sheetWidth(&cfg);return cfg.plate?min(cfg.plate,width):width;}
static int setup,scrollY,scrollMax,follow=1;
#define UNIT (WHOLE/cfg.den)
#define BAR (cfg.num*UNIT)
static int barStart(const SystemSpec *c,int a,int b){
    int total=0,len=c->num*(WHOLE/c->den);
    for(int j=0;j<b;j++){
        Signature sig=c->change[a][j];
        if(sig.num)len=sig.num*(WHOLE/sig.den);
        total+=len;
    }
    return total;
}
static int barAt(const SystemSpec *c,int a,int t){
    int start=0,len=c->num*(WHOLE/c->den);
    for(int b=0;b<c->bars-1;b++){
        Signature sig=c->change[a][b];
        if(sig.num)len=sig.num*(WHOLE/sig.den);
        start+=len;
        if(t<start)return b;
    }
    return c->bars-1;
}
static int endOf(int a){return barStart(&cfg,a,cfg.bars);}
#define END endOf(s.staff)
#define MAXNOTES 8
#define MAXPITCH 69
enum { SHOWN, HIDDEN_KEEP, NEGLECT };
static int toggleInk(int old,int mode){return old==mode||(mode==HIDDEN_KEEP&&old)?SHOWN:mode;}
#define MAX_GRACE 8
typedef struct {unsigned char pitch,level,sign,slash,cue;} Grace;
/* Indexed by position within one metric onset. Zero in a selection
   means the measured event, 1..countGrace are the preceding attacks. */
typedef struct {
    unsigned char end:3,cut:3,stem:2; /* zero-based end, 0 = no beam */
    signed char x,tip,signX;
    unsigned char dots:3,hidden:1;
    signed char trem:4;
    signed char cross;
} GraceEdit;
static int graceMode,cueMode;
typedef struct {
    unsigned short unit,pos,sub,inside;
    unsigned char n,m,vacant,reserved;
} TupleSlot;
typedef struct {
    unsigned short dur,beamEnd,written;
    signed char adjustL,adjustR;
    unsigned char actual,normal,index;
    signed char stem;
    unsigned char clef,n,dots,p[MAXNOTES];
    WCHAR accidental[MAXNOTES];
    short signX[MAXNOTES]; /* manual shifts in fortieths of a staff space */
    unsigned char countGrace,cue;
    Grace grace[MAX_GRACE];
    short stemY; /* Free stem tip Y in 1/40 sp, in the former alignment gap. */
    int restSteps,hidden;
    int barRest,xOffset; /* X in local fortieths */
    signed char cross,numberX,numberY,bracketX,bracketY;
    unsigned char hideNumber,bracketMode,graceNeglect; /* formerly reserved, slice 22 */
    TupleSlot slot;
    short innerOffset[4];
    signed char fine[4];
    unsigned char innerHide,innerMode,cut;
    signed char trem; /* Positive single, negative alternating pair start. */
    short tremDelta[4]; /* left and right endpoint XY in local 1/40 sp */
    GraceEdit small[MAX_GRACE]; /* appended in slice 19 */
    /* Slice 21. Zero means inherit. Each sign uses two bits. */
    unsigned signVisibility;
    signed char beamEdge,beamReach;
    unsigned char beamHidden,graceBeamHidden;
    unsigned char exempt,graceExempt,beamExempt,tupletHidden;
    unsigned char stemOverride,weightOverride,restClearance,tupleExempt;
    unsigned short partVisibility,signExempt;
    /* Slice 23. Uniform events use cross, split chords use relative offsets. */
    signed char display[MAXNOTES];
    /* Slice 24. Dot group X in local 1/40 sp. Zero indexes the
       measured event, remaining entries follow grace attack order. */
    short dotX[1+MAX_GRACE];
} Event;
typedef struct {
    /* A pair of short rows (including both end sentinels) can instead
       store one long row. Inactive rows are never written. */
    Event storage[STAVES/2][LIMIT+2];
    Event *notes[STAVES];
    int staff,t,pitch,chord,rest,aligned,preview;
    WCHAR pendingSign;int dots;
} Score;
static Score s,draft;
static int tickLimit(const SystemSpec *c){return c->count>STAVES/2?LIMIT/2:LIMIT;}
static void bindRows(Score *p){
    for(int a=0;a<STAVES/2;a++){
        p->notes[a]=p->storage[a];
        p->notes[a+STAVES/2]=p->storage[a]+LIMIT/2+1;
    }
}
static void copyScore(Score *dst,const Score *src){
    CopyMemory(dst,src,sizeof *dst);
    bindRows(dst);
}
static int focusGrace,focusStaff,focusTick,anchorGrace;
static int graceAt(void){
    return focusStaff==s.staff&&focusTick==s.t&&focusGrace<=s.notes[s.staff][s.t].countGrace?focusGrace:0;
}
static void focusAt(int g){
    focusStaff=s.staff;focusTick=s.t;focusGrace=g;
    if(g)s.pitch=s.notes[s.staff][s.t].grace[g-1].pitch;
}
static int graceOwner(const Event *e,int j){
    for(int i=0;i<=j;i++)if(e->small[i].end&&e->small[i].end>=j)return i;
    return -1;
}
static int graceUp(const Event *e,int j){
    int owner=graceOwner(e,j);
    return e->small[owner<0?j:owner].stem!=2;
}
static int voice(int a);
static int graceCross(int a,const Event *e,int i){
    if(!s.preview||i<0||i>=e->countGrace)return 0;
    int owner=graceOwner(e,i);
    if(owner<0)return 0;
    for(int j=owner;j<=e->small[owner].end;j++){
        int d=e->small[j].cross,b=a+d;
        if(d&&b>=0&&b<cfg.count)return d;
    }
    return 0;
}
static void syncGrace(void){
    Event *e=&s.notes[s.staff][s.t];
    if(s.preview){
        Event *d=&draft.notes[s.staff][s.t];
        d->countGrace=e->countGrace;d->graceNeglect=e->graceNeglect;
        CopyMemory(d->grace,e->grace,sizeof e->grace);
        CopyMemory(d->small,e->small,sizeof e->small);
        CopyMemory(d->dotX+1,e->dotX+1,MAX_GRACE*sizeof(short));
    }else s.aligned=0;
}
static void deleteGrace(int j);
static int editGraceKey(int k,int shift);
#include "staff_offsets.h"
static int voice(int a){return cfg.pair[a]?1:a&&cfg.pair[a-1]?-1:0;}
static int merged(int a){return s.preview&&setup!=NEW_SYSTEM&&voice(a)<0;}
static int restY(int a,const Event *e){return 5*e->restSteps-voice(a)*30;}
static int stemUp(int a,Event *e,int automatic){
    return e->stem?e->stem>0:voice(a)?voice(a)>0:automatic;
}
static int sliceIndex,sliceCount=1,appending,extensions;
static int appendSlice(void);
static void clearSlices(void);
static int goSlice(int index);
static int projectCommand(HWND win,const char *v);
static int tupletN,tupletD;
static int written(Event *e){return e->written?e->written:e->dur;}
static int tupletTime(int i,int d,int n,int m){return MulDiv(i*d,m,n);}
static int memberDelta(const Event *e,int i){return e->cross?e->cross:e->display[i];}
static int movedEvent(const Event *e){
    if(e->cross)return 1;
    for(int i=0;i<e->n;i++)if(e->display[i])return 1;
    return 0;
}
static int displayStaff(int a,int d){
    int b=a+d;
    if(!s.preview||b<0||b>=cfg.count)b=a;
    return b-merged(b);
}
static int memberStaff(int a,const Event *e,int j){return displayStaff(a,memberDelta(e,j));}
/* The two sources of a voice pair share one physical staff. Compare
   the final destination so split chords, ties and sign extents agree. */
static int chordShift(int a,Event *e,int i,int up){
    int step=up?-1:1,p=e->p[i],count=0;
    for(;;){
        int found=0;p+=step;
        for(int j=0;j<e->n;j++)if(e->p[j]==p&&memberStaff(a,e,i)==memberStaff(a,e,j)){found=1;break;}
        if(!found)break;
        count++;
    }
    return count%2?(up?1:-1):0;
}
static int editGrace;
static int editA=-1,editT,editSide,editL,editR;
enum { TUP_FLIP=4 };
static int tupleStaff=-1,tupleTick,tupleInner,tuplePart,tupleDrag;
static void clearEdits(void){tupleStaff=-1;editA=-1;tupletN=tupletD=0;}
static int anchor=-1,selecting,spanEdge,stemMode;
static int clefAt(int a,int t){
    if(merged(a))a--;
    if(setup!=NEW_SYSTEM)for(int i=t;i>=0;i--)
        if(s.notes[a][i].clef)return s.notes[a][i].clef-1;
    return cfg.bass[a];
}
static int pitchCenter(int a,int t){return clefs[clefAt(a,t)].center;}
typedef struct {Event event;Signature sig;int courtesyClef,sigIndex,atStaff,atTime,staff,t,pitch,chord,rest,aligned;} Change;
static Change history[64];
static void *batchHistory[64];
static void swapBatch(int slot);
static void freeBatch(int slot){
    if(batchHistory[slot])GlobalFree(batchHistory[slot]);
    batchHistory[slot]=NULL;
}
static int past,future,head;
static DWORD dotTime,signTime;
static int dotStaff=-1,dotOnset;
static int dotA=-1; /* Engrave dot selection, separate from entry timing. */
enum {UNDO_EDIT=800,REDO_EDIT};
static void selectSign(int keyCode,DWORD now){
    WCHAR sign=keyCode=='0'?0xe261:keyCode==VK_OEM_MINUS?0xe260:0xe262;
    if(sign!=0xe261&&s.pendingSign==sign&&now-signTime<=GetDoubleClickTime())
        sign=sign==0xe260?0xe264:0xe263;
    s.pendingSign=sign;s.rest=0;signTime=now;
}
static const char *notice;
static int center(int a){return pitchCenter(a,a==s.staff?s.t:0);}
static int tail(int a){
    if(setup==NEW_SYSTEM)return 0;
    for(int i=endOf(a)-1;i>=0;i--)if(s.notes[a][i].dur||s.notes[a][i].countGrace)return i+s.notes[a][i].dur;
    return 0;
}
static void resetMarks(void);
static int deleting(int a,int t,int pitch);
static void reset(void){
    for(int i=0;i<64;i++)freeBatch(i);
    columnMode=columnDrag=columnPart=0;
    staffEdits.count=staffFrozen.count=0;dropStaffChoice();
    focusGrace=anchorGrace=graceMode=cueMode=0;resetMarks();ZeroMemory(&s,sizeof s);bindRows(&s);bindRows(&draft);
    clearEdits();anchor=dotStaff=dotA=-1;selecting=spanEdge=stemMode=0;s.pitch=center(0);
    past=future=0;scrollY=0;follow=1;
    notice="Ready   /   Enter a pitch, then a duration";
}
static void capture(Change *u,int a,int t){
    u->courtesyClef=cfg.next[a].clef;u->sigIndex=-1;u->atStaff=a;u->atTime=t;
    u->staff=s.staff;u->t=s.t;u->pitch=s.pitch;u->chord=s.chord;
    u->rest=s.rest;u->aligned=s.aligned;u->event=s.notes[a][t];
}
static void saveAt(int a,int t){
    freeBatch(head);capture(&history[head],a,t);
    head=(head+1)%64;future=0;
    if(past<64)past++;
}
static void save(void){saveAt(s.staff,s.t);}
static void restore(int redo){
    if(redo?!future:!past){notice=redo?"Nothing to redo":"Nothing to undo";return;}
    if(!redo)head=(head+63)%64;
    Change u=history[head];
    capture(&history[head],u.atStaff,u.atTime);
    if(batchHistory[head])swapBatch(head);
    else if(u.sigIndex==-2){
        history[head].sigIndex=-2;
        cfg.next[u.atStaff].clef=u.courtesyClef;
    }else if(u.sigIndex>=0){
        Change *other=&history[head];
        other->sigIndex=u.sigIndex;other->sig=cfg.change[u.atStaff][u.sigIndex];
        cfg.change[u.atStaff][u.sigIndex]=u.sig;
    }else s.notes[u.atStaff][u.atTime]=u.event;
    s.staff=u.staff;s.t=u.t;s.pitch=u.pitch;focusGrace=anchorGrace=0;anchor=-1;selecting=0;s.chord=u.chord;
    s.rest=u.rest;s.aligned=u.aligned;s.pendingSign=0;s.dots=0;follow=1;
    if(redo){head=(head+1)%64;past++;future--;}
    else{past--;future++;}
    notice=redo?"Redo":"Undo";
}
static int capacity(int a,int t){
    if(t>=endOf(a))return 0;
    int end=barStart(&cfg,a,barAt(&cfg,a,t)+1);
    for(int i=t+1;i<end;i++)if(s.notes[a][i].dur||s.notes[a][i].countGrace)return i-t;
    return end-t;
}
static int previous(int a,int t){
    while(t>0)if(s.notes[a][--t].dur)return t;
    return -1;
}
/* Compare rhythmic ticks, independent of engraving offsets. A rest
   has an onset, but the append position after the last event does not. */
static int nearestOnset(int a,int t){
    int end=endOf(a);
    if(t<end&&s.notes[a][t].dur)return t;
    int left=previous(a,min(t,end));
    for(int right=t+1;right<end;right++){
        if(left>=0&&right-t>=t-left)return left;
        if(s.notes[a][right].dur)return right;
    }
    return left<0?0:left;
}
static int wholeBar(int a,int t){
    if(t>=endOf(a)||barStart(&cfg,a,barAt(&cfg,a,t))!=t)return 0;
    int end=barStart(&cfg,a,barAt(&cfg,a,t)+1);
    for(int i=t;i<end;i++){
        Event *e=&s.notes[a][i];
        if(e->dur||e->countGrace||(i!=t&&e->clef))return 0;
    }
    return end-t;
}
static void barRest(void){
    int a=s.staff,t=s.t,len=wholeBar(a,t);
    if(!len){notice="Choose the beginning of an empty bar.";return;}
    save();
    Event *e=&s.notes[a][t];
    e->barRest=1;e->dur=len;e->written=WHOLE;e->hidden=s.rest==2;
    s.t+=len;s.chord=s.rest=s.pendingSign=s.dots=s.aligned=graceMode=tupletN=tupletD=0;
    notice="Centered bar rest";
}
static void captureSpacing(void);
#include "tuplet.h"
static void dot(DWORD now){
    int a=s.staff,t=s.chord&&s.notes[a][s.t].dur?s.t:previous(a,s.t);
    if(t<0){notice="Enter a duration first.";return;}
    Event *e=&s.notes[a][t];
    if(e->barRest){notice="Bar rests follow the meter.";return;}
    if(e->actual&&!e->slot.unit){notice="Use equal values inside a legacy tuplet.";return;}
    if(t!=s.t&&t+e->dur!=s.t){notice="Point just after the event.";return;}
    if(e->dots>=4||(e->dots&&(dotStaff!=a||dotOnset!=t||now-dotTime>GetDoubleClickTime())))return;
    int dots=e->dots+1,length=e->dur+e->dur/((1<<dots)-1)/2;
    if(e->slot.unit){
        int added=e->written/((1<<dots)-1)/2;
        Event first=*e;first.dots=dots;
        if(!added||!reshapeTuple(a,t,first,e->written+added,0,0,0)){notice="No room for this dot in the tuplet.";return;}
        if(!s.chord)s.t=t+e->dur;
        dotTime=now;dotStaff=a;dotOnset=t;return;
    }
    if(length>capacity(a,t)){notice="Not enough room for a dot.";return;}
    saveAt(a,t);e->dots=dots;e->dur=e->written=length;
    if(!s.chord)s.t=t+length;
    s.aligned=0;dotTime=now;dotStaff=a;dotOnset=t;
}
static int removeChange(int a,int t){
    Event *e=&s.notes[a][t];
    if(e->clef){save();e->clef=0;s.pitch=center(a);s.aligned=0;notice="Clef removed";return 1;}
    int b=barAt(&cfg,a,t);
    if(t!=barStart(&cfg,a,b))return 0;
    Signature *q=&cfg.change[a][b];
    int keyHere=b?q->key:initialKey(a)&&!(q->hidden&2);
    if(!keyHere&&((b&&!q->num)||(q->hidden&1)))return 0;
    if(keyHere&&b&&voice(a)){notice="Use KSC on both voices in Setup.";return 1;}
    save();Change *u=history+((head+63)%64);u->sigIndex=b;u->sig=*q;
    if(keyHere){if(b)q->key=0;else q->hidden|=2;notice="Key signature removed";}
    else{q->hidden|=1;notice="Time signature hidden. Meter retained.";}
    s.aligned=0;return 1;
}
static void put(int d,int repeat){
    dotStaff=-1;
    int a=s.staff,t=s.t,prev=previous(a,t);
    Event *e=&s.notes[a][t],*prior=prev<0?NULL:&s.notes[a][prev];
    if(graceMode){
        focusGrace=0;
        if(t>=endOf(a)||repeat||s.rest||e->countGrace>=MAX_GRACE){
            notice="Choose an onset and enter up to eight pitched grace notes.";return;
        }
        int level=0;for(int v=d;v<WHOLE;v*=2)level++;
        if(graceMode==2&&!level){notice="A slashed grace needs a stem.";return;}
        save();
        e->small[e->countGrace]=(GraceEdit){0};e->dotX[e->countGrace+1]=0;
        e->grace[e->countGrace++]=(Grace){s.pitch,level,s.pendingSign?s.pendingSign-0xe260+1:0,graceMode==2,cueMode};
        s.pendingSign=s.aligned=0;notice="Grace added    Esc returns to measured entry";return;
    }
    if(repeat){
        if(!prior||s.chord){notice="Finish a chord or enter a note first";return;}
        if(prior->barRest){s.rest=prior->hidden?2:1;barRest();return;}
        d=written(prior);
    }else if(e->n&&s.chord&&e->dots&&d*(2*(1<<e->dots)-1)/(1<<e->dots)==written(e))s.dots=e->dots;
    int nominal=repeat?d:d*(2*(1<<s.dots)-1)/(1<<s.dots);
    if(e->slot.unit){
        Event first=*e;
        if(!e->slot.vacant&&(!e->n||!s.chord||s.rest||repeat||nominal!=e->written)){
            notice="Delete the entered event first, or add a chord member of the same duration.";return;
        }
        if(repeat){
            first.n=prior->n;first.dots=prior->dots;first.hidden=prior->hidden;first.cue=prior->cue;
            CopyMemory(first.p,prior->p,sizeof first.p);CopyMemory(first.accidental,prior->accidental,sizeof first.accidental);
        }else{
            if(!s.rest){
                int j=0;while(j<first.n&&first.p[j]!=s.pitch)j++;
                if(j>=MAXNOTES){notice="Eight notes per chord.";return;}
                if(j==first.n)first.n++;
                first.p[j]=s.pitch;first.accidental[j]=s.pendingSign;
            }
            first.dots=s.dots;first.hidden=s.rest==2;first.cue=cueMode;
        }
        first.slot.vacant=0;first.stem=stemMode;
        if(!reshapeTuple(a,t,first,nominal,0,0,0)){notice="Duration exceeds unused tuplet space.";return;}
        tupletN=tupletD=s.pendingSign=s.rest=s.dots=0;
        if(!s.chord)s.t+=e->dur;
        return;
    }
    int length=nominal,n=tupletN,m=tupletD,index=0;
    if(e->actual){n=e->actual;m=e->normal;index=e->index;}
    else if(prior&&!prior->slot.unit&&prev+prior->dur==t&&prior->index+1<prior->actual){
        n=prior->actual;m=prior->normal;index=prior->index+1;
    }
    if(n){
        if((index&&prior&&written(prior)!=nominal)||(e->actual&&written(e)!=nominal)){
            notice="Use equal values inside a tuplet.";return;
        }
        if(!index&&!e->actual&&nominal*m>capacity(a,t)){
            notice="Not enough space for the tuplet.";return;
        }
        length=tupletTime(index+1,nominal,n,m)-tupletTime(index,nominal,n,m);
    }
    if(!length||length>capacity(a,t)){notice="Duration exceeds the available space.";return;}
    if(e->dur&&!(e->actual&&!e->n)&&(!s.chord||!e->n||s.rest)){notice="Occupied   /   Delete first or use Tab for a chord";return;}
    int j=0;
    while(j<e->n&&e->p[j]!=s.pitch)j++;
    if(!repeat&&!s.rest&&j>=MAXNOTES){notice="Eight notes per chord.";return;}
    save();
    if(repeat){
        Event target=*e;int clef=e->clef;*e=*prior;
        ZeroMemory(&e->slot,sizeof e->slot);
        e->dotX[0]=0;CopyMemory(e->dotX+1,target.dotX+1,MAX_GRACE*sizeof(short));
        e->countGrace=target.countGrace;CopyMemory(e->grace,target.grace,sizeof e->grace);CopyMemory(e->small,target.small,sizeof e->small);e->signVisibility=(e->signVisibility&65535u)|(target.signVisibility&0xffff0000u);e->graceNeglect=target.graceNeglect;e->graceExempt=target.graceExempt;e->graceBeamHidden=target.graceBeamHidden;e->clef=clef;e->beamEdge=e->beamHidden=e->beamEnd=0;e->adjustL=e->adjustR=0;ZeroMemory(e->signX,sizeof e->signX);
    }else if(!s.rest){
        if(j==e->n)e->n++;
        e->p[j]=s.pitch;e->accidental[j]=s.pendingSign;e->signX[j]=0;
    }
    if(!repeat&&!e->dur)e->cue=cueMode;
    e->actual=n;e->normal=m;e->index=index;e->written=nominal;e->dur=length;
    if(!repeat){e->hidden=s.rest==2;e->restSteps=0;e->dots=s.dots;e->stem=stemMode;}
    tupletN=tupletD=s.pendingSign=s.rest=s.dots=s.aligned=0;
    if(!s.chord)s.t+=length;
}
static void eraseEvent(Event *e){
    e->graceNeglect=e->countGrace=e->cue=e->hidden=e->stemY=e->restSteps=0;
    if(e->actual){
        if(e->slot.unit)e->slot.vacant=1;
        e->n=0;e->beamEnd=0;
        ZeroMemory(&e->signVisibility,sizeof(Event)-FIELD_OFFSET(Event,signVisibility));
        ZeroMemory(e->accidental,sizeof e->accidental);ZeroMemory(e->signX,sizeof e->signX);
    }else{int clef=e->clef;ZeroMemory(e,sizeof *e);e->clef=clef;}
}
static void moveMember(int delta){
    Event *e=&s.notes[s.staff][s.t];
    int target=s.pitch+delta;
    if(graceAt()){
        if(target>=0&&target<=MAXPITCH&&saveBatch(s.staff)){
            e->grace[graceAt()-1].pitch=s.pitch=target;syncGrace();
        }
        return;
    }
    if(target<0||target>MAXPITCH)return;
    for(int j=0;j<e->n;j++)if(e->p[j]==target)return;
    for(int j=0;j<e->n;j++)if(e->p[j]==s.pitch){
        save();e->p[j]=s.pitch=target;s.aligned=0;return;
    }
    notice="Point at a chord member first.";
}
static void fillPreview(int space){
    graceMode=cueMode=0;
    if(!assembly)copyScore(&draft,&s);
    for(int a=0;a<cfg.count;a++)for(int t=0;t<endOf(a);){
        Event *e=&s.notes[a][t];
        if(!e->dur){
            int p=previous(a,t);
            Event *q=p<0?NULL:&s.notes[a][p];
            if(q&&!q->slot.unit&&q->actual>q->index+1&&p+q->dur==t){
                int j=q->index+1;
                int len=tupletTime(j+1,q->written,q->actual,q->normal)-tupletTime(j,q->written,q->actual,q->normal);
                if(len<=capacity(a,t)){
                    e->dur=len;e->actual=q->actual;e->normal=q->normal;e->index=j;
                    e->written=q->written;e->dots=q->dots;t+=len;continue;
                }
            }
            int full=wholeBar(a,t);
            if(full){e->barRest=1;e->written=WHOLE;e->dur=full;t+=full;continue;}
            int d=WHOLE;
            int offset=t-barStart(&cfg,a,barAt(&cfg,a,t));
            while(d>capacity(a,t)||offset%d)d/=2;
            e->dur=d;
        }
        t+=e->dur;
    }
    s.preview=s.aligned=1;if(space)captureSpacing();
    notice="Rests filled   /   Lineup + Justify   /   F3 returns to Input";
}
static void preview(void){fillPreview(1);}
#include "spans.h"
static void key(int k,int shift){
    if(k==VK_ESCAPE){graceMode=cueMode=0;}
    if(k==VK_ESCAPE)tupletN=tupletD=0;
    if(k!=VK_OEM_PERIOD&&k!=VK_DECIMAL)dotStaff=-1;
    if(!s.preview&&spanKey(k,shift))return;
    if(graceAt()&&!graceMode&&editGraceKey(k,shift))return;
    if(k==VK_ESCAPE||k==VK_F3||(shift&&(k==VK_UP||k==VK_DOWN)))focusGrace=0;
    int a=s.staff,t=s.t;
    Event *e=&s.notes[a][t];
    notice="";
    if(s.preview){
        if(k==VK_SPACE){s.aligned=1;captureSpacing();notice="Respaced with current offsets";return;}
        if(k==VK_ESCAPE){cancelSpan();notice="Engrave    F3 for Input";return;}
        if(k==VK_F3){
            /* Return to the edited source attack, not the old input caret.
               Pending entry modifiers belong only to their original slot. */
            columnMode=columnDrag=0;
            int pitch=s.pitch;dropStaffChoice();copyScore(&s,&draft);
            if(a!=s.staff||t!=s.t)s.chord=s.rest=s.pendingSign=s.dots=0;
            s.staff=a;s.t=t;s.pitch=pitch;
        }
        return;
    }
    if(k==UNDO_EDIT||k==REDO_EDIT){restore(k==REDO_EDIT);return;}
    if(graceMode&&(k==VK_BACK||k==VK_DELETE)){
        if(e->countGrace)deleteGrace(e->countGrace-1);
        else notice="No grace notes here.";
        return;
    }
    if(graceMode&&(k==VK_OEM_PERIOD||k==VK_DECIMAL)&&e->countGrace){
        save();GraceEdit *q=e->small+e->countGrace-1;q->dots=(q->dots+1)%5;if(!q->dots)e->dotX[e->countGrace]=0;s.aligned=0;return;
    }
    if(graceMode&&(k==VK_TAB||k=='R'||k==VK_OEM_PERIOD||k==VK_DECIMAL)){notice="Esc ends grace entry.";return;}
    if(k==VK_OEM_PERIOD||k==VK_DECIMAL){dot(GetTickCount());return;}
    if(k==VK_ESCAPE||k==VK_LEFT||k==VK_RIGHT||k==VK_DELETE||k==VK_BACK||
       (shift&&(k==VK_UP||k==VK_DOWN)))s.dots=0;
    if(k=='0'||k==VK_OEM_MINUS||k==VK_OEM_PLUS){
        selectSign(k,GetTickCount());return;
    }
    if(k==VK_ESCAPE||k==VK_BACK||k==VK_LEFT||k==VK_RIGHT||k==VK_DELETE||
       k=='R'||(shift&&(k==VK_UP||k==VK_DOWN)))s.pendingSign=0;
    if(k==VK_F3){preview();return;}
    if(k==VK_SPACE){s.aligned=1;notice="Space   /   Lineup + Justify";return;}
    if(k==VK_BACK){
        if(removeChange(a,t))return;
        int p=previous(a,t);
        if(p>=0){
            if(!deleting(a,p,-1))return;eraseEvent(&s.notes[a][p]);
            s.t=p;s.chord=s.rest=s.aligned=0;
        }
        return;
    }
    if(k==VK_RETURN&&s.chord&&e->n){put(written(e)*(1<<e->dots)/(2*(1<<e->dots)-1),0);return;}
    if(k==VK_TAB){
        if(s.chord)s.t+=e->dur;
        s.chord=!s.chord;s.rest=0;
    }else if(shift&&(k==VK_UP||k==VK_DOWN)){
        int dest=a+(k==VK_DOWN?1:-1);
        if(dest<0||dest>=cfg.count)return;
        follow=1;s.staff=dest;
        s.t=nearestOnset(dest,t);
        s.pitch=center(s.staff);s.chord=s.rest=0;
    }else if(k==VK_DELETE&&e->dur){
        if(shift){
            for(int i=0;i<e->n;i++)if(e->p[i]==s.pitch&&e->n>1){
                if(!deleting(a,t,s.pitch))return;e->p[i]=e->p[--e->n];e->display[i]=e->display[e->n];e->display[e->n]=0;e->accidental[i]=e->accidental[e->n];e->signX[i]=e->signX[e->n];e->signX[e->n]=0;
                unsigned vis=(e->signVisibility>>(2*e->n))&3;
                e->signExempt=(e->signExempt&~((1<<i)|(1<<e->n)))|(((e->signExempt>>e->n)&1)<<i);
                e->signVisibility=(e->signVisibility&~((3u<<(2*i))|(3u<<(2*e->n))))|(vis<<(2*i));s.aligned=0;return;
            }
            notice="Point at a member of a chord";
        }else{if(!deleting(a,t,-1))return;eraseEvent(e);s.aligned=0;}
    }else if(k=='R'&&shift)put(0,1);
    else if(k=='R'){s.rest=!s.rest;if(s.rest)s.pitch=center(a);}
    else if(k>='1'&&k<='8')put(16<<(k-'1'),0);
    else{
        if(k>='A'&&k<='G'){
            s.pitch+=((k-'A'+5-s.pitch+773)%7)-3;
            if(s.pitch<0)s.pitch+=7;
            if(s.pitch>MAXPITCH)s.pitch-=7;
        }
        else if(k==VK_UP)s.pitch++;
        else if(k==VK_DOWN)s.pitch--;
        else if(k==VK_OEM_4)s.pitch-=7;
        else if(k==VK_OEM_6)s.pitch+=7;
        else return;
        s.pitch=max(0,min(MAXPITCH,s.pitch));s.rest=0;follow=1;
    }
}






