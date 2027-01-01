/* .urs v11: little-endian prototype snapshots. Only occupied ticks are stored.
   Read into staging memory and validate before touching the active draft. */
#include <commdlg.h>
typedef struct {
    int count,left,right,bars,num,den,common,keySig,bass[LEGACY_STAVES];
    int line,group,gap;
    Group layers[LEGACY_GROUPS];
    int gaps[LEGACY_STAVES],leftInset[LEGACY_STAVES],rightInset[LEGACY_STAVES];
    int join[LEGACY_STAVES],plate;
    int ras[LEGACY_STAVES];
    Signature change[LEGACY_STAVES][6];
    /* Project v5 appends the opening boundary and the right edge of each bar. */
    unsigned char rule[LEGACY_STAVES][7];
    int pageHeight,pageTop;
    int pair[LEGACY_STAVES]; /* true on the upper row of a two-row pair */
    Courtesy next[LEGACY_STAVES]; /* virtual bar n+1, never counted by barStart */
} LegacySystemSpec;
typedef struct {
    DWORD magic,version,checksum;
    int count,markCount,aligned;
    LegacySystemSpec spec;
} LegacyProject;
/* Keep all offsets through v26 fixed. From v27 only the extra bars
   on active staves follow this header, before the sparse onset list. */
typedef struct {
    int count,left,right,bars,num,den,common,keySig,bass[STAVES];
    int line,group,gap;
    Group layers[GROUPS];
    int gaps[STAVES],leftInset[STAVES],rightInset[STAVES];
    int join[STAVES],plate;
    int ras[STAVES];
    Signature change[STAVES][6];
    /* Project v5 appends the opening boundary and the right edge of each bar. */
    unsigned char rule[STAVES][7];
    int pageHeight,pageTop;
    int pair[STAVES]; /* true on the upper row of a two-row pair */
    Courtesy next[STAVES]; /* virtual bar n+1, never counted by barStart */
    unsigned char omittedLines[STAVES]; /* v26. Zero retains the five-line staff. */
} DiskSpec;
typedef struct {
    DWORD magic,version,checksum;
    int count,markCount,aligned;
    DiskSpec spec;
} Project;
#define LEGACY_HEADER ((unsigned)FIELD_OFFSET(LegacyProject,spec.rule))
static unsigned headerSize(unsigned v){return v<5?LEGACY_HEADER:v==5?FIELD_OFFSET(LegacyProject,spec.pageHeight):v<8?FIELD_OFFSET(LegacyProject,spec.next):v<12?sizeof(LegacyProject):v<26?FIELD_OFFSET(Project,spec.omittedLines):sizeof(Project);}
static unsigned payloadStart(unsigned v,int count,int bars){
    unsigned extra=v>=27&&bars>OLD_BARS?count*(bars-OLD_BARS)*(sizeof(Signature)+1):0;
    return headerSize(v)+((extra+3)&~3u);
}
static unsigned onsetStart(Project *p){
    return payloadStart(p->version,p->spec.count,p->spec.bars);
}
static void readSpec(Project *p,SystemSpec *c){
    ZeroMemory(c,sizeof *c);
    if(p->version>=12){
        DiskSpec *d=&p->spec;
        CopyMemory(c,d,FIELD_OFFSET(DiskSpec,change));
        CopyMemory(&c->pageHeight,&d->pageHeight,headerSize(p->version)-FIELD_OFFSET(Project,spec.pageHeight));
        BYTE *extra=(BYTE *)(p+1);
        for(int a=0;a<STAVES;a++){
            CopyMemory(c->change[a],d->change[a],sizeof d->change[a]);
            CopyMemory(c->rule[a],d->rule[a],sizeof d->rule[a]);
            if(p->version>=27&&a<c->count&&c->bars>OLD_BARS){
                unsigned n=c->bars-OLD_BARS;
                CopyMemory(c->change[a]+OLD_BARS,extra,n*sizeof(Signature));extra+=n*sizeof(Signature);
                CopyMemory(c->rule[a]+OLD_BARS+1,extra,n);extra+=n;
            }
        }
        return;
    }
    static LegacySystemSpec old;ZeroMemory(&old,sizeof old);CopyMemory(&old,&p->spec,headerSize(p->version)-FIELD_OFFSET(Project,spec));
    (*c).count=old.count;
    (*c).left=old.left;
    (*c).right=old.right;
    (*c).bars=old.bars;
    (*c).num=old.num;
    (*c).den=old.den;
    (*c).common=old.common;
    (*c).keySig=old.keySig;
    (*c).line=old.line;
    (*c).group=old.group;
    (*c).gap=old.gap;
    (*c).plate=old.plate;
    (*c).pageHeight=old.pageHeight;
    (*c).pageTop=old.pageTop;
    CopyMemory((*c).bass,old.bass,sizeof old.bass);
    CopyMemory((*c).layers,old.layers,sizeof old.layers);
    CopyMemory((*c).gaps,old.gaps,sizeof old.gaps);
    CopyMemory((*c).leftInset,old.leftInset,sizeof old.leftInset);
    CopyMemory((*c).rightInset,old.rightInset,sizeof old.rightInset);
    CopyMemory((*c).join,old.join,sizeof old.join);
    CopyMemory((*c).ras,old.ras,sizeof old.ras);
    for(int a=0;a<LEGACY_STAVES;a++){
        CopyMemory(c->change[a],old.change[a],sizeof old.change[a]);
        CopyMemory(c->rule[a],old.rule[a],sizeof old.rule[a]);
    }
    CopyMemory((*c).pair,old.pair,sizeof old.pair);
    CopyMemory((*c).next,old.next,sizeof old.next);
}
static void writeSpec(Project *p,const SystemSpec *c){
    if(p->version>=12){
        DiskSpec *d=&p->spec;
        CopyMemory(d,c,FIELD_OFFSET(DiskSpec,change));
        CopyMemory(&d->pageHeight,&c->pageHeight,headerSize(p->version)-FIELD_OFFSET(Project,spec.pageHeight));
        BYTE *extra=(BYTE *)(p+1);
        for(int a=0;a<STAVES;a++){
            CopyMemory(d->change[a],c->change[a],sizeof d->change[a]);
            CopyMemory(d->rule[a],c->rule[a],sizeof d->rule[a]);
            if(p->version>=27&&a<c->count&&c->bars>OLD_BARS){
                unsigned n=c->bars-OLD_BARS;
                CopyMemory(extra,c->change[a]+OLD_BARS,n*sizeof(Signature));extra+=n*sizeof(Signature);
                CopyMemory(extra,c->rule[a]+OLD_BARS+1,n);extra+=n;
            }
        }
        return;
    }
    static LegacySystemSpec old;ZeroMemory(&old,sizeof old);
    old.count=(*c).count;
    old.left=(*c).left;
    old.right=(*c).right;
    old.bars=(*c).bars;
    old.num=(*c).num;
    old.den=(*c).den;
    old.common=(*c).common;
    old.keySig=(*c).keySig;
    old.line=(*c).line;
    old.group=(*c).group;
    old.gap=(*c).gap;
    old.plate=(*c).plate;
    old.pageHeight=(*c).pageHeight;
    old.pageTop=(*c).pageTop;
    CopyMemory(old.bass,(*c).bass,sizeof old.bass);
    CopyMemory(old.layers,(*c).layers,sizeof old.layers);
    CopyMemory(old.gaps,(*c).gaps,sizeof old.gaps);
    CopyMemory(old.leftInset,(*c).leftInset,sizeof old.leftInset);
    CopyMemory(old.rightInset,(*c).rightInset,sizeof old.rightInset);
    CopyMemory(old.join,(*c).join,sizeof old.join);
    CopyMemory(old.ras,(*c).ras,sizeof old.ras);
    for(int a=0;a<LEGACY_STAVES;a++){
        CopyMemory(old.change[a],c->change[a],sizeof old.change[a]);
        CopyMemory(old.rule[a],c->rule[a],sizeof old.rule[a]);
    }
    CopyMemory(old.pair,(*c).pair,sizeof old.pair);
    CopyMemory(old.next,(*c).next,sizeof old.next);
    CopyMemory(&p->spec,&old,headerSize(p->version)-FIELD_OFFSET(Project,spec));
}

