/* Align events within connected groups, or across the system after Space. */
static int rhythmX[STAVES][LIMIT+1];
static int xpos[STAVES][LIMIT+1],barX[STAVES],lines[STAVES][7],signGap[STAVES];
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
static int changeWidth(int a,int b,Signature q){
    KeyPlan k=keyPlan(a,b,q);
    int count=k.naturals+k.signs;
    int width=count?12*count+8+(k.naturals&&k.signs?6:0):0;
    int at=b==cfg.bars?SC_NEXT:b;
    int extra=width&&reserves(q,2)?staffExtra(a,SC_KEY,at,1):0;
    if(q.num&&reserves(q,1))extra=max(extra,staffExtra(a,SC_TIME,at,1));
    return (reserves(q,2)?width:0)+(q.num&&reserves(q,1)?42:0)+extra;
}
/* Anchor X in fortieths of a local space. The incoming anchor is
   refined from the visible staff-head ink during drawing. */
static int incomingX[STAVES],outgoingX[STAVES];
/* Suppress only interior ticks of complete equal-value groups. Other
   staves still contribute their own independent spacing constraints. */
static int voiceShift(int a,int t){
    if(!merged(a))return 0;
    Event *u=&s.notes[a-1][t],*v=&s.notes[a][t];
    int shift=0;
    for(int i=0;i<u->n;i++)for(int j=0;j<v->n;j++){
        int d=u->p[i]-v->p[j];
        if(d>=-1&&d<=1){
            int width=(written(u)>=WHOLE||written(v)>=WHOLE)?19:14;
            if(chordShift(u,i,1)||chordShift(v,j,0))width+=13;
            shift=max(shift,width+u->dots*6);
        }
    }
    return shift;
}
static int extraSignSpace(int a,int t){
    if(!merged(a))return 0;
    int cols[MAXNOTES];
    return 14*signColumns(&s.notes[a-1][t],cols);
}
/* Widths in tenths of a local staff space, measured once at the nominal
   em. Use the same column rule as the painter, independent of view zoom. */
static int signAdvance[5]={8,6,9,10,14},clefAdvance[C_COUNT]={27,28,27,27,13};
static int signReach(int a,int t,int gap){
    Event *e=&s.notes[a][t];
    int cols[MAXNOTES],width[MAXNOTES+1]={0},n=signColumns(e,cols);
    if(!n)return 0;
    int reach=extraSignSpace(a,t);
    for(int j=0;j<e->n;j++)if(cols[j]){
        int k=e->accidental[j]-0xe260;
        int w=(unsigned)k<5?signAdvance[k]:9;
        if(e->cue)w=MulDiv(w,cuePercent,100);
        width[cols[j]]=max(width[cols[j]],w+gap);
    }
    for(int j=1;j<=n;j++)reach+=j<n?max(9,width[j]):width[j];
    return reach;
}
static int clefBar(int a,int t){
    int b=barAt(&cfg,a,t);
    return b>0&&b<cfg.bars&&barStart(&cfg,a,b)==t?b:0;
}
static int clefSlot(Event *e,int atRule){
    return MulDiv(clefAdvance[e->clef-1],style.small,100)+(atRule?SP(1):4);
}
static int spacerAt(int a,int t);
/* EB-Vivace ink bounds in tenths of a space, relative to the stem tip.
   Compare each sign against the preceding free flag on this staff. */
