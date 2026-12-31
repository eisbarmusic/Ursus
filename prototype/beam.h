/* See docs/BEAM_PLACEMENT.md. Candidate centers use twentieths of an sp. */
static int beamPercent=100,beamWeight=10000;
/* Keep both factors until the final conversion to output units.
   A continuous beam has a single weight, even in a mixed-size group. */
static int beamWeightFor(int grace,int cue){
    return (grace?graceBeamPercent:100)*(cue?cueBeamPercent:100);
}
static int bx,run,rise,base,midY;
static int magnitude(int v){return v<0?-v:v;}
static int nearPitch(Event *e,int up){
    int p=e->p[0];
    for(int i=1;i<e->n;i++)p=up?max(p,e->p[i]):min(p,e->p[i]);
    return p;
}
static int slopeAt(int x){return MulDiv(x-bx,rise,run);}
static int snapPenalty(int y,int direction){
    int thick=max(1,MulDiv(style.beam,beamWeight,10000));
    if(magnitude(y)>40+thick)return 0;
    int offset=(y+210)%20-10;
    if(offset&&magnitude(offset)!=thick)return 1000000;
    return direction*offset>0?80:0;
}
/* Clearance toward the beam in twentieths of a local space. A
   positive baseline is below the middle line. */
static int inkReach(int code,int baseline,int percent,int fallback){
    int j=code-0xe000,ink=(unsigned)j<GLYPH_METRICS_COUNT?(beamUp?inkAbove[j]:inkBelow[j]):0;
    return (beamUp?-baseline:baseline)+MulDiv(ink?ink:fallback,percent,100);
}
static int crossedInk(int a,int left,int right){
    int owner=merged(a)?a-1:a,reach=0;
    /* A merged upper voice can change clef between lower onsets. */
    for(int j=left+1;j<=right;j++){
        int id=s.notes[owner][j].clef;
        if(id)reach=max(reach,inkReach(clefs[id-1].glyph,2*clefs[id-1].offset,style.small,90));
    }
    int b=barAt(&cfg,owner,right);
    if(b&&barStart(&cfg,owner,b)>left){
        Signature q=cfg.change[owner][b];
        /* A thin rule may pass through a continuous beam. Keep
           the heavier end and repeat signs clear of the stack. */
        if(cfg.rule[owner][b]>=BL_FINAL)reach=max(reach,42);
        if(q.num&&!(q.hidden&1))reach=max(reach,44);
        if(q.key&&!(q.hidden&2)){
            KeyPlan k=keyPlan(owner,b,q);
            int clef=clefAt(owner,barStart(&cfg,owner,b));
            for(int j=0;j<k.naturals;j++){
                int h=-10*keyStep(clef,k.oldKey,k.first+j);
                reach=max(reach,inkReach(0xe261,h,100,32));
            }
            for(int j=0;j<k.signs;j++){
                int h=-10*keyStep(clef,k.value,j);
                reach=max(reach,inkReach(k.value>0?0xe262:0xe260,h,100,32));
            }
        }
    }
    return reach;
}
/* A grace run supplies an ordered row and its local x positions.
   Its synthetic stride is private to this solver, never a score tick. */
