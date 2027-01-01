static POINT grips[MAXMARK][6],mouseStart;
static Mark mouseMark;
static POINT trace[MAXMARK][41];
static int markVisible[MAXMARK];
static RECT bounds[MAXMARK],closingBounds[MAXMARK];
static int lastGrip(int kind){return kind<=TIE?5:(wedge(kind)||linear(kind))?2:0;}
static int finalHandle(const Mark *m){return stimmePair(m)?2:lastGrip(m->kind);}
enum {BOX_LEFT=1,BOX_RIGHT,BOX_TOP,BOX_BOTTOM};
static int boxEdge;
static void guideLine(int vertical,int at,int w,int h,COLORREF color){
    if(vertical)box(at,0,1,h,color);else box(0,at,w,1,color);
}
static void boxGuides(RECT r,int w,int h,int active){
    int at[]={0,r.left,r.right,r.top,r.bottom};
    for(int i=1;i<=4;i++)guideLine(i<=2,at[i],w,h,i==active?RGB(0,104,40):RGB(0,180,78));
}
static void crosshair(POINT p,int w,int h){
    if(!guides||!s.preview||setup||p.x<0||p.y<0||p.x>=w||p.y>=h)return;
    guideLine(0,p.y,w,h,RED);guideLine(1,p.x,w,h,RED);
}
static void drawGuides(int w,int h){
    if(selected>=0&&marks[selected].kind==TAPE){
        if(markVisible[selected]&&s.preview&&!setup)boxGuides(bounds[selected],w,h,boxEdge);
        return;
    }
    if(selected>=0&&markVisible[selected])crosshair(grips[selected][handle],w,h);
    else for(int i=0;i<hitCount;i++)if(hits[i].a==editA&&hits[i].t==editT){
        POINT *p=hits[i].p;
        crosshair(editSide?p[editSide-1]:(POINT){(p[0].x+p[1].x)/2,(p[0].y+p[1].y)/2},w,h);
    }
}
/* Mark shifts use fortieths of the local staff space. */
static int dragUnits(int a,int pixels){return MulDiv(pixels,40*sliceSpace(),zoom*staffSpace(a));}
static int dragDelta(int a,int pixels){
    int raw=dragUnits(a,pixels);
    return grid?MulDiv(raw,1,grid)*grid:raw;
}
static int blend(int a,int b,int t){return a+MulDiv(b-a,t,1000);}
static int fineBlend(int a,int b,int t){return a+MulDiv(b-a,t,65536);}
static int bez(int a,int b,int c,int d,int t){
    return fineBlend(fineBlend(fineBlend(a,b,t),fineBlend(b,c,t),t),fineBlend(fineBlend(b,c,t),fineBlend(c,d,t),t),t);
}
/* Use the same end curve in reverse at the right. Both controls lie
   on the extended shoulder line, so the join has zero curvature even
   when the middle is tilted. Coordinates are 1/200 of a space. */
