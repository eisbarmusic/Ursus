/* Only an individual accidental moves. The automatic columns and
   rhythmic positions remain independent of the engraving offset. */
typedef struct {int a,t,j;POINT center;RECT bounds;} SignHit;
static SignHit signHits[2048];
static int signCount,signStaff=-1,signTimeIndex,signMember,signDragging,signStart,signOrigin,signPreview;
static int dragDelta(int a,int pixels);
static void crosshair(POINT p,int w,int h);
/* Grace signs use member numbers after the chord's fixed capacity. */
static int signOffset(int a,int t,int j){
    Event *e=&s.notes[a][t];
    return j>=MAXNOTES?e->small[j-MAXNOTES].signX:e->signX[j];
}
static int signSelected(int a,int t,int j){
    return signStaff==a&&signTimeIndex==t&&signMember==j;
}
static void recordSign(int a,int t,int j,int x,int y,int width){
    if(!s.preview||setup||signCount>=(int)(sizeof signHits/sizeof *signHits))return;
    SignHit *h=signHits+signCount++;
    h->a=a;h->t=t;h->j=j;
    int code=j>=MAXNOTES?0xe25f+s.notes[a][t].grace[j-MAXNOTES].sign:s.notes[a][t].accidental[j];
    int flat=code==0xe260||code==0xe264;
    h->center=(POINT){x+width/2,y-(flat?4:0)};
    SetRect(&h->bounds,x,h->center.y-13,x+width,h->center.y+13);
    LPtoDP(dc,&h->center,1);LPtoDP(dc,(POINT *)&h->bounds,2);
    InflateRect(&h->bounds,1,1);
}
static void signHandles(int w,int h){
    if(signStaff<0||setup||!s.preview)return;
    for(int i=0;i<signCount;i++){
        SignHit *p=signHits+i;
        if(!signSelected(p->a,p->t,p->j))continue;
        crosshair(p->center,w,h);
        FrameRect(dc,&p->bounds,GetSysColorBrush(COLOR_HIGHLIGHT));
        return;
    }
}
static void selectAccidental(int a,int t,int j){
    selected=editA=-1;noteFocus=0;cancelSpan();
    s.staff=signStaff=a;s.t=signTimeIndex=t;signMember=j;
    focusAt(j>=MAXNOTES?1+j-MAXNOTES:0);
    if(j<MAXNOTES)s.pitch=s.notes[a][t].p[j];
    notice="Accidental    Drag or Left/Right    Tab cycles    Home resets    Esc exits";
}
static int hitSign(int x,int y){
    if(!s.preview||setup)return 0;
    int best=-1;long long cost=0;
    for(int i=0;i<signCount;i++){
        SignHit *h=signHits+i;
        if(!PtInRect(&h->bounds,(POINT){x,y}))continue;
        int dx=x-h->center.x,dy=y-h->center.y;
        long long d=4LL*dx*dx+(long long)dy*dy;
        if(best<0||d<cost){best=i;cost=d;}
    }
    if(best<0)return 0;
    SignHit *h=signHits+best;
    selectAccidental(h->a,h->t,h->j);
    signStart=x;signOrigin=signPreview=signOffset(h->a,h->t,h->j);signDragging=1;
    return 1;
}
static int limitSign(int value){return max(-3200,min(3200,value));}
static void storeSign(int value){
    int a=signStaff,t=signTimeIndex,j=signMember;
    if(a<0||!s.preview||setup)return;
    Event *e=&s.notes[a][t];
    if(j>=MAXNOTES){
        j-=MAXNOTES;value=max(-120,min(120,value));
        if(j>=e->countGrace||!e->grace[j].sign||value==e->small[j].signX||!saveBatch(a))return;
        draft.notes[a][t].small[j].signX=e->small[j].signX=value;return;
    }
    value=limitSign(value);
    if(j>=e->n||!e->accidental[j]||e->signX[j]==value||!saveBatch(a))return;
    draft.notes[a][t].signX[j]=e->signX[j]=value;
    notice="Accidental    Left/Right moves    Tab cycles    Home resets    Ctrl+Z undoes";
}
static int signKey(int k,int shift){
    if(!s.preview||setup)return 0;
    if(k==VK_F9||(signStaff>=0&&k==VK_TAB)){
        Event *e=&s.notes[s.staff][s.t];
        if(graceAt()&&e->grace[graceAt()-1].sign){
            selectAccidental(s.staff,s.t,MAXNOTES+graceAt()-1);return 1;
        }
        for(int i=0;i<e->n;i++){
            int j=signStaff<0?i:(signMember+e->n+(shift?-1:1)*(i+1))%e->n;
            if(e->accidental[j]){selectAccidental(s.staff,s.t,j);return 1;}
        }
        notice="Select a note with an explicit accidental first.";return 1;
    }
    if(signStaff<0)return 0;
    if(k==VK_LEFT||k==VK_RIGHT){
        int step=grid?grid:4;
        storeSign(signOffset(signStaff,signTimeIndex,signMember)+(k==VK_LEFT?-step:step));
    }else if(k==VK_HOME)storeSign(0);
    else if(k==VK_ESCAPE||k==VK_RETURN){signStaff=-1;noteFocus=1;notice="";}
    else if(k==VK_UP||k==VK_DOWN)return 1;
    else return 0;
    return 1;
}