static int flagClearance(int a,int prev,int t){
    Event *e=&s.notes[a][prev],*next=&s.notes[a][t];
    if(!e->n||!e->dur||written(e)>=WHOLE/4||beamOwner(a,prev)>=0)return 0;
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
    for(int j=0;j<next->n;j++)if(next->accidental[j]){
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
        if(q->slot.n||!q->dur||q->actual!=e->actual||q->normal!=e->normal||q->index!=j||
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
static int overflow;
static int tremPair(int a,int t);
static void layout(int left,int right){
    overflow=0;
    /* All staves continue through the same post-rule strip, even when
       only one staff has a courtesy signature. The clef stays before it. */
    int strip=0;
    for(int k=0;k<cfg.count;k++)if(!merged(k)){
        int width=changeWidth(k,cfg.bars,cfg.next[k].sig);
        if(width)strip=max(strip,scaled(k,width+10));
    }
    static int soften[LIMIT+1],reach[2][LIMIT+1],preRule[LIMIT+1],barPad[LIMIT+1];
    static int stacked[LIMIT+1],lead[LIMIT+1],trail[LIMIT+1];
    static unsigned char gaps[LIMIT+1];
    static int ornamentSpace[LIMIT+1],inlineFlex[LIMIT+1];
    static int closingInset[LIMIT+1],reserve[LIMIT+1],flagPad[LIMIT+1];
    static int floorWidth[LIMIT+1],durationWeight[LIMIT+1],steps[LIMIT+1];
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
        ZeroMemory(stacked,(limit+1)*sizeof(int));
        ZeroMemory(inlineFlex,(limit+1)*sizeof(int));
        ZeroMemory(ornamentSpace,(limit+1)*sizeof(int));
        ZeroMemory(barline,limit+1);ZeroMemory(before,(limit+1)*sizeof(int));
        ZeroMemory(boundary,limit+1);ZeroMemory(signs,limit+1);ZeroMemory(dots,limit+1);
        for(int k=a;k<=last;k++){
            if(!merged(k)){
            start=max(start,left+cfg.leftInset[k]);
            int rule=right-cfg.rightInset[k]-strip-rules[cfg.rule[k][cfg.bars]].width;
            lines[k][cfg.bars]=rule;
            int id=cfg.next[k].clef;
            if(id)rule-=scaled(k,MulDiv(clefAdvance[id-1],style.small,100)+SP(1)+staffExtra(k,SC_LAST,0,-1));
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
            for(int t=0;t<endOf(k);t++){
                Event *e=&s.notes[k][t];
                if(e->clef&&!merged(k)){
                    boundary[t]=1;
                    int b=clefBar(k,t),slot=scaled(k,clefSlot(e,b)+staffExtra(k,SC_CLEF,t,-1));
                    if(b)preRule[t]=max(preRule[t],slot);
                    else{
                        /* Borrow up to half a space from a roomy preceding
                           interval. The full clef still fits at minimum width.
                           Keep the clef-to-note distance and rule slots intact. */
                        int flex=t&&!barline[t]?scaled(k,SP(0.5)):0;
                        if(slot>before[t]+inlineFlex[t]){
                            inlineFlex[t]=flex;before[t]=slot-flex;
                        }
                    }
                }
                if(e->countGrace){
                    boundary[t]=1;
                    ornamentSpace[t]=max(ornamentSpace[t],scaled(k,graceWidth(e)));
                }
                if(!e->dur)continue;
                int spacer=spacerAt(k,t);
                if(spacer)reserve[t]=max(reserve[t],scaled(k,spacer));
                if(s.preview){
                    Clearance q=manual[k][t];
                    lead[t]=max(lead[t],scaled(k,q.left));
                    trail[t]=max(trail[t],scaled(k,q.right));
                }
                if(t<outer)continue;
                outer=evenGroup(k,t);
                int cols[MAXNOTES],count=signColumns(e,cols);
                if(merged(k)){
                    if(count)count+=extraSignSpace(k,t)/14;
                    stacked[t]=max(stacked[t],scaled(k,voiceShift(k,t)));
                }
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
                    if(barline[t])space+=SP(0.6)+localGap;
                    else if(t)space+=SP(1.3)+localGap;
                    reach[pass][t]=max(reach[pass][t],scaled(k,space));
                }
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
            for(int i=0;i<=limit;i++)gaps[i]=gap;
            initial=opening+lead[0]+reach[pass][0];
            fixed=initial;
            for(int t=0;t<=limit;t++)if(boundary[t]){
                barPad[t]=barline[t]?barline[t]+lead[t]+(signs[t]?reach[pass][t]:SP(1.9)):0;
                /* Solve in note-center distances. A barline replaces the
                   next notehead, so give back half a local sp at every
                   closing edge. Fit a change clef inside the interval. */
                fixed+=reserve[t]+ornamentSpace[t]+before[t]+barPad[t]-closingInset[t];
                if(t){
                    int need=trail[prev]+stacked[prev]+SP(1.3)+gap+dots[prev]*SP(0.6);
                    if(barline[t]||t==limit)need-=SP(0.6);
                    else{
                        need+=lead[t];
                        if(signs[t]){
                            /* Fit each sign locally before allowing unequal rhythmic steps. */
                            need+=max(0,reach[1][t]-SP(1.3)-gap)+flagPad[t];
                        }
                    }
                    floorWidth[prev]=need+closingInset[t]+preRule[t]+inlineFlex[t];
                    durationWeight[prev]=weight(t-prev);
                    total+=durationWeight[prev];
                    steps[prev]=soften[prev]=0;
                }
                prev=t;
            }
            /* Share the pair minimum over intervening onsets on other staves. */
            for(int k=a;k<=last;k++)for(int i=0;i<endOf(k);i++){
                Event *e=s.notes[k]+i;
                if(e->trem>=0||!tremPair(k,i))continue;
                int end=i+e->dur,sum=0,n=0;
                for(int j=i;j<end;j++)if(boundary[j]){sum+=floorWidth[j];n++;}
                int missing=scaled(k,70)-sum;
                if(missing>0)for(int j=i;j<end;j++)if(boundary[j]){
                    int add=missing/n--;floorWidth[j]+=add;missing-=add;
                }
            }
            int available=stop-start-fixed;
            int minimum=0;
            for(int t=0;t<limit;t++)if(boundary[t])minimum+=floorWidth[t];
            if(!pass&&minimum>available){gap=style.tightGap;continue;}
            /* A short run reads as a unit. Raise its other minima toward the
               sign-bearing step, using only space left after hard clearances. */
            int extra=0;
            for(int i=0;i<limit;){
                int stopRun=i,peak=0,hasSign=0,d=0;
                while(stopRun<limit){
                    int next=stopRun+1;while(!boundary[next])next++;
                    if(next==limit||barline[next]||next-stopRun>128||(d&&next-stopRun!=d))break;
                    d=next-stopRun;
                    if(signs[next]){
                        hasSign=1;peak=max(peak,min(floorWidth[stopRun],22+2*style.tightGap));
                    }
                    stopRun=next;
                }
                if(stopRun==i){i++;while(!boundary[i])i++;continue;}
                if(hasSign)for(int j=i;j<stopRun;j+=d){
                    soften[j]=max(0,peak-floorWidth[j]);extra+=soften[j];
                }
                i=stopRun;
            }
            if(extra&&available>minimum){
                int budget=min(extra,(available-minimum)*2/3);
                int taken=0;
                for(int j=0;j<limit;j++)if(boundary[j]&&soften[j]){
                    floorWidth[j]+=MulDiv(taken+soften[j],budget,extra)-MulDiv(taken,budget,extra);
                    taken+=soften[j];
                }
            }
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
                x+=barPad[t];
            }
            x+=reserve[t]+ornamentSpace[t]+before[t];
            xpos[a][t]=x;
            if(t==limit)break;
            int next=t+1;
            while(!boundary[next])next++;
            int step=steps[t]-closingInset[next];
            if(signs[next]&&!barline[next]){
                int spare=max(0,step-floorWidth[t]);
                gaps[next]=min(gap,style.tightGap+spare/(1+signs[next]));
            }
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
        for(int k=a;k<=last;k++)CopyMemory(rhythmX[k],xpos[k],(limit+1)*sizeof(int));
        for(int k=a;k<=last;k++)if(merged(k))
            for(int i=0;i<endOf(k);i++)if(s.notes[k][i].n)
                xpos[k][i]+=scaled(k,voiceShift(k,i));
        if(setup!=NEW_SYSTEM)for(int k=a;k<=last;k++){
            int owner=k-merged(k);
            for(int b=0;b<cfg.bars;b++){
                int t=barStart(&cfg,k,b);
                if(!s.notes[k][t].barRest)continue;
                int l=b?lines[owner][b]+rules[cfg.rule[owner][b]].width+scaled(k,changeWidth(owner,b,cfg.change[owner][b])):start+opening;
                int r=b+1==cfg.bars?stop:lines[owner][b+1]-preRule[barStart(&cfg,owner,b+1)];
                xpos[k][t]=(l+r+reserve[t])/2;
            }
            if(s.preview)for(int t=0;t<endOf(k);t++)if(s.notes[k][t].xOffset)
                xpos[k][t]+=MulDiv(s.notes[k][t].xOffset,staffSpace(k),4*sliceSpace());
        }
        a=last+1;
    }
}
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