static int restLevel(Event *e){
    int d=written(e),n=0;
    while(d>0&&d<WHOLE&&n<11){d*=2;n++;}
    return n;
}
/* Ink bounds, independent of dots and glyph side bearings. */
static int restEdge(int x,int level,int right,int percent){
    int j=REST_INDEX+level,w=advance(REST_GLYPH+level);
    int edge=right?headRight[j]:headLeft[j];
    return x-w/2+(headRight[j]>headLeft[j]?MulDiv(edge,percent,400):(right?w:0));
}
static void fitBeam(int a,int t,int y,Event *notes,const int *positions,int tick,int percent){
    static int height[LIMIT+1],clearance[LIMIT+1];
    beamPercent=percent;
    int inkWidth=style.beam*beamWeight;
    int interval=inkWidth+penStyle.gap*percent*100;
    int shift=beamUp?advance(0xe0a4)-1-advance(0xe0a4)/2:-advance(0xe0a4)/2;
    bx=(positions?positions[t]:staffX(a,t))+shift;run=max(1,(positions?positions[beamLast]:staffX(a,beamLast))+shift-bx);midY=y;
    int first=nearPitch(notes+t,beamUp)-pitchCenter(a,positions?tick:t);
    int last=nearPitch(notes+beamLast,beamUp)-pitchCenter(a,positions?tick:beamLast);
    if(!positions){
        first=MulDiv(-outerY(a,t,beamUp),1,5);
        last=MulDiv(-outerY(a,beamLast,beamUp),1,5);
    }
    if(!notes[t].n||!notes[beamLast].n)first=last=0;
    if(!positions){
        int right=bx+run;
        if(!notes[t].n)bx=restEdge(staffX(a,t),restLevel(notes+t),0,notes[t].cue?cuePercent:100);
        if(!notes[beamLast].n){
            int endScale=notes[beamLast].cue?cuePercent:100,here=notes[t].cue?cuePercent:100;
            int level=restLevel(notes+beamLast);
            right=restEdge(staffX(a,beamLast),level,1,endScale);
            if(here!=endScale){
                int w=advance(REST_GLYPH+level);
                right+=w/2-MulDiv(w,endScale,here)/2;
            }
        }
        int offset=MulDiv(notes[t].beamReach,1,4);
        if(notes[t].beamEdge<0)bx=min(bx-8,MulDiv(incomingX[a],1,4)+offset);
        if(notes[t].beamEdge>0)right=max(right+8,MulDiv(outgoingX[a],1,4)+offset);
        run=max(1,right-bx);
    }
    int dir=(first>last)-(first<last),target=min(20,min(run/2,5*magnitude(first-last)));
    int sign=beamUp?-1:1;
    int prev=t,prevLevel=0;
    for(int i=t;i<=beamLast;i+=notes[i].dur){
        int p=nearPitch(notes+i,beamUp)-pitchCenter(a,positions?tick:i);
        if(!positions&&notes[i].n)p=MulDiv(-outerY(a,i,beamUp),1,5);
        height[i]=-10*p;
        int level=0;
        for(int d=written(notes+i);d<WHOLE/4;d*=2)level++;
        int ink=positions||i==t?0:crossedInk(a,prev,i);
        /* Clear the innermost continuous beam by at least 0.3 sp. */
        int stack=inkWidth+2*(min(prevLevel,level)-1)*interval;
        clearance[i]=ink?ink+7+MulDiv(stack,1,10000):0;
        prev=i;prevLevel=level;
        if(notes[i].n&&(beamUp?p>max(first,last):p<min(first,last)))dir=0;

    }
    if(!dir)target=0;
    int best=2147483647;
    for(int r=0;r<=(dir?min(20,run/2):0);r+=5){
        int required=-1000000,priorSlope=0;
        for(int i=t;i<=beamLast;i+=notes[i].dur){
            int level=0;
            for(int d=written(notes+i);d<WHOLE/4;d*=2)level++;
            int h=height[i];
            int minimum=MulDiv(max((2*style.stem-10)*percent*100-inkWidth,
                30*percent*100+inkWidth+(level-1)*2*interval),1,10000);
            int need=sign*h+minimum;
            if(sign*h<=-60&&(positions||!movedEvent(notes+i)))need=max(need,-style.beam);
            if(!notes[i].n){
                int scale=notes[i].cue?cuePercent:100;
                int gap=notes[t].restClearance?notes[t].restClearance-1:beamRestGap;
                need=inkReach(REST_GLYPH+level+2,2*restY(a,notes+i),scale,30)+2*gap+
                     MulDiv(inkWidth+2*(level-1)*interval,1,10000)+2;
            }
            int slope=sign*MulDiv((positions?positions[i]:staffX(a,i))+shift-bx,r*dir,run);
            required=max(required,need-slope);
            if(clearance[i])required=max(required,clearance[i]-min(priorSlope,slope));
            priorSlope=slope;
        }
        for(int n=required;n<=required+40;n++){
            if(n%5)continue; /* quarter-space centers, both ends */
            int v=n*sign;
            int cost=12*magnitude(target-r)+3*magnitude(n-required-8)
                +snapPenalty(v,r*dir)+snapPenalty(v+r*dir,-r*dir);
            if(cost<best){best=cost;base=v;rise=r*dir;}
        }
    }
}
static void positionBeam(int a,int t,int y){
    int cue=1;
    for(int i=t;i<=beamLast;i+=s.notes[a][i].dur)if(!s.notes[a][i].cue){cue=0;break;}
    beamWeight=beamWeightFor(0,cue);
    fitBeam(a,t,y,s.notes[a],NULL,0,cue?cuePercent:100);
}
static int projected(int width,int span,int delta){
    /* Vertical projection of normal thickness at the current slope. */
    int ratio=MulDiv(magnitude(delta),512,max(1,span));
    int n=512*512+ratio*ratio,root=0;
    for(int bit=16384;bit;bit>>=1)if((root+bit)*(root+bit)<=n)root+=bit;
    return MulDiv(width,root,512);
}
static int beamThickness(int span,int delta){return projected(style.beam,span,delta);}
/* All joins below use device coordinates. Each uninterrupted beam level
   has exactly two endpoints, even if the group contains inner stems. */
