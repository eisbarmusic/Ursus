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

/* One horizontal adjustment per attack keeps every row and every
   successive augmentation dot in the same column pattern. */
typedef struct {int a,t,g;POINT center;int radius;} DotHit;
static DotHit dotHits[8192];
static int dotCount,dotA=-1,dotT,dotG,dotDragging,dotStart,dotOrigin,dotPreview;
static int dotActive(int a,int t,int g){
    return dotA==a&&dotT==t&&dotG==g&&s.staff==a&&s.t==t&&graceAt()==g&&s.preview&&!setup;
}
static int setDotOffset(int a,int t,int g,int value){
    if(!s.preview||setup||a<0||a>=cfg.count||t<0||t>=endOf(a)||value<-3200||value>3200)return 0;
    Event *e=s.notes[a]+t;
    if(g<0||g>e->countGrace||!(g?e->small[g-1].dots:e->dots))return 0;
    if(e->dotX[g]==value)return 1;
    if(!saveBatch(a))return 0;
    e->dotX[g]=draft.notes[a][t].dotX[g]=value;
    return 1;
}
static void selectDots(int a,int t,int g){
    Event *e=s.notes[a]+t;
    if(!(g?e->small[g-1].dots:e->dots)){notice="Choose a dotted note or rest.";return;}
    signStaff=-1;selectMark(-1);tupleStaff=-1;noteFocus=1;
    s.staff=dotA=a;s.t=dotT=t;focusAt(dotG=g);
    notice="Augmentation dots    Drag or Left/Right    Home resets    Esc exits";
}
/* Traverse only the parts present at this attack. Tab alone still
   cycles accidentals or beam handles within their existing editors. */
static void cycleNoteParts(int reverse){
    int a=s.staff,t=s.t,g=graceAt();
    Event *e=s.notes[a]+t;
    if(t>=endOf(a)||(!g&&!e->dur)){notice="Choose an entered note or rest.";return;}
    enum { WHOLE_EVENT=-1, DOT_GROUP=-2, SIGN_BASE=MAXNOTES };
    int parts[2*MAXNOTES+2]={WHOLE_EVENT},n=1,index=0;
    if(g){
        if(e->grace[g-1].sign)parts[n++]=SIGN_BASE+MAXNOTES+g-1;
    }else{
        int order[MAXNOTES];
        for(int j=0;j<e->n;j++){
            int i=j;
            while(i&&e->p[order[i-1]]>e->p[j]){order[i]=order[i-1];i--;}
            order[i]=j;
        }
        if(e->n>1)for(int i=0;i<e->n;i++)parts[n++]=order[i];
        for(int i=0;i<e->n;i++)if(e->accidental[order[i]])parts[n++]=SIGN_BASE+order[i];
    }
    if(g?e->small[g-1].dots:e->dots)parts[n++]=DOT_GROUP;
    int active=WHOLE_EVENT;
    if(dotActive(a,t,g))active=DOT_GROUP;
    else if(signStaff==a&&signTimeIndex==t)active=SIGN_BASE+signMember;
    else if(!g)for(int j=0;j<e->n;j++)if(selectedMembers(a,t)==(1u<<j))active=j;
    for(int i=0;i<n;i++)if(parts[i]==active)index=i;
    int part=parts[(index+(reverse?n-1:1))%n];
    dotA=signStaff=-1;tupleStaff=-1;selectMark(-1);focusAt(g);noteFocus=1;
    if(part==DOT_GROUP)selectDots(a,t,g);
    else if(part==WHOLE_EVENT)notice="Whole event    Ctrl+arrows adjust onset or stem tip";
    else if(part>=SIGN_BASE)selectAccidental(a,t,part-SIGN_BASE);
    else{selectMembers(a,t,1u<<part);notice="Notehead    Ctrl+Tab cycles    Alt+Up/Down moves display staff";}
}
static int hitDots(int x,int y){
    if(!s.preview||setup)return 0;
    int best=-1,cost=0;
    for(int i=0;i<dotCount;i++){
        DotHit *q=dotHits+i;
        int dx=magnitude(x-q->center.x),dy=magnitude(y-q->center.y);
        if(dx<=q->radius&&dy<=q->radius&&(best<0||dx+dy<cost)){best=i;cost=dx+dy;}
    }
    if(best<0)return 0;
    DotHit q=dotHits[best];
    selectDots(q.a,q.t,q.g);
    dotStart=x;dotPreview=dotOrigin=s.notes[q.a][q.t].dotX[q.g];dotDragging=1;
    return 1;
}
static int dotKey(int k){
    if(dotA<0)return 0;
    if(dotActive(dotA,dotT,dotG)){
        if(k==VK_LEFT||k==VK_RIGHT||k==VK_HOME){
            int step=grid?grid:4,x=s.notes[dotA][dotT].dotX[dotG];
            setDotOffset(dotA,dotT,dotG,k==VK_HOME?0:limitSign(x+(k==VK_LEFT?-step:step)));
            return 1;
        }
        if(k==VK_ESCAPE||k==VK_RETURN){dotA=-1;notice="";return 1;}
        if(k==VK_CONTROL||k==VK_SHIFT||k==VK_SPACE)return 0;
    }
    dotA=-1;return 0;
}
