/* Align events within connected groups, or across the system after Space. */
static int rhythmX[STAVES][LIMIT+1];
static int xpos[STAVES][LIMIT+1],barX[STAVES],lines[STAVES][BAR_CAPACITY+1],signGap[STAVES];
#define URSUS_RATIO MulDiv
#include "engraving_core.h"
/* Measured at a fixed em, in twentieths of a staff space. Never use
   screen pixels or an individual sign's manual displacement here. */
enum { REST_GLYPH=0xe4e3,REST_INDEX=REST_GLYPH-0xe000,GLYPH_METRICS_COUNT=REST_INDEX+12 };
static int inkAbove[GLYPH_METRICS_COUNT],inkBelow[GLYPH_METRICS_COUNT];
static int neglectedSign(const Event *e,int j){return ((e->signVisibility>>(2*j))&3)==3;}
static int signColumns(int a,Event *e,int *cols){
    UrsusSign signs[MAXNOTES];
    if(!e->n||e->n>MAXNOTES)return 0;
    for(int i=0;i<e->n;i++){
        int glyph=e->accidental[i]-0xe000,known=glyph>=0x260&&glyph<=0x264;
        signs[i]=(UrsusSign){memberStaff(a,e,i),e->p[i],e->accidental[i]&&!neglectedSign(e,i),
            known?inkAbove[glyph]:0,known?inkBelow[glyph]:0};
    }
    return ursusSigns(signs,e->n,cols,interlockSigns,e->cue?cuePercent:100);
}
/* Written grace values negotiate horizontal space, never score ticks.
   16th = 1 unit, 8th = 1.6 units. Keep short flags legible. */
static int graceScale(const Grace *g){return gracePercent*(g->cue?cuePercent:100);}
static int graceStep(const Grace *g){
    int w=31;
    for(int i=4;i>g->level;i--)w=MulDiv(w,8,5);
    for(int i=4;i<g->level;i++)w=max(27,MulDiv(w,5,8));
    return MulDiv(w,graceScale(g),10000);
}
/* The last interval is an edge gap plus the two nominal head radii.
   A normal head is 1.2 staff spaces wide in the spacing model. */
static int graceAdvance(const Event *e,int j){
    if(e->graceNeglect&(1<<j))return 0;
    const Grace *g=e->grace+j;
    int extra=MulDiv(6*e->small[j].dots,graceScale(g),10000);
    for(int i=j+1;i<e->countGrace;i++)if(!(e->graceNeglect&(1<<i)))return extra+graceStep(g);
    return graceGap+extra+MulDiv(6,graceScale(g),10000)+MulDiv(6,e->cue?cuePercent:100,100);
}
static int graceSign(const Grace *g){return g->sign?MulDiv(15,graceScale(g),10000):0;}
static int graceSignSpace(const Event *e,int j){
    return (e->graceNeglect&(1<<j))||neglectedSign(e,MAXNOTES+j)?0:graceSign(e->grace+j);
}
static int graceWidth(const Event *e){
    int sum=0;
    for(int j=0;j<e->countGrace;j++)sum+=graceAdvance(e,j)+graceSignSpace(e,j);
    return sum;
}
static int groupEnd(int a){
    if(s.aligned&&setup!=NEW_SYSTEM)return cfg.count-1;
    while(a+1<cfg.count&&cfg.join[a])a++;
    return a;
}
static int reserves(Signature q,int bit){return !(q.hidden&bit)||(q.hidden&(bit*4));}
/* Both the painter and spacing use the same cancellation plan. */
typedef struct {int oldKey,first,naturals,value,signs;} KeyPlan;
static KeyPlan keyPlan(int a,int b,Signature q){
    int old=cfg.change[a][0].hidden&2?0:initialKey(a);
    for(int j=1;j<b;j++){
        Signature prev=cfg.change[a][j];
        if(prev.key&&!(prev.hidden&2))old=prev.key-8;
    }
    int value=q.key?q.key-8:0,n=max(value,-value);
    int first=old*value>0?n:0;
    return (KeyPlan){old,first,q.key?max(0,max(old,-old)-first):0,value,n};
}
static int keyStep(int clef,int key,int i){
    static const int sharp[]={4,1,5,2,-1,3,0},flat[]={0,3,-1,2,-2,1,-3};
    static const int tenor[]={-2,2,-1,3,0,4,1};
    if(clef==C_TE&&key>0)return tenor[i];
    int shift=clef==C_BA?-2:clef==C_AL?-1:clef==C_TE?1:0;
    return (key>0?sharp[i]:flat[i])+shift;
}
/* Local tenths of a staff space. The same plan drives fitting and ink. */
enum { COURTESY_GAP=5, KEY_STEP=12, CANCEL_STEP=13 };
typedef struct {int width,natural,key,meter;} CourtesyPlan;
static CourtesyPlan courtesyPlan(int a,Signature q);
static int changeWidth(int a,int b,Signature q){
    if(b==cfg.bars)return courtesyPlan(a,q).width;
    KeyPlan k=keyPlan(a,b,q);
    int count=k.naturals+k.signs;
    int width=count?KEY_STEP*count+8+(k.naturals&&k.signs?CANCEL_STEP-KEY_STEP:0):0;
    int at=signatureSlot(b);
    if(staffNeglected(a,SC_KEY,at))width=0;
    if(staffNeglected(a,SC_TIME,at))q.num=0;
    int extra=width&&reserves(q,2)?staffExtra(a,SC_KEY,at,1):0;
    if(q.num&&reserves(q,1))extra=max(extra,staffExtra(a,SC_TIME,at,1));
    return (reserves(q,2)?width:0)+(q.num&&reserves(q,1)?42:0)+extra;
}
/* Anchor X in fortieths of a local space. The incoming anchor is
   refined from the visible staff-head ink during drawing. */