static POINT flatEnd(POINT tip,POINT join,POINT other,int t){
    int dx=other.x-join.x,dy=other.y-join.y;
    int span=max(magnitude(dx),magnitude(dy));
    int reach=magnitude(join.x-tip.x);
    if(!span){dx=tip.x<=join.x?1:-1;dy=0;span=1;}
    int x=MulDiv(reach,dx,span),y=MulDiv(reach,dy,span);
    POINT b={join.x-MulDiv(x,68,100),join.y-MulDiv(y,68,100)};
    POINT c={join.x-MulDiv(x,36,100),join.y-MulDiv(y,36,100)};
    return (POINT){bez(tip.x,b.x,c.x,join.x,t),bez(tip.y,b.y,c.y,join.y,t)};
}
static POINT curveAt(POINT *p,int flat,int t){
    POINT a=p[1],b=p[2],c=p[3],d=p[4];
    if(flat){
        if(t<16384)return flatEnd(a,b,c,4*t);
        if(t>49152)return flatEnd(d,c,b,4*(65536-t));
        return (POINT){fineBlend(b.x,c.x,2*(t-16384)),fineBlend(b.y,c.y,2*(t-16384))};
    }
    return (POINT){bez(a.x,b.x,c.x,d.x,t),bez(a.y,b.y,c.y,d.y,t)};
}
static POINT curvePoint(POINT *p,int flat,int t){
    return curveAt(p,flat,MulDiv(t,65536,1000));
}
static int segmentLength(int dx,int dy){
    if(magnitude(dx)>30000||magnitude(dy)>30000)return 2*segmentLength(dx/2,dy/2);
    int lo=max(magnitude(dx),magnitude(dy)),hi=magnitude(dx)+magnitude(dy);
    unsigned square=(unsigned)dx*dx+(unsigned)dy*dy;
    while(lo<hi){
        int m=(lo+hi+1)/2;
        if((unsigned)m*m<=square)lo=m;else hi=m-1;
    }
    return lo;
}
/* Smoothstep on each half of the measured arc. Zero slope at tips and crown. */
static int curveWeight(int distance,int length){
    if(!length)return 0;
    int u=MulDiv(min(distance,length-distance),2000,length);
    return MulDiv(u*u,3000-2*u,1000000);
}
/* Adaptive sampling on a 1/20000 sp grid. Start at each quarter so
   opposite bends cannot cancel and both flat joins are exact samples. */
#define RIBBON_LIMIT 4096
static POINT ribbonPath[RIBBON_LIMIT+1];
static int ribbonCount;
static void sampleBand(POINT *p,int flat,int t,int u,POINT l,POINT r){
    int mid=(t+u)/2;
    POINT q=curveAt(p,flat,mid);
    if(u-t>16&&(magnitude(r.x-l.x)>6000||magnitude(r.y-l.y)>6000||
        magnitude(2*q.x-l.x-r.x)>24||magnitude(2*q.y-l.y-r.y)>24)){
        sampleBand(p,flat,t,mid,l,q);sampleBand(p,flat,mid,u,q,r);
    }else ribbonPath[ribbonCount++]=r;
}
static int sampleRibbon(POINT *p,int flat){
    POINT ctrl[5]={0};
    for(int i=1;i<=4;i++)ctrl[i]=(POINT){100*p[i].x,100*p[i].y};
    ribbonPath[0]=ctrl[1];ribbonCount=1;
    for(int t=0;t<65536;t+=16384)
        sampleBand(ctrl,flat,t,t+16384,curveAt(ctrl,flat,t),curveAt(ctrl,flat,t+16384));
    return ribbonCount;
}
static void ribbon(POINT *p,int flat,int cue,int staff){
    static POINT band[2*(RIBBON_LIMIT+1)];
    static int arc[RIBBON_LIMIT+1];
    int n=sampleRibbon(p,flat);
    POINT *path=ribbonPath;
    for(int i=1;i<n;i++)
        arc[i]=arc[i-1]+segmentLength(path[i].x-path[i-1].x,path[i].y-path[i-1].y);
    for(int i=0;i<n;i++){
        int radius=100*penStyle.tip+MulDiv(100*(penStyle.belly-penStyle.tip),curveWeight(arc[i],arc[n-1]),1000);
        if(cue)radius=MulDiv(radius,cuePercent,100);
        POINT q=path[i],a=path[max(0,i-1)],b=path[min(n-1,i+1)];
        int dx=b.x-a.x,dy=b.y-a.y,len=segmentLength(dx,dy);
        if(!len){dx=len=1;dy=0;}
        int nx=MulDiv(-dy,radius,len),ny=MulDiv(dx,radius,len);
        band[i]=(POINT){q.x-nx,q.y-ny};band[2*n-1-i]=(POINT){q.x+nx,q.y+ny};
    }
    if(vectorMode){
        POINT origin={0,0};LPtoDP(dc,&origin,1);
        for(int i=0;i<2*n;i++){
            band[i].x=origin.x*100+MulDiv(band[i].x,staffSpace(staff),2*deviceRef());
            band[i].y=origin.y*100+MulDiv(band[i].y,staffSpace(staff),2*deviceRef());
        }
        fineGeometry(band,NULL,2*n);return;
    }
    for(int i=0;i<2*n;i++){
        band[i].x=MulDiv(band[i].x,1,100);band[i].y=MulDiv(band[i].y,1,100);
    }
    for(int i=0;i<n;i++){
        path[i].x=MulDiv(path[i].x,1,100);path[i].y=MulDiv(path[i].y,1,100);
    }
    int state=SaveDC(dc);
    ScaleWindowExtEx(dc,20,1,20,1,NULL);
    SelectObject(dc,GetStockObject(ghost?LTGRAY_BRUSH:BLACK_BRUSH));SelectObject(dc,GetStockObject(NULL_PEN));
    Polygon(dc,band,2*n);
    if(!printingScore&&!ghost){SelectObject(dc,GetStockObject(BLACK_PEN));Polyline(dc,path,n);}
    RestoreDC(dc,state);
}
/* Staff-relative anchors in fortieths. Quantize the nominal anchor
   before applying the edit, preserving fine and free edits on repaint. */