typedef struct {int a,t;Event e;} Onset;
/* Versions 1 and 2 have the same fixed onset prefix. */
#define OLD_ONSET ((unsigned)FIELD_OFFSET(Onset,e.signX))
static unsigned onsetSize(unsigned version){return version<3?OLD_ONSET:version==3?FIELD_OFFSET(Onset,e.countGrace):version<6?FIELD_OFFSET(Onset,e.restSteps):version==6?FIELD_OFFSET(Onset,e.barRest):version<13?FIELD_OFFSET(Onset,e.cross):version<15?FIELD_OFFSET(Onset,e.slot):version<16?FIELD_OFFSET(Onset,e.innerOffset):version<17?FIELD_OFFSET(Onset,e.tremDelta):version<19?FIELD_OFFSET(Onset,e.small):version<21?FIELD_OFFSET(Onset,e.signVisibility):version<23?FIELD_OFFSET(Onset,e.display):version<24?FIELD_OFFSET(Onset,e.dotX):sizeof(Onset);}
static unsigned markSize(unsigned version){return version==1?OLD_MARK_SIZE:version<4?FIELD_OFFSET(Mark,cue):version==4?FIELD_OFFSET(Mark,hidden):version<7?FIELD_OFFSET(Mark,line):version<8?FIELD_OFFSET(Mark,edge):version<19?FIELD_OFFSET(Mark,startGrace):version<20?FIELD_OFFSET(Mark,lineFlags):version<21?FIELD_OFFSET(Mark,exempt):sizeof(Mark);}
static DWORD checksum(Project *p,DWORD size){
    DWORD h=2166136261u;
    for(DWORD i=12;i<size;i++)h=(h^((BYTE *)p)[i])*16777619u;
    return h;
}
static int validMeter(int n,int d){return n>=1&&n<=16&&d>=1&&d<=32&&!(d&(d-1));}
static int validProject(Project *p,DWORD size){
    if(size<LEGACY_HEADER||size<headerSize(p->version))return 0;
    static SystemSpec spec;SystemSpec *c=&spec;
    if(p->magic!=0x31535255||(p->version<1||p->version>27)||p->count<0||p->count>STAVES*LIMIT||
       p->markCount<0||p->markCount>MAXMARK||
       (p->version>=27&&(p->spec.count<1||p->spec.count>STAVES||p->spec.bars<1||p->spec.bars>BAR_CAPACITY))||
       size!=onsetStart(p)+p->count*onsetSize(p->version)+p->markCount*markSize(p->version)+(p->version>=9?sizeof(StaffEdits):0)||
       checksum(p,size)!=p->checksum)return 0;
    readSpec(p,c);
    if(p->version<12&&(c->count>LEGACY_STAVES||c->group>LEGACY_GROUPS))return 0;
    if(p->version>=9){
        StaffEdits *set=(StaffEdits *)((BYTE *)p+size-sizeof(StaffEdits));
        if(!validStaffEdits(set)||(p->version<25&&hasColumnEdits(set)))return 0;
    }
    if(c->count<1||c->count>STAVES||c->bars<1||c->bars>(p->version<27?OLD_BARS:BAR_CAPACITY)||
       !validMeter(c->num,c->den)||c->group<0||c->group>GROUPS||
       c->keySig < -7||c->keySig>7||(unsigned)c->plate>5000||
       (unsigned)c->left>20000||(unsigned)c->right>20000||(unsigned)c->gap>5000)return 0;
    if(p->version>=6&&(!validPairs(c)||(unsigned)c->pageHeight>5000||(unsigned)c->pageTop>5001))return 0;
    for(int j=0;j<c->group;j++){
        Group g=c->layers[j];
        if(g.top<0||g.bottom<=g.top||g.bottom>=c->count||g.kind<1||g.kind>(p->version>=14?SUBBRACKET:p->version>=11?6:2))return 0;
        if(g.kind==SUBBRACKET&&bracketParent(c,j,g.top,g.bottom)<0)return 0;
    }
    for(int a=0;a<STAVES;a++){
        if(c->omittedLines[a]>5)return 0;
        if((unsigned)c->bass[a]>=(p->version<8?2:C_COUNT))return 0;
        if(p->version>=8){
            Signature q=c->next[a].sig;
            if(c->next[a].clef>C_COUNT||q.key>15||(q.num&&!validMeter(q.num,q.den)))return 0;
        }
        if(p->version>=5)for(int b=0;b<=max(c->bars,OLD_BARS);b++)if(c->rule[a][b]>=BL_TYPES)return 0;
        if((unsigned)c->gaps[a]>5000||(unsigned)c->leftInset[a]>20000||
           (unsigned)c->rightInset[a]>20000||(c->ras[a]&&(c->ras[a]<100||c->ras[a]>10000)))return 0;
        for(int j=0;j<max(c->bars,OLD_BARS);j++){
            Signature q=c->change[a][j];
            if(q.key>15||(q.num&&!validMeter(q.num,q.den)))return 0;
        }
        if(a<c->count&&barStart(c,a,c->bars)>(p->version<27?LIMIT/2:tickLimit(c)))return 0;
    }
    BYTE *o=(BYTE *)p+onsetStart(p);
    int prev=-1,next=0;
    for(int i=0;i<p->count;i++){
        Onset record={0};unsigned bytes=onsetSize(p->version);
        CopyMemory(&record,o+i*bytes,bytes);
        int a=record.a,t=record.t;Event *e=&record.e;
        for(int k=0;k<4;k++)if(e->tremDelta[k] < -480||e->tremDelta[k]>480)return 0;
        int mask=p->version>=18?~TUP_FLIP:-1;
        if(e->beamEdge < -1||e->beamEdge>1||e->beamHidden>1||e->weightOverride>70||e->stemOverride>70||
            (e->beamEdge&&(!e->dur||e->beamEnd<t))||e->restClearance>51)return 0;
        if(e->cut>8||e->trem < -4||e->trem>4||e->innerHide>1||(e->innerMode&mask)>2)return 0;
        if(p->version>=24)for(int j=0;j<=MAX_GRACE;j++)
            if(e->dotX[j]<-3200||e->dotX[j]>3200)return 0;
        if(p->version>=23){
            for(int j=0;j<MAXNOTES;j++)if(e->display[j]<=-STAVES||e->display[j]>=STAVES)return 0;
        }
        int reach=p->version>=23?STAVES-1:1;
        if(e->cross < -reach||e->cross>reach||(e->bracketMode&mask)>2||e->hideNumber>1)return 0;
        if(a<0||a>=c->count||a<prev||t<0||t>=barStart(c,a,c->bars)||(a==prev&&t<next)||
           t+e->dur>barStart(c,a,barAt(c,a,t)+1)||e->n>MAXNOTES||e->dots>4||
           e->clef>(p->version<8?2:C_COUNT)||e->actual>9||e->normal>9||e->written>4096||
           (e->actual&&(!e->written||!e->normal||e->index>=e->actual))||
           (e->beamEnd&&((e->beamEnd<t||(!e->beamEdge&&e->beamEnd==t))||e->beamEnd>=barStart(c,a,c->bars)))||
           (!e->dur&&((!e->clef&&!e->countGrace)||e->n||e->beamEnd)))return 0;
        if(!slotValid(e,t,barStart(c,a,barAt(c,a,t)+1))||(e->slot.unit&&slotStart(t,e)<barStart(c,a,barAt(c,a,t))))return 0;
        if(p->version>=10&&(e->stemY < -320||e->stemY>320))return 0;
        if((unsigned)e->barRest>1||e->xOffset < -3200||e->xOffset>3200)return 0;
        if(e->barRest&&(e->n||e->written!=WHOLE||t!=barStart(c,a,barAt(c,a,t))||
            t+e->dur!=barStart(c,a,barAt(c,a,t)+1)))return 0;
        if((unsigned)e->hidden>(p->version>=22?NEGLECT:1)||e->restSteps < -64||e->restSteps>64||e->countGrace>MAX_GRACE||e->cue>1)return 0;
        int through=-1;
        for(int j=0;j<e->countGrace;j++){
            GraceEdit q=e->small[j];
            if(q.cross< -reach||q.cross>reach||q.stem==3||q.dots>4||q.trem< -4||q.trem>4)return 0;
            if(q.end){
                if(j<=through||q.end<=j||q.end>=e->countGrace)return 0;
                through=q.end;
            }
            if(j<=through&&e->grace[j].level<3)return 0;
            Grace *g=e->grace+j;
            if(g->pitch>(p->version>=12?MAXPITCH:60)||g->level>7||g->sign>5||g->slash>1||g->cue>1)return 0;
        }
        for(int j=0;j<e->n;j++)if(e->p[j]>(p->version>=12?MAXPITCH:60)||e->signX[j]<-3200||e->signX[j]>3200)return 0;
        prev=a;next=t+max(1,e->dur);
    }
    for(int i=0;i<p->markCount;i++){
        Mark *m=(Mark *)((o+p->count*onsetSize(p->version))+i*markSize(p->version));
        if(p->version>=21&&(m->inkId>0x7ffffff||m->inherit>3||m->exempt>1||(m->targets&~MASK_ALL)||
           (m->kind==TAPE&&(m->delta[1].x<1||m->delta[1].y<1))))return 0;
        if(m->kind==STIMME&&(m->code!=HAUPT&&m->code!=NEBEN&&
            (m->code!=STIMME_END||stimmePair(m))))return 0;
        if(p->version>=20&&m->lineFlags&&(!linear(m->kind)||
            (m->lineFlags&~(OTTAVA|DASH_HOOKS|FIXED_GAP))||
            ((m->lineFlags&OTTAVA)&&m->kind!=LIN)))return 0;
        if(p->version>=19&&(m->startGrace>MAX_GRACE||m->endGrace>MAX_GRACE))return 0;
        if(p->version>=8&&m->edge){
            if((m->edge!=1&&m->edge!=-1)||m->end!=m->t||
               !(m->kind<=TIE||wedge(m->kind)||(m->kind>=GLI&&m->kind<=LIN)))return 0;
        }
        if(p->version>=7&&linear(m->kind)&&!validLine(m->line))return 0;
        if(p->version>=4&&(unsigned)m->cue>1)return 0;
        if(p->version>=5&&(unsigned)m->hidden>(p->version>=22?NEGLECT:1))return 0;
        if(wedge(m->kind)&&(unsigned)m->code>160)return 0;
        if(m->kind==SPACER&&(m->t!=m->end||m->code<1||m->code>500))return 0;
        if(m->kind==STAFFLABEL&&(m->a<0||m->code<m->a||m->code>=c->count||m->t||m->end))return 0;
        if(p->version>=2){
            RichLabel *q=&m->rich;
            if(q->count<0||q->count>RUNS||q->chars[255])return 0;
            for(int j=0;j<q->count;j++){
                TextRun *r=&q->run[j];
                if(r->start<0||r->start>=lstrlenW(q->chars)||r->family[LF_FACESIZE-1]||
                   r->twips<20||r->twips>10000||(j?r->start<=q->run[j-1].start:r->start!=0))return 0;
            }
        }
        if(m->a<0||m->a>=c->count||m->t<0||m->end<m->t||
           m->end>=barStart(c,m->a,c->bars)||m->kind<SLUR||m->kind>(p->version==1?ORNAMENT:p->version<7?DIMIN:p->version<11?LIN:p->version<12?SPACER:p->version<21?STAFFLABEL:p->version<27?TAPE:STIMME)||
           (m->side!=1&&m->side!=-1)||m->text[sizeof m->text-1])return 0;
        for(int j=0;j<=4;j++)if(m->delta[j].x < -50000||m->delta[j].x>50000||
            m->delta[j].y < -50000||m->delta[j].y>50000)return 0;
    }
    return 1;
}
static Project *packSlice(DWORD *bytes){
    Score *src=s.preview?&draft:&s;
    /* Leave slices that use only legacy features readable by 22c. */
    int count=0,version=7,stemOffsets=0,tips=0,details=0,extended=0,flexible=0,wide=cfg.count>LEGACY_STAVES||cfg.group>LEGACY_GROUPS||cfg.left>5000||cfg.right>5000;
    for(int a=0;a<STAVES;a++)
        if(cfg.bass[a]>1||cfg.next[a].clef||cfg.next[a].sig.num||cfg.next[a].sig.key)version=8;
    int shiftedDots=0,routing=0,neglect=0,modern=0,flipped=0,graceEdits=0;
    for(int i=0;i<nmarks;i++)if(marks[i].startGrace||marks[i].endGrace)graceEdits=1;
    for(int i=0;i<nmarks;i++)if(marks[i].edge)version=8;
    for(int a=0;a<cfg.count;a++)for(int t=0,stopTick=endOf(a);t<stopTick;t++){
        Event *e=&src->notes[a][t];
        if(e->hidden==NEGLECT||e->graceNeglect||(e->signVisibility&(e->signVisibility>>1)&0x55555555u))neglect=1;
        if(e->signVisibility||e->partVisibility||e->signExempt||e->tupleExempt||e->beamEdge||e->beamReach||e->beamHidden||e->graceBeamHidden||e->exempt||
           e->graceExempt||e->beamExempt||e->tupletHidden||e->stemOverride||e->weightOverride||e->restClearance||(e->hidden&&e->n))modern=1;
        if(e->clef>2)version=8;
        for(int j=0;j<e->countGrace;j++){
            GraceEdit q=e->small[j];
            if(q.end||q.stem||q.cut||q.x||q.tip||q.signX||q.dots||q.hidden||q.trem||q.cross)graceEdits=1;
        }
        if(movedEvent(e))routing=1;
        for(int j=0;j<=e->countGrace;j++)if(e->dotX[j])shiftedDots=1;
        for(int j=0;j<e->countGrace;j++)if(e->small[j].cross)routing=1;
        if(e->cross||e->numberX||e->numberY||e->bracketX||e->bracketY||e->hideNumber||e->bracketMode)extended=1;
        if(e->stemY)stemOffsets=1;
        if((e->innerMode|e->bracketMode)&TUP_FLIP)flipped=1;
        if(e->slot.unit)flexible=1;
        for(int k=0;k<4;k++)if(e->tremDelta[k])tips=1;
        if(e->cut||e->trem||e->innerMode||e->innerHide)details=1;
        for(int k=0;k<4;k++)if(e->fine[k]||e->innerOffset[k])details=1;
        for(int j=0;j<e->n;j++)if(e->p[j]>60)wide=1;
        for(int j=0;j<e->countGrace;j++)if(e->grace[j].pitch>60)wide=1;
        if(e->dur||e->clef||e->countGrace)count++;
    }
    if(staffEdits.count)version=9;
    if(stemOffsets)version=10;
    for(int i=0;i<nmarks;i++)if(marks[i].kind==SPACER)version=11;
    for(int i=0;i<cfg.group;i++)if(cfg.layers[i].kind>2)version=11;
    if(wide)version=12;
    for(int a=0;a<cfg.count;a++)if(cfg.leftInset[a]>5000||cfg.rightInset[a]>5000)version=12;
    for(int j=0;j<nmarks;j++)if(marks[j].kind==STAFFLABEL)version=12;
    for(int a=0;a<cfg.count;a++)if(cfg.change[a][0].num||cfg.change[a][0].key)version=12;
    if(extended)version=13;
    for(int i=0;i<cfg.group;i++)if(cfg.layers[i].kind==SUBBRACKET)version=14;
    if(flexible)version=15;
    if(details)version=16;
    if(tips)version=17;
    if(flipped)version=18;
    if(graceEdits)version=19;
    for(int i=0;i<nmarks;i++)if(marks[i].lineFlags)version=20;
    for(int i=0;i<nmarks;i++)if(marks[i].kind==TAPE||marks[i].exempt||marks[i].inherit||marks[i].inkId)modern=1;
    for(int i=0;i<staffEdits.count;i++)if(staffEdits.item[i].ref.kind>=SC_BAR||staffEdits.item[i].exempt)modern=1;
    if(modern)version=21;
    for(int i=0;i<nmarks;i++)if(marks[i].hidden==NEGLECT)neglect=1;
    for(int i=0;i<staffEdits.count;i++)if(staffEdits.item[i].hidden==NEGLECT)neglect=1;
    if(neglect)version=22;
    if(routing)version=23;
    if(shiftedDots)version=24;
    if(hasColumnEdits(&staffEdits))version=25;
    for(int a=0;a<cfg.count;a++)if(cfg.omittedLines[a])version=26;
    for(int j=0;j<nmarks;j++)if(linear(marks[j].kind)&&marks[j].line.pattern==TRILL_LINE)version=26;
    if(cfg.bars>OLD_BARS)version=27;
    for(int i=0;i<staffEdits.count;i++){
        StaffRef r=staffEdits.item[i].ref;
        if(((r.kind==SC_KEY||r.kind==SC_TIME||r.kind==SC_BAR)&&r.at>OLD_BARS)||
           ((r.kind==SC_COLUMN||r.kind==SC_CLEF)&&r.at>=LIMIT/2))version=27;
    }
    for(int a=0;a<cfg.count;a++)if(endOf(a)>LIMIT/2)version=27;
    for(int j=0;j<nmarks;j++)if(marks[j].kind==STIMME)version=27;
    DWORD size=(version>=9?sizeof(StaffEdits):0)+payloadStart(version,cfg.count,cfg.bars)+count*onsetSize(version)+nmarks*markSize(version);
    Project *p=GlobalAlloc(GPTR,size);if(!p)return 0;
    p->magic=0x31535255;p->version=version;p->count=count;writeSpec(p,&cfg);
    p->aligned=src->aligned;p->markCount=nmarks;
    BYTE *o=(BYTE *)p+onsetStart(p);
    for(int a=0;a<cfg.count;a++)for(int t=0,stopTick=endOf(a);t<stopTick;t++){
        Event *e=&src->notes[a][t];
        if(e->dur||e->clef||e->countGrace){Onset item={a,t,*e};CopyMemory(o,&item,onsetSize(version));o+=onsetSize(version);}
    }
    for(int i=0;i<nmarks;i++){CopyMemory(o,marks+i,markSize(version));o+=markSize(version);}
    if(version>=9){
        /* The allocation is zeroed. Never write obsolete edit records. */
        CopyMemory(o,&staffEdits,FIELD_OFFSET(StaffEdits,item)+staffEdits.count*sizeof(StaffOffset));
    }
    p->checksum=checksum(p,size);
    if(!validProject(p,size)){GlobalFree(p);return NULL;}
    *bytes=size;return p;
}
static void unpackSlice(Project *p){
        readSpec(p,&cfg);setup=0;
        if(assembly){
            for(int a=0;a<cfg.count;a++)ZeroMemory(s.notes[a],(endOf(a)+1)*sizeof(Event));
            focusGrace=anchorGrace=s.staff=s.t=s.preview=0;selected=editA=anchor=-1;noteFocus=0;
        }else reset();
        dotStaff=-1;s.aligned=p->aligned;
        BYTE *o=(BYTE *)p+onsetStart(p);
        for(int i=0;i<p->count;i++){
            Onset item={0};unsigned bytes=onsetSize(p->version);
            CopyMemory(&item,o+i*bytes,bytes);
            if(p->version<10)item.e.stemY=0;
            if(p->version<22)item.e.graceNeglect=0;
            s.notes[item.a][item.t]=item.e;
        }
        dropStaffChoice();staffEdits.count=0;
        if(p->version>=9)CopyMemory(&staffEdits,o+p->count*onsetSize(p->version)+p->markCount*markSize(p->version),sizeof staffEdits);
        if(p->version<21)for(int j=0;j<staffEdits.count;j++)staffEdits.item[j].exempt=0;
        nmarks=p->markCount;
        for(int i=0;i<nmarks;i++){
            ZeroMemory(marks+i,sizeof(Mark));
            CopyMemory(marks+i,(o+p->count*onsetSize(p->version))+i*markSize(p->version),markSize(p->version));
            freezeLineHeight(marks+i);
            if(p->version>=2)continue;
            for(int j=0;j<5;j++){marks[i].delta[j].x*=4;marks[i].delta[j].y*=4;}
        }
        s.t=tail(0);s.pitch=center(0);notice="Project opened in Input";
    
}
/* One live editor, packed records for the other slices. */

