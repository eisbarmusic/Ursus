/* SMuFL multi-segment lines. All of these glyphs are horizontal in
   the font, even the arpeggiato. Keep their original bearings. */
enum { W_TRILL, W_GLISS, W_ARP, W_PLAIN, W_PREFIX, W_COUNT };
enum { W_EM=4000, W_POINTS=1024 };
typedef struct {
    int count,step,left,right,center;
    POINT p[W_POINTS];
    BYTE types[W_POINTS];
} WaveGlyph;

/* Capture an outline once at a fixed resolution, independent of zoom,
   print resolution and the current staff transform. Do not send the
   measurement path to the vector exporter. */
static int loadWave(WaveGlyph *g,WCHAR code){
    HDC d=CreateCompatibleDC(NULL);
    if(!d)return 0;
    HFONT f=CreateFontA(-W_EM,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    if(!f){DeleteDC(d);return 0;}
    HGDIOBJ old=SelectObject(d,f);
    GlyphIndices indices=(GlyphIndices)GetProcAddress(GetModuleHandleA("gdi32.dll"),"GetGlyphIndicesW");
    WORD index=0;
    int present=!indices||(indices(d,&code,1,&index,1)==1&&index&&index!=0xffff);
    SIZE size={0};int n=0;
    SetTextAlign(d,TA_LEFT|TA_BASELINE);SetBkMode(d,TRANSPARENT);
    if(present&&GetTextExtentPoint32W(d,&code,1,&size)&&size.cx>0&&
       BeginPath(d)&&(TextOutW)(d,0,0,&code,1)&&EndPath(d))
        n=GetPath(d,g->p,g->types,W_POINTS);
    SelectObject(d,old);DeleteObject(f);DeleteDC(d);
    while(n>0&&g->types[n-1]==PT_MOVETO)n--;
    if(n<3)return 0;
    int l=g->p[0].x,r=l,t=g->p[0].y,b=t;
    for(int j=1;j<n;j++){
        l=min(l,g->p[j].x);r=max(r,g->p[j].x);
        t=min(t,g->p[j].y);b=max(b,g->p[j].y);
    }
    if(r<=l||b<=t)return 0;
    g->step=size.cx;g->left=l;g->right=r;g->center=(t+b)/2;
    return n;
}
static WaveGlyph *waveGlyph(int id){
    static const WCHAR code[W_COUNT]={0xeaa4,0xeaaf,0xeaa9,0xeab5,0xe566};
    static WaveGlyph cache[W_COUNT];
    WaveGlyph *g=cache+id;
    if(!g->count){
        int n=loadWave(g,code[id]);g->count=n?n:-1;
    }
    return g->count>0?g:NULL;
}
static int waveKind(int kind,int pattern){
    if(pattern==TRILL_LINE)return W_TRILL;
    return kind==ARP?W_ARP:kind==LIN?W_PLAIN:W_GLISS;
}
/* One em is four spaces. Count whole repeats at nominal scale. The
   two bearings belong to the outside of the complete run just once. */
static int waveCount(const WaveGlyph *g,int length,int scale){
    if(length<=0)return 0;
    int available=MulDiv(length,W_EM*100,160*scale);
    int extra=max(0,available-(g->right-g->left));
    return 1+min(2047,MulDiv(extra,1,g->step));
}
static void stampWave(Axis *axis,int lo,int hi,int scale,WaveGlyph *g,int count,int reverse){
    if(hi<=lo||count<=0)return;
    POINT ends[]={along(axis,reverse?hi:lo,0),along(axis,reverse?lo:hi,0)};
    LPtoDP(dc,ends,2);
    int dx=ends[1].x-ends[0].x,dy=ends[1].y-ends[0].y;
    if(!dx&&!dy)return;
    int span=g->right-g->left+(count-1)*g->step;
    /* Retain the native transverse dimension. Only fit along the axis.
       Project from a common origin so each join has identical rounding. */
    int em=deviceScale(160*scale,100)*(reverse?-1:1);
    int nx=MulDiv(-axis->dy,em,axis->length),ny=MulDiv(axis->dx,em,axis->length);
    static POINT p[W_POINTS];
    int state=0;
    if(vectorMode)beginGeometry(GLYPH_FILL);
    else{
        state=deviceSpace();
        SelectObject(dc,GetStockObject(ghost?LTGRAY_BRUSH:BLACK_BRUSH));
        SetPolyFillMode(dc,WINDING);BeginPath(dc);
    }
    for(int k=0;k<count;k++){
        int origin=k*g->step-g->left;
        for(int j=0;j<g->count;j++){
            int u=origin+g->p[j].x,v=g->p[j].y-g->center;
            p[j].x=ends[0].x+MulDiv(dx,u,span)+MulDiv(nx,v,W_EM);
            p[j].y=ends[0].y+MulDiv(dy,u,span)+MulDiv(ny,v,W_EM);
        }
        if(vectorMode)appendGeometry(p,g->types,g->count,1);
        else PolyDraw(dc,p,g->types,g->count);
    }
    if(vectorMode)endGeometry(GLYPH_FILL);
    else{EndPath(dc);FillPath(dc);RestoreDC(dc,state);}
}
static void waveRun(Axis *axis,int lo,int hi,int scale,int id){
    if(hi<=lo)return;
    WaveGlyph *g=waveGlyph(id);
    if(!g)g=waveGlyph(W_GLISS);
    if(!g)g=waveGlyph(W_TRILL);
    if(!g)g=waveGlyph(W_PLAIN);
    if(g){
        /* ARP handles go from top to bottom, wiggleArpeggiatoUp
           reads from the low end of the chord toward the high end. */
        stampWave(axis,lo,hi,scale,g,waveCount(g,hi-lo,scale),id==W_ARP);
        return;
    }
    /* Legacy faces without any segment glyphs still show a line. */
    static const int wave[]={0,4,7,8,7,4,0,-4,-7,-8,-7,-4};
    int cycles=max(1,MulDiv(hi-lo,100,40*scale)),steps=min(24000,cycles*12);
    POINT p=along(axis,lo,0);
    MoveToEx(dc,p.x,p.y,NULL);
    for(int k=1;k<=steps;k++){
        p=along(axis,lo+MulDiv(hi-lo,k,steps),MulDiv(wave[k%12],scale,100));
        LineTo(dc,p.x,p.y);
    }
}
/* Keep one horizontal default across the span. The larger tr sign
   on the first note needs more clearance than a repeated segment.
   The caller applies the user's offsets after computing this height. */
static int trillHeight(const Mark *m){
    int side=m->side,a=m->a,height=50;
    for(int t=m->t;t<=m->end;t++){
        Event *e=s.notes[a]+t;
        if(!e->dur||e->hidden==NEGLECT)continue;
        int edge=e->n?outerY(a,t,side<0)*side+6:restY(a,e)*side+12;
        edge=max(edge,lineTip[t]*side+3);
        int label=t==m->t&&*m->text;
        int pad=MulDiv(m->kind==STIMME?16:label?13:8,m->cue?cuePercent:100,100);
        height=max(height,edge+pad);
    }
    return side*height;
}
/* A real ornamentTrill before the extension. Leave short spans to the
   standard outside-label placement when both parts cannot fit. */
static int trillPrefix(Axis *axis,int scale,RECT *bounds){
    WaveGlyph *g=waveGlyph(W_PREFIX);
    if(!g)return 0;
    int width=MulDiv(g->right-g->left,160*scale,W_EM*100);
    int gap=max(1,MulDiv(8,scale,100)),half=MulDiv(36,scale,100);
    if(width+gap+MulDiv(40,scale,100)>axis->length)return 0;
    stampWave(axis,0,width,scale,g,1,0);
    POINT p[]={along(axis,0,-half),along(axis,width,-half),
               along(axis,0,half),along(axis,width,half)};
    LPtoDP(dc,p,4);
    SetRect(bounds,p[0].x,p[0].y,p[0].x,p[0].y);
    for(int i=1;i<4;i++){
        bounds->left=min(bounds->left,p[i].x);bounds->right=max(bounds->right,p[i].x);
        bounds->top=min(bounds->top,p[i].y);bounds->bottom=max(bounds->bottom,p[i].y);
    }
    return width+gap;
}
