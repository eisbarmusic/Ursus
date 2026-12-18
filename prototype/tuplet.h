/* pos is in outer written ticks. For an inner tuplet it denotes the
   start of the whole inner group. Round only at final time boundaries. */
static int slotTick(const Event *e,int extra){
    const TupleSlot *q=&e->slot;
    int den=q->n?q->n:1;
    int num=q->n?q->pos*den+(q->inside+extra)*q->m:q->pos+extra;
    return MulDiv(num,e->normal,e->actual*den);
}
static int slotStart(int t,const Event *e){return t-slotTick(e,0);}
static int slotStop(int t,const Event *e){return slotStart(t,e)+e->slot.unit*e->normal;}
static int innerStop(int t,const Event *e){
    return slotStart(t,e)+slotTick(e,e->slot.sub*e->slot.n-e->slot.inside);
}
static int slotValid(const Event *e,int t,int end){
    const TupleSlot *q=&e->slot;
    if(!q->unit)return !q->n&&!q->m&&!q->sub&&!q->pos&&!q->inside&&!q->vacant;
    if(!e->dur||!e->written||e->actual<2||!e->normal||e->barRest||q->vacant>1||(q->vacant&&e->n))return 0;
    if(q->unit>WHOLE||q->unit<16||(q->unit&(q->unit-1)))return 0;
    if(q->n){
        if(q->n<2||q->n>9||!q->m||q->m>9||q->sub<16||q->sub>WHOLE||(q->sub&(q->sub-1)))return 0;
        if(q->inside+e->written>q->n*q->sub)return 0;
    }else if(q->inside||q->sub||q->m)return 0;
    return q->pos+(q->n?q->m*q->sub:e->written)<=q->unit*e->actual&&
        slotStart(t,e)>=0&&slotStop(t,e)<=end&&slotTick(e,e->written)-slotTick(e,0)==e->dur;
}
static int pinnedOnset(int a,int t);
typedef struct {int tick;Event event;} TuplePiece;
typedef struct {TuplePiece piece[32];int count,start;} TuplePlan;
static int planPiece(TuplePlan *p,Event base,int writtenTicks){
    if(p->count>=32||writtenTicks<=0)return 0;
    int at=slotTick(&base,0),len=slotTick(&base,writtenTicks)-at;
    if(len<1||p->start+at+len>LIMIT)return 0;
    base.index=min(base.actual-1,base.slot.pos/base.slot.unit);
    base.written=writtenTicks;base.dur=len;
    p->piece[p->count++]=(TuplePiece){p->start+at,base};return 1;
}
static Event emptySlot(const Event *src){
    Event rest={0};rest.actual=src->actual;rest.normal=src->normal;
    rest.slot=src->slot;rest.slot.vacant=1;return rest;
}
static int commitPlan(int a,int t,TuplePlan *p,int stop){
    if(!p->count||p->piece[0].tick!=t||stop>endOf(a))return 0;
    int check=t;
    for(int j=0;j<p->count;j++){
        if(p->piece[j].tick!=check)return 0;
        check+=p->piece[j].event.dur;
    }
    if(check!=stop||!saveBatch(a))return 0;
    ZeroMemory(s.notes[a]+t,(stop-t)*sizeof(Event));
    for(int j=0;j<p->count;j++)s.notes[a][p->piece[j].tick]=p->piece[j].event;
    s.aligned=0;return 1;
}
/* Replace the minimum run of unused rests. A shorter value leaves
   binary rests through the end of the last consumed event. */