#define FILE_LIMIT (128u*1024*1024)
/* Transient Engrave snapshot. Keep only printable onsets and staff
   boundaries. Slot replacement invalidates it, and it never goes on disk. */
typedef struct {int x;unsigned short tick;BYTE staff,gap;} PlacedOnset;
typedef struct {
    int width,reference,extra,shortage,count,last[STAVES],gap[STAVES];
    int *bar; /* Only active staves and boundaries, after the onset records. */
    PlacedOnset onset[];
} Positions;
static int systemHeadWidth(void);
static Positions *freezePositions(void){
    int count=0;
    for(int a=0;a<cfg.count;a++)for(int t=0,stopTick=endOf(a);t<=stopTick;t++){
        Event *e=&s.notes[a][t];
        if(e->dur||e->clef||e->countGrace||t==stopTick)count++;
    }
    int slots=count+2*nmarks,stride=cfg.bars+1;
    Positions *p=GlobalAlloc(GPTR,sizeof *p+slots*sizeof(PlacedOnset)+cfg.count*stride*sizeof(int));
    if(!p)return NULL;
    p->bar=(int *)(p->onset+slots);
    /* Resolve the same frozen constraints as the editor at origin zero.
       Never call captureSpacing here. Uncommitted offsets stay graphical. */
    p->width=plateWidth();p->reference=sliceSpace();
    layoutAfterHead(cfg.left+systemHeadWidth(),p->width-cfg.right);
    p->extra=overflow;p->shortage=crowding;
    for(int a=0;a<cfg.count;a++){
        CopyMemory(p->bar+a*stride,lines[a],stride*sizeof(int));
        p->last[a]=barX[a];p->gap[a]=signGap[a];
        for(int t=0,stopTick=endOf(a);t<=stopTick;t++){
            Event *e=&s.notes[a][t];
            if(e->dur||e->clef||e->countGrace||t==stopTick)
                p->onset[p->count++]=(PlacedOnset){xpos[a][t],t,a,onsetGap[a][t]};
        }
    }
    for(int i=0;i<nmarks;i++)if(marks[i].kind!=TAPE&&byTime(marks[i].kind)){
        int a=marks[i].a,t=marks[i].t,u=marks[i].end;
        p->onset[p->count++]=(PlacedOnset){rhythmX[a][t],t,a+STAVES,0};
        p->onset[p->count++]=(PlacedOnset){rhythmX[a][u],u,a+STAVES,0};
    }
    return p;
}
/* The owning slice lends its positions to one paint call. A later
   export cannot accidentally reuse the previous page's coordinates. */