typedef struct {int x,y,w,levels,cut,up,hidden,rest,exempt;unsigned inkKey;} StemJoin;
static int connected(StemJoin l,StemJoin r){
    return max(1,min(l.levels,r.levels)-r.cut);
}
static StemJoin measuredJoins[LIMIT+3],*joins=measuredJoins;
static int joinCount;
static int deviceScale(int n,int denominator){
    SIZE view,window;GetViewportExtEx(dc,&view);GetWindowExtEx(dc,&window);
    return MulDiv(n,view.cx,window.cx*denominator);
}
static int deviceSpace(void){
    int state=SaveDC(dc);SetMapMode(dc,MM_TEXT);SetViewportOrgEx(dc,0,0,NULL);
    SelectObject(dc,GetStockObject(BLACK_BRUSH));SelectObject(dc,GetStockObject(NULL_PEN));
    return state;
}
static void strip(int x,int right,int l,int r,int thick){
    POINT p[]={{x,l},{right,r},{right,r+thick},{x,l+thick}};
    if(vectorMode)appendGeometry(p,NULL,4,1);else Polygon(dc,p,4);
}
/* Prefer the end facing the interior of the primary group. A centred
   segment uses its middle stem, including a one-note hook. */
static int beamSide(int first,int last){
    int left=first,right=joinCount-1-last;
    int inner=left<right?last:left>right?first:(first+last)/2;
    return joins[inner].up?1:-1;
}
static int stemJoinDepth(int i,int prev,int next,const int *side){
    StemJoin q=joins[i];
    int headSide=q.up?1:-1;
    /* A segment boundary must close the stack even when the head lies
       across the primary from the ending stroke. Check outer levels first. */
    for(int j=q.levels-1;j>0;j--)
        if((j>=prev||j>=next)&&side[j]!=headSide)return j;
    if(!style.french||prev<q.levels||next<q.levels)return 0;
    for(int j=q.levels-1;j>0;j--)
        if(side[j]==headSide)return j;
    return 0;
}
static int beamInk(int span,int delta){
    return max(1,projected(deviceScale(style.beam*beamWeight,10000),span,delta));
}
static int muteBeam,freeBeam;
static unsigned beamKey;
static void finishBeams(void){
    StemJoin *last=joins+joinCount-1;
    int left=joins[0].x,span=max(1,last->x+last->w-left);
    POINT m={0,midY};LPtoDP(dc,&m,1);
    int start=m.y+deviceScale(base,2),delta=deviceScale(rise,2);
    int thick=beamInk(span,delta);
    int interval=style.beam*beamWeight+penStyle.gap*beamPercent*100;
    int step=max(thick+(penStyle.gap>0),projected(deviceScale(interval,10000),span,delta));
    int hook=max(1,deviceScale(11*beamPercent,100));
    int state=deviceSpace(),from[10]={0},side[10]={0};
    /* One winding fill prevents antialiasing the common edge twice. */
    int split=vectorMode&&tapeCount;
    if(vectorMode&&!split)beginGeometry(-1);
    for(int i=0;i<joinCount;i++){
        StemJoin q=joins[i];
        int prev=i?connected(joins[i-1],q):0,next=i+1<joinCount?connected(q,joins[i+1]):0;
        for(int j=1;j<q.levels;j++)if(j>=prev){
            int k=i;
            while(k+1<joinCount&&connected(joins[k],joins[k+1])>j)k++;
            side[j]=beamSide(i,k);
        }
        int inner=stemJoinDepth(i,prev,next,side);
        int end=start+inner*side[inner]*step+MulDiv(q.x+q.w/2-left,delta,span);
        int top=min(end,q.y),height=max(1,magnitude(end-q.y));
        if(!q.rest&&(!q.hidden||shadows()))WITH_INK(q.inkKey,q.exempt){
            if(vectorMode){
                if(split)beginGeometry(-1);
                strip(q.x,q.x+q.w,top,top,height);
                if(split)endGeometry(-1);
            }else box(q.x,top,q.w,height,q.hidden?RGB(175,185,198):RGB(0,0,0));
        }
        if(muteBeam&&!shadows())continue;
        for(int j=0;j<q.levels;j++){
            if(j>=prev)from[j]=q.x;
            if(j<next)continue;
            int x=from[j],right=q.x+q.w;
            if(j>=prev){if(next&&(!joins[i+1].cut||!prev))right+=hook;else x-=hook;}
            int y=start+j*side[j]*step-thick/2;
            WITH_INK(beamKey,freeBeam){
                if(split)beginGeometry(-1);
                HGDIOBJ old=muteBeam?SelectObject(dc,GetStockObject(LTGRAY_BRUSH)):NULL;
                strip(x,right,y+MulDiv(x-left,delta,span),y+MulDiv(right-left,delta,span),thick);
                if(old)SelectObject(dc,old);
                if(split)endGeometry(-1);
            }
        }
    }
    if(vectorMode&&!split)endGeometry(-1);
    RestoreDC(dc,state);
}
/* Use the outer tangent of the actual head, not the font advance.
   The distal chord tone is always on the undisplaced side. */
