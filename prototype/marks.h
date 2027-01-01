#define MAXMARK 512
enum {SLUR=1,FLAT,TIE,ART,DYNAMIC,WORDS,ORNAMENT,CRESC,DIMIN,ARP,GLI,POR,LIN,SPACER,STAFFLABEL,TAPE,STIMME};
enum {HAUPT=0xe860,NEBEN=0xe861,STIMME_END=0xe863};
enum {SOLID,DASHED,DOTTED,WAVY,TRILL_LINE};
typedef struct {int pattern,dash,gap,startHook,endHook;} LineStyle;
static int linear(int kind){return kind>=ARP&&kind<=LIN;}
static LineStyle lineDefaults(int kind){return (LineStyle){kind==GLI||kind==ARP?WAVY:SOLID,30,16,0,0};}
static int validLine(LineStyle q){
    return (unsigned)q.pattern<=TRILL_LINE&&q.dash>=2&&q.dash<=800&&q.gap>=2&&q.gap<=800&&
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
           (unsigned)t->center>3||!t->rich.count||!validRich(&t->rich))return 0;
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
    unsigned short startGrace,endGrace;
    unsigned lineFlags; /* Appended in slice 20. Zero keeps automatic fitting on. */
    unsigned exempt,targets,inherit,inkId;
    /* Per-tape exceptions to category choices. A key names a concrete item. */
    unsigned exceptions[64];
} Mark;
static int stimmePair(const Mark *m){
    return m->kind==STIMME&&(m->t!=m->end||m->startGrace!=m->endGrace);
}
enum { MASK_STAFF=1,MASK_BAR=2,MASK_SIGNATURE=4,MASK_NOTE=8,MASK_REST=16,MASK_SIGN=32,
    MASK_BEAM=64,MASK_TUPLET=128,MASK_CURVE=256,MASK_LINE=512,MASK_SYMBOL=1024,MASK_TEXT=2048,MASK_ALL=4095 };
static int markMask(int k){
    return k<=TIE?MASK_CURVE:k==WORDS||k==DYNAMIC||k==STAFFLABEL?MASK_TEXT:
        linear(k)||k==CRESC||k==DIMIN?MASK_LINE:MASK_SYMBOL;
}
enum {OTTAVA=1,DASH_HOOKS=2,FIXED_GAP=4};
static int ottava(const Mark *m){return m->kind==LIN&&(m->lineFlags&OTTAVA);}
/* Inheritance flags stay clear for legacy projects, retaining their explicit values. */
enum { AUTO_FIRST=1,AUTO_SECOND=2 };
static LineStyle resolvedLine(const Mark *m){
    LineStyle q=m->line;
    if(m->inherit&AUTO_FIRST)q.dash=MulDiv(ottava(m)?ottDash:defaultDash,40,100);
    if(m->inherit&AUTO_SECOND)q.gap=MulDiv(ottava(m)?ottSpace:defaultSpace,40,100);
    return q;
}
static POINT tapeSize(const Mark *m){
    POINT p=m->delta[1];if(m->inherit&AUTO_FIRST)p.x=4*tapeWidth;
    if(m->inherit&AUTO_SECOND)p.y=4*tapeHeight;return p;
}
static const char *octaveLabels[]={"8va","8ba","8vb","15ma","15ba","15mb","22ma","22ba","22mb","8","15","22"};
static int octaveIndex(const char *v){
    for(unsigned j=0;j<sizeof octaveLabels/sizeof *octaveLabels;j++)
        if(!lstrcmpiA(v,octaveLabels[j]))return (int)j;
    return -1;
}
static int octaveSide;
static void setOctave(Mark *m,int side){
    m->lineFlags|=OTTAVA;m->side=side;
    m->line=(LineStyle){DASHED,40,20,0,-side*40};
}
#define OLD_MARK_SIZE ((unsigned)FIELD_OFFSET(Mark,rich))
static int wedge(int kind){return kind==CRESC||kind==DIMIN;}
static Mark marks[MAXMARK];
static int nmarks,selected=-1,handle,markDrag,rangeKind,rangePitch,noteFocus;
static unsigned newInkId(void){
    unsigned m=0;
    for(int i=0;i<nmarks;i++){
        m=max(m,marks[i].inkId);
        if(marks[i].kind==TAPE)for(int j=0;j<64&&marks[i].exceptions[j];j++){
            unsigned key=marks[i].exceptions[j];
            if(key&0x8000000u)m=max(m,key&0x7ffffffu);
        }
    }
    return m+1;
}
static BYTE marked[MAXMARK];
static void clearMarked(void){ZeroMemory(marked,sizeof marked);}
static int markedCount(void){
    if(selected<0||!marked[selected])return selected>=0;
    int n=0;for(int i=0;i<nmarks;i++)n+=marked[i]!=0;return n;
}
static int isMarked(int i){return selected>=0&&(selected==i||(marked[selected]&&marked[i]));}