static int restorePositions(const Positions *p,int origin){
    if(!p)return 0;
    /* Frozen X coordinates include the displacement. Rebuild the matching
       voice offsets for the accidental columns of this slice. */
    resolveColumns();
    overflow=p->extra;crowding=p->shortage;
    for(int a=0;a<cfg.count;a++){
        for(int b=0;b<=cfg.bars;b++)lines[a][b]=origin+p->bar[a*(cfg.bars+1)+b];
        barX[a]=origin+p->last[a];signGap[a]=p->gap[a];
        outgoingX[a]=local(a,lines[a-merged(a)][cfg.bars]*4)-MulDiv(outgoingGap,40,100);
    }
    for(int i=0;i<p->count;i++){
        PlacedOnset q=p->onset[i];
        if(q.staff>=STAVES){rhythmX[q.staff-STAVES][q.tick]=origin+q.x;continue;}
        xpos[q.staff][q.tick]=origin+q.x;onsetGap[q.staff][q.tick]=q.gap;
    }
    return 1;
}
typedef struct {Project *data;DWORD bytes;Positions *positions;} Slot;
static Slot slices[MAX_SLICES];
static WCHAR projectPath[MAX_PATH];
static int pathChanged;
static void clearSlices(void){
    projectPath[0]=0;pathChanged=1;
    for(int i=0;i<sliceCount;i++){
        if(slices[i].data)GlobalFree(slices[i].data);
        if(slices[i].positions)GlobalFree(slices[i].positions);
    }
    ZeroMemory(slices,sizeof slices);ZeroMemory(placements,sizeof placements);pageTexts.count=0;listDirty=1;sliceIndex=0;sliceCount=1;
}
static int storeSlice(void){
    Slot *at=&slices[sliceIndex];DWORD bytes;
    Project *p=packSlice(&bytes);if(!p)return 0;
    Positions *positions=s.preview?freezePositions():NULL;
    if(s.preview&&!positions){GlobalFree(p);return 0;}
    if(at->positions)GlobalFree(at->positions);
    at->positions=positions;
    if(at->data)GlobalFree(at->data);
    at->data=p;at->bytes=bytes;return 1;
}
static int appendSlice(void){
    if(sliceCount>=MAX_SLICES||!storeSlice())return 0;
    listDirty=1;sliceIndex=sliceCount++;return 1;
}
static void resetView(void);
static int goSlice(int index){
    if(index<0||index>=sliceCount||setup)return 0;
    if(index==sliceIndex)return 1;
    int engrave=s.preview;
    if(!storeSlice())return 0;
    sliceIndex=index;unpackSlice(slices[index].data);resetView();
    if(engrave)preview();
    return 1;
}
typedef struct {
    DWORD magic,version,hash;
    int count,current;
    WCHAR styleFile[MAX_PATH];
} Book;
typedef struct {Paper sheet;Placement placement[MAX_SLICES];} PageData;
#define BOOK_MAGIC 0x31425355u
/* Books 6/7 save an explicitly applied style. Keep the original field
   order stable and default future fields when reading this record. */