static StemJoin headJoin(int x,int y,int width,int up,int scale,WCHAR ch){
    POINT q={x+(up?width:0),y};LPtoDP(dc,&q,1);
    int w=max(1,deviceScale(scale,10000));
    if(vectorMode||printingScore){
        static POINT p[1024];static BYTE types[1024];
        int mode=vectorMode;vectorMode=0;
        BeginPath(dc);glyph(x,y,ch,INK);EndPath(dc);vectorMode=mode;
        int state=deviceSpace(),n=GetPath(dc,p,types,1024);
        RestoreDC(dc,state);AbortPath(dc);
        if(n>0){
            q=p[0];
            for(int i=1;i<n;i++){
                if((types[i]&~PT_CLOSEFIGURE)==PT_BEZIERTO)i+=2;
                if(i<n&&(up?p[i].x>q.x:p[i].x<q.x))q=p[i];
            }
        }
    }
    return (StemJoin){q.x-(up?w:0),q.y,w,0,0,up};
}
static void singleStem(StemJoin q,int end,int nominal,int flag,int offset40){
    POINT p={nominal,end};LPtoDP(dc,&p,1);
    int dy=deviceScale(offset40,4);p.y+=dy;
    int state=deviceSpace();
    box(q.x,min(q.y,p.y),q.w,max(1,magnitude(q.y-p.y)),INK);
    RestoreDC(dc,state);
    if(flag){
        state=SaveDC(dc);OffsetViewportOrgEx(dc,q.x-p.x,dy,NULL);
        glyph(nominal,end,flag,INK);RestoreDC(dc,state);
    }
}