static int incomingX[STAVES],outgoingX[STAVES];
/* A split chord has a single continuous stem. Only a group of whole
   attacks on two display staves can use the traditional central beam. */
static int betweenStaves(int a,int t,int *top,int *bottom){
    int home=a-merged(a),lo=home,hi=home;
    if(!s.preview)return 0;
    for(int u=t;u<=s.notes[a][t].beamEnd;){
        Event *e=s.notes[a]+u;
        if(!e->dur)return 0;
        for(int j=0;j<e->n;j++){
            int b=memberStaff(a,e,j);
            if(j&&b!=memberStaff(a,e,0))return 0;
            lo=min(lo,b);hi=max(hi,b);
        }
        u+=e->dur;
    }
    if(hi==lo)return 0;
    /* Never put a beam through an intervening staff. */
    for(int k=lo+1;k<hi;k++)if(!merged(k))return 0;
    for(int u=t;u<=s.notes[a][t].beamEnd;u+=s.notes[a][u].dur){
        Event *e=s.notes[a]+u;
        if(e->n&&memberStaff(a,e,0)!=lo&&memberStaff(a,e,0)!=hi)return 0;
    }
    *top=lo;*bottom=hi;return 1;
}
static int magnitude(int value);
static int stemPointsUp(int a,int t);
/* Full head clearance wins over a crossing anywhere in a chord.
   A wider inversion only needs separation between the opposing stems. */
/* Work in a shared display column. A split chord has one stem, so the
   strongest constraint on any of its staves moves the whole event. */
static short displayShift[STAVES][LIMIT+1];
static int routedStaff[STAVES];
static int commonStaff(int a,int b,int t){
    Event *u=s.notes[a]+t,*v=s.notes[b]+t;
    if(!u->n||!v->n||u->hidden==NEGLECT||v->hidden==NEGLECT)return 0;
    for(int i=0;i<u->n;i++)for(int j=0;j<v->n;j++)
        if(memberStaff(a,u,i)==memberStaff(b,v,j))return 1;
    return 0;
}
static void displayVoice(UrsusVoice *v,int a,int t,int up){
    Event *e=s.notes[a]+t;
    v->count=e->hidden==NEGLECT?0:e->n;v->home=a-merged(a);
    v->up=up;v->stemless=written(e)>=WHOLE;v->dots=scaled(a,6*e->dots);v->crossGap=scaled(a,crossGap);
    for(int i=0;i<2;i++)for(int j=0;j<2;j++)v->headClearance[i][j]=scaled(a,(i?19:14)+13*j);
    for(int i=0;i<v->count;i++){
        int b=memberStaff(a,e,i);
        v->heads[i]=(UrsusHead){b,e->p[i],chordShift(a,e,i,up),scaled(b,5)};
    }
}
static int stemDistance(int a,int b,int t,int up,int other){
    UrsusVoice u,v;displayVoice(&u,a,t,up);displayVoice(&v,b,t,other);
    return ursusDistance(&u,&v);
}
static void resolveColumns(void){
    int limit=0;
    for(int a=0;a<cfg.count;a++){
        routedStaff[a]=0;
        limit=max(limit,endOf(a));
        ZeroMemory(displayShift[a],(endOf(a)+1)*sizeof(short));
    }
    if(!s.preview||setup==NEW_SYSTEM||cfg.count<2)return;
    static UrsusColumnWork work;
    static UrsusVoice voices[STAVES];
    for(int t=0;t<limit;t++){
        int order[STAVES],n=0;
        for(int a=0;a<cfg.count;a++){
            Event *e=s.notes[a]+t;
            if(!e->n&&!e->countGrace)continue;
            if(t>=endOf(a))continue;
            if(e->n)order[n++]=a;
            if(movedEvent(e))routedStaff[a]=1;
            for(int j=0;j<e->countGrace;j++)if(e->small[j].cross)routedStaff[a]=1;
        }
        if(n<2)continue;
        int shift[STAVES];
        for(int i=0;i<n;i++)displayVoice(voices+i,order[i],t,stemPointsUp(order[i],t));
        if(ursusColumns(voices,n,&work,shift))for(int i=0;i<n;i++){
            int a=order[i];displayShift[a][t]=min(32000,local(a,shift[i]));
        }
    }
}
static int voiceShift(int a,int t){return s.preview?displayShift[a][t]:0;}
/* Widths in tenths of a local staff space, measured once at the nominal
   em. Use the same column rule as the painter, independent of view zoom. */
static int signAdvance[5]={8,6,9,10,14},clefAdvance[C_COUNT]={27,28,27,27,13};
static int chordHeadAdvance[3]={17,13,13};
/* Accidentals are placed to the left of the outermost head, not the
   rhythmic centre. A chain of seconds occupies just two head columns. */
static int displacedHeadLeft(int a,int t){
    Event *e=&s.notes[a][t];
    if(e->n<2)return 0;
    for(int j=0;j<e->n;j++)if(chordShift(a,e,j,0)<0){
        if(stemPointsUp(a,t))return 0;
        int d=written(e);
        int w=chordHeadAdvance[d>=WHOLE?0:d>=WHOLE/2?1:2];
        if(e->cue)w=MulDiv(w,cuePercent,100);
        return max(0,w-1);
    }
    return 0;
}
static int signBlock(int a,int t,int gap){
    Event *e=&s.notes[a][t];if(e->hidden==NEGLECT)return 0;
    int cols[MAXNOTES],width[MAXNOTES+1]={0},n=signColumns(a,e,cols);
    if(!n)return 0;
    int reach=0;
    for(int j=0;j<e->n;j++)if(cols[j]){
        int k=e->accidental[j]-0xe260;
        int w=(unsigned)k<5?signAdvance[k]:9;
        if(e->cue)w=MulDiv(w,cuePercent,100);
        width[cols[j]]=max(width[cols[j]],w+gap);
    }
    for(int j=1;j<=n;j++)reach+=j<n?max(9,width[j]):width[j];
    return reach;
}
/* Accidental stacks start outside all shared heads. Earlier stacks
   propagate through a split chord even if its neighbours don't meet. */