static int reshapeTuple(int a,int t,Event first,int amount,int n,int m,int unit){
    Event *row=s.notes[a],*e=row+t;
    static TuplePlan plan;plan.count=0;plan.start=slotStart(t,e);
    TupleSlot q=e->slot;
    int pos=q.n?q.inside:q.pos,limit=q.n?q.n*q.sub:e->actual*q.unit;
    if(amount<=0||pos+amount>limit||(n&&q.n))return 0;
    int used=0,stop=t;
    while(used<amount){
        if(stop>=endOf(a))return 0;
        Event *v=row+stop;
        if(!v->dur||!v->slot.unit||slotStart(stop,v)!=plan.start||q.n!=v->slot.n||
           (q.n&&(q.pos!=v->slot.pos||q.m!=v->slot.m||q.sub!=v->slot.sub))||
           (q.n?v->slot.inside:v->slot.pos)!=pos+used)return 0;
        if(stop!=t&&(!v->slot.vacant||v->countGrace||v->clef||v->beamEnd||pinnedOnset(a,stop)))return 0;
        used+=v->written;stop+=v->dur;
    }
    for(int u=t+1;u<stop;u++)if(row[u].clef||row[u].countGrace)return 0;
    if(n){
        first.slot.sub=unit;first.slot.n=n;first.slot.m=m;
        for(int i=0;i<n;i++){
            first.slot.inside=i*unit;
            if(!planPiece(&plan,first,unit))return 0;
            first=emptySlot(&first);
        }
    }else if(!planPiece(&plan,first,amount))return 0;
    while(amount<used){
        int d=WHOLE;
        while(d>used-amount)d/=2;
        Event rest=emptySlot(e);
        if(q.n)rest.slot.inside=pos+amount;else rest.slot.pos=pos+amount;
        if(!planPiece(&plan,rest,d))return 0;
        amount+=d;
    }
    return commitPlan(a,t,&plan,stop);
}
static void removeTuple(void){
    int a=s.staff,t=s.t;Event *e=&s.notes[a][t];
    if(!e->slot.unit){notice="Select a duration-first tuplet rest.";return;}
    int root=slotStart(t,e),inner=e->slot.n;
    int start=inner?root+MulDiv(e->slot.pos,e->normal,e->actual):root;
    int end=inner?innerStop(t,e):slotStop(t,e);
    if(start<0||end>endOf(a)||start>=end)return;
    for(int i=start;i<end;i++){
        Event *q=&s.notes[a][i];
        if((q->dur&&(!q->slot.vacant||slotStart(i,q)!=root))||q->countGrace||q->clef||pinnedOnset(a,i)){
            notice="Delete the entered events and attached marks first.";return;
        }
    }
    if(inner){
        static TuplePlan plan;plan.count=0;plan.start=root;
        Event rest=emptySlot(e);int count=rest.slot.m,unit=rest.slot.sub;
        rest.slot.n=rest.slot.m=rest.slot.sub=rest.slot.inside=0;
        for(int i=0;i<count;i++){
            if(!planPiece(&plan,rest,unit))return;
            rest.slot.pos+=unit;
        }
        if(!commitPlan(a,start,&plan,end))return;
    }else{
        if(!saveBatch(a))return;
        ZeroMemory(s.notes[a]+start,(end-start)*sizeof(Event));
    }
    s.t=start;s.aligned=s.chord=tupletN=tupletD=0;notice="Empty tuplet removed.";
}
static void makeTuple(int unit,int n,int m){
    int a=s.staff,t=s.t;
    if(t>=endOf(a)||s.chord||graceMode){notice="Choose an empty position outside chord or grace entry.";return;}
    Event *e=&s.notes[a][t];
    if(e->slot.unit){
        if(e->slot.n){notice="This version supports one nested level.";return;}
        if(!e->slot.vacant||!reshapeTuple(a,t,*e,unit*m,n,m,unit)){
            notice="Nested tuplet needs enough unused tuplet rests.";return;
        }
    }else{
        int stop=t+unit*m,prev=previous(a,t);
        if(stop>barStart(&cfg,a,barAt(&cfg,a,t)+1)||(prev>=0&&prev+s.notes[a][prev].dur>t)){
            notice="Tuplet does not fit this bar.";return;
        }
        for(int i=t;i<stop;i++)if(s.notes[a][i].dur||(i>t&&(s.notes[a][i].clef||s.notes[a][i].countGrace))){
            notice="Tuplet would overwrite existing music.";return;
        }
        static TuplePlan plan;plan.start=t;plan.count=0;
        Event rest=*e;rest.actual=n;rest.normal=m;rest.slot.unit=unit;rest.slot.vacant=1;
        for(int i=0;i<n;i++){
            rest.slot.pos=i*unit;
            if(!planPiece(&plan,rest,unit)){notice="Tuplet exceeds timing resolution.";return;}
            rest=emptySlot(&rest);
        }
        if(!commitPlan(a,t,&plan,stop))return;
    }
    s.rest=s.dots=tupletN=tupletD=0;dotStaff=-1;
    notice="Tuplet rests ready. Enter notes or R and duration. Right skips a rest.";
}
