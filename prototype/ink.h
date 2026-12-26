/* Clip the selected ink, so even overlapping tapes leave unrelated ink intact.
   Rectangles are in device coordinates, shared by native printing and export. */
typedef struct {RECT rect;unsigned targets;int id;} TapeBox;
static TapeBox tapes[MAXMARK];
static int tapeCount,clipSerial;
static int shadows(void){return showHidden&&!vectorMode&&!printingScore;}
enum { INK_HEAD,INK_STEM,INK_FLAG,INK_DOTS,INK_LEDGER,INK_TREM };
static int partHidden(const Event *e,int part){
    unsigned v=(e->partVisibility>>(2*part))&3;
    return v?v==1:e->hidden;
}
static int visiblePart(const Event *e,int part){
    ghost=partHidden(e,part);return !ghost||shadows();
}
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
typedef struct {int saved,depth,measure;} InkClip;
/* High nibble identifies an ink family. An onset uses 6 bits for the
   staff, 15 for time and 6 for the member. Marks have their own IDs. */
static unsigned objectKey(unsigned kind,int a,int t,int part){
    unsigned n=1;while(kind>1){kind>>=1;n++;}
    return (n<<28)|((unsigned)a<<21)|((unsigned)t<<6)|part;
}
static unsigned componentKey(StaffRef ref){
    int k=ref.kind==SC_BAR||ref.kind==SC_SYSTEM?MASK_BAR:ref.kind>=SC_LINES?MASK_STAFF:MASK_SIGNATURE;
    return objectKey(k,ref.a,ref.at,ref.kind==SC_KEY?ref.part:ref.kind==SC_TIME?16+ref.part:32+ref.kind);
}
static unsigned markKeyId(const Mark *m){
    return objectKey(markMask(m->kind),0,0,0)|0x8000000u|m->inkId;
}
static int covers(const Mark *m,unsigned key){
    if(!key||m->hidden)return 0;
    int match=!!(m->targets&(1u<<((key>>28)-1)));
    for(int i=0;i<64&&m->exceptions[i];i++)if(m->exceptions[i]==key)return !match;
    return match;
}
static RECT measuredInk;
static int measuringInk,measureMark,trackingBounds;
static void collectBounds(void){
    RECT r;
    if(GetBoundsRect(dc,&r,DCB_RESET)==DCB_SET){
        LPtoDP(dc,(POINT *)&r,2);UnionRect(&measuredInk,&measuredInk,&r);
    }
}
static int measureKey(unsigned key);
static InkClip clipInk(unsigned key,int exempt){
    InkClip clip={0};
    if(measuringInk&&measureKey(key)){trackingBounds=clip.measure=1;SetBoundsRect(dc,NULL,DCB_ENABLE|DCB_RESET);}
    if(exempt||!tapeCount)return clip;
    for(int i=0;i<tapeCount;i++)if(covers(marks+tapes[i].id,key)){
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
    if(clip.measure){
        collectBounds();trackingBounds=0;SetBoundsRect(dc,NULL,DCB_DISABLE);
    }
    if(clip.saved)RestoreDC(dc,clip.saved);
    while(clip.depth-->0)emit(vectorMode==OUT_SVG?"</g>\n":vectorMode==OUT_PDF?"Q\n":"grestore\n");
}
#define WITH_INK(key,skip) for(InkClip scope=clipInk(key,skip);scope.depth>=0;endClip(scope),scope.depth=-1)