static int extraSignSpace(int a,int t,int gap){
    if(!s.preview||cfg.count<2)return 0;
    int depth[STAVES]={0};
    for(int b=0;b<=a;b++){
        Event *e=s.notes[b]+t;
        if(!e->n||e->hidden==NEGLECT)continue;
        int block=signBlock(b,t,gap);
        if(!block)continue;
        int own=displacedHeadLeft(b,t),edge=scaled(b,own);
        for(int c=0;c<cfg.count;c++)if(c!=b&&commonStaff(b,c,t)){
            int head=displacedHeadLeft(c,t)-voiceShift(c,t);
            if(head>0)edge=max(edge,scaled(c,head));
            if(c<b)edge=max(edge,depth[c]);
        }
        int extra=max(0,local(b,edge)-own);
        if(b==a)return extra;
        depth[b]=scaled(b,own+extra+block);
    }
    return 0;
}
static int signReach(int a,int t,int gap){
    int block=signBlock(a,t,gap);
    return block?block+displacedHeadLeft(a,t)+extraSignSpace(a,t,gap):0;
}
static int clefBar(int a,int t){
    int b=barAt(&cfg,a,t);
    return b>0&&b<cfg.bars&&barStart(&cfg,a,b)==t?b:0;
}
/* Change clefs use local fortieths for the exact trailing gap.
   Round outward only for the coarser spacing constraint. */
static int clefGap40(int atRule){return atRule?40:26;}
static int changeClefWidth(int id){return MulDiv(clefAdvance[id],style.small,100);}
static int changeClefSlot(int id,int atRule){
    return changeClefWidth(id)+(clefGap40(atRule)+3)/4;
}
static int clefSlot(Event *e,int atRule){return changeClefSlot(e->clef-1,atRule);}
static int spacerAt(int a,int t);
/* EB-Vivace ink bounds in tenths of a space, relative to the stem tip.
   Compare each sign against the preceding free flag on this staff. */
static int flagClearance(int a,int prev,int t){
    Event *e=&s.notes[a][prev],*next=&s.notes[a][t];
    if(e->hidden==NEGLECT||!e->n||!e->dur||written(e)>=WHOLE/4||beamOwner(a,prev)>=0)return 0;
    int lo=1000,hi=-1000,scale=e->cue?cuePercent:100;
    for(int i=0;i<e->n;i++){
        int y=5*(pitchCenter(a,prev)-e->p[i]);
        lo=min(lo,y);hi=max(hi,y);
    }
    int up=stemUp(a,e,lo+hi>0),level=0;
    for(int d=written(e);d<WHOLE/8&&level<4;d*=2)level++;
    static const int top[]={-2,-32,-2,-37,-10,-36,-17,-29,-24,-27};
    static const int bottom[]={31,2,34,1,34,9,32,17,30,25};
    int f=2*level+!up,len=MulDiv(style.stem,scale,100);
    int tip=(up?lo-len:hi+len)+MulDiv(e->stemY,1,4);
    int left=tip+MulDiv(top[f],scale,100),right=tip+MulDiv(bottom[f],scale,100);
    int reach=MulDiv((up?5:-6)+(level?(up?12:13):(up?11:12)),scale,100);
    int signScale=next->cue?cuePercent:100;
    for(int j=0;j<next->n;j++)if(next->accidental[j]&&!neglectedSign(next,j)){
        int k=next->accidental[j]-0xe260;
        static const int above[]={18,14,14,6,18},below[]={7,14,14,5,7};
        if((unsigned)k>=5)k=2;
        int y=5*(pitchCenter(a,t)-next->p[j]);
        if(y+MulDiv(below[k],signScale,100)>=left&&y-MulDiv(above[k],signScale,100)<=right)
            return max(0,reach-7);
    }
    return 0;
}
static int evenGroup(int a,int t){
    if(s.preview&&voice(a))return 0;
    Event *e=&s.notes[a][t];
    if((e->slot.unit&&(e->slot.pos||e->slot.n||e->written!=e->slot.unit))||!evenTuplets||!s.aligned||e->actual<3||e->index||!e->written)return 0;
    int u=t;
    for(int j=0;j<e->actual;j++){
        if(u>=endOf(a))return 0;
        Event *q=&s.notes[a][u];
        if(q->hidden==NEGLECT||q->slot.n||!q->dur||q->actual!=e->actual||q->normal!=e->normal||q->index!=j||
           q->written!=e->written||(j&&(q->clef||q->countGrace||spacerAt(a,u))))return 0;
        if(j+1==e->actual)return u;
        u+=q->dur;
    }
    return 0;
}
/* Freeze spacing constraints until Space. Live edits remain relative to the onset. */
typedef struct {short left,right,tuck;} Clearance;
static Clearance manual[STAVES][LIMIT+1];
static unsigned char onsetGap[STAVES][LIMIT+1];
static int overflow,crowding;
static int tremPair(int a,int t);
/* An onset on another staff between two inner notes must not push an
   accidental-bearing note to the far end of the group. Fit a regular
   inner division between its existing endpoints, in this voice only. */