typedef struct {int modified,values[47];WCHAR family[LF_FACESIZE];} SavedStyle;
static int decodeStyle(const SavedStyle *p,StyleValues *v){
    if((unsigned)p->modified>1||!p->family[0]||p->family[LF_FACESIZE-1])return 0;
    styleValues(v,1);
    for(int i=0;i<47;i++){
        int n=p->values[i];
        if(n<fields[i].minVal||n>fields[i].maxVal)return 0;
        v->v[i]=n;
    }
    lstrcpyW(v->family,p->family);
    return badPair(v)<0;
}
static int saveProject(const WCHAR *path){
    if(!assembly&&!storeSlice())return 0;
    DWORD size=sizeof(Book)+sizeof(PageData)+(styleAttached?sizeof(SavedStyle):0)+(pageTexts.count?sizeof(PageTexts):0);
    for(int i=0;i<sliceCount;i++){
        if(slices[i].bytes>FILE_LIMIT-size-4)return 0;
        size+=4+slices[i].bytes;
    }
    Book *p=GlobalAlloc(GPTR,size);if(!p)return 0;
    p->magic=BOOK_MAGIC;p->version=pageTexts.count?3:2;
    for(int i=0;i<sliceCount;i++)if(placements[i].shift)p->version=pageTexts.count?5:4;p->count=sliceCount;p->current=sliceIndex;
    if(styleAttached)p->version=pageTexts.count?7:6;
    lstrcpynW(p->styleFile,*missingStyle?missingStyle:activeStylePath,MAX_PATH);
    PageData *pages=(PageData *)(p+1);pages->sheet=paper;
    CopyMemory(pages->placement,placements,sizeof placements);
    BYTE *out=(BYTE *)(pages+1);
    if(styleAttached){
        SavedStyle *snapshot=(SavedStyle *)out;
        snapshot->modified=activeModified;
        for(int i=0;i<47;i++)snapshot->values[i]=*fields[i].live;
        lstrcpynW(snapshot->family,textFamily,LF_FACESIZE);
        out+=sizeof *snapshot;
    }
    if(pageTexts.count){CopyMemory(out,&pageTexts,FIELD_OFFSET(PageTexts,item)+pageTexts.count*sizeof(PageText));out+=sizeof(PageTexts);}
    for(int i=0;i<sliceCount;i++){
        DWORD len=slices[i].bytes;
        CopyMemory(out,&len,4);CopyMemory(out+4,slices[i].data,len);out+=4+len;
    }
    p->hash=checksum((Project *)p,size);
    WCHAR tmp[MAX_PATH];int ok=0;
    if(lstrlenW(path)<MAX_PATH-5){
        lstrcpyW(tmp,path);lstrcatW(tmp,L".tmp");
        HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f!=INVALID_HANDLE_VALUE){
            DWORD done;
            ok=WriteFile(f,p,size,&done,NULL)&&done==size&&FlushFileBuffers(f);
            CloseHandle(f);
            ok=ok&&MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
            if(!ok)DeleteFileW(tmp);
        }
    }
    GlobalFree(p);return ok;
}
static void loadProjectStyle(const WCHAR *project,const WCHAR *ref){
    StyleValues v;int bad;activeModified=0;
    if(ref&&*ref){
        const WCHAR *leaf=ref;
        for(const WCHAR *p=ref;*p;p++)if(*p=='\\'||*p=='/')leaf=p+1;
        int n=lstrlenW(leaf);
        if(n>4&&!lstrcmpiW(leaf+n-4,L".ini")){
            WCHAR localPath[MAX_PATH];lstrcpynW(localPath,project,MAX_PATH);
            int i=lstrlenW(localPath);
            while(i&&localPath[i-1]!='\\'&&localPath[i-1]!='/')i--;
            if(ref[1]==':'&&ref[2]=='\\'&&GetDriveTypeW((WCHAR[]){ref[0],':','\\',0})==DRIVE_FIXED&&readStyleFile(ref,&v,&bad)){
                installStyle(&v,ref);return;
            }
            if(i&&i+n<MAX_PATH){
                lstrcpyW(localPath+i,leaf);
                if(readStyleFile(localPath,&v,&bad)){installStyle(&v,localPath);return;}
            }
        }
    }
    settings();
    if(ref&&*ref){lstrcpynW(missingStyle,ref,MAX_PATH);notice="Linked style unavailable. Using default house style.";}
}
static int openProject(const WCHAR *path){
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    DWORD high=0,size=GetFileSize(f,&high),done;
    BYTE *data=(!high&&size>=LEGACY_HEADER&&size<=FILE_LIMIT)?GlobalAlloc(GPTR,size):NULL;
    int ok=data&&ReadFile(f,data,size,&done,NULL)&&done==size;
    CloseHandle(f);
    if(!ok){if(data)GlobalFree(data);return 0;}
    Book *book=(Book *)data;
    int multi=book->magic==BOOK_MAGIC;
    int count=1,current=0;
    DWORD off=0;
    PageData *pages=NULL;PageTexts *texts=NULL;
    SavedStyle *snapshot=NULL;StyleValues saved;
    if(multi){
        count=book->count;current=book->current;off=sizeof(Book);
        ok=size>=sizeof(Book)&&book->version>=1&&book->version<=7&&book->hash==checksum((Project *)book,size)&&count>0&&count<=MAX_SLICES&&
           current>=0&&current<count&&!book->styleFile[MAX_PATH-1];
        if(ok&&book->version>=2){
            off+=sizeof(PageData);pages=(PageData *)(book+1);
            ok=off<=size&&validPaper(pages->sheet);
            for(int j=0;ok&&j<count;j++)if((unsigned)pages->placement[j].breakBefore>1||
                pages->placement[j].shift < -(book->version>=4?MAX_SHIFT:60000)||pages->placement[j].shift>(book->version>=4?MAX_SHIFT:60000))ok=0;
        }
        if(ok&&book->version>=6){
            snapshot=(SavedStyle *)(data+off);off+=sizeof *snapshot;
            ok=off<=size&&decodeStyle(snapshot,&saved);
        }
        if(ok&&(book->version==3||book->version==5||book->version==7)){texts=(PageTexts *)(data+off);off+=sizeof(PageTexts);ok=off<=size&&validPageTexts(texts);}
    }
    static Slot incoming[MAX_SLICES];ZeroMemory(incoming,sizeof incoming);
    int built=0;
    while(ok&&built<count){
        DWORD len=size;
        if(multi){
            if(size-off<4){ok=0;break;}
            CopyMemory(&len,data+off,4);off+=4;
        }
        if(len>size-off||!validProject((Project *)(data+off),len)){ok=0;break;}
        Slot *item=incoming+built;
        item->data=GlobalAlloc(GPTR,len);
        if(!item->data){ok=0;break;}
        CopyMemory(item->data,data+off,len);item->bytes=len;
        off+=len;built++;
    }
    if(ok&&off==size){
        if(assembly)assemblyMode(NULL,0);
        clearSlices();paper=pages?pages->sheet:defaultPaper;
        if(pages)CopyMemory(placements,pages->placement,sizeof placements);
        if(texts)pageTexts=*texts;
        CopyMemory(slices,incoming,sizeof slices);
        sliceCount=count;sliceIndex=current;appending=0;
        loadProjectStyle(path,multi?book->styleFile:NULL);
        /* An available, unmodified link stays live. Applied edits take
           precedence. Preserve missing links for later reconnection. */
        if(snapshot&&(snapshot->modified||*missingStyle||!*book->styleFile)){
            int unavailable=!!*missingStyle;
            installStyle(&saved,unavailable?L"":book->styleFile);
            activeModified=snapshot->modified;
            if(unavailable){
                lstrcpynW(missingStyle,book->styleFile,MAX_PATH);
                notice="Linked style unavailable. Using the saved project style.";
            }
        }
        unpackSlice(slices[current].data);resetView();
        if(pages&&book->version<4)for(int i=0;i<count;i++)
            placements[i].shift=MulDiv(placements[i].shift,style.reference,40);
    }else{
        ok=0;for(int i=0;i<built;i++)GlobalFree(incoming[i].data);
    }
    GlobalFree(data);return ok;
}
enum {SAVE_AS=890};
static int writeDraft(const WCHAR *path){
    if(!saveProject(path))return 0;
    if(path!=projectPath)lstrcpynW(projectPath,path,MAX_PATH);
    pathChanged=1;notice="Project saved";return 1;
}
static int readDraft(const WCHAR *path){
    WCHAR target[MAX_PATH];lstrcpynW(target,path,MAX_PATH);
    if(!openProject(target))return 0;
    lstrcpynW(projectPath,target,MAX_PATH);pathChanged=1;return 1;
}
static void projectDialog(HWND win,int saving){
    if(saving&&setup){MessageBoxA(win,"Finish setup with INP or DONE before saving.","Ursus",MB_OK);return;}
    if(saving==1&&*projectPath){
        if(!writeDraft(projectPath))MessageBoxA(win,"Could not update the project. Use Save As to choose another location.","Ursus",MB_ICONERROR);
        InvalidateRect(win,NULL,FALSE);return;
    }
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *Picker)(LPOPENFILENAMEW);
    Picker pick=lib?(Picker)GetProcAddress(lib,saving?"GetSaveFileNameW":"GetOpenFileNameW"):NULL;
    WCHAR path[MAX_PATH]={0};
    if(saving)lstrcpynW(path,projectPath,MAX_PATH);
    OPENFILENAMEW dlg={0};dlg.lStructSize=OPENFILENAME_SIZE_VERSION_400W;
    dlg.hwndOwner=win;dlg.lpstrFile=path;dlg.nMaxFile=MAX_PATH;
    dlg.lpstrFilter=L"Ursus project (*.urs)\0*.urs\0";dlg.lpstrDefExt=L"urs";
    dlg.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(saving?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!pick)MessageBoxA(win,"File dialog unavailable.","Ursus",MB_OK);
    else if(pick(&dlg)){
        if(saving){
            if(!writeDraft(path))MessageBoxA(win,"Could not save. Try a different file name or folder.","Ursus",MB_ICONERROR);
        }else if(MessageBoxA(win,"Replace the current draft with the selected project?","Ursus",MB_YESNO|MB_DEFBUTTON2)==IDYES){
            if(readDraft(path)){ready();SetWindowTextA(entry,"");SetFocus(win);}
            else MessageBoxA(win,"Unreadable or incompatible Ursus project. Current draft retained.","Ursus",MB_ICONERROR);
        }
        InvalidateRect(win,NULL,FALSE);
    }
    if(lib)FreeLibrary(lib);
}








