/* A part of zero addresses the whole glyph group. Keys and meters use
   bar indices, small clefs use ticks. Courtesy items use a fixed slot
   so changing the number of real bars never changes their identity. */
enum {SC_HEAD=1,SC_CLEF,SC_KEY,SC_TIME,SC_LAST,SC_BAR,SC_LINES,SC_BRACE,SC_SYSTEM,SC_COLUMN,SC_NEXT=6};
/* Leave the serialized courtesy slot in place, even on long systems. */
static int signatureSlot(int b){return b<SC_NEXT?b:b+1;}
typedef struct {unsigned short at;BYTE a,kind,part;} StaffRef;
typedef struct {StaffRef ref;short x,y;BYTE hidden,exempt;} StaffOffset;
typedef struct {int count;StaffOffset item[512];} StaffEdits;
static StaffEdits staffEdits,staffFrozen;
static StaffRef staffChoice;
static int staffDrag;
static int columnMode,columnPart,columnDrag;
static int setSpacingX(int a,int t,int part,int value);
static void dropStaffChoice(void){staffChoice.kind=0;staffDrag=0;}
static int sameStaffRef(StaffRef l,StaffRef r){
    return l.a==r.a&&l.at==r.at&&l.kind==r.kind&&l.part==r.part;
}
static int staffIndex(const StaffEdits *set,StaffRef ref){
    for(int i=0;i<set->count;i++)if(sameStaffRef(set->item[i].ref,ref))return i;
    return -1;
}
static StaffOffset staffValue(const StaffEdits *set,StaffRef ref){
    int i=staffIndex(set,ref);
    if(i>=0)return set->item[i];
    StaffOffset zero={0};zero.ref=ref;return zero;
}
static int hasColumnEdits(const StaffEdits *set){
    for(int i=0;i<set->count;i++)if(set->item[i].ref.kind==SC_COLUMN)return 1;
    return 0;
}
static int columnOffset(int t){return staffValue(&staffEdits,(StaffRef){t,0,SC_COLUMN,0}).x;}
static int validStaffEdits(const StaffEdits *set){
    if((unsigned)set->count>512)return 0;
    for(int i=0;i<set->count;i++){
        const StaffOffset *q=set->item+i;
        StaffRef r=q->ref;
        if(r.kind<SC_HEAD||r.kind>SC_COLUMN||
           (r.kind==SC_COLUMN&&(r.a||r.part||q->y||q->hidden||q->exempt||!q->x))||r.a>=STAVES||q->hidden>NEGLECT||
           r.part>(r.kind==SC_KEY?14:r.kind==SC_TIME?2:0)||
           r.at>(r.kind==SC_BAR?BAR_CAPACITY:r.kind==SC_BRACE?GROUPS-1:(r.kind==SC_CLEF||r.kind==SC_COLUMN)?LIMIT-1:r.kind==SC_KEY||r.kind==SC_TIME?BAR_CAPACITY:0)||
           q->x < -3200||q->x>3200||q->y < -3200||q->y>3200||staffIndex(set,r)!=i)return 0;
    }
    return 1;
}
/* Frozen horizontal overhang in tenths of an sp, refreshed by RSP.
   Child shifts are relative to the entire time or key signature. */
static int staffNeglected(int a,int kind,int at){
    return s.preview&&setup!=NEW_SYSTEM&&staffEdits.count&&
        staffValue(&staffEdits,(StaffRef){at,a,kind,0}).hidden==NEGLECT;
}
static int staffExtra(int a,int kind,int at,int direction){
    if(!s.preview||setup==NEW_SYSTEM||!staffFrozen.count)return 0;
    StaffRef r={at,a,kind,0};
    StaffOffset group=staffValue(&staffFrozen,r);
    if(group.hidden==NEGLECT)return 0;
    int extra=0;
    for(int i=0;i<staffFrozen.count;i++){
        StaffOffset q=staffFrozen.item[i];
        if(q.ref.a==a&&q.ref.kind==kind&&q.ref.at==at&&q.ref.part&&q.hidden!=NEGLECT)
            extra=max(extra,direction*q.x);
    }
    return max(0,(direction*group.x+extra+3)/4);
}
