/* See docs/BEAM_PLACEMENT.md. Candidate centers use twentieths of an sp. */
static int beamPercent=100;
static int bx,run,rise,base,midY;
static int magnitude(int v){return v<0?-v:v;}
static int nearPitch(Event *e,int up){
    int p=e->p[0];
    for(int i=1;i<e->n;i++)p=up?max(p,e->p[i]):min(p,e->p[i]);
    return p;
}
static int slopeAt(int x){return MulDiv(x-bx,rise,run);}
static int snapPenalty(int y,int direction){
    if(magnitude(y)>40+style.beam)return 0;
    int offset=(y+210)%20-10;
    if(offset&&magnitude(offset)!=style.beam)return 1000000;
    return direction*offset>0?80:0;
}
static void positionBeam(int a,int t,int y,int mid){
    Event *notes=s.notes[a];
    beamPercent=notes[t].cue?cuePercent:100;
    int shift=beamUp?advance(0xe0a4)-1-advance(0xe0a4)/2:-advance(0xe0a4)/2;
    bx=staffX(a,t)+shift;run=max(1,staffX(a,beamLast)+shift-bx);midY=y;
    int first=nearPitch(notes+t,beamUp),last=nearPitch(notes+beamLast,beamUp);
    int dir=(first>last)-(first<last),target=min(20,min(run/2,5*magnitude(first-last)));
    int sign=beamUp?-1:1;
    for(int i=t;i<=beamLast;i+=notes[i].dur){
        int p=nearPitch(notes+i,beamUp);
        if(beamUp?p>max(first,last):p<min(first,last))dir=0;

    }
    if(!dir)target=0;
    int best=2147483647;
    for(int r=0;r<=(dir?min(20,run/2):0);r+=5){
        int required=-1000;
        for(int i=t;i<=beamLast;i+=notes[i].dur){
            int p=nearPitch(notes+i,beamUp),level=0;
            for(int d=written(notes+i);d<WHOLE/4;d*=2)level++;
            int h=(mid-p)*10;
            int minimum=MulDiv(max(2*style.stem-style.beam-10,30+style.beam+(level-1)*2*(style.beam+penStyle.gap)),beamPercent,100);
            int need=sign*h+minimum;
            if(sign*h<=-60)need=max(need,-style.beam);
            required=max(required,need-sign*MulDiv(staffX(a,i)+shift-bx,r*dir,run));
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
static int projected(int width,int span,int delta){
    /* Vertical projection of normal thickness at the current slope. */
    int ratio=MulDiv(magnitude(delta),512,max(1,span));
    int n=512*512+ratio*ratio,root=0;
    for(int bit=16384;bit;bit>>=1)if((root+bit)*(root+bit)<=n)root+=bit;
    return MulDiv(width,root,512);
}
static int beamThickness(int span,int delta){return projected(style.beam,span,delta);}
static int beamStep(void){return max(1,MulDiv(projected(style.beam+penStyle.gap,2*run,rise),beamPercent,100));}
static void beamStrip(int left,int right,int level){
    int thick=max(1,MulDiv(beamThickness(2*run,rise),beamPercent,100));
    int dy=(beamUp?1:-1)*level*beamStep();
    int l=midY+MulDiv(base+slopeAt(left)-thick,1,2)+dy;
    int r=midY+MulDiv(base+slopeAt(right)-thick,1,2)+dy;
    POINT p[]={{left,l},{right,r},{right,r+thick},{left,l+thick}};
    HGDIOBJ brush=SelectObject(dc,GetStockObject(BLACK_BRUSH));
    HGDIOBJ pen=SelectObject(dc,GetStockObject(NULL_PEN));
    Polygon(dc,p,4);SelectObject(dc,pen);SelectObject(dc,brush);
}