static int arpInset(int a,Event *e){
    int cols[MAXNOTES],n=signColumns(a,e,cols);
    int d=16+n*(10+style.normalGap);
    for(int i=0;i<e->n;i++)if(cols[i])d=max(d,16+cols[i]*(10+style.normalGap)-e->signX[i]/4);
    return d;
}
static int spacerAt(int a,int t){
    int width=0;
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;
        if(m->hidden!=NEGLECT&&m->kind==SPACER&&m->a==a&&m->t==t)width=max(width,m->code);
    }
    return width;
}
static void captureSpacing(void){
    staffFrozen=staffEdits;
    for(int a=0;a<cfg.count;a++)for(int t=0;t<endOf(a);t++){
        Event *e=&s.notes[a][t];
        Clearance *q=&manual[a][t];q->left=q->right=q->tuck=0;
        if(!e->dur||e->hidden==NEGLECT)continue;
        int left=0,right=0,cols[MAXNOTES],count=signColumns(a,e,cols),outer=0;
        for(int i=0;i<e->n;i++)if(cols[i]){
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
        if(m->hidden==NEGLECT||m->kind==TAPE||m->kind==SPACER||m->kind==STAFFLABEL||m->kind==DYNAMIC||m->kind==WORDS||m->kind<=TIE||wedge(m->kind)||m->kind==GLI||
           m->kind==POR||m->kind==LIN||m->kind==STIMME)continue;
        int t=m->t;
        Event *e=&s.notes[m->a][t];
        if(!e->dur)continue;
        int x=e->xOffset+m->delta[0].x;
        if(m->kind==ARP){
            int cols[MAXNOTES];
            int reach=arpInset(m->a,e)-signColumns(m->a,e,cols)*(10+style.normalGap)-2;
            x+=m->side*4*reach;
        }
        Clearance *q=&manual[m->a][t];
        q->left=max(q->left,(-x+3)/4);q->right=max(q->right,(x+3)/4);
    }
}
static void resetMarks(void){
    clearMembers();
    nmarks=markDrag=rangeKind=noteFocus=0;selected=-1;clearMarked();
}
static int wholeGrip(int kind){return kind<=TIE?5:0;}
static void selectMark(int i){
    dotA=-1;dropStaffChoice();
    if(i>=0)focusGrace=0;
    clearMarked();if(i>=0)marked[i]=1;selected=i;handle=i>=0?wholeGrip(marks[i].kind):0;editA=-1;noteFocus=0;cancelSpan();
    if(i>=0){notice=s.preview?"Mark selected    Del removes    Tab handles    Arrows move    X flips    Esc deselects":"Mark selected    Del removes    F4 to adjust in Engrave";}
}

/* Use staff positions throughout a beam, even when a clef changes. */
static int groupStemsUp(int a,int t){
    Event *e=&s.notes[a][t];
    int last=e->beamEnd?e->beamEnd:t,hi=-100,lo=100;
    for(int i=t;i<=last;i++)for(int j=0;j<s.notes[a][i].n;j++){
        int p=s.notes[a][i].p[j]-pitchCenter(memberStaff(a,&s.notes[a][i],j),i);hi=max(hi,p);lo=min(lo,p);
    }
    return stemUp(a,e,hi+lo<0);
}
static int stemPointsUp(int a,int t){
    int owner=beamOwner(a,t);
    if(s.preview&&owner>=0){
        int top,bottom;
        if(betweenStaves(a,owner,&top,&bottom))
            return memberStaff(a,&s.notes[a][t],0)==bottom;
    }
    if(owner<0&&t&&!s.notes[a][t].stem){
        int p=previous(a,t);
        if(p>=0&&s.notes[a][p].trem<0&&p+s.notes[a][p].dur==t&&tremPair(a,p))
            return groupStemsUp(a,p);
    }
    return groupStemsUp(a,owner>=0?owner:t);
}
static int byTime(int k){
    return k==TAPE||k==DYNAMIC||k==WORDS||k==CRESC||k==DIMIN||k==LIN||k==GLI||k==POR;
}
static int pinnedOnset(int a,int t){
    for(int i=0;i<nmarks;i++)if(marks[i].a==a&&!byTime(marks[i].kind)&&
        (marks[i].t==t||marks[i].end==t))return 1;
    return 0;
}
#include "batch.h"
/* Project an unmetered endpoint onto the same pitch/mark operations.
   The returned value is temporary and cannot advance the score. */
static Event *endpoint(int a,int t,int g,Event *out){
    Event *e=&s.notes[a][t];
    if(!g)return e;
    ZeroMemory(out,sizeof *out);
    if(g>e->countGrace)return out;
    Grace q=e->grace[g-1];
    out->n=1;out->p[0]=q.pitch;out->cue=q.cue;
    out->written=WHOLE>>q.level;out->stem=graceUp(e,g-1)?1:-1;
    if(q.sign)out->accidental[0]=0xe25f+q.sign;
    return out;
}
static int endpointUp(int a,int t,int g){
    return g&&g<=s.notes[a][t].countGrace?graceUp(&s.notes[a][t],g-1):stemPointsUp(a,t);
}
static void removeGraceAt(int j){
    int a=s.staff,t=s.t;
    Event *e=&s.notes[a][t];
    if(j<0||j>=e->countGrace)return;
    for(int i=nmarks-1;i>=0;i--){
        Mark *m=marks+i;if(m->a!=a)continue;
        if((m->t==t&&m->startGrace==j+1)||(m->end==t&&m->endGrace==j+1)){
            marks[i]=marks[--nmarks];continue;
        }
        if(m->t==t&&m->startGrace>j+1)m->startGrace--;
        if(m->end==t&&m->endGrace>j+1)m->endGrace--;
    }
    int owner=graceOwner(e,j);
    if(j&&e->small[j-1].trem<0)e->small[j-1].trem=0;
    if(owner==j&&e->small[j].end>j+1){
        e->small[j+1].end=e->small[j].end;e->small[j+1].stem=e->small[j].stem;
    }
    for(int i=j;i+1<e->countGrace;i++){
        e->grace[i]=e->grace[i+1];e->small[i]=e->small[i+1];e->dotX[i+1]=e->dotX[i+2];
    }
    unsigned mask=(1u<<j)-1,signMask=(1u<<(16+2*j))-1;
    unsigned signBits=(1u<<(8+j))-1;
    e->signExempt=(e->signExempt&signBits)|((e->signExempt>>1)&~signBits);
    e->signVisibility=(e->signVisibility&signMask)|((e->signVisibility>>2)&~signMask);
    e->graceNeglect=(e->graceNeglect&mask)|((e->graceNeglect>>1)&~mask);
    e->graceExempt=(e->graceExempt&mask)|((e->graceExempt>>1)&~mask);
    e->graceBeamHidden=(e->graceBeamHidden&mask)|((e->graceBeamHidden>>1)&~mask);
    e->dotX[e->countGrace]=0;e->small[--e->countGrace]=(GraceEdit){0};
    for(int i=0;i<e->countGrace;i++){
        GraceEdit *q=e->small+i;
        if(q->end&&q->end>=j)q->end=q->end>i+1?q->end-1:0;
        int group=graceOwner(e,i);if(group>=0&&group<i)continue;
        q->cut=0;
    }
    clearMarked();selected=-1;cancelSpan();focusAt(0);syncGrace();
}
static void deleteGrace(int j){
    int lo=j,hi=j;
    if(anchor>=0&&graceRange()){
        if(anchor!=s.t||!anchorGrace||!graceAt()){
            notice="Select notes within a single grace group.";return;
        }
        lo=min(anchorGrace,graceAt())-1;hi=max(anchorGrace,graceAt())-1;
    }
    if(!saveBatch(s.staff))return;
    for(int i=hi;i>=lo;i--)removeGraceAt(i);
}
static int editGraceKey(int k,int shift){
    int j=graceAt()-1;
    if(j<0)return 0;
    Event *e=&s.notes[s.staff][s.t];Grace *g=e->grace+j;
    if(k==VK_DELETE||k==VK_BACK){deleteGrace(j);return 1;}
    if(s.preview)return 0;
    if(k=='0'||k==VK_OEM_MINUS||k==VK_OEM_PLUS){
        if(saveBatch(s.staff)){
            selectSign(k,GetTickCount());g->sign=s.pendingSign-0xe25f;syncGrace();
        }
        return 1;
    }
    if(k>='1'&&k<='8'){
        int level='8'-k;
        if((level<3&&graceOwner(e,j)>=0)||(!level&&g->slash)){notice="Remove the beam or slash first.";return 1;}
        if(saveBatch(s.staff)){g->level=level;g->pitch=s.pitch;s.pendingSign=0;syncGrace();}
        return 1;
    }
    if(k==VK_OEM_PERIOD||k==VK_DECIMAL){
        if(saveBatch(s.staff)){e->small[j].dots=(e->small[j].dots+1)%5;if(!e->small[j].dots)e->dotX[j+1]=0;syncGrace();}
        return 1;
    }
    if(k==VK_TAB||k=='R'||k==VK_OEM_PERIOD||k==VK_DECIMAL||k==VK_RETURN)return 1;
    return 0;
}
static int deleting(int a,int t,int pitch){
    int saved=0;
    for(int i=nmarks-1;i>=0;i--){
        Mark *m=marks+i;
        if(m->a!=a||byTime(m->kind)||m->kind==STAFFLABEL||(m->t!=t&&m->end!=t))continue;
        if(pitch>=0&&(m->kind!=TIE||m->pitch!=pitch))continue;
        if(!saved&&!saveBatch(a))return 0;
        saved=1;marks[i]=marks[--nmarks];
    }
    if(saved){clearMarked();selected=-1;}else saveAt(a,t);
    return 1;
}
typedef struct {int tick;Event event;} ClipEvent;
static ClipEvent clipEvents[LIMIT+1];
static Mark clipMarks[MAXMARK];
static int clipEventCount,clipMarkCount,clipStaff,clipTick,clipLength;
static int clipOnset(int t){
    for(int j=0;j<clipEventCount;j++)if(clipEvents[j].tick==t&&clipEvents[j].event.dur)return 1;
    return 0;
}
static Event graceClip;
static void copySelection(void){
    if(selected<0&&graceRange()){
        int g=graceAt(),other=anchor<0?g:anchorGrace;
        if(!g||!other||(anchor>=0&&anchor!=s.t)){
            notice="Copy one grace group at a time.";return;
        }
        Event *e=&s.notes[s.staff][s.t];
        int first=min(g,other)-1,last=max(g,other)-1;
        graceClip=(Event){0};clipEventCount=clipMarkCount=clipLength=0;
        for(int i=first;i<=last;i++){
            GraceEdit q=e->small[i];
            if(q.end)q.end=q.end>last?0:q.end-first;
            if(i==first||graceOwner(e,i)<first)q.cut=0;
            if(i==last&&q.trem<0)q.trem=0;
            graceClip.signExempt|=((e->signExempt>>(8+i))&1)<<(8+i-first);
            graceClip.signVisibility|=((e->signVisibility>>(16+2*i))&3)<<(16+2*(i-first));
            graceClip.graceNeglect|=((e->graceNeglect>>i)&1)<<(i-first);
            graceClip.graceExempt|=((e->graceExempt>>i)&1)<<(i-first);
            graceClip.graceBeamHidden|=((e->graceBeamHidden>>i)&1)<<(i-first);
            graceClip.dotX[i-first+1]=e->dotX[i+1];graceClip.small[i-first]=q;graceClip.grace[i-first]=e->grace[i];graceClip.countGrace++;
        }
        for(int i=0;i<nmarks;i++){
            Mark m=marks[i];
            if(m.a!=s.staff||m.t!=s.t||m.end!=s.t||m.startGrace<=first||m.endGrace<=first||
                m.startGrace>last+1||m.endGrace>last+1)continue;
            m.startGrace-=first;m.endGrace-=first;clipMarks[clipMarkCount++]=m;
        }
        notice="Grace selection copied";return;
    }
    graceClip.countGrace=0;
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
            if(e->slot.unit){
                if(slotStart(t,e)<l||slotStop(t,e)>r+src->notes[a][r].dur){
                    notice="Select the whole outer tuplet.";return;
                }
                continue;
            }
            if(e->actual&&((e->index&&t-tupletTime(e->index,e->written,e->actual,e->normal)<l)||
                (e->index+1<e->actual&&t+tupletTime(e->actual-1,e->written,e->actual,e->normal)-tupletTime(e->index,e->written,e->actual,e->normal)>r))){
                notice="Select the complete tuplet before copying.";return;
            }
        }
    }
    clipEventCount=clipMarkCount=clipLength=0;clipStaff=a;clipTick=l;
    if(!hasMarks)for(int t=l;t<=r;t++){
        Event e=src->notes[a][t];if(!e.dur&&!e.clef&&!e.countGrace)continue;
        if(e.beamEnd||e.beamEdge){if(e.beamEnd>r){e.beamEdge=e.beamEnd=e.adjustL=e.adjustR=0;}else e.beamEnd-=l;}
        clipEvents[clipEventCount++]=(ClipEvent){t-l,e};
        clipLength=max(clipLength,t-l+max(1,e.dur));
    }
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;
        if(hasMarks?isMarked(i):m->a==a&&m->t>=l&&m->t<=r){
            if(!hasMarks&&m->kind==STAFFLABEL)continue;
            if(!hasMarks&&(m->edge||m->end>r||(!byTime(m->kind)&&(!clipOnset(m->t-l)||!clipOnset(m->end-l))))){skipped++;continue;}
            clipMarks[clipMarkCount++]=*m;
        }
    }
    notice=skipped?"Copied; incomplete spanning marks omitted":"Copied selection";
}
static int pasteAt(int a,int t){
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
            if((e->slot.unit&&slotStop(u,e)>end)||u+e->dur>end||(e->barRest&&(u!=barStart(&cfg,a,b)||u+e->dur!=end))){
                notice="Passage does not fit destination bar boundaries.";return 0;
            }
        }
    }
    for(int j=0;j<clipMarkCount;j++){
        Mark *m=clipMarks+j;int dest=a+m->a-clipStaff,l=t+m->t-clipTick,r=t+m->end-clipTick;
        if(m->kind==STAFFLABEL){if(dest<0||m->code+a-clipStaff>=cfg.count){notice="Staff label group does not fit.";return 0;}continue;}
        if(dest<0||dest>=cfg.count||l<0||r>=endOf(dest)){notice="Mark lies outside destination staff or system.";return 0;}
        if(byTime(m->kind))continue;
        if(clipEventCount&&dest==a){if(!clipOnset(l-t)||!clipOnset(r-t)){notice="Copied mark lacks an onset.";return 0;}}
        else if(!src->notes[dest][l].dur||!src->notes[dest][r].dur){notice="Paste marks onto corresponding written onsets.";return 0;}
        if(!clipEventCount&&(m->kind<=TIE||m->kind==ARP)&&(!src->notes[dest][l].n||!src->notes[dest][r].n)){
            notice="Choose pitched notes for these marks.";return 0;
        }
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
        if(e.beamEnd||e.beamEdge)e.beamEnd+=t;
        src->notes[a][t+c->tick]=e;
    }
    int first=nmarks;
    for(int j=0;j<clipMarkCount;j++){
        Mark m=clipMarks[j];m.a+=a-clipStaff;m.t+=t-clipTick;m.end+=t-clipTick;
        if(m.kind==STAFFLABEL){m.t=m.end=0;m.code+=a-clipStaff;}
        m.inkId=0;marks[nmarks++]=m;
    }
    clearMarked();selected=-1;cancelSpan();s.chord=s.rest=s.pendingSign=0;s.staff=a;
    if(clipEventCount){s.t=t+clipLength;s.aligned=0;}
    else{s.t=nearestOnset(a,t);selectMark(first);for(int i=first;i<nmarks;i++)marked[i]=1;}
    notice="Pasted   Ctrl+Z to undo";return 1;
}