static POINT bases[MAXMARK][5];
static POINT placed(int i,int j,int x,int y,int origin){
    POINT q={snapUnit(x-origin,10),snapUnit(y,10)};
    bases[i][j]=q;
    Mark *m=&marks[i];
    /* Preserve the edge inset even when the reference falls off grid. */
    if((m->edge<0&&j==1)||(m->edge>0&&j==(m->kind<=TIE?4:2))){
        q.x=(m->edge<0?incomingX[m->a]:outgoingX[m->a])-origin;
        bases[i][j].x=q.x;
    }
    q.x+=origin+m->delta[0].x;q.y+=m->delta[0].y;
    if(j){q.x+=m->delta[j].x;q.y+=m->delta[j].y;}
    return q;
}
/* Positive direction leaves the first note, negative enters the last.
   Test against the shared stem, including a second on its far side.
   The stem extends through the chord but stops at the distal head. */
static int tieStemInset(Event *e,int pitch,int side,int direction,int up,int width,int shift){
    int dy=(nearPitch(e,!up)-pitch)*5+side*penStyle.tieOffset;
    if(up?dy>0:dy<0)return 0;
    int edge=(up?width:0)-width/2;
    int reach=direction*(edge-shift);
    return reach>0&&penStyle.tieStemGap?reach+penStyle.tieStemGap:0;
}
static int tieAnchor(int a,int t,int grace,Event *e,int pitch,int side,int direction,int *x){
    int up=endpointUp(a,t,grace),d=written(e),scale=e->cue?cuePercent*100:10000;
    Event *host=&s.notes[a][t];
    if(grace){
        int cross=graceCross(a,host,grace-1);
        if(cross)up=host->small[grace-1].cross==cross?cross>0:cross<0;
        scale=graceScale(host->grace+grace-1);
    }else if(d>=WHOLE/4&&d<=WHOLE/2){
        int prev=t?previous(a,t):-1;
        if((e->trem<0&&tremPair(a,t))||
           (prev>=0&&s.notes[a][prev].trem<0&&prev+s.notes[a][prev].dur==t&&tremPair(a,prev)))d*=2;
    }
    int width=MulDiv(advance(d>=WHOLE?0xe0a2:d>=WHOLE/2?0xe0a3:0xe0a4),scale,10000);
    for(int j=0;j<e->n;j++)if(e->p[j]==pitch){
        int shift=chordShift(a,e,j,up)*(width-1);
        *x+=shift;
        return d>=WHOLE?0:tieStemInset(e,pitch,side,direction,up,width,shift);
    }
    return 0;
}
#include "linear.h"
static int pointGlyph(int code,int side){
    if(side<0)return code;
    if(code==0xe631)return 0xe630;
    if((code>=0xe4a0&&code<=0xe4cc&&!(code&1))||code==0xe5f0||code==0xe5f2||code==0xe620)return code+1;
    return code;
}
/* The SMuFL H, N and closing corner share a baseline. Center the
   letter over the start and finish the closing hook on the last head.
   Hit-test the two pieces independently, leaving the gap unpainted. */
