/* Align events within connected groups, or across the system after Space. */
static int xpos[STAVES][LIMIT+1],barX[STAVES],lines[STAVES][6],signGap[STAVES];
static int weight(int d){
    int w=100;
    while(d>=32){w=w*8/5;d/=2;}
    return w+(d>16?w*(d-16)*3/80:0);
}
/* Start at the highest sign, then the lowest, and work inward.
   A column can be reused at an octave or more. Never reorder pitches. */
static int signColumns(Event *e,int *cols){
    int total=0,order[MAXNOTES],n=0;
    for(int i=0;i<e->n;i++){
        cols[i]=0;
        if(!e->accidental[i])continue;
        int j=n++;
        while(j&&e->p[order[j-1]]<e->p[i]){order[j]=order[j-1];j--;}
        order[j]=i;
    }
    for(int k=0;k<n;k++){
        int i=order[k%2?n-1-k/2:k/2],col=1;
        for(int j=0;j<e->n;j++){
            int delta=e->p[i]-e->p[j];
            if(cols[j]==col&&delta>-7&&delta<7){col++;j=-1;}
        }
        cols[i]=col;total=max(total,col);
    }
    return total;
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
    const Grace *g=e->grace+j;
    if(j+1<e->countGrace)return graceStep(g);
    return graceGap+MulDiv(6,graceScale(g),10000)+MulDiv(6,e->cue?cuePercent:100,100);
}
static int graceSign(const Grace *g){return g->sign?MulDiv(15,graceScale(g),10000):0;}
static int graceWidth(const Event *e){
    int sum=0;
    for(int j=0;j<e->countGrace;j++)sum+=graceAdvance(e,j)+graceSign(e->grace+j);
    return sum;
}
static int groupEnd(int a){
    if(s.aligned&&setup!=NEW_SYSTEM)return cfg.count-1;
    while(a+1<cfg.count&&cfg.join[a])a++;
    return a;
}
static int changeWidth(Signature q){
    int k=q.key?(q.key>8?q.key-8:8-q.key):0;
    return (q.key?max(1,k)*12+8:0)+(q.num&&!(q.hidden&1)?42:0);
}
/* Suppress only interior ticks of complete equal-value groups. Other
   staves still contribute their own independent spacing constraints. */
