#ifndef URSUS_ENGRAVING_CORE_H
#define URSUS_ENGRAVING_CORE_H
/* Host-independent code. No windows, drawing contexts, global score,
   allocation, or input events. Distances use tenths of a reference space. */
#include "spacing.h"
enum { URSUS_VOICES=52, URSUS_HEADS=8 };
/* The adapter supplies the visible staff and measured glyph extents in
   twentieths of a space. A zero extent means there is no reliable metric. */
typedef struct {int staff,pitch,visible,above,below;} UrsusSign;
static int ursusShare(const UrsusSign *p,const UrsusSign *q,int interlock,int scale){
    if(p->staff!=q->staff)return 1;
    if(p->pitch<q->pitch){const UrsusSign *tmp=p;p=q;q=tmp;}
    int delta=p->pitch-q->pitch;
    if(delta>=7)return 1;
    if(!interlock||delta<4||!p->below||!q->above)return 0;
    return delta*10>=URSUS_RATIO(p->below+q->above,scale,100)+5;
}
/* Allocate highest, lowest, then alternate inward. The user's manual
   nudges are deliberately separate from column assignment. */
static int ursusSigns(const UrsusSign *sign,int count,int *cols,int interlock,int scale){
    int total=0,order[URSUS_HEADS],n=0;
    if(count<0||count>URSUS_HEADS)return 0;
    for(int i=0;i<count;i++){
        cols[i]=0;
        if(!sign[i].visible)continue;
        int j=n++;
        while(j&&sign[order[j-1]].pitch<sign[i].pitch){order[j]=order[j-1];j--;}
        order[j]=i;
    }
    for(int k=0;k<n;k++){
        int i=order[k%2?n-1-k/2:k/2],col=1;
        for(int j=0;j<count;j++)if(cols[j]==col&&!ursusShare(sign+i,sign+j,interlock,scale)){
            col++;j=-1;
        }
        cols[i]=col;total=spMax(total,col);
    }
    return total;
}
typedef struct { int staff,pitch,displaced,halfSpace; } UrsusHead;
typedef struct {
    int count,home,up,stemless,dots,crossGap;
    int headClearance[2][2]; /* whole head present, displaced head present */
    UrsusHead heads[URSUS_HEADS];
} UrsusVoice;
typedef struct {
    int edges[URSUS_VOICES][URSUS_VOICES];
    int order[URSUS_VOICES],pending[URSUS_VOICES];
} UrsusColumnWork;

/* Signed minimum, positive when v is to the right of u. The whole
   split chord takes the strongest constraint on any shared staff. */
static int ursusDistance(const UrsusVoice *u,const UrsusVoice *v){
    int width=0,crossed=0,lowA=1000,lowB=1000,transferred=0,space=0;
    for(int i=0;i<u->count;i++)for(int j=0;j<v->count;j++){
        const UrsusHead *p=u->heads+i,*q=v->heads+j;
        if(p->staff!=q->staff)continue;
        space=spMax(space,p->halfSpace);
        if(p->staff!=u->home||q->staff!=v->home)transferred=1;
        int d=p->pitch-q->pitch;
        lowA=spMin(lowA,p->pitch);lowB=spMin(lowB,q->pitch);
        if(u->up?d<0:d>0)crossed=1;
        if(d>=-1&&d<=1){
            int whole=u->stemless||v->stemless,extra=p->displaced||q->displaced;
            width=spMax(width,spMax(u->headClearance[whole][extra],v->headClearance[whole][extra]));
        }
    }
    if(lowA==1000)return 0;
    int rightA=u->up==v->up?lowA<lowB:(crossed||transferred?u->up:!u->up);
    if(width)width+=rightA?v->dots:u->dots;
    else if(!u->stemless&&!v->stemless){
        if(u->up==v->up)width=spMax(1,space);
        else if(crossed)width=u->up?u->crossGap:v->crossGap;
    }
    return rightA?-width:width;
}
/* Stable topological order. In a cycle prefer same-stem pitch order,
   then the fewest remaining conflicts, then original source order. */
