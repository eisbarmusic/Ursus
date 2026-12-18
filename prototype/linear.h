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
static void drawLinear(int i,int x,int end,int origin){
    Mark *m=marks+i;int a=m->a;
    Event *l=&s.notes[a][m->t],*r=&s.notes[a][m->end];
    int y=m->side*50,z=y;
    if(m->kind==ARP){
        if(!l->n)return;
        x+=m->side*(arpInset(l)+extraSignSpace(a,m->t));end=x;
        y=(pitchCenter(a,m->t)-nearPitch(l,1))*5-8;
        z=(pitchCenter(a,m->t)-nearPitch(l,0))*5+8;
    }else if(m->kind!=LIN){
        if(m->code>0&&m->code<524288){
            y=(m->code/1024-256)*5;z=(m->code%1024-256)*5;
        }else{
            if(l->n)y=(pitchCenter(a,m->t)-nearPitch(l,m->side<0))*5;
            if(r->n)z=(pitchCenter(a,m->end)-nearPitch(r,m->side<0))*5;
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
    LineStyle q=m->line;
    HPEN pen=CreatePen(PS_SOLID,max(2,MulDiv(4,scale,100)),INK);
    SelectObject(dc,pen);SelectObject(dc,GetStockObject(BLACK_BRUSH));
    for(int j=0;j<2;j++){
        int hook=j?q.endHook:q.startHook;
        if(hook){
            POINT segment[]={p[j+1],along(&axis,j?len:0,hook)};
            Polyline(dc,segment,2);
        }
    }
    int blank=0;HFONT font=NULL;
    if(*m->text){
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
        POINT at=along(&axis,len/2,fits?ht/3:-ht/2);
        TextOutA(dc,at.x,at.y,m->text,chars);
        if(fits)blank=size.cx/2+10;
        int w=(MulDiv(size.cx,ax,len)+MulDiv(ht,ay,len))/2+4;
        int h=(MulDiv(size.cx,ay,len)+MulDiv(ht,ax,len))/2+4;
        POINT center=along(&axis,len/2,fits?0:-ht*5/6);
        SetRect(&bounds[i],center.x-w,center.y-h,center.x+w,center.y+h);
        LPtoDP(dc,(POINT *)&bounds[i],2);
    }
    for(int j=0;j<(blank?2:1);j++){
        int lo=j?len/2+blank:0,hi=blank&&!j?len/2-blank:len;
        if(q.pattern==WAVY){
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
    LPtoDP(dc,p,3);RestoreDC(dc,state);DeleteObject(pen);if(font)DeleteObject(font);
    for(int k=0;k<=40;k++)trace[i][k]=(POINT){blend(p[1].x,p[2].x,25*k),blend(p[1].y,p[2].y,25*k)};
    markVisible[i]=1;
}