static void flipObject(void){
    if(selected<0&&(editA<0||editGrace)&&graceCommand("FLP"))return;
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
static int nearPitch(Event *e,int up);
static int pasteSelection(void){
    if(graceClip.countGrace){
        if(s.preview||s.t>=endOf(s.staff)){notice="Choose an onset in Input.";return 0;}
        Event *e=&s.notes[s.staff][s.t];int offset=e->countGrace;
        if(offset+graceClip.countGrace>MAX_GRACE||nmarks+clipMarkCount>MAXMARK){
            notice="Not enough room at this onset.";return 0;
        }
        if(!saveBatch(s.staff))return 0;
        for(int i=0;i<graceClip.countGrace;i++){
            GraceEdit q=graceClip.small[i];
            if(q.end)q.end+=offset;
            e->signExempt|=((graceClip.signExempt>>(8+i))&1)<<(8+offset+i);
            e->signVisibility|=((graceClip.signVisibility>>(16+2*i))&3)<<(16+2*(offset+i));
            e->graceNeglect|=((graceClip.graceNeglect>>i)&1)<<(offset+i);
            e->graceExempt|=((graceClip.graceExempt>>i)&1)<<(offset+i);
            e->graceBeamHidden|=((graceClip.graceBeamHidden>>i)&1)<<(offset+i);
            e->dotX[offset+i+1]=graceClip.dotX[i+1];e->small[offset+i]=q;e->grace[offset+i]=graceClip.grace[i];
        }
        e->countGrace+=graceClip.countGrace;
        for(int i=0;i<clipMarkCount;i++){
            Mark m=clipMarks[i];m.a=s.staff;m.t=m.end=s.t;
            m.startGrace+=offset;m.endGrace+=offset;m.inkId=0;marks[nmarks++]=m;
        }
        cancelSpan();focusAt(offset+1);syncGrace();notice="Grace notes pasted";return 1;
    }
    return selected>=0?pasteAt(marks[selected].a,marks[selected].t):pasteAt(s.staff,s.t);
}
/* Preserve both endpoint heights, in staff steps. A zero code denotes
   an older pitch-relative line. The file record already has this field. */
static void freezeLineHeight(Mark *m){
    if((m->kind!=GLI&&m->kind!=POR)||m->code)return;
    int a=m->a,t=m->t,end=m->end;
    if(!s.notes[a][t].n||!s.notes[a][end].n)return;
    int u=pitchCenter(a,t)-nearPitch(&s.notes[a][t],m->side<0);
    int v=pitchCenter(a,end)-nearPitch(&s.notes[a][end],m->side<0);
    m->code=(u+256)*1024+v+256;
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
    if(linear(kind)){m->line=lineDefaults(kind);m->inherit=AUTO_FIRST|AUTO_SECOND;}
    freezeLineHeight(m);
    if(text)lstrcpynA(m->text,text,sizeof m->text);
    if(kind==LIN&&text&&(!lstrcmpiA(text,"tr")||!lstrcmpiA(text,"tr.")))m->line.pattern=TRILL_LINE;
    if(kind==LIN&&text&&octaveSide&&octaveIndex(text)>=0)setOctave(m,octaveSide);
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
        if(selectedMembers(a,r)&&!(selectedMembers(a,r)&(1u<<i)))continue;
        if(selectedMembers(a,l)){
            int chosen=0;
            for(int k=0;k<left->n;k++)if(left->p[k]==p&&(selectedMembers(a,l)&(1u<<k)))chosen=1;
            if(!chosen)continue;
        }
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
    if(graceRange()){
        int gl=graceFirst()?anchorGrace:graceAt(),gr=graceFirst()?graceAt():anchorGrace;
        Event left,right;
        Event *p=endpoint(a,l,gl,&left),*q=endpoint(a,r,gr,&right);
        if(!hasSpan()||!p->n||!q->n||!s.notes[a][l].dur){
            notice="Choose distinct pitched endpoints with a main onset.";return;
        }
        int pitch=gl?p->p[0]:q->p[0];
        if(rangeKind==TIE&&(!hasPitch(p,pitch)||!hasPitch(q,pitch))){
            notice="No matching pitches.";return;
        }
        if(!saveBatch(a))return;
        int old=nmarks;addMark(rangeKind,a,l,r,0,linear(rangeKind)?lineText:NULL);
        if(nmarks>old){
            Mark *m=marks+old;m->startGrace=gl;m->endGrace=gr;m->pitch=pitch;
            if(rangeKind<=TIE)m->side=voice(a)?-voice(a):endpointUp(a,l,gl)&&endpointUp(a,r,gr)?1:-1;
            selectMark(old);
        }
        return;
    }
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
    if(kind==TIE&&chordStaff==a&&!hasSpan()){
        int first=-1,last=-1;
        for(int t=0;t<endOf(a);t++)if(selectedMembers(a,t)){
            if(last>=0){notice="Select at most two chords for a tie.";return;}
            if(first<0)first=t;else last=t;
        }
        if(last>=0){anchor=first;s.t=last;}
    }
    if(graceRange()){
        rangeKind=kind;rangePitch=s.pitch;selected=editA=-1;selecting=2;noteFocus=1;
        if(hasSpan())finishRange();else{anchorHere();notice="Choose the other endpoint and press Enter.";}
        return;
    }
    if((kind==FLAT||kind==SLUR)&&anchor>=0&&anchor!=s.t){rangeKind=kind;selecting=2;finishRange();return;}
    if((wedge(kind)||kind==LIN)?!s.notes[a][s.t].dur:!s.notes[a][s.t].n){notice="Choose a note first.";return;}
    rangeKind=kind;rangePitch=s.pitch;
    if(kind!=LIN&&!wedge(kind)&&!hasPitch(&s.notes[a][s.t],rangePitch))rangePitch=s.notes[a][s.t].p[0];
    selected=editA=-1;selecting=2;noteFocus=1;
    if(anchor>=0&&anchor!=s.t)finishRange();
    else{
        anchorHere();
        notice=kind<=TIE?"Enter or double-click the other note. Home from previous system, End to next.":
            "Choose the other endpoint and press Enter or double-click.";
    }
}
typedef struct {const char *name;int kind,code;} Symbol;
static const Symbol symbols[]={
 {"ACC",ART,0xe4a0},{"STA",ART,0xe4a2},{"TEN",ART,0xe4a4},{"STI",ART,0xe4a6},
 {"MAR",ART,0xe4ac},{"FER",ART,0xe4c0},{"TR",ORNAMENT,0xe566},{"TURN",ORNAMENT,0xe567},
 {"MOR",ORNAMENT,0xe56d},{"INV",ORNAMENT,0xe568},
 {"DBW",ART,0xe610},{"UBW",ART,0xe612},{"HAR",ART,0xe614},{"MUT",ART,0xe616},{"UMT",ART,0xe617},
 {"WED",ART,0xe4a8},{"STR",ART,0xe4aa},{"MST",ART,0xe4ae},{"TST",ART,0xe4b2},
 {"SFR",ART,0xe4c4},{"LFR",ART,0xe4c6},{"VFR",ART,0xe4c8},
 {"TRN",ORNAMENT,0xe569},{"TRS",ORNAMENT,0xe56a},{"SHT",ORNAMENT,0xe56c},
 {"M4B0",ART,0xE4B0},
 {"M4B4",ART,0xE4B4},
 {"M4B6",ART,0xE4B6},
 {"M4B8",ART,0xE4B8},
 {"M4BA",ART,0xE4BA},
 {"M4BC",ART,0xE4BC},
 {"M4C2",ART,0xE4C2},
 {"M4CA",ART,0xE4CA},
 {"M4CC",ART,0xE4CC},
 {"M4CE",ART,0xE4CE},
 {"M4CF",ART,0xE4CF},
 {"M4D0",ART,0xE4D0},
 {"M4D1",ART,0xE4D1},
 {"M4D2",ART,0xE4D2},
 {"M4D3",ART,0xE4D3},
 {"M4D4",ART,0xE4D4},
 {"M4D5",ART,0xE4D5},
 {"M4D6",ART,0xE4D6},
 {"M4D7",ART,0xE4D7},
 {"M56B",ORNAMENT,0xE56B},
 {"M56E",ORNAMENT,0xE56E},
 {"M56F",ORNAMENT,0xE56F},
 {"M570",ORNAMENT,0xE570},
 {"M571",ORNAMENT,0xE571},
 {"M572",ORNAMENT,0xE572},
 {"M573",ORNAMENT,0xE573},
 {"M574",ORNAMENT,0xE574},
 {"M581",ORNAMENT,0xE581},
 {"M582",ORNAMENT,0xE582},
 {"M584",ORNAMENT,0xE584},
 {"M587",ORNAMENT,0xE587},
 {"M588",ORNAMENT,0xE588},
 {"M589",ORNAMENT,0xE589},
 {"M5E4",ART,0xE5E4},
 {"M5E5",ART,0xE5E5},
 {"M5E6",ART,0xE5E6},
 {"M5E7",ART,0xE5E7},
 {"M5E8",ART,0xE5E8},
 {"M5EF",ART,0xE5EF},
 {"M5F0",ART,0xE5F0},
 {"M5F2",ART,0xE5F2},
 {"M5FB",ART,0xE5FB},
 {"M5FC",ART,0xE5FC},
 {"M5FD",ART,0xE5FD},
 {"M5FE",ART,0xE5FE},
 {"M5FF",ART,0xE5FF},
 {"M600",ART,0xE600},
 {"M601",ART,0xE601},
 {"M602",ART,0xE602},
 {"M603",ART,0xE603},
 {"M604",ART,0xE604},
 {"M605",ART,0xE605},
 {"M606",ART,0xE606},
 {"M60A",ART,0xE60A},
 {"M60B",ART,0xE60B},
 {"M615",ART,0xE615},
 {"M618",ART,0xE618},
 {"M619",ART,0xE619},
 {"M61A",ART,0xE61A},
 {"M61B",ART,0xE61B},
 {"M61C",ART,0xE61C},
 {"M61D",ART,0xE61D},
 {"M61E",ART,0xE61E},
 {"M61F",ART,0xE61F},
 {"M620",ART,0xE620},
 {"M622",ART,0xE622},
 {"M624",ART,0xE624},
 {"M626",ART,0xE626},
 {"M627",ART,0xE627},
 {"M628",ART,0xE628},
 {"M629",ART,0xE629},
 {"M62A",ART,0xE62A},
 {"M631",ART,0xE631},
 {"M632",ART,0xE632},
 {"M633",ART,0xE633},
 {"M636",ART,0xE636},
 {"M637",ART,0xE637},
 {"M638",ART,0xE638},
 {"M639",ART,0xE639},
 {"M63A",ART,0xE63A},
 {"M640",ART,0xE640},
 {"M641",ART,0xE641},
 {"M642",ART,0xE642},
 {"M643",ART,0xE643},
 {"M644",ART,0xE644},
 {"M645",ART,0xE645},
 {"M646",ART,0xE646},
 {"M647",ART,0xE647},
 {"M648",ART,0xE648},
 {"M649",ART,0xE649},
 {"M64A",ART,0xE64A},
 {"M64B",ART,0xE64B},
 {"HPT",STIMME,HAUPT},{"NBN",STIMME,NEBEN},{"STE",STIMME,STIMME_END}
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
static int strokes(Event *e){
    int n=0;for(int d=written(e);d>0&&d<WHOLE/4;d*=2)n++;
    return n;
}
static int tremPair(int a,int t){
    if(t<0||t>=endOf(a))return 0;
    Event *e=s.notes[a]+t;
    if(!e->n||!e->dur||t+e->dur>=endOf(a)||written(e)>WHOLE/2||written(e)<WHOLE/8)return 0;
    Event *r=e+e->dur;
    return r->n&&r->dur==e->dur&&written(e)==written(r)&&r->dots==e->dots&&
        beamOwner(a,t)<0&&beamOwner(a,t+e->dur)<0;
}
static int strokeCommand(const char *v){
    int a=s.staff,t=rangeStart(a,s.t),cut=(v[0]=='B'&&v[1]=='S'&&v[2]=='B'),pair=(v[0]=='T'&&v[1]=='R'&&v[2]=='2');
    if(!cut&&!pair&&!(v[0]=='T'&&v[1]=='R'&&v[2]=='M'))return 0;
    if(v[3]&&v[3]!=' ')return 0;
    int n=v[3]?(v[4]&&!v[5]?v[4]-'0':-1):cut?0:3;
    if(graceAt()){
        Event *host=s.notes[a]+s.t;
        int j=graceAt()-1,owner=graceOwner(host,j);
        if(!cut){
            if(n<0||n>4){notice="Use 0 to 4 strokes.";return 1;}
            if(j&&host->small[j-1].trem<0)j--;
            if(pair&&n&&(j+1>=host->countGrace||graceOwner(host,j)>=0||graceOwner(host,j+1)>=0||
                host->grace[j].level!=host->grace[j+1].level||host->grace[j].level<1||
                host->grace[j].level>3||host->small[j+1].trem)){
                notice="Select two equal unbeamed notes, eighth through half.";return 1;
            }
            if(saveBatch(a)){host->small[j].trem=pair?-n:n;syncGrace();}
            return 1;
        }
        if(owner<0||owner==j){notice="Choose a note inside the beam.";return 1;}
        int shared=min(host->grace[j-1].level,host->grace[j].level)-2;
        if(!v[3])n=shared-1;
        if(n<0||n>=shared||(!v[3]&&!n)){notice="Leave the primary connected.";return 1;}
        if(saveBatch(a)){host->small[j].cut=n;syncGrace();}
        return 1;
    }
    if(ranged()&&!cut)t=min(anchor,s.t);
    Event *e=s.notes[a]+t;
    if(!e->n||n<0||n>(cut?8:4)){notice="Select a note. BSB [count], TRM or TR2 [0-4].";return 1;}
    int p=previous(a,t);
    if(cut){
        if(p<0||beamOwner(a,t)<0||beamOwner(a,t)>=t){notice="Choose a note within a beam, after its first note.";return 1;}
        int shared=min(strokes(e),strokes(s.notes[a]+p));
        if(!v[3])n=shared-1;
        if(n>=shared||(!v[3]&&n<1)){notice="Leave at least the primary beam connected.";return 1;}
        if(e->cut==n||!saveBatch(a))return 1;
        e->cut=n;notice=n?"Secondary beams broken before caret.":"Beam connection restored.";
    }else{
        if(p>=0&&s.notes[a][p].trem<0&&t==p+s.notes[a][p].dur&&tremPair(a,p)){
            if(n&&!pair){notice="Remove the pair with TR2 0 first.";return 1;}
            t=p;e=s.notes[a]+t;
        }
        if(n&&pair&&(!tremPair(a,t)||e[e->dur].trem||(ranged()&&max(anchor,s.t)!=t+e->dur))){
            notice="TR2 needs two adjacent equal unbeamed notes, eighth through half.";return 1;
        }
        if(!saveBatch(a))return 1;
        if(!n||!pair||e->trem>=0)ZeroMemory(e->tremDelta,sizeof e->tremDelta);
        e->trem=pair?-n:n;notice=n?"Tremolo applied.":"Tremolo removed.";
    }
    if(s.preview)draft.notes[a][t]=*e;
    return 1;
}
/* Member numbers are musical order, independent of input order. */
static int chordRank(const Event *e,int i){
    int n=1;
    for(int j=0;j<e->n;j++)if(e->p[j]<e->p[i])n++;
    return n;
}
static unsigned memberList(Event *e,const char *arg){
    unsigned mask=0;
    if(!lstrcmpA(arg,"NOTE")){
        for(int j=0;j<e->n;j++)if(e->p[j]==s.pitch||e->n==1)mask|=1u<<j;
        return mask;
    }
    while(*arg){
        int rank=*arg++-'0';
        if(rank<1||rank>e->n||(*arg&&*arg!=','&&*arg!=' '))return 0;
        for(int j=0;j<e->n;j++)if(chordRank(e,j)==rank)mask|=1u<<j;
        while(*arg==' '||*arg==',')arg++;
    }
    return mask;
}
static void selectMembers(int a,int t,unsigned mask){
    cancelSpan();selectMark(-1);tupleStaff=-1;focusAt(0);
    s.staff=a;s.t=t;noteFocus=1;
    if(mask){
        chordStaff=a;chordTick=t;chordMask[t]=mask;
        for(int i=0;i<s.notes[a][t].n;i++)if(mask&(1u<<i)){s.pitch=s.notes[a][t].p[i];break;}
        notice="Chord members   Ctrl+click toggles   Esc selects whole chord";
    }else notice="Whole chord selected";
}
static void routeMembers(Event *e,int delta,unsigned mask){
    for(int i=0;i<e->n;i++)e->display[i]=(mask&(1u<<i))?delta:memberDelta(e,i);
    e->cross=0;
    for(int i=1;i<e->n;i++)if(e->display[i]!=e->display[0])return;
    e->cross=e->display[0];ZeroMemory(e->display,sizeof e->display);
}
static int nextDisplay(int a,int d,int step){
    int b=displayStaff(a,d);
    b+=step;
    while(b>=0&&b<cfg.count&&merged(b))b+=step;
    return b;
}
/* Check the full gesture before writing. One undo restores every chord. */
static int routeSelection(int dest,int step){
    int a=s.staff,picked=chordStaff==a;
    int l=picked?0:ranged()?min(anchor,s.t):rangeStart(a,s.t);
    int r=picked?endOf(a)-1:ranged()?max(anchor,s.t):l;
    if(l<0||r>=endOf(a))return 0;
    int changed=0;
    for(int pass=0;pass<2;pass++){
        if(pass&&(!changed||!saveBatch(a)))return 0;
        for(int t=l;t<=r;t++){
            Event *e=&s.notes[a][t];
            unsigned mask=picked?selectedMembers(a,t):~0u;
            if(!e->n||!mask)continue;
            for(int j=0;j<e->n;j++)if(mask&(1u<<j)){
                int d=memberDelta(e,j);
                int b=step?nextDisplay(a,d,step):dest;
                if(b<0||b>=cfg.count){notice="Selection would leave the system.";return 0;}
                if(d!=b-a)changed=1;
                if(pass)routeMembers(e,b-a,1u<<j);
            }
            if(pass)draft.notes[a][t]=*e;
        }
    }
    notice="Display staff updated. One undo restores the selection.";return 1;
}
static void displayCommand(const char *arg){
    int a=s.staff,t=s.t,b=-1;
    if(!s.preview||t>=endOf(a)){notice="Select a note in Engrave.";return;}
    char dest[8];int n=0;
    while(*arg&&*arg!=' '&&n<7)dest[n++]=*arg++;
    dest[n]=0;while(*arg==' ')arg++;
    if(!lstrcmpA(dest,"UP"))b=a-merged(a)-1;
    else if(!lstrcmpA(dest,"DOWN"))b=a-merged(a)+1+(voice(a-merged(a))>0);
    else if(!lstrcmpA(dest,"HOME"))b=a;
    else b=staffNumber(dest);
    if(b<0||b>=cfg.count){notice="XST requires a staff letter, UP, DOWN or HOME.";return;}
    Event *e=&s.notes[a][t];int g=graceAt();
    if(!g&&chordStaff==a&&!*arg){routeSelection(b,0);return;}
    if(g){
        int h=anchor>=0?anchorGrace:g;
        if(*arg||!h||(anchor>=0&&anchor!=t)||h>e->countGrace){notice="Select grace notes at one onset.";return;}
        if(!saveBatch(a))return;
        for(int j=min(g,h)-1;j<max(g,h);j++)e->small[j].cross=b-a;
        syncGrace();
    }else{
        int l=ranged()?min(anchor,t):rangeStart(a,t),r=ranged()?max(anchor,t):l;
        if(l<0||r>=endOf(a)||!s.notes[a][l].n||!s.notes[a][r].n||anchorGrace){
            notice="Select pitched notes on the source staff.";return;
        }
        unsigned mask=~0u;
        if(*arg){
            if(l!=r){notice="Choose one chord for a member selection.";return;}
            e=&s.notes[a][l];mask=memberList(e,arg);
            if(!mask){notice="Choose NOTE or chord numbers from the bottom, starting at 1.";return;}
        }
        if(!saveBatch(a))return;
        for(int i=l;i<=r;i++)if(s.notes[a][i].n){
            routeMembers(&s.notes[a][i],b-a,mask);
            draft.notes[a][i]=s.notes[a][i];
        }
    }
    cancelSpan();notice="Display staff updated. Voice and rhythm remain on the source staff.";
}
static void createTape(HWND win);
static int markCommand(const char *v,const char *original){
    if(!lstrcmpA(v,"TAPE")){
        if(!s.preview||nmarks>=MAXMARK){notice="Use TAPE in Engrave with room for a mark.";return 1;}
        createTape(NULL);
        return 1;
    }
    if(!lstrcmpA(v,"BEM PREV")||!lstrcmpA(v,"BEM NEXT")){
        if(spanToEdge(v[4]=='P'?-1:1))commitBeam();
        else notice="Choose a measured note or rest.";
        return 1;
    }
    if(graceRange()&&(!lstrcmpA(v,"CHD")||!lstrcmpA(v,"TUP")||
        (v[0]=='T'&&v[1]=='U'&&(v[2]=='P'||v[2]=='N'||v[2]=='B')))){
        notice="Select a measured event for chord or tuplet entry.";return 1;
    }
    if(graceAt()&&selected<0&&(!lstrcmpA(v,"HID")||!lstrcmpA(v,"HNG"))){
        Event *e=&s.notes[s.staff][s.t];
        int l=graceAt()-1,r=l;
        if(anchor==s.t&&anchorGrace){l=min(anchorGrace,graceAt())-1;r=max(anchorGrace,graceAt())-1;}
        if(l<0||r>=e->countGrace||!saveBatch(s.staff))return 1;
        int mode=v[1]=='N'?NEGLECT:HIDDEN_KEEP,all=1;
        for(int j=l;j<=r;j++)if(!e->small[j].hidden||(mode==NEGLECT&&!(e->graceNeglect&(1<<j))))all=0;
        for(int j=l;j<=r;j++){
            e->small[j].hidden=!all;
            e->graceNeglect=(e->graceNeglect&~(1<<j))|((!all&&mode==NEGLECT)<<j);
        }
        syncGrace();return 1;
    }
    if(selected<0&&(editA<0||editGrace)&&graceCommand(v)){
        if(!lstrcmpA(v,"UNB"))editA=-1;
        return 1;
    }
    if(graceAt()&&selected<0&&!lstrcmpA(v,"DEL")){deleteGrace(graceAt()-1);return 1;}
    if(v[0]=='S'&&v[1]=='E'&&v[2]=='L'&&v[3]==' '){
        int a=s.staff,l=ranged()?min(anchor,s.t):s.t,r=ranged()?max(anchor,s.t):s.t;
        if(!lstrcmpA(v+4,"ALL")){clearMembers();notice="Whole events selected";return 1;}
        if(!s.preview||graceAt()||r>=endOf(a)){notice="Select measured notes in Engrave.";return 1;}
        int first=-1;
        for(int i=l;i<=r;i++){
            Event *e=&s.notes[a][i];if(!e->n)continue;
            if(!memberList(e,v+4)){notice="Choose member numbers present in every selected chord.";return 1;}
            if(first<0)first=i;
        }
        if(first<0){notice="Select a chord first.";return 1;}
        selectMembers(a,first,memberList(&s.notes[a][first],v+4));
        for(int i=first+1;i<=r;i++)if(s.notes[a][i].n)chordMask[i]=memberList(&s.notes[a][i],v+4);
        return 1;
    }
    if(v[0]=='X'&&v[1]=='S'&&v[2]=='T'&&v[3]==' '){displayCommand(v+4);return 1;}
    if(strokeCommand(v))return 1;
    if(v[0]=='T'&&v[1]=='U'&&(v[2]=='N'||v[2]=='B')&&v[3]==' '){
        int a=s.staff,t=rangeStart(a,s.t),num=v[2]=='N';
        Event *e=&s.notes[a][t];
        if(!e->actual){notice="Select a tuplet member.";return 1;}
        int inner=v[4]=='I'&&v[5]=='N'&&v[6]==' ';
        if(inner){
            if(!e->slot.n){notice="Choose a nested tuplet.";return 1;}
            t=slotStart(t,e)+slotTick(e,-e->slot.inside);
        }else if(e->slot.unit)t=slotStart(t,e);else t-=tupletTime(e->index,e->written,e->actual,e->normal);
        if(t<0||!s.notes[a][t].actual||(!inner&&s.notes[a][t].index)){notice="Incomplete tuplet.";return 1;}
        e=&s.notes[a][t];
        const char *arg=v+(inner?7:4);
        signed char *x=num?&e->numberX:&e->bracketX,*y=num?&e->numberY:&e->bracketY;
        unsigned char *mode=num?&e->hideNumber:&e->bracketMode;
        int dx=(!lstrcmpA(arg,"RIGHT")-!lstrcmpA(arg,"LEFT"))*5;
        int dy=(!lstrcmpA(arg,"DOWN")-!lstrcmpA(arg,"UP"))*5;
        int reset=!lstrcmpA(arg,"RESET"),hide=!lstrcmpA(arg,"HIDE"),show=!lstrcmpA(arg,"SHOW");
        if(!(dx||dy||reset||hide||show)){notice="TUN / TUB   SHOW HIDE LEFT RIGHT UP DOWN RESET";return 1;}
        if(!saveBatch(a))return 1;
        if(inner){
            int k=num?0:2;mode=num?&e->innerHide:&e->innerMode;
            if(reset)e->innerOffset[k]=e->innerOffset[k+1]=*mode=0;
            else if(hide||show)*mode=(*mode&TUP_FLIP)|(hide?1:num?0:2);
            else for(int i=0;i<2;i++)e->innerOffset[k+i]=max(-480,min(480,e->innerOffset[k+i]+4*(i?dy:dx)));
        }else if(reset){*x=*y=*mode=0;e->fine[num?0:2]=e->fine[num?1:3]=0;}
        else if(hide||show)*mode=(*mode&TUP_FLIP)|(hide?1:num?0:2);
        else {*x=(signed char)max(-120,min(120,*x+dx));*y=(signed char)max(-120,min(120,*y+dy));}
        /* In Input the live row is authoritative. Engrave must also
           preserve the edit when the user returns to the source row. */
        if(s.preview)draft.notes[a][t]=*e;
        notice="Tuplet updated.";return 1;
    }
    if(!lstrcmpA(v,"CPY")){copySelection();return 1;}
    if(!lstrcmpA(v,"PST")){pasteSelection();return 1;}
    if(v[0]=='P'&&v[1]=='S'&&v[2]=='T'&&v[3]==' '){
        int a=staffNumber(v+4);
        if(a<0||a>=cfg.count)notice="PST followed by a destination staff, e.g. PST B";
        else if(clipEventCount||!clipMarkCount)notice="Copy marks alone to paste at their original times.";
        else pasteAt(a,clipTick);
        return 1;
    }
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
    if(!lstrcmpA(v,"OTT")||!prefix4(v,"OTT ")){
        char arg[32];lstrcpynA(arg,v[3]?v+4:"8va",sizeof arg);
        char *place=arg;while(*place&&*place!=' ')place++;
        if(*place)*place++=0;
        int j=octaveIndex(arg);
        if(j<0||(*place&&lstrcmpA(place,"ABOVE")&&lstrcmpA(place,"BELOW"))){
            notice="Use OTT 8va, 8ba, 15ma, 15mb, 22ma or a number with ABOVE or BELOW.";return 1;
        }
        octaveSide=*place?(!lstrcmpA(place,"BELOW")?1:-1):(j<9&&j%3?1:-1);
        lstrcpyA(lineText,octaveLabels[j]);beginRange(LIN);return 1;
    }
    if(boundaryMark(v))return 1;
    static const char *verbs[]={"ARP","GLI","POR","LIN"};
    for(int j=0;j<4;j++)if(lstrlenA(v)>=3&&(!v[3]||v[3]==' ')&&v[0]==verbs[j][0]&&v[1]==verbs[j][1]&&v[2]==verbs[j][2]){
        int kind=ARP+j;
        lstrcpynA(lineText,v[3]&&original?original+4:kind==GLI?"gliss.":kind==POR?"port.":"",sizeof lineText);
        octaveSide=0; /* LIN retains generic, centered text, including legacy LIN 8va. */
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
            if(e->countGrace)deleteGrace(e->countGrace-1);
            else notice="No grace notes here.";
        }else{
            focusGrace=0;graceMode=v[3]?0:v[2]=='S'?2:1;s.rest=0;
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
    if(kind==STIMME){
        startFromTail();
        int a=s.staff,l=s.t,r=s.t,gl=graceAt(),gr=gl;
        if(spanEdge){notice="Use individual signs on each side of a system break.";return 1;}
        if(hasSpan()){
            if(graceFirst()){l=anchor;gl=anchorGrace;}
            else{r=anchor;gr=anchorGrace;}
        }
        if(code==STIMME_END){l=r;gl=gr;}
        if(l<0||r>=endOf(a)||!s.notes[a][l].dur||!s.notes[a][r].dur){
            notice="Choose a written onset or range.";return 1;
        }
        if(nmarks>=MAXMARK){notice="No room for another mark.";return 1;}
        if(saveBatch(a)){
            int i=addMark(kind,a,l,r,code,NULL);
            marks[i].startGrace=gl;marks[i].endGrace=gr;
            selectMark(i);
        }
        return 1;
    }
    int first=anchor<0?s.t:min(anchor,s.t),last=anchor<0?s.t:max(anchor,s.t),old=nmarks;
    if(!saveBatch(s.staff))return 1;
    if(graceRange()&&first==last){
        int lo=anchor<0?graceAt():graceFirst()?anchorGrace:graceAt();
        int hi=anchor<0?graceAt():graceFirst()?graceAt():anchorGrace;
        for(int g=lo;g&&g<=(hi?hi:s.notes[s.staff][first].countGrace);g++){
            int i=nmarks;addMark(kind,s.staff,first,first,code,txt);
            if(nmarks>i)marks[i].startGrace=marks[i].endGrace=g;
        }
        if(!hi)addMark(kind,s.staff,first,first,code,txt);
    }else for(int t=first;t<=last;t++)if(s.notes[s.staff][t].dur)
        addMark(kind,s.staff,t,t,code,txt);
    /* Initial placement only. A low slur launch can cross the top of
       a new dynamic. Leave a little room for the rising shoulder and
       the ascender. Existing scores and manual adjustments stay intact. */
    if(kind==DYNAMIC&&s.preview)for(int i=old;i<nmarks;i++){
        Mark *d=marks+i;int t=d->t,a=d->a;Event *e=s.notes[a]+t;
        if(d->startGrace||!e->n||movedEvent(e)||voice(a))continue;
        for(int j=0;j<old;j++){
            Mark *q=marks+j;
            if((q->kind!=SLUR&&q->kind!=FLAT)||q->a!=a||q->t!=t||q->side!=1||
               q->startGrace||q->hidden||q->edge<0)continue;
            int launch=4*(5*(pitchCenter(a,t)-nearPitch(e,0))+9)+q->delta[0].y+q->delta[1].y;
            int extra=launch+4*22-4*50;
            if(extra>0&&extra<=80)d->delta[0].y=max(d->delta[0].y,extra);
        }
    }
    if(nmarks>old)selectMark(nmarks-1);else notice="Select an event first.";
    return 1;
}