static int evenGroup(int a,int t){
    Event *e=&s.notes[a][t];
    if(!evenTuplets||!s.aligned||e->actual<3||e->index||!e->written)return 0;
    int u=t;
    for(int j=0;j<e->actual;j++){
        if(u>=endOf(a))return 0;
        Event *q=&s.notes[a][u];
        if(!q->dur||q->actual!=e->actual||q->normal!=e->normal||q->index!=j||
           q->written!=e->written||(j&&(q->clef||q->countGrace)))return 0;
        if(j+1==e->actual)return u;
        u+=q->dur;
    }
    return 0;
}
static int overflow;
static void layout(int left,int right){
    overflow=0;
    static int ornamentSpace[LIMIT+1];
    static int floorWidth[LIMIT+1],durationWeight[LIMIT+1],steps[LIMIT+1];
    static unsigned char boundary[LIMIT+1],signs[LIMIT+1],dots[LIMIT+1];
    for(int a=0;a<cfg.count;){
        int last=groupEnd(a),start=left,stop=right;
        static unsigned char barline[LIMIT+1],before[LIMIT+1];
        int limit=0;
        for(int k=a;k<=last;k++)limit=max(limit,endOf(k));
        ZeroMemory(ornamentSpace,(limit+1)*sizeof(int));
        ZeroMemory(barline,limit+1);ZeroMemory(before,limit+1);
        ZeroMemory(boundary,limit+1);ZeroMemory(signs,limit+1);ZeroMemory(dots,limit+1);
        for(int k=a;k<=last;k++){
            start=max(start,left+cfg.leftInset[k]);
            stop=min(stop,right-cfg.rightInset[k]);
            for(int b=1;b<cfg.bars;b++){
                int t=barStart(&cfg,k,b);
                boundary[t]=barline[t]=1;
                int extra=scaled(k,changeWidth(cfg.change[k][b]));
                before[t]=max(before[t],min(250,extra));
            }
            boundary[endOf(k)]=1;
            if(setup==NEW_SYSTEM)continue;
            int outer=-1;
            for(int t=0;t<endOf(k);t++){
                Event *e=&s.notes[k][t];
                if(e->clef){boundary[t]=1;before[t]=max(before[t],scaled(k,SP(3)));}
                if(e->countGrace){
                    boundary[t]=1;
                    ornamentSpace[t]=max(ornamentSpace[t],scaled(k,graceWidth(e)));
                }
                if(!e->dur)continue;
                if(t<outer)continue;
                outer=evenGroup(k,t);
                int cols[MAXNOTES],count=signColumns(e,cols);
                boundary[t]=1;
                if(!outer)boundary[t+e->dur]=1;
                int shift=0;
                for(int j=0;j<e->n;j++)if(chordShift(e,j,1))shift=2;
                dots[t]=max(dots[t],e->dots+shift);
                signs[t]=max(signs[t],count);
            }
        }
        boundary[0]=1;
        /* Water-fill intervals. Wide gaps already contain the accidental.
           Only a shortfall increases an interval's minimum. */
        int fixed=0,prev=0,total=0,gap=style.normalGap,initial=0;
        for(int pass=0;pass<2;pass++){
            fixed=0;prev=0;total=0;
            initial=signs[0]*(SP(0.9)+gap);
            fixed=initial;
            for(int t=0;t<=limit;t++)if(boundary[t]){
                fixed+=ornamentSpace[t]+before[t]+barline[t]*(SP(2)+signs[t]*(SP(0.9)+gap));
                if(t){
                    int need=SP(1.3)+gap+dots[prev]*SP(0.6);
                    if(barline[t])need-=SP(0.6);
                    else if(signs[t])need+=signs[t]*(SP(0.9)+gap);
                    floorWidth[prev]=need;
                    durationWeight[prev]=weight(t-prev);
                    total+=durationWeight[prev];
                    steps[prev]=0;
                }
                prev=t;
            }
            int available=stop-start-fixed;
            int minimum=0;
            for(int t=0;t<limit;t++)if(boundary[t])minimum+=floorWidth[t];
            if(!pass&&minimum>available){gap=style.tightGap;continue;}
            int changed=1;
            while(changed&&total){
                changed=0;
                for(int i=0;i<limit&&total;i++)if(boundary[i]&&!steps[i]&&
                    MulDiv(available,durationWeight[i],total)<floorWidth[i]){
                    steps[i]=floorWidth[i];available-=steps[i];total-=durationWeight[i];changed=1;
                }
            }
            int used=0;
            for(int i=0;i<limit;i++)if(boundary[i]&&!steps[i]){
                int w=durationWeight[i];
                steps[i]=MulDiv(used+w,available,total)-MulDiv(used,available,total);used+=w;
            }
            break;
        }
        int x=start+initial;
        for(int t=0;t<=limit;){
            if(barline[t]){
                for(int k=a;k<=last;k++)for(int b=1;b<cfg.bars;b++)
                    if(barStart(&cfg,k,b)==t)lines[k][b]=x;
                x+=SP(2)+signs[t]*(SP(0.9)+gap);
            }
            x+=ornamentSpace[t]+before[t];
            xpos[a][t]=x;
            if(t==limit)break;
            int next=t+1;
            while(!boundary[next])next++;
            int step=steps[t];
            for(int i=t+1;i<next;i++)xpos[a][i]=x+(i-t)*step/(next-t);
            x+=step;t=next;
        }
        overflow=max(overflow,x-stop);
        for(int k=a;k<=last;k++){
            signGap[k]=gap;
            if(k!=a){
                CopyMemory(xpos[k],xpos[a],(limit+1)*sizeof(int));

            }
            barX[k]=cfg.bars>1?lines[k][1]:stop;
        }
        /* Delay interpolation until each staff has its own copy. */
        if(evenTuplets&&s.aligned&&setup!=NEW_SYSTEM)for(int k=a;k<=last;k++)
            for(int t=0;t<endOf(k);t++){
                int u=evenGroup(k,t);
                if(!u)continue;
                int n=s.notes[k][t].actual;
                for(int j=1,i=t;j<n-1;j++){
                    i+=s.notes[k][i].dur;
                    xpos[k][i]=xpos[k][t]+MulDiv(xpos[k][u]-xpos[k][t],j,n-1);
                }
                t=u;
            }
        a=last+1;
    }
}
static void address(char *buf){
    int t=s.t,b=barAt(&cfg,s.staff,t),unit=UNIT;
    for(int i=1;i<=b;i++)if(cfg.change[s.staff][i].den)unit=WHOLE/cfg.change[s.staff][i].den;
    int offset=t-barStart(&cfg,s.staff,b),d=unit;
    int p=previous(s.staff,t);
    if(p>=0){
        Event *e=&s.notes[s.staff][p];
        if(e->actual&&e->index+1<e->actual&&p+e->dur==t){
            int i=e->index+1;
            offset=(offset-tupletTime(i,e->written,e->actual,e->normal))*e->actual+i*e->written*e->normal;
            d*=e->actual;
        }
    }
    int whole=offset/d,f=offset%d;
    if(t==END){wsprintfA(buf,"%c%d  end",'A'+s.staff,cfg.bars);return;}
    int u=f,v=d;while(v){int r=u%v;u=v;v=r;}if(u){f/=u;d/=u;}
    wsprintfA(buf,"%c%d:%d",'A'+s.staff,1+b,1+whole);
    if(f)wsprintfA(buf+lstrlenA(buf)," %d/%d",f,d);
}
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
