/* Clip the selected ink, so even overlapping tapes leave unrelated ink intact.
   Rectangles are in device coordinates, shared by native printing and export. */
typedef struct {RECT rect;unsigned targets;int id;} TapeBox;
static TapeBox tapes[MAXMARK];
static int tapeCount,clipSerial;
static int shadows(void){return showHidden&&!vectorMode&&!printingScore;}
static int signHidden(const Event *e,int index,int parent){
    unsigned v=(e->signVisibility>>(2*index))&3;
    return v?v==1:parent;
}
static void prepareTapes(int origin,int *rows){
    tapeCount=0;if(setup)return;
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;if(m->kind!=TAPE)continue;
        int a=m->a;
        int x=4*origin+m->delta[0].x,y=4*rows[a]+m->delta[0].y;
        POINT size=tapeSize(m);RECT r={x,y,x+size.x,y+size.y};
        int st=SaveDC(dc);ScaleWindowExtEx(dc,4,1,4,1,NULL);
        LPtoDP(dc,(POINT *)&r,2);RestoreDC(dc,st);
        r.right=max(r.left+1,r.right);r.bottom=max(r.top+1,r.bottom);
        tapes[tapeCount++]=(TapeBox){r,m->hidden?0:m->targets,i};
    }
}
typedef struct {int saved,depth;} InkClip;
static InkClip clipInk(unsigned kind,int exempt){
    InkClip clip={0};if(exempt||!tapeCount)return clip;
    for(int i=0;i<tapeCount;i++)if(tapes[i].targets&kind){
        RECT r=tapes[i].rect;
        if(!vectorMode){
            if(!clip.saved)clip.saved=SaveDC(dc);
            if(!clip.saved)break;
            HRGN hole=CreateRectRgnIndirect(&r);
            if(hole){ExtSelectClipRgn(dc,hole,RGN_DIFF);DeleteObject(hole);}
        }else{
            char b[384];
            if(vectorMode==OUT_SVG){
                ++clipSerial;
                wsprintfA(b,"<defs><clipPath id=\"t%d\"><path clip-rule=\"evenodd\" d=\"M-1000000 -1000000H1000000V1000000H-1000000Z M%d %dH%dV%dH%dZ\"/></clipPath></defs><g clip-path=\"url(#t%d)\">\n",clipSerial,r.left,r.top,r.right,r.bottom,r.left,clipSerial);
            }else if(vectorMode==OUT_PDF)
                wsprintfA(b,"q -1000000 -1000000 2000000 2000000 re %d %d %d %d re W* n\n",r.left,r.top,r.right-r.left,r.bottom-r.top);
            else wsprintfA(b,"gsave newpath -1000000 -1000000 m 1000000 -1000000 l 1000000 1000000 l -1000000 1000000 l h %d %d m %d %d l %d %d l %d %d l h eoclip newpath\n",r.left,r.top,r.right,r.top,r.right,r.bottom,r.left,r.bottom);
            emit(b);clip.depth++;
        }
    }
    return clip;
}
static void endClip(InkClip clip){
    if(clip.saved)RestoreDC(dc,clip.saved);
    while(clip.depth-->0)emit(vectorMode==OUT_SVG?"</g>\n":vectorMode==OUT_PDF?"Q\n":"grestore\n");
}
#define WITH_INK(kind,skip) for(InkClip scope=clipInk(kind,skip);scope.depth>=0;endClip(scope),scope.depth=-1)