static void balanceInner(int k,int t,int first,int last){
    Event *e=&s.notes[k][t];
    int n=e->slot.n,unit=e->slot.sub;
    if(n<3||n>9||e->slot.inside||!unit||voice(k))return;
    int tick[9],u=t;
    for(int j=0;j<n;j++){
        if(u>=endOf(k))return;
        Event *q=&s.notes[k][u];
        if(q->hidden==NEGLECT||!q->dur||q->written!=unit||q->slot.n!=n||q->slot.m!=e->slot.m||
           q->slot.sub!=unit||q->slot.inside!=j*unit||slotStart(u,q)!=slotStart(t,e)||
           movedEvent(q)||q->trem<0||q->clef||q->countGrace||spacerAt(k,u)||
           manual[k][u].left||manual[k][u].right||manual[k][u].tuck)return;
        if(j&&j<n-1)for(int a=first;a<=last;a++)
            if(a!=k&&s.notes[a][u].dur&&s.notes[a][u].hidden!=NEGLECT)return;
        tick[j]=u;u+=q->dur;
    }
    if(u!=innerStop(t,e))return;
    int x=xpos[k][t],width=xpos[k][tick[n-1]]-x,prev=x;
    for(int j=1;j<n;j++){
        int l=tick[j-1],r=tick[j],next=x+MulDiv(width,j,n-1);
        Event *p=&s.notes[k][l];
        int need=13+style.tightGap+6*p->dots+signReach(k,r,onsetGap[k][r]);
        for(int h=0;h<p->n;h++)if(chordShift(k,p,h,1)){need+=12;break;}
        if(next-prev<scaled(k,need+flagClearance(k,l,r)))return;
        prev=next;
    }
    for(int j=1;j<n-1;j++)xpos[k][tick[j]]=x+MulDiv(width,j,n-1);
}
/* A nested group has irregular onsets, but a concurrent straight run
   still divides the outer span evenly. Keep common attacks anchored. */
static void balanceAgainstNested(int k,int t,int end,int first,int last){
    Event *row=s.notes[k];
    int d=row[t].dur;
    if(voice(k)||!d||end>endOf(k)||end<=t||end-t<2*d||(end-t)%d)return;
    int x=xpos[k][t],width=xpos[k][end]-x,n=(end-t)/d,prev=x;
    for(int u=t;u<end;u+=d){
        Event *e=row+u;
        if(e->hidden==NEGLECT||e->dur!=d||e->actual||movedEvent(e)||e->clef||e->countGrace||e->trem<0||
           manual[k][u].left||manual[k][u].right||manual[k][u].tuck||
           spacerAt(k,u)||(u!=t&&clefBar(k,u)))return;
        if(u!=t)for(int j=first;j<=last;j++)if(j!=k&&s.notes[j][u].dur&&s.notes[j][u].hidden!=NEGLECT)return;
        int r=u+d,next=x+MulDiv(width,(r-t)/d,n);
        int need=13+style.tightGap+6*e->dots;
        for(int h=0;h<e->n;h++)if(chordShift(k,e,h,1)){need+=12;break;}
        if(r<endOf(k)){
            if(row[r].clef||row[r].countGrace||clefBar(k,r)||spacerAt(k,r))return;
            need+=signReach(k,r,onsetGap[k][r])+flagClearance(k,u,r);
        }
        if(next-prev<scaled(k,need))return;
        prev=next;
    }
    for(int j=1;j<n;j++)xpos[k][t+j*d]=x+MulDiv(width,j,n);
}
/* One shared interval for regular subdivisions. Each voice supplies its
   own minimum and rhythmic weight. A near coincidence on another staff
   is not itself a short note. Keep irregular groups on the normal grid. */
