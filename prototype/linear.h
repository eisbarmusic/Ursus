/* Local coordinates are 1/40 sp. Project each dash, wave and hook onto
   the tangent and normal of the edited endpoints. */
typedef struct {POINT start;int dx,dy,length;} Axis;
static POINT along(Axis *a,int d,int n){
    POINT p={a->start.x+MulDiv(a->dx,d,a->length)-MulDiv(a->dy,n,a->length),
             a->start.y+MulDiv(a->dy,d,a->length)+MulDiv(a->dx,n,a->length)};
    return p;
}
static int axisLength(int dx,int dy){
    int big=max(magnitude(dx),magnitude(dy)),small=min(magnitude(dx),magnitude(dy));
    if(!big)return 1;
    int ratio=MulDiv(small,1000,big),r=1200;
    for(int i=0;i<4;i++)r=(r+(1000000+ratio*ratio)/r)/2;
    return max(1,MulDiv(big,r,1000));
}
/* Keep the mouth centered on its handle, including a vertical axis. */
static void wedgePath(POINT tip,POINT mouth,int half,POINT *path){
    Axis axis={mouth,mouth.x-tip.x,mouth.y-tip.y};
    if(!axis.dx&&!axis.dy)axis.dx=1;
    axis.length=axisLength(axis.dx,axis.dy);
    path[0]=along(&axis,0,-half);path[1]=tip;path[2]=along(&axis,0,half);
}
/* A continuous ribbon with a heavy downstroke and a light return.
   Fit whole periods to the visible line on either side of a label. */
static void trillRun(Axis *a,int lo,int hi,int scale){
    static const int wave[]={0,-4,-8,-10,-10,-8,-5,0,5,8,10,10,8,4,0};
    static const int weight[]={2,2,3,4,5,6,7,8,7,6,5,4,3,2,2};
    if(hi<=lo)return;
    int cycles=min(2048,max(1,MulDiv(hi-lo,100,42*scale)));
    HGDIOBJ pen=SelectObject(dc,GetStockObject(NULL_PEN));
    for(int i=0;i<cycles;i++){
        POINT ribbon[30];
        for(int j=0;j<=14;j++){
            int d=lo+MulDiv(hi-lo,14*i+j,14*cycles);
            ribbon[j]=along(a,d,MulDiv(wave[j]-weight[j],scale,100));
            ribbon[29-j]=along(a,d,MulDiv(wave[j]+weight[j],scale,100));
        }
        Polygon(dc,ribbon,30);
    }
    SelectObject(dc,pen);
}
/* With n gaps the pitch is (length - dash) / n. It decreases
   monotonically, so compare the two neighbours of the ideal count.
   Keep the pitch rational until positioning each dash to avoid drift. */