static int ursusColumns(const UrsusVoice *v,int n,UrsusColumnWork *w,int *shift){
    if(n<0||n>URSUS_VOICES||!w||!v||!shift)return 0;
    for(int i=0;i<n;i++){
        if(v[i].count<0||v[i].count>URSUS_HEADS)return 0;
        w->order[i]=i;w->pending[i]=shift[i]=0;
        for(int j=0;j<i;j++){
            int d=ursusDistance(v+j,v+i);
            w->edges[j][i]=d;w->edges[i][j]=-d;
            if(d)w->pending[d>0?i:j]+=v[j].up==v[i].up?URSUS_VOICES:1;
        }
    }
    for(int i=0;i<n;i++){
        int best=i;
        for(int j=i+1;j<n;j++)if(w->pending[w->order[j]]<w->pending[w->order[best]])best=j;
        int a=w->order[best];
        for(int j=best;j>i;j--)w->order[j]=w->order[j-1];
        w->order[i]=a;
        for(int j=i+1;j<n;j++){
            int b=w->order[j],d=w->edges[a][b];
            if(!d)continue;
            if(d>0)w->pending[b]-=v[a].up==v[b].up?URSUS_VOICES:1;
            int gap=d<0?-d:d;
            if(d<0&&gap>=spMin(v[a].headClearance[0][0],v[b].headClearance[0][0]))
                gap+=spMax(0,v[a].dots-v[b].dots);
            shift[b]=spMax(shift[b],shift[a]+gap);
        }
    }
    return 1;
}

static int ursusEquals(const char *a,const char *b){
    while(*a&&*a==*b){a++;b++;}
    return *a==*b;
}
/* Canonical codes and old project scripts share one decoder. */
static int ursusGroupKind(const char *token){
    static const char *const codes[]={"BRC","BRK","BRC1","BRC2","BRC3","BRC4","SBK"};
    static const char *const aliases[]={"BRACE","BRACKET","BRACE1","BRACE2","BRACE3","BRACE4","SUBBRACKET"};
    if(!*token)return 2;
    for(int i=0;i<7;i++)if(ursusEquals(token,codes[i])||ursusEquals(token,aliases[i]))return i+1;
    return 0;
}
static int readOffset(const char *v,int *out){
    int sign=1,n=0,k=0,unit=1000;
    if(*v=='-'||*v=='+'){if(*v=='-')sign=-1;v++;}
    while(*v>='0'&&*v<='9'){if(n>1000)return 0;n=n*10+*v++-'0';k++;}
    if(*v=='.'){v++;while(*v>='0'&&*v<='9'&&unit>1){n=n*10+*v++-'0';unit/=10;k++;}}
    if(!k||*v||n>1000000||n*unit%25)return 0;
    *out=sign*n*unit/25;return *out>=-50000&&*out<=50000;
}
/* Host-neutral command layer. Callers supply the normalized command line
   (uppercase verb, single separator). Keep window IDs out of this API. */
enum UrsusWorkspace { URSUS_STAY,URSUS_SETUP,URSUS_INPUT,URSUS_ENGRAVE,URSUS_LAYOUT };
static enum UrsusWorkspace ursusWorkspace(const char *v,int inSetup){
    if(ursusEquals(v,"SETUP")||(!inSetup&&ursusEquals(v,"SET")))return URSUS_SETUP;
    if(ursusEquals(v,"INPUT")||ursusEquals(v,"INP")||(!inSetup&&ursusEquals(v,"IN")))return URSUS_INPUT;
    if(ursusEquals(v,"ENGRAVE")||ursusEquals(v,"ENG"))return URSUS_ENGRAVE;
    if(ursusEquals(v,"LAYOUT")||ursusEquals(v,"LAY")||ursusEquals(v,"ASM"))return URSUS_LAYOUT;
    return URSUS_STAY;
}
enum UrsusSpacingOp { URSUS_OTHER,URSUS_RULER,URSUS_COLUMN_X,URSUS_EVENT_X,URSUS_BAD_OFFSET };
typedef struct {enum UrsusSpacingOp op;int value;} UrsusSpacingCommand;
static UrsusSpacingCommand ursusSpacingCommand(const char *v){
    UrsusSpacingCommand c={URSUS_OTHER,0};
    int event=v[0]=='X'&&v[1]=='O'&&v[2]=='F';
    if(!event&&!(v[0]=='C'&&v[1]=='O'&&v[2]=='L'))return c;
    if(!v[3])c.op=event?URSUS_BAD_OFFSET:URSUS_RULER;
    else if(v[3]==' '){
        if(!readOffset(v+4,&c.value)||c.value< -3200||c.value>3200)c.op=URSUS_BAD_OFFSET;
        else c.op=event?URSUS_EVENT_X:URSUS_COLUMN_X;
    }
    return c;
}
#endif