static void drawStimme(int i,int x,int end,int origin){
    Mark *m=marks+i;POINT *p=grips[i];
    int pair=stimmePair(m),y=4*trillHeight(m);
    int state=SaveDC(dc);
    ScaleWindowExtEx(dc,4,1,4,1,NULL);
    if(pair){
        p[1]=placed(i,1,4*x,y,origin);p[2]=placed(i,2,4*end,y,origin);
        bases[i][0]=bases[i][1];
        p[0]=(POINT){(p[1].x+p[2].x)/2,(p[1].y+p[2].y)/2};
    }else p[0]=placed(i,0,4*x,y,origin);
    LPtoDP(dc,p,pair?3:1);RestoreDC(dc,state);
    for(int j=pair;j<=(pair?2:0);j++){
        int code=j==2?STIMME_END:m->code;
        state=SaveDC(dc);SetViewportOrgEx(dc,p[j].x,p[j].y,NULL);
        if(m->cue)ScaleViewportExtEx(dc,cuePercent,100,cuePercent,100,NULL);
        int w=advance(code),left=code==STIMME_END?-w/2:-(w*3/8);
        glyph(left,11,code,INK);
        RECT *box=j==2?closingBounds+i:bounds+i;
        SetRect(box,left-1,-12,left+w+1,code==STIMME_END?0:12);
        LPtoDP(dc,(POINT *)box,2);
        RestoreDC(dc,state);
    }
}
static void renderMarks(int a,int staffLeft){
    int origin=staffLeft*4;
    for(int i=0;i<nmarks;i++){
        Mark *m=&marks[i];
        if((m->hidden&&!shadows())||m->kind==TAPE||m->kind==STAFFLABEL||m->a!=a||m->end>=endOf(a))continue;
        Event left,right;
        Event *l=endpoint(a,m->t,m->startGrace,&left),*r=endpoint(a,m->end,m->endGrace,&right);
        if((m->startGrace&&!l->n)||(m->endGrace&&!r->n))continue;
        if(!byTime(m->kind)&&((!l->dur&&!m->startGrace)||(!r->dur&&!m->endGrace)))continue;
        ghost=m->hidden;
        measureMark=i;
        WITH_INK(markKeyId(m),m->exempt){
        POINT *p=grips[i];
        int side=m->side,x=staffX(a,m->t),end=staffX(a,m->end);
        if(byTime(m->kind)){x=local(a,rhythmX[a][m->t]);end=local(a,rhythmX[a][m->end]);}
        if(m->startGrace)x=graceX(a,m->t,m->startGrace);
        if(m->endGrace)end=graceX(a,m->end,m->endGrace);
        if(m->edge<0)x=MulDiv(incomingX[a],1,4);
        if(m->edge>0)end=MulDiv(outgoingX[a],1,4);
        int pitch=l->n?nearPitch(l,side<0):pitchCenter(a,m->t);
        int y=m->startGrace?graceBaseline(a,m->t,m->startGrace)+(pitchCenter(a,m->t)-pitch)*5:l->n?outerY(a,m->t,side<0):0;
        SetRectEmpty(&bounds[i]);
        if(linear(m->kind)){drawLinear(i,x,end,origin);continue;}
        if(m->kind==STIMME)drawStimme(i,x,end,origin);
        else if(wedge(m->kind)){
            int state=SaveDC(dc);
            ScaleWindowExtEx(dc,4,1,4,1,NULL);
            for(int j=1;j<=2;j++)p[j]=placed(i,j,4*(j==1?x:end),side*200,origin);
            bases[i][0]=bases[i][1];
            p[0]=(POINT){(p[1].x+p[2].x)/2,(p[1].y+p[2].y)/2};
            POINT tip=p[m->kind==CRESC?1:2],mouth=p[m->kind==CRESC?2:1];
            int opening=m->code?m->code:24;
            if(m->cue)opening=MulDiv(opening,cuePercent,100);
            POINT path[3];wedgePath(tip,mouth,opening,path);
            HPEN pen=CreatePen(PS_SOLID,4,INK);
            HGDIOBJ old=SelectObject(dc,pen);Polyline(dc,path,3);SelectObject(dc,old);DeleteObject(pen);
            LPtoDP(dc,p,3);LPtoDP(dc,path,3);RestoreDC(dc,state);
            for(int k=0;k<=40;k++){
                int j=k<20?0:1,t=(k%20)*50;
                if(k==40)t=1000;
                trace[i][k]=(POINT){blend(path[j].x,path[j+1].x,t),blend(path[j].y,path[j+1].y,t)};
            }
        }else if(m->kind<=TIE){
            if(!l->n||!r->n)continue;
            int tie=m->kind==TIE,flat=m->kind==FLAT;
            int y2=m->endGrace?graceBaseline(a,m->end,m->endGrace)+(pitchCenter(a,m->end)-nearPitch(r,side<0))*5:outerY(a,m->end,side<0);
            if(tie){
                if(!hasPitch(l,m->pitch)||!hasPitch(r,m->pitch))continue;
                y=m->startGrace?graceBaseline(a,m->t,m->startGrace)+(pitchCenter(a,m->t)-m->pitch)*5:pitchY(a,m->t,m->pitch);
                y2=m->endGrace?graceBaseline(a,m->end,m->endGrace)+(pitchCenter(a,m->end)-m->pitch)*5:pitchY(a,m->end,m->pitch);
                int left=m->edge<0?0:tieAnchor(a,m->t,m->startGrace,l,m->pitch,side,1,&x);
                int right=m->edge>0?0:tieAnchor(a,m->end,m->endGrace,r,m->pitch,side,-1,&end);
                /* The normal quarter-space snap must not round a tie tip
                   back into the required stem clearance. */
                if(left&&snapUnit(4*(x+left)-origin,10)<4*(x+left)-origin)left++;
                if(right&&snapUnit(4*(end-right)-origin,10)>4*(end-right)-origin)right++;
                int inset=penStyle.tieInset+(l->n>1||r->n>1?5:0);
                if(m->edge>=0)left=max(left,inset);
                if(m->edge<=0)right=max(right,inset);
                /* Leave a visible span on compressed systems. The normal
                   per-handle and group deltas are applied afterwards. */
                int room=max(0,end-x-5);
                if(left+right>room){
                    left=MulDiv(left,room,left+right);right=room-left;
                }
                x+=left;end-=right;
            }
            if(voice(a)&&!tie){
                if(written(l)<WHOLE&&endpointUp(a,m->t,m->startGrace)==(side<0))y+=side*style.stem;
                if(written(r)<WHOLE&&endpointUp(a,m->end,m->endGrace)==(side<0))y2+=side*style.stem;
            }
            int clearance=side*(tie?penStyle.tieOffset:9);
            int lift=side*(tie?penStyle.tieLift:penStyle.lift);
            int peak=(side<0?min(y,y2):max(y,y2))+clearance+lift;
            p[1]=placed(i,1,4*x,4*(y+clearance),origin);
            p[4]=placed(i,4,4*end,4*(y2+clearance),origin);
            if(tie)for(int j=1;j<=4;j+=3){
                int h=bases[i][j].y;
                if(clearance&&h%40==0&&magnitude(h)<=80){bases[i][j].y-=side*10;p[j].y-=side*10;}
            }
            p[2]=placed(i,2,4*x+(end-x),4*peak,origin);
            p[3]=placed(i,3,4*end-(end-x),4*peak,origin);
            /* Shift both shoulders one quarter if the crown lands on a staff line. */
            if(tie&&y==y2){
                int crown=(bases[i][1].y+3*bases[i][2].y)/4;
                if(magnitude(crown)<=86&&magnitude(crown-snapUnit(crown,40))<=10){
                    int adjust=crown< snapUnit(crown,40)?-10:10;
                    if((bases[i][2].y+adjust-bases[i][1].y)*side>0)
                        for(int j=2;j<=3;j++){bases[i][j].y+=adjust;p[j].y+=adjust;}
                }
            }
            bases[i][0]=bases[i][1];
            for(int j=1;j<=4;j++){p[j].x*=5;p[j].y*=5;}
            p[0]=curvePoint(p,flat,500);
            ribbon(p,flat,m->cue,a);
            for(int k=0;k<=40;k++){
                POINT q=curvePoint(p,flat,k*25);
                trace[i][k]=q;
            }
            int state=SaveDC(dc);
            ScaleWindowExtEx(dc,20,1,20,1,NULL);
            LPtoDP(dc,trace[i],41);
            LPtoDP(dc,p,5);RestoreDC(dc,state);p[5]=p[0];p[5].y+=side*max(20,zoom*2);
        }else{
            int state=SaveDC(dc);
            int v=side<0?min(-32,y-13):max(32,y+13);
            if(m->kind==WORDS||m->kind==DYNAMIC)v=side*50;
            p[0]=placed(i,0,4*x,4*v,origin);
            ScaleWindowExtEx(dc,4,1,4,1,NULL);LPtoDP(dc,p,1);
            RestoreDC(dc,state);state=SaveDC(dc);
            SetViewportOrgEx(dc,p[0].x,p[0].y,NULL);
            if(m->cue)ScaleViewportExtEx(dc,cuePercent,100,cuePercent,100,NULL);
            x=v=0;
            if(m->kind==SPACER){
                if(assembly||printingScore||vectorMode){RestoreDC(dc,state);continue;}
                char caption[32];wsprintfA(caption,"<%d.%d>",m->code/10,m->code%10);
                int pixels=deviceSpace();label(p[0].x-12,p[0].y-7,ui,TEAL,caption);RestoreDC(dc,pixels);
            }else if(m->kind==WORDS){
                if(m->rich.count)drawRich(&m->rich,a,x,v,&bounds[i]);
                else{
                HFONT font=CreateFontA(-17,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,0,0,"Times New Roman");
                label(x,v-9,font,INK,m->text);SelectObject(dc,ui);DeleteObject(font);
                }
            }else if(m->kind==DYNAMIC){
                int start=x-5;
                for(char *q=m->text;*q;q++){
                    int ch=*q=='P'?0:*q=='M'?1:*q=='F'?2:*q=='R'?3:*q=='S'?4:*q=='Z'?5:6;
                    glyph(start,v+5,0xe520+ch,INK);start+=advance(0xe520+ch);
                }
                SetRect(&bounds[i],x-6,v-12,start,v+12);
                LPtoDP(dc,(POINT *)&bounds[i],2);
            }else centered(x,v,pointGlyph(m->code,side),INK);
            RestoreDC(dc,state);
        }
        markVisible[i]=1;
        }
        ghost=0;
    }
}
static void markHandles(void){
    if(selected<0||setup)return;
    for(int i=0;i<nmarks;i++)if(i!=selected&&isMarked(i)&&markVisible[i]){
        POINT p=grips[i][wholeGrip(marks[i].kind)];box(p.x-4,p.y-4,9,9,TEAL);
    }
    if(!markVisible[selected]||marks[selected].kind==TAPE)return;
    int oct=ottava(marks+selected);
    for(int j=0;j<=(s.preview?(oct?4:finalHandle(marks+selected)):0);j++){
        if(oct&&((j==4&&handle!=4)||(!j&&handle==4)))continue;
        POINT p=grips[selected][j];
        if(j==5){
            box(p.x-5,p.y-5,11,11,TEAL);box(p.x-4,p.y-4,9,9,PAPER);
        }
        box(p.x-3,p.y-3,7,7,TEAL);
        if(handle!=j&&!(oct&&!handle&&j==3))box(p.x-2,p.y-2,5,5,PAPER);
    }
}
static int cycleHit;
static int hitMark(int x,int y){
    int best=-1,grip=0,cost=100;
    for(int rank=0;rank<nmarks;rank++){
        int i=cycleHit&&selected>=0?(selected+1+rank)%nmarks:nmarks-1-rank;
        if(!markVisible[i])continue;
        if(cycleHit&&best>=0)break;
        int pair=stimmePair(marks+i);
        if(pair){
            POINT pt={x,y};
            int part=PtInRect(bounds+i,pt)?1:PtInRect(closingBounds+i,pt)?2:0;
            if(part&&cost>0){best=i;grip=i==selected?part:0;cost=0;}
        }
        for(int j=0;j<=finalHandle(marks+i);j++){
            if(pair&&!j&&i!=selected)continue;
            if(i!=selected&&j>0)break;
            POINT p=grips[i][j];
            if((magnitude(x-p.x)<=7&&magnitude(y-p.y)<=7)||(!j&&PtInRect(&bounds[i],(POINT){x,y}))){
                int d=(x-p.x)*(x-p.x)+(y-p.y)*(y-p.y);
                if(!j&&PtInRect(&bounds[i],(POINT){x,y}))d=0;
                if(d<cost){best=i;grip=i==selected?j:wholeGrip(marks[i].kind);cost=d;}
            }
        }
        if(marks[i].kind<=TIE||wedge(marks[i].kind)||linear(marks[i].kind))for(int k=1;k<=(linear(marks[i].kind)?42:40);k++){
            POINT a=k<=40?trace[i][k-1]:grips[i][k-40],b=k<=40?trace[i][k]:hookTips[i][k-41];
            int dx=b.x-a.x,dy=b.y-a.y;
            int t=dx||dy?MulDiv((x-a.x)*dx+(y-a.y)*dy,1000,dx*dx+dy*dy):0;
            t=max(0,min(1000,t));
            int ex=x-blend(a.x,b.x,t),ey=y-blend(a.y,b.y,t);
            if(magnitude(ex)<=6&&magnitude(ey)<=6&&ex*ex+ey*ey+4<cost){
                best=i;grip=wholeGrip(marks[i].kind);cost=ex*ex+ey*ey+4;
            }
        }
    }
    if(best<0)return 0;
    if(best!=selected)selectMark(best);
    handle=grip;mouseStart=(POINT){x,y};mouseMark=marks[best];return 1;
}
static int toggleMarkHit(int x,int y){
    BYTE was[MAXMARK];ZeroMemory(was,sizeof was);
    for(int i=0;i<nmarks;i++)was[i]=isMarked(i);
    if(!hitMark(x,y))return 0;
    int hit=selected;CopyMemory(marked,was,sizeof was);marked[hit]=!was[hit];
    if(!marked[hit]){
        selected=-1;for(int i=0;i<nmarks;i++)if(marked[i]){selected=i;break;}
        if(selected>=0)handle=wholeGrip(marks[selected].kind);
    }
    notice="Shift-click to toggle marks   Ctrl+C copies   Delete removes";return 1;
}

