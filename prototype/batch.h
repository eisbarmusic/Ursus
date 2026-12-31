/* A single history slot swaps all changes made by one range command.
   Store just the active staff, and the marks needed on either side. */
typedef struct {int a,count,len,clef,ras,gap,positionOnly;StaffEdits edits;Event events[1];} Batch;
/* The key handler enables merging only for repeated nudges of one target. */
static int mergeNudge;
static int saveBatch(int a){
    if(mergeNudge)return 1;
    int len=endOf(a)+1;
    Batch *b=GlobalAlloc(GPTR,sizeof(Batch)+len*sizeof(Event)+MAXMARK*sizeof(Mark));
    if(!b){notice="Insufficient memory for undo.";return 0;}
    b->clef=cfg.bass[a];b->ras=cfg.ras[a];b->gap=cfg.gaps[a];
    b->edits=staffEdits;b->a=a;b->count=nmarks;b->len=len;
    CopyMemory(b->events,(s.preview?draft.notes[a]:s.notes[a]),len*sizeof(Event));
    CopyMemory(b->events+len,marks,nmarks*sizeof(Mark));
    int slot=head;saveAt(a,s.t);batchHistory[slot]=b;
    return 1;
}
/* Dragging an onset is a graphical edit. Undoing it must not also
   respace all the other manual edits in the system. */
static int savePositionBatch(int a){
    if(!saveBatch(a))return 0;
    if(!mergeNudge){Batch *b=batchHistory[(head+63)%64];b->positionOnly=1;}
    return 1;
}
static void swapBatch(int slot){
    Batch *b=batchHistory[slot];
    int a=b->a,clef=cfg.bass[a],ras=cfg.ras[a],gap=cfg.gaps[a];
    cfg.bass[a]=b->clef;cfg.ras[a]=b->ras;cfg.gaps[a]=b->gap;
    b->clef=clef;b->ras=ras;b->gap=gap;
    static StaffEdits tmpEdits;tmpEdits=staffEdits;staffEdits=b->edits;b->edits=tmpEdits;dropStaffChoice();
    Event *events=s.preview?draft.notes[b->a]:s.notes[b->a];
    for(int i=0;i<b->len;i++){
        Event e=events[i];events[i]=b->events[i];b->events[i]=e;
    }
    Mark *stored=(Mark *)(b->events+b->len);
    static Mark tmp;
    for(int i=0;i<max(b->count,nmarks);i++){tmp=marks[i];marks[i]=stored[i];stored[i]=tmp;}
    int n=nmarks;nmarks=b->count;b->count=n;
    selected=editA=-1;noteFocus=1;cancelSpan();
    if(s.preview){CopyMemory(&s,&draft,sizeof s);fillPreview(!b->positionOnly);}
}
static void mirrorMark(Mark *m){
    m->side*=-1;
    if(ottava(m)){m->line.startHook*=-1;m->line.endHook*=-1;}
    for(int j=0;j<5;j++)m->delta[j].y=-m->delta[j].y;
}
enum {DROP_EVENTS,DROP_MARKS,FLIP_RANGE,FLIP_MARKS,UP_RANGE,DOWN_RANGE,AUTO_RANGE,UNBEAM_RANGE,FLIP_STEMS};
static int ranged(void){return !selecting&&anchor>=0&&anchor!=s.t;}
static int applyRange(int op){
    if(graceRange()){
        if(op==DROP_EVENTS){deleteGrace(graceAt()-1);return 1;}
        if(op==UP_RANGE||op==DOWN_RANGE||op==AUTO_RANGE||op==UNBEAM_RANGE||op==FLIP_RANGE||op==FLIP_STEMS)
            return graceCommand(op==UP_RANGE?"SU":op==DOWN_RANGE?"SD":op==AUTO_RANGE?"SO":op==UNBEAM_RANGE?"UNB":"FLP");
        notice="Select individual marks to edit.";return 0;
    }
    if(!ranged()){notice="Shift-select a range on one staff first.";return 0;}
    if(op==DROP_EVENTS&&s.preview){notice="Return to Input to delete events.";return 0;}
    int a=s.staff,l=min(anchor,s.t),r=min(endOf(a)-1,max(anchor,s.t));
    if(!saveBatch(a))return 0;
    int count=0;
    if(op==DROP_EVENTS||op==DROP_MARKS||op==FLIP_MARKS||op==FLIP_RANGE){
        for(int i=nmarks-1;i>=0;i--){
            Mark *m=marks+i;
            if(m->a!=a||m->kind==STAFFLABEL)continue;
            int left=m->t>=l&&m->t<=r,right=m->end>=l&&m->end<=r;
            if(op==DROP_EVENTS&&byTime(m->kind))continue;
            if(op==DROP_EVENTS?!(left||right):!(left&&right))continue;
            if(op==DROP_EVENTS||op==DROP_MARKS)marks[i]=marks[--nmarks];
            else mirrorMark(m);
            count++;
        }
    }
    if(op!=DROP_MARKS&&op!=FLIP_MARKS){
        int owner=beamOwner(a,l);
        for(int i=owner<0?l:owner;i<=r;i++){
            Event *e=&s.notes[a][i];
            if(!e->dur)continue;
            if(op==DROP_EVENTS){
                if(i<l)e->beamEdge=e->beamEnd=0;
                else eraseEvent(e);
            }else{
                if(!e->n&&!e->beamEnd&&!e->beamEdge)continue;
                int last=e->beamEnd;
                if(op==UNBEAM_RANGE)e->beamReach=e->beamHidden=e->beamEdge=e->beamEnd=0;
                else if(op==FLIP_RANGE||op==FLIP_STEMS){
                    e->stem=stemPointsUp(a,i)?-1:1;
                    e->stemY=-e->stemY;e->adjustL=-e->adjustL;e->adjustR=-e->adjustR;
                }else e->stem=op==UP_RANGE?1:op==DOWN_RANGE?-1:0;
                if(s.preview)draft.notes[a][i]=*e;
                if(last>i)i=last;
            }
            count++;
        }
    }
    if(op==DROP_EVENTS){s.t=l;s.chord=s.rest=s.aligned=0;}
    selected=editA=-1;cancelSpan();
    notice=count?"Range applied    Ctrl+Z to undo":"No matching objects in range";
    return 1;
}