typedef struct {int end,weight,minimum[2],divisions;} SharedBeat;
static SharedBeat sharedBeat(int a,int last,int t,int limit){
    SharedBeat none={0},span={0};
    int end=0;
    for(int k=a;k<=last;k++){
        Event *e=&s.notes[k][t];
        if(!e->dur||e->actual<3||e->index||e->slot.n)continue;
        end=t;
        for(int j=0;j<e->actual;j++){
            if(end>=limit||!s.notes[k][end].dur)return none;
            end+=s.notes[k][end].dur;
        }
        break;
    }
    if(!end||end>limit)return none;
    int smallest=limit,largest=0;
    for(int k=a;k<=last;k++){
        if(end>endOf(k))return none;
        int n=0,lo=limit,hi=0,need[2]={0},pitched=0;
        for(int u=t;u<end;){
            Event *e=&s.notes[k][u];
            if(e->hidden==NEGLECT)return none;
            if(!e->dur){
                if(u!=t)return none;
                int p=previous(k,t);
                if(p<0||p+s.notes[k][p].dur<end)return none;
                break; /* A sustained voice contributes no interior onsets. */
            }
            int next=u+e->dur;
            if(next>end){
                if(u!=t)return none;
                break;
            }
            if(e->slot.n||movedEvent(e)||e->trem<0||e->countGrace||e->clef||
               spacerAt(k,u)||manual[k][u].left||manual[k][u].right||
               (u>t&&clefBar(k,u)))return none;
            if(e->actual&&(e->index!=n||e->actual!=s.notes[k][t].actual))return none;
            lo=min(lo,e->dur);hi=max(hi,e->dur);
            if(hi-lo>1)return none;
            pitched|=e->n;
            int chord=0;
            for(int h=0;h<e->n;h++)if(chordShift(k,e,h,1))chord=12;
            int width=13+6*e->dots+chord+voiceShift(k,u);
            int signs=next<endOf(k)&&!clefBar(k,next)?signReach(k,next,style.tightGap):0;
            if(signs)width+=signs+flagClearance(k,u,next);
            for(int pass=0;pass<2;pass++)
                need[pass]=max(need[pass],scaled(k,width+(pass?style.tightGap:style.normalGap)));
            n++;u=next;
        }
        if(n<2)continue;
        if(s.notes[k][t].actual&&n!=s.notes[k][t].actual)return none;
        if(pitched){smallest=min(smallest,n);largest=max(largest,n);}
        span.divisions=max(span.divisions,n);
        span.weight=max(span.weight,n*rhythmWeight((end-t+n/2)/n));
        for(int pass=0;pass<2;pass++)span.minimum[pass]=max(span.minimum[pass],n*need[pass]);
    }
    if(smallest>=largest)return none;
    span.end=end;return span;
}
static void fitMusic(int left,int right,int openingFlex){
    overflow=crowding=0;resolveColumns();
    /* All staves continue through the same post-rule strip, even when
       only one staff has a courtesy signature. The clef stays before it. */
    int strip=0;
    for(int k=0;k<cfg.count;k++)if(!merged(k)){
        int width=changeWidth(k,cfg.bars,cfg.next[k].sig);
        if(width)strip=max(strip,scaled(k,width));
    }
    static int reach[2][LIMIT+1],preRule[LIMIT+1],barPad[LIMIT+1];
    static int headLeft[LIMIT+1],stacked[LIMIT+1],lead[LIMIT+1],trail[LIMIT+1];
    static unsigned char gaps[LIMIT+1];
    static int ornamentSpace[LIMIT+1],inlineFlex[LIMIT+1],clefFrom[LIMIT+1];
    static int closingInset[LIMIT+1],reserve[LIMIT+1],flagPad[LIMIT+1];
    static SpacingSpring springs[LIMIT];
    static int indexAt[LIMIT+1],ticks[LIMIT+1];
    /* Bit 0 records a neglected onset, bit 1 a participating onset.
       Only a column with bit 0 alone can lose its rhythmic spring. */
    static unsigned char activity[LIMIT+1];
    static unsigned char boundary[LIMIT+1],signs[LIMIT+1],dots[LIMIT+1];
    for(int a=0;a<cfg.count;){
        int last=groupEnd(a),start=left,stop=right,opening=0;
        static unsigned char barline[LIMIT+1];static int before[LIMIT+1];
        int limit=0;
        for(int k=a;k<=last;k++)limit=max(limit,endOf(k));
        ZeroMemory(reserve,(limit+1)*sizeof(int));ZeroMemory(flagPad,(limit+1)*sizeof(int));
        ZeroMemory(closingInset,(limit+1)*sizeof(int));
        ZeroMemory(preRule,(limit+1)*sizeof(int));
        ZeroMemory(reach[0],(limit+1)*sizeof(int));ZeroMemory(reach[1],(limit+1)*sizeof(int));
        ZeroMemory(lead,(limit+1)*sizeof(int));ZeroMemory(trail,(limit+1)*sizeof(int));
        ZeroMemory(headLeft,(limit+1)*sizeof(int));
        ZeroMemory(stacked,(limit+1)*sizeof(int));
        ZeroMemory(clefFrom,(limit+1)*sizeof(int));
        ZeroMemory(inlineFlex,(limit+1)*sizeof(int));
        ZeroMemory(ornamentSpace,(limit+1)*sizeof(int));
        ZeroMemory(barline,limit+1);ZeroMemory(before,(limit+1)*sizeof(int));
        ZeroMemory(activity,limit+1);ZeroMemory(boundary,limit+1);ZeroMemory(signs,limit+1);ZeroMemory(dots,limit+1);
        for(int k=a;k<=last;k++){
            if(!merged(k)){
            start=max(start,left+cfg.leftInset[k]);
            int rule=right-cfg.rightInset[k]-strip-rules[cfg.rule[k][cfg.bars]].width;
            lines[k][cfg.bars]=rule;
            int id=cfg.next[k].clef;
            if(id&&!staffNeglected(k,SC_LAST,0))rule-=scaled(k,changeClefSlot(id-1,1)+staffExtra(k,SC_LAST,0,-1));
            stop=min(stop,rule);
            closingInset[limit]=max(closingInset[limit],scaled(k,SP(0.5)));
            if(cfg.rule[k][0])opening=max(opening,rules[cfg.rule[k][0]].width+SP(2));
            for(int b=1;b<cfg.bars;b++){
                int t=barStart(&cfg,k,b);
                boundary[t]=1;
                closingInset[t]=max(closingInset[t],scaled(k,SP(0.5)));
                barline[t]=max(barline[t],rules[cfg.rule[k][b]].width);
                int extra=scaled(k,changeWidth(k,b,cfg.change[k][b]));
                before[t]=max(before[t],extra);
            }
            }
        }
        for(int k=a;k<=last;k++){
            boundary[endOf(k)]=1;
            if(setup==NEW_SYSTEM)continue;
            int outer=-1;
            for(int t=0,stopTick=endOf(k);t<stopTick;t++){
                Event *e=&s.notes[k][t];
                if(e->clef&&!merged(k)&&!staffNeglected(k,SC_CLEF,t)){
                    boundary[t]=1;
                    int b=clefBar(k,t),slot=scaled(k,clefSlot(e,b)+staffExtra(k,SC_CLEF,t,-1));
                    if(b)preRule[t]=max(preRule[t],slot);
                    else{
                        /* Inline changes are clearance constraints, not
                           additional rhythmic time. The first column
                           has no preceding spring to borrow from. */
                        if(t&&!barline[t]){
                            int from=previous(k,t);
                            if(voice(k)>0&&merged(k+1))from=max(from,previous(k+1,t));
                            int startBar=barStart(&cfg,k,barAt(&cfg,k,t));
                            clefFrom[t]=max(clefFrom[t],max(startBar,from));
                            inlineFlex[t]=max(inlineFlex[t],slot);
                        }
                        else before[t]=max(before[t],slot);
                    }
                }
                if(e->countGrace&&graceWidth(e)){
                    activity[t]|=2;boundary[t]=1;
                    ornamentSpace[t]=max(ornamentSpace[t],scaled(k,graceWidth(e)));
                }
                if(!e->dur)continue;
                if(e->hidden==NEGLECT){
                    activity[t]|=1;
                    int spacer=spacerAt(k,t);
                    if(spacer){activity[t]|=2;boundary[t]=1;reserve[t]=max(reserve[t],scaled(k,spacer));}
                    continue;
                }
                activity[t]|=2;
                int displacement=voiceShift(k,t);
                if(displacement)stacked[t]=max(stacked[t],scaled(k,displacement));
                int spacer=spacerAt(k,t);
                if(spacer)reserve[t]=max(reserve[t],scaled(k,spacer));
                if(s.preview){
                    Clearance q=manual[k][t];
                    lead[t]=max(lead[t],scaled(k,q.left));
                    trail[t]=max(trail[t],scaled(k,q.right));
                }
                if(t<outer)continue;
                outer=evenGroup(k,t);
                int cols[MAXNOTES],count=signColumns(k,e,cols);
                /* Signed chords already include displaced heads in signReach.
                   For bare seconds the normal bar gap starts at the left
                   head. A rightward voice offset can supply part of it. */
                if(!count&&e->n>1){
                    int extra=displacedHeadLeft(k,t)-displacement;
                    if(extra>0)headLeft[t]=max(headLeft[t],scaled(k,extra));
                }
                if(count)count+=extraSignSpace(k,t,style.normalGap)/14;
                if(count&&t&&!barline[t]){
                    int p=previous(k,t);
                    if(p>=0&&p+s.notes[k][p].dur==t)
                        flagPad[t]=max(flagPad[t],scaled(k,flagClearance(k,p,t)));
                }
                if(count)for(int pass=0;pass<2;pass++){
                    int localGap=pass?style.tightGap:style.normalGap;
                    int space=signReach(k,t,localGap)-(s.preview?manual[k][t].tuck:0);
                    /* At a barline measure from the outer sign to the rule.
                       A plain onset already includes the head radius. */
                    if(barline[t])space+=SP(0.6)+max(SP(0.8),localGap);
                    else if(t)space+=SP(1.3)+localGap;
                    reach[pass][t]=max(reach[pass][t],scaled(k,space));
                }
                boundary[t]=1;
                if(!outer)boundary[t+e->dur]=1;
                int shift=0;
                for(int j=0;j<e->n;j++)if(chordShift(k,e,j,1))shift=2;
                dots[t]=max(dots[t],e->dots+shift);
                signs[t]=max(signs[t],count);
            }
        }
        boundary[0]=1;
        static SharedBeat beats[LIMIT+1];
        ZeroMemory(beats,(limit+1)*sizeof *beats);
        if(a<last&&s.preview&&s.aligned&&evenTuplets&&setup!=NEW_SYSTEM)
            for(int t=0;t<limit;t++)if(boundary[t]){
                SharedBeat beat=sharedBeat(a,last,t,limit);
                if(!beat.end)continue;
                int u=beat.end;
                for(int i=t+1;i<u;i++)if(barline[i]||before[i]||inlineFlex[i]||reserve[i]||ornamentSpace[i]){u=0;break;}
                if(!u)continue;
                beats[t]=beat;
                for(int i=t+1;i<u;i++)boundary[i]=0;
                boundary[u]=1;t=u-1;
            }
        /* Index the shared rhythmic grid once for both clearance passes. */
        int count=0,prev=0;
        for(int t=0;t<=limit;t++){
            indexAt[t]=count;
            if(!boundary[t])continue;
            ticks[count]=t;
            if(t)springs[count-1].weight=activity[prev]==1?0:beats[prev].end?beats[prev].weight:rhythmWeight(t-prev);
            if(t<limit)count++;
            prev=t;
        }
        /* Carry the following head's left clearance across a run of
           collapsed columns, but never across a barline. */
        for(int i=count-1;i>=0;i--){
            int t=ticks[i],next=ticks[i+1];
            if(activity[t]!=1||barline[next]||next==limit)continue;
            headLeft[t]=headLeft[next];lead[t]=lead[next];signs[t]=signs[next];flagPad[t]=flagPad[next];
            for(int p=0;p<2;p++){
                int reachHere=reach[p][next];
                if(signs[next]&&(!t||barline[t])){
                    int g=p?style.tightGap:style.normalGap;
                    reachHere-=SP(1.3)+g-(barline[t]?SP(0.6)+max(SP(0.8),g):0);
                }
                reach[p][t]=max(0,reachHere);
            }
        }
        /* Give the incoming accidental stack priority over the tail
           of the preceding bar. Preserve pre-rule clef clearance. */
        for(int i=1;i<count;i++){
            int t=ticks[i];
            if(barline[t]&&signs[t])closingInset[t]+=SP(0.3);
        }
        int gap=style.normalGap,initial=0;
        for(int pass=0;pass<2;pass++){
            int fixed=0;prev=0;
            for(int i=0;i<=limit;i++)gaps[i]=gap;
            initial=opening+lead[0]+max(headLeft[0],reach[pass][0]);
            int protectedStart=signs[0]?openingFlex:0;
            initial+=protectedStart;
            fixed=initial;
            for(int t=0;t<=limit;t++)if(boundary[t]){
                int inset=signs[t]?reach[pass][t]:SP(1.9);
                if(headLeft[t])inset=max(inset,SP(1.9)+headLeft[t]);
                barPad[t]=barline[t]?barline[t]+lead[t]+inset:0;
                /* Solve in note-center distances. A barline replaces the
                   next notehead, so give back half a local sp at every
                   closing edge. Fit a change clef inside the interval. */
                fixed+=reserve[t]+ornamentSpace[t]+before[t]+barPad[t]-closingInset[t];
                if(t){
                    int need=trail[prev]+stacked[prev]+SP(1.3)+gap+dots[prev]*SP(0.6);
                    if(barline[t]||t==limit){
                        need-=SP(0.6);
                        if(barline[t]&&signs[t]&&!preRule[t])need-=SP(0.3);
                    }
                    else{
                        need+=lead[t];
                        if(signs[t]){
                            /* Fit each sign locally before allowing unequal rhythmic steps. */
                            need+=max(0,reach[1][t]-SP(1.3)-gap)+flagPad[t];
                        }
                    }
                    SpacingSpring *p=&springs[indexAt[prev]];
                    /* A faster staff may have several intervening notes.
                       Constrain the whole distance from the previous
                       local note instead of opening the last step alone. */
                    int span=inlineFlex[t]&&boundary[clefFrom[t]]&&clefFrom[t]<prev;
                    int slot=closingInset[t]+preRule[t]+(span?0:inlineFlex[t]);
                    if(!p->weight){
                        p->minimum=p->protectedWidth=slot;
                        prev=t;continue;
                    }
                    p->minimum=slot+max(1,need);
                    if(beats[prev].end)p->minimum=max(p->minimum,slot+beats[prev].minimum[pass]);
                    /* A clef change needs its entry clearance even on an
                       impossible plate. Keep explicit manual padding too. */
                    p->protectedWidth=preRule[t]||(inlineFlex[t]&&!span)?p->minimum:
                        min(p->minimum,slot+1+trail[prev]+lead[t]);
                    p->protectedWidth=max(p->protectedWidth,slot+beats[prev].divisions);
                }
                prev=t;
            }
            for(int i=1;i<=count;i++){
                int t=ticks[i],from=clefFrom[t];
                if(!inlineFlex[t]||!boundary[from]||from>=ticks[i-1])continue;
                int need=trail[from]+stacked[from]+SP(1.3)+gap+dots[from]*SP(0.6)+lead[t]+inlineFlex[t];
                if(signs[t])need+=max(0,reach[1][t]-SP(1.3)-gap)+flagPad[t];
                spanMinimum(springs+indexAt[from],i-indexAt[from],need);
            }
            /* Share the pair minimum over intervening onsets on other staves. */
            for(int k=a;k<=last;k++)for(int i=0,stopTick=endOf(k);i<stopTick;i++){
                Event *e=s.notes[k]+i;
                if(e->hidden==NEGLECT||e->trem>=0||!tremPair(k,i)||s.notes[k][i+e->dur].hidden==NEGLECT)continue;
                int end=i+e->dur;
                if(end<=limit&&boundary[i]&&boundary[end]){
                    spanMinimum(springs+indexAt[i],indexAt[end]-indexAt[i],scaled(k,70));
                }
            }
            int available=stop-start-fixed;
            int minimum=0;
            for(int i=0;i<count;i++)minimum+=springs[i].minimum;
            if(!pass&&minimum>available){gap=style.tightGap;continue;}
            /* Give up the preferred opening before tightening the music.
               Leave at least two thirds of spare room for the notes. */
            int padding=min(openingFlex-protectedStart,max(0,available-minimum)/3);
            initial+=padding;available-=padding;
            /* A leading accidental shares the extra room. Each column
               expands by one tenth only if the opening can pay for it. */
            if(!pass&&signs[0]&&padding+protectedStart>signs[0]&&available-minimum>3*signs[0])gaps[0]++;
            if(available>minimum)
                balanceShortRuns(springs,count,ticks,signs,barline,22+2*style.tightGap,available-minimum,runBalance);
            int shortage=justifySprings(springs,count,available);
            crowding=max(crowding,shortage);
            break;
        }
        /* Walk bar boundaries in time order once per staff. */
        int x=start+initial,nextBar[STAVES];
        for(int k=a;k<=last;k++)nextBar[k]=1;
        for(int t=0;t<=limit;){
            if(barline[t]){
                for(int k=a;k<=last;k++){
                    int b=nextBar[k];
                    if(b<cfg.bars&&barStart(&cfg,k,b)==t){
                        lines[k][b]=x;nextBar[k]++;
                    }
                }
                x+=barPad[t];
            }
            x+=reserve[t]+ornamentSpace[t]+before[t];
            xpos[a][t]=x;
            if(t==limit)break;
            int next=t+1;
            while(!boundary[next])next++;
            int step=springs[indexAt[t]].width-closingInset[next];
            if(signs[next]&&!barline[next]&&activity[t]!=1){
                int spare=max(0,step-springs[indexAt[t]].minimum);
                gaps[next]=min(gap,style.tightGap+spare/(1+signs[next]));
            }
            if(activity[t]==1&&!barline[next])gaps[next]=gaps[t];
            for(int i=t+1;i<next;i++)xpos[a][i]=x+(i-t)*step/(next-t);
            x+=step;t=next;
        }
        overflow=max(overflow,x-stop);
        for(int k=a;k<=last;k++){
            signGap[k]=gap;CopyMemory(onsetGap[k],gaps,limit+1);
            lines[k][0]=left+cfg.leftInset[k];
            if(k!=a){
                CopyMemory(xpos[k],xpos[a],(limit+1)*sizeof(int));

            }
            int owner=merged(k)?k-1:k;
            outgoingX[k]=local(k,lines[owner][cfg.bars]*4)-MulDiv(outgoingGap,40,100);
            barX[k]=cfg.bars>1?lines[k][1]:stop;
        }
        /* Delay interpolation until each staff has its own copy. */
        if(a<last)for(int t=0;t<limit;t++)if(beats[t].end){
            int end=beats[t].end;
            int edge=xpos[a][end]-barPad[end]-before[end]-reserve[end]-ornamentSpace[end];
            for(int k=a;k<=last;k++){
                int n=0;
                for(int i=t;i<end&&s.notes[k][i].dur;i+=s.notes[k][i].dur)n++;
                int i=t;
                for(int j=1;j<n;j++){
                    i+=s.notes[k][i].dur;
                    xpos[k][i]=xpos[k][t]+MulDiv(edge-xpos[k][t],j,n);
                }
            }
        }
        if(evenTuplets&&s.aligned&&setup!=NEW_SYSTEM)for(int k=a;k<=last;k++)
            for(int t=0,stopTick=endOf(k);t<stopTick;t++){
                if(beats[t].end){t=beats[t].end-1;continue;}
                Event *e=&s.notes[k][t];
                if(e->slot.n){
                    balanceInner(k,t,a,last);
                    if(!e->slot.inside){
                        int begin=slotStart(t,e),end=slotStop(t,e);
                        if(begin>=0&&end<=endOf(k)&&end<=limit)
                            for(int j=a;j<=last;j++)if(j!=k)balanceAgainstNested(j,begin,end,a,last);
                    }
                    continue;
                }
                int u=evenGroup(k,t);
                if(!u)continue;
                int n=s.notes[k][t].actual;
                for(int j=1,i=t;j<n-1;j++){
                    i+=s.notes[k][i].dur;
                    xpos[k][i]=xpos[k][t]+MulDiv(xpos[k][u]-xpos[k][t],j,n-1);
                }
                t=u;
            }
        /* Keep manual column positions out of the automatic spacing pass.
           Time anchors take this offset. Voice and event shifts come later. */
        if(s.preview&&setup!=NEW_SYSTEM)for(int j=0;j<staffEdits.count;j++){
            StaffOffset *q=staffEdits.item+j;
            if(q->ref.kind!=SC_COLUMN)continue;
            int t=q->ref.at;
            for(int k=a;k<=last;k++)if(t<endOf(k))xpos[k][t]+=MulDiv(q->x,1,4);
        }
        for(int k=a;k<=last;k++)CopyMemory(rhythmX[k],xpos[k],(limit+1)*sizeof(int));
        for(int k=a;k<=last;k++)
            for(int i=0,stopTick=endOf(k);i<stopTick;i++)if(s.notes[k][i].n)
                xpos[k][i]+=scaled(k,voiceShift(k,i));
        if(setup!=NEW_SYSTEM)for(int k=a;k<=last;k++){
            int owner=k-merged(k);
            for(int b=0;b<cfg.bars;b++){
                int t=barStart(&cfg,k,b);
                if(!s.notes[k][t].barRest||s.notes[k][t].hidden==NEGLECT)continue;
                int l=b?lines[owner][b]+rules[cfg.rule[owner][b]].width+scaled(k,changeWidth(owner,b,cfg.change[owner][b])):start+opening;
                int r=b+1==cfg.bars?stop:lines[owner][b+1]-preRule[barStart(&cfg,owner,b+1)];
                xpos[k][t]=(l+r+reserve[t])/2;
            }
            if(s.preview)for(int t=0,stopTick=endOf(k);t<stopTick;t++)if(s.notes[k][t].xOffset)
                xpos[k][t]+=MulDiv(s.notes[k][t].xOffset,staffSpace(k),4*sliceSpace());
        }
        a=last+1;
    }
}
static void layout(int left,int right){fitMusic(left,right,0);}
static void layoutAfterHead(int left,int right){fitMusic(left,right,4);}
static void addressAt(char *buf,int a,int t){
    int b=barAt(&cfg,a,t),unit=UNIT;
    for(int i=1;i<=b;i++)if(cfg.change[a][i].den)unit=WHOLE/cfg.change[a][i].den;
    int offset=t-barStart(&cfg,a,b),d=unit;
    int p=previous(a,t);
    if(t<endOf(a)&&s.notes[a][t].slot.unit){
        Event *e=&s.notes[a][t];TupleSlot q=e->slot;
        int sub=q.n?q.n:1,den=e->actual*sub;
        offset=(slotStart(t,e)-barStart(&cfg,a,b))*den+(q.pos*sub+q.inside*q.m)*e->normal;
        d*=den;
    }else if(p>=0){
        Event *e=&s.notes[a][p];
        if(!e->slot.unit&&e->actual&&e->index+1<e->actual&&p+e->dur==t){
            int i=e->index+1;
            offset=(offset-tupletTime(i,e->written,e->actual,e->normal))*e->actual+i*e->written*e->normal;
            d*=e->actual;
        }
    }
    int whole=offset/d,f=offset%d;
    if(t==endOf(a)){wsprintfA(buf,"%s%d  end",staffName(a),cfg.bars);return;}
    int u=f,v=d;while(v){int r=u%v;u=v;v=r;}if(u){f/=u;d/=u;}
    wsprintfA(buf,"%s%d:%d",staffName(a),1+b,1+whole);
    if(f)wsprintfA(buf+lstrlenA(buf)," %d/%d",f,d);
}
static void address(char *buf){addressAt(buf,s.staff,s.t);}
static void example(void){
    setup=0;cfg=piano;reset();
    const char *seq="E[6D6C6D6|C6E6|**R6";
    for(;*seq;seq++){
        int k=*seq;
        key(k=='|'?VK_TAB:k=='['?VK_OEM_4:k=='*'?'R':k,k=='*');
    }
    key(VK_DOWN,1);
    seq="C7G7C7R7";
    while(*seq)key(*seq++,0);
    notice="Example loaded   /   Space to line up both staves";
}