static int differentOffsets(const Mark *m,const Mark *n){
    for(int j=0;j<5;j++)if(m->delta[j].x!=n->delta[j].x||m->delta[j].y!=n->delta[j].y)return 1;
    return 0;
}
static void commitOffsets(const Mark *old){
    Mark *m=marks+selected;
    if(!differentOffsets(old,m))return;
    POINT next[5];CopyMemory(next,m->delta,sizeof next);CopyMemory(m->delta,old->delta,sizeof next);
    if(saveBatch(m->a))CopyMemory(m->delta,next,sizeof next);
}
/* Work in staff-relative fortieths, before the master translation.
   Retain the original ratios across repeated small arrow steps, so
   rounding a single step cannot accumulate into shoulder drift. */
static int curveX(int j){return bases[selected][j].x+marks[selected].delta[j].x;}
static int stretchShoulders(int endpoint,int dx){
    static int owner=-1,prior[5],span,offset[4];
    int x[5],same=owner==selected;
    for(int j=1;j<=4;j++){
        x[j]=curveX(j);
        if(x[j]!=prior[j])same=0;
    }
    if(!same){
        span=x[4]-x[1];
        for(int j=2;j<=3;j++)offset[j]=x[j]-x[1];
        if(!span){span=4;offset[2]=1;offset[3]=3;}
    }
    x[endpoint]+=dx;
    int width=x[4]-x[1];
    for(int j=2;j<=3;j++){
        x[j]=x[1]+MulDiv(offset[j],width,span);
        if(magnitude(x[j]-bases[selected][j].x)>50000){owner=-1;return 0;}
    }
    for(int j=2;j<=3;j++)marks[selected].delta[j].x=x[j]-bases[selected][j].x;
    owner=selected;
    for(int j=1;j<=4;j++)prior[j]=x[j];
    return 1;
}
static void centerShoulders(void){
    if(!s.preview||selected<0||marks[selected].kind>TIE||!markVisible[selected]){
        notice="Select a visible slur or tie in Engrave.";return;
    }
    Mark *m=marks+selected,old=*m;
    int sum=curveX(1)+curveX(4),diff=sum-curveX(2)-curveX(3);
    /* If the midpoint is half a unit off grid, split the residual. */
    int l=m->delta[2].x+diff/2,r=m->delta[3].x+(diff-diff/2);
    if(magnitude(l)>50000||magnitude(r)>50000){notice="Curve offset too large.";return;}
    m->delta[2].x=l;m->delta[3].x=r;
    commitOffsets(&old);
    if(curveX(2)+curveX(3)==sum)notice="Shoulders centered horizontally";
}
static void nudgeMark(int dx,int dy,int mirror){
    Mark *m=&marks[selected];
    if(handle==0&&m->kind<=TIE){
        for(int j=2;j<=3;j++){m->delta[j].x+=dx;m->delta[j].y+=dy;}
        return;
    }
    if(m->kind<=TIE&&(handle==1||handle==4)&&dx){
        if(magnitude(m->delta[handle].x+dx)>50000||!stretchShoulders(handle,dx)){
            notice="Curve offset too large.";return;
        }
    }
    int index=handle==5?0:handle;
    m->delta[index].x+=dx;m->delta[index].y+=dy;
    if(m->kind<=TIE&&mirror&&(handle==2||handle==3)){
        m->delta[5-handle].x-=dx;m->delta[5-handle].y+=dy;
    }
}
static void moveOnGrid(int dx,int dy,int mirror){
    Mark *m=marks+selected;
    int j=handle==5?0:!handle&&m->kind<=TIE?2:handle;
    POINT pos=m->delta[j];
    nudgeMark(gridMove(pos.x,dx)-pos.x,gridMove(pos.y,dy)-pos.y,mirror);
}
static int markKey(int k,int shift){
    if(selected<0||setup)return 0;
    Mark *m=&marks[selected];
    if(k==VK_DELETE||k==VK_BACK){removeMark();return 1;}
    if(markedCount()>1&&(k==VK_TAB||(k>=VK_LEFT&&k<=VK_DOWN)||k==VK_HOME)){notice="Select one mark for handle edits.";return 1;}
    if(!s.preview&&k!=VK_RETURN&&k!=VK_ESCAPE){
        if(k==VK_SHIFT||k==VK_CONTROL||k==VK_F3||k==VK_OEM_2||k==VK_DIVIDE)return 0;
        selected=-1;return 0;
    }
    Mark prior=*m;
    int count=ottava(m)?5:finalHandle(m)+1,step=grid?grid:4;
    if(k==VK_TAB)handle=(handle+(shift?count-1:1))%count;
    else if(k>=VK_LEFT&&k<=VK_DOWN)moveOnGrid(step*((k==VK_RIGHT)-(k==VK_LEFT)),step*((k==VK_DOWN)-(k==VK_UP)),shift);
    else if(k==VK_ESCAPE){
        if(handle!=wholeGrip(m->kind))handle=wholeGrip(m->kind);
        else{selected=-1;noteFocus=1;}
        notice="";
    }
    else if(k==VK_RETURN){selected=-1;noteFocus=1;notice="Mark applied";}
    else if(k==VK_HOME){
        if(handle==wholeGrip(m->kind))ZeroMemory(m->delta,sizeof m->delta);
        else if(!handle)m->delta[2]=m->delta[3]=(POINT){0,0};
        else if(m->kind<=TIE&&(handle==1||handle==4))
            nudgeMark(-m->delta[handle].x,-m->delta[handle].y,0);
        else m->delta[handle]=(POINT){0,0};
    }
    else return 0;
    if(selected>=0)commitOffsets(&prior);
    return 1;
}