typedef struct {int span,count,ink;} DashPlan;
static DashPlan dashPlan(int length,int dash,int gap,int fit){
    if(!fit)return (DashPlan){dash+gap,1,dash};
    if(length<=2*dash)return (DashPlan){max(length,dash+gap),1,length};
    int span=length-dash,pitch=dash+gap,n=max(1,span/pitch);
    if(span>=(n+1)*(dash+1)&&span>n*pitch&&
       (long long)(span-n*pitch)*(n+1)>(long long)((n+1)*pitch-span)*n)n++;
    return (DashPlan){span,n,dash};
}
static int dashAt(DashPlan plan,int j){return MulDiv(plan.span,j,plan.count);}
static void dashRect(Axis *a,int x1,int y1,int x2,int y2){
    POINT pts[]={along(a,x1,y1),along(a,x2,y1),along(a,x2,y2),along(a,x1,y2)};
    Polygon(dc,pts,4);
}
static void dashedRun(Axis *axis,int lo,int hi,int startHook,int endHook,LineStyle q,unsigned flags,int thickness){
    int fit=(startHook||endHook)&&!(flags&FIXED_GAP);
    DashPlan plan=dashPlan(hi-lo,q.dash,q.gap,fit);
    /* A single solid span has no fitted gap to inherit on its hooks. */
    DashPlan hookPlan=fit&&hi-lo<=2*q.dash?dashPlan(hi-lo,q.dash,q.gap,0):plan;
    int left=thickness/2,right=thickness-left;
    HGDIOBJ old=SelectObject(dc,GetStockObject(NULL_PEN));
    for(int j=0;;j++){
        int x=lo+dashAt(plan,j);if(x>=hi)break;
        dashRect(axis,x,-left,min(hi,x+plan.ink),right);
    }
    /* Both hooks start in ink at their corner. Reuse the shaft pitch
       and clip only the free tip. A short hook remains one stroke. */
    for(int i=0;i<2;i++){
        int h=i?endHook:startHook,x=i?hi:lo,dir=h<0?-1:1;
        for(int j=0;h;j++){
            int d=dashAt(hookPlan,j);if(d>=magnitude(h))break;
            int end=(flags&DASH_HOOKS)?min(magnitude(h),d+q.dash):magnitude(h);
            dashRect(axis,x-left,j?dir*d:(h<0?right:-left),x+right,dir*end);
            if(!(flags&DASH_HOOKS))break;
        }
    }
    SelectObject(dc,old);
}
static POINT hookTips[MAXMARK][2];
static void drawLinear(int i,int x,int end,int origin){
    Mark *m=marks+i;int a=m->a;
    Event *l=&s.notes[a][m->t],*r=&s.notes[a][m->end];
    int y=m->side*50,z=y;
    if(m->kind==ARP){
        if(!l->n)return;
        x+=m->side*(arpInset(a,l)+extraSignSpace(a,m->t,onsetGap[a][m->t]));end=x;
        y=outerY(a,m->t,1)-8;
        z=outerY(a,m->t,0)+8;
    }else if(m->kind!=LIN){
        if(m->code>0&&m->code<524288){
            y=(m->code/1024-256)*5;z=(m->code%1024-256)*5;
        }else{
            if(l->n)y=outerY(a,m->t,m->side<0);
            if(r->n)z=outerY(a,m->end,m->side<0);
        }
        int inset=min(11,max(0,(end-x-4)/2));
        if(m->edge>=0)x+=inset;
        if(m->edge<=0)end-=inset;
    }
    POINT *p=grips[i];
    p[1]=placed(i,1,x*4,y*4,origin);p[2]=placed(i,2,end*4,z*4,origin);
    p[0]=(POINT){(p[1].x+p[2].x)/2,(p[1].y+p[2].y)/2};
    bases[i][0]=bases[i][1];
    Axis axis={p[1],p[2].x-p[1].x,p[2].y-p[1].y};
    int len=axis.length=axisLength(axis.dx,axis.dy);
    int state=SaveDC(dc);ScaleWindowExtEx(dc,4,1,4,1,NULL);
    int scale=m->cue?cuePercent:100;
    LineStyle q=resolvedLine(m);
    HPEN pen=CreatePen(PS_SOLID,max(2,MulDiv(4,scale,100)),INK);
    SelectObject(dc,pen);SelectObject(dc,GetStockObject(ghost?LTGRAY_BRUSH:BLACK_BRUSH));
    int blank=0,prefix=0;HFONT font=NULL;
    if(ottava(m)){
        /* Independent anchors share delta[0]. Delta[3] moves only the
           label, delta[4] translates the shaft and both hooks. */
        int ht=MulDiv(93,scale,100),chars=lstrlenA(m->text);
        font=CreateFontA(-ht,0,0,0,600,TRUE,0,0,DEFAULT_CHARSET,0,0,0,0,"Times New Roman");
        SelectObject(dc,font);SetTextColor(dc,INK);SetBkMode(dc,TRANSPARENT);SetTextAlign(dc,TA_LEFT|TA_BASELINE);
        SIZE sz={0};GetTextExtentPoint32A(dc,m->text,chars,&sz);
        POINT at=placed(i,3,x*4,y*4,origin);
        int inset=min(sz.cx+12,max(0,(end-x)*4-24));
        /* TA_BASELINE puts the text on the shaft before the independent offsets. */
        at.x+=inset-sz.cx-12;
        TextOutA(dc,at.x,at.y,m->text,chars);
        SetRect(&bounds[i],at.x,at.y-ht,at.x+sz.cx,at.y+ht/5);
        LPtoDP(dc,(POINT *)&bounds[i],2);
        p[3]=(POINT){at.x+sz.cx/2,at.y-ht/3};
        bases[i][3].x+=inset-sz.cx/2-12;
        p[1].x+=inset;bases[i][1].x+=inset;
        bases[i][4]=bases[i][1];
        for(int j=1;j<=2;j++){p[j].x+=m->delta[4].x;p[j].y+=m->delta[4].y;}
        p[4]=p[0]=(POINT){(p[1].x+p[2].x)/2,(p[1].y+p[2].y)/2};
        axis=(Axis){p[1],p[2].x-p[1].x,p[2].y-p[1].y};
        len=axis.length=axisLength(axis.dx,axis.dy);
    }else if(*m->text){
        int ax=magnitude(axis.dx),ay=magnitude(axis.dy);
        int t=MulDiv(min(ax,ay),1000,max(1,max(ax,ay)));
        int angle=MulDiv(t,450+MulDiv(156,1000-t,1000),1000);
        if(ay>ax)angle=900-angle;
        if((axis.dy>0)!=(axis.dx<0))angle=-angle;
        int ht=MulDiv(54,scale,100);
        font=CreateFontA(-ht,0,angle,angle,400,TRUE,0,0,DEFAULT_CHARSET,0,0,0,0,"Times New Roman");
        SelectObject(dc,font);SetTextColor(dc,INK);SetBkMode(dc,TRANSPARENT);SetTextAlign(dc,TA_CENTER|TA_BASELINE);
        SIZE size;int chars=lstrlenA(m->text);GetTextExtentPoint32A(dc,m->text,chars,&size);
        int fits=size.cx+48<len;
        int trill=q.pattern==TRILL_LINE&&m->kind==LIN&&
            (!lstrcmpiA(m->text,"tr")||!lstrcmpiA(m->text,"tr."));
        int labelPos=trill?size.cx/2:len/2;
        POINT at=along(&axis,labelPos,fits?ht/3:-ht/2);
        TextOutA(dc,at.x,at.y,m->text,chars);
        if(trill&&fits)prefix=size.cx+10;
        else if(fits)blank=size.cx/2+10;
        int w=(MulDiv(size.cx,ax,len)+MulDiv(ht,ay,len))/2+4;
        int h=(MulDiv(size.cx,ay,len)+MulDiv(ht,ax,len))/2+4;
        POINT center=along(&axis,labelPos,fits?0:-ht*5/6);
        SetRect(&bounds[i],center.x-w,center.y-h,center.x+w,center.y+h);
        LPtoDP(dc,(POINT *)&bounds[i],2);
    }
    if(q.pattern!=DASHED)for(int j=0;j<2;j++){
        int hook=j?q.endHook:q.startHook;
        if(hook){
            POINT segment[]={p[j+1],along(&axis,j?len:0,hook)};
            Polyline(dc,segment,2);
        }
    }
    for(int j=0;j<(blank?2:1);j++){
        int lo=j?len/2+blank:prefix,hi=blank&&!j?len/2-blank:len;
        if(q.pattern==DASHED){
            int width=max(2,MulDiv(4,scale,100));
            if(!vectorMode&&!printingScore)width=max(width,MulDiv(40,sliceSpace(),zoom*staffSpace(a)));
            dashedRun(&axis,lo,hi,j?0:q.startHook,hi==len?q.endHook:0,q,m->lineFlags,width);
        }else if(q.pattern==TRILL_LINE)trillRun(&axis,lo,hi,scale);
        else if(q.pattern==WAVY){
            static const int wave[]={0,4,7,8,7,4,0,-4,-7,-8,-7,-4};
            int cycles=max(1,MulDiv(hi-lo,100,40*scale));
            int steps=min(24000,cycles*12);
            MoveToEx(dc,p[1].x,p[1].y,NULL);
            for(int k=0;k<=steps;k++){
                POINT v=along(&axis,lo+MulDiv(hi-lo,k,steps),MulDiv(wave[k%12],scale,100));
                if(k)LineTo(dc,v.x,v.y);else MoveToEx(dc,v.x,v.y,NULL);
            }
        }else{
            int dash=q.pattern==SOLID?len:q.pattern==DOTTED?6:q.dash;
            for(int d=lo;d<hi;d+=dash+q.gap){
                POINT seg[]={along(&axis,d,0),along(&axis,min(hi,d+dash),0)};
                if(q.pattern==DOTTED)Ellipse(dc,seg[0].x-2,seg[0].y-2,seg[0].x+3,seg[0].y+3);
                else Polyline(dc,seg,2);
            }
        }
    }
    hookTips[i][0]=along(&axis,0,q.startHook);
    hookTips[i][1]=along(&axis,len,q.endHook);
    LPtoDP(dc,hookTips[i],2);
    LPtoDP(dc,p,ottava(m)?5:3);RestoreDC(dc,state);DeleteObject(pen);if(font)DeleteObject(font);
    for(int k=0;k<=40;k++)trace[i][k]=(POINT){blend(p[1].x,p[2].x,25*k),blend(p[1].y,p[2].y,25*k)};
    markVisible[i]=1;
}

