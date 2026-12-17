/* Record the same GDI paths as the score renderer, including font outlines.
   Vector device units are hundredths of one reference space. */
enum {OUT_PDF=1,OUT_SVG,OUT_EPS};
static int printingScore;
static int vectorMode,vectorError,buffered,byteCount,pdfOffset[6],streamStart;
static HANDLE vectorFile;
static char outputBuffer[32768];
static void flushOutput(void){
    DWORD n=0;
    if(buffered&&(!WriteFile(vectorFile,outputBuffer,buffered,&n,NULL)||n!=buffered))vectorError=1;
    buffered=0;
}
static void emit(const char *s1){
    int len=lstrlenA(s1);
    if(buffered+len>sizeof outputBuffer)flushOutput();
    if(len>sizeof outputBuffer){vectorError=1;return;}
    CopyMemory(outputBuffer+buffered,s1,len);buffered+=len;byteCount+=len;
}
static void pdfObject(int i){
    char line[64];pdfOffset[i]=byteCount;wsprintfA(line,"%d 0 obj\n",i);emit(line);
}
static void startVector(int type,int width,int height){
    vectorMode=type;vectorError=buffered=byteCount=0;
    char b[512],w[32],h[32],scale[32];
    int x=MulDiv(width,7200,254),y=MulDiv(height,7200,254);
    wsprintfA(w,"%d.%03d",x/1000,x%1000);wsprintfA(h,"%d.%03d",y/1000,y%1000);
    wsprintfA(scale,"0.%06d",MulDiv(style.reference,7200,254));
    if(type==OUT_SVG){
        char mmw[24],mmh[24];mmString(mmw,width);mmString(mmh,height);
        wsprintfA(b,"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%smm\" height=\"%smm\" viewBox=\"0 0 %d %d\">\n",
            mmw,mmh,MulDiv(width,1000,style.reference),MulDiv(height,1000,style.reference));emit(b);
    }else if(type==OUT_EPS){
        emit("%!PS-Adobe-3.0 EPSF-3.0\n%%BoundingBox: ");
        wsprintfA(b,"0 0 %d %d\n",(x+999)/1000,(y+999)/1000);emit(b);
        emit("%%HiResBoundingBox: ");wsprintfA(b,"0 0 %s %s\n",w,h);emit(b);
        emit("%%EndComments\ngsave\n/m {moveto} bind def /l {lineto} bind def /c {curveto} bind def /h {closepath} bind def\n");
        wsprintfA(b,"0 %s translate %s -%s scale 1 setlinejoin 1 setlinecap\n",h,scale,scale);emit(b);
    }else{
        emit("%PDF-1.4\n");pdfObject(1);emit("<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
        pdfObject(2);emit("<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n");pdfObject(3);
        wsprintfA(b,"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %s %s] /Resources << >> /Contents 4 0 R >>\nendobj\n",w,h);emit(b);
        pdfObject(4);emit("<< /Length 5 0 R >>\nstream\n");streamStart=byteCount;
        wsprintfA(b,"q %s 0 0 -%s 0 %s cm 1 j 1 J\n",scale,scale,h);emit(b);
    }
}
static void finishVector(void){
    if(vectorMode==OUT_SVG)emit("</svg>\n");
    else if(vectorMode==OUT_EPS)emit("grestore\n%%EOF\n");
    else{
        char b[160];emit("Q\n");int len=byteCount-streamStart;
        emit("endstream\nendobj\n");pdfObject(5);wsprintfA(b,"%d\nendobj\n",len);emit(b);
        int xref=byteCount;emit("xref\n0 6\n0000000000 65535 f \n");
        for(int i=1;i<=5;i++){wsprintfA(b,"%010d 00000 n \n",pdfOffset[i]);emit(b);}
        wsprintfA(b,"trailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n%d\n",xref);emit(b);emit("%%EOF\n");
    }
    flushOutput();vectorMode=0;
}
static void beginGeometry(int width){
    char b[160];int svg=vectorMode==OUT_SVG,eps=vectorMode==OUT_EPS;
    if(svg){
        if(width>0){wsprintfA(b,"<path fill=\"none\" stroke=\"black\" stroke-width=\"%d\" stroke-linejoin=\"round\" stroke-linecap=\"round\" d=\"",width);emit(b);}
        else if(width<0)emit("<path fill-rule=\"nonzero\" d=\"");
        else emit("<path fill-rule=\"evenodd\" d=\"");
    }else if(width>0){wsprintfA(b,"%d %s\n",width,eps?"setlinewidth":"w");emit(b);}
 }
static void appendGeometry(POINT *p,BYTE *types,int count,int closeShape){
    char b[160];int svg=vectorMode==OUT_SVG;
    for(int i=0;i<count;i++){
        int op=types?types[i]&~PT_CLOSEFIGURE:i?PT_LINETO:PT_MOVETO;
        if(op==PT_BEZIERTO&&i+2<count){
            wsprintfA(b,"%s%d %d %d %d %d %d%s ",svg?"C":"",p[i].x,p[i].y,p[i+1].x,p[i+1].y,p[i+2].x,p[i+2].y,svg?"":" c");
            i+=2;
        }else wsprintfA(b,"%s%d %d%s ",svg?(op==PT_MOVETO?"M":"L"):"",p[i].x,p[i].y,svg?"":op==PT_MOVETO?" m":" l");
        emit(b);if(types&&(types[i]&PT_CLOSEFIGURE))emit(svg?"Z ":"h ");
        if(i%16==15)emit("\n");
    }
    if(!types&&closeShape)emit(svg?"Z ":"h ");
}
static void endGeometry(int width){
    int svg=vectorMode==OUT_SVG,eps=vectorMode==OUT_EPS;
    if(svg)emit("\"/>\n");
    else if(width>0)emit(eps?"stroke\n":"S\n");
    else if(width<0)emit(eps?"fill\n":"f\n");
    else emit(eps?"eofill\n":"f*\n");
}
static void geometry(POINT *p,BYTE *types,int count,int width){
    beginGeometry(width);appendGeometry(p,types,count,width<=0);endGeometry(width);
}
/* Use winding fill for font contours. Even-odd fill punches holes
   where strokes of a single glyph overlap (e.g. Vivace's sharp). */
enum { GLYPH_FILL=-1 };
/* Hundredths of a vector unit (1/10000 reference sp). Keep the
   fractional part through the shared SVG, EPS and PDF path writer. */
static void fineNumber(int value){
    char b[40];int v=value<0?-value:value;
    wsprintfA(b,"%s%d.%02d ",value<0?"-":"",v/100,v%100);emit(b);
}
static void fineGeometry(POINT *p,BYTE *types,int count){
    int svg=vectorMode==OUT_SVG;
    beginGeometry(GLYPH_FILL);
    for(int i=0;i<count;i++){
        int op=types?types[i]&~PT_CLOSEFIGURE:i?PT_LINETO:PT_MOVETO;
        int last=op==PT_BEZIERTO?i+2:i;
        if(last>=count){vectorError=1;break;}
        if(svg)emit(op==PT_BEZIERTO?"C":op==PT_MOVETO?"M":"L");
        for(int j=i;j<=last;j++){fineNumber(p[j].x);fineNumber(p[j].y);}
        if(!svg)emit(op==PT_BEZIERTO?"c ":op==PT_MOVETO?"m ":"l ");
        i=last;
        if(types&&(types[i]&PT_CLOSEFIGURE))emit(svg?"Z ":"h ");
        if(!(i%12))emit("\n");
    }
    if(!types)emit(svg?"Z ":"h ");
    endGeometry(GLYPH_FILL);
}
static BOOL endOutline(HDC d,BOOL ok,int fillMode){
    static BYTE types[65536];static POINT pts[65536];
    if(!EndPath(d)||!ok){vectorError=1;AbortPath(d);return FALSE;}
    int state=SaveDC(d);SetMapMode(d,MM_TEXT);SetViewportOrgEx(d,0,0,NULL);
    int n=GetPath(d,pts,types,65536);
    RestoreDC(d,state);AbortPath(d);
    if(n<0)vectorError=1;else if(n)geometry(pts,types,n,fillMode);
    return n>=0;
}
static int strokeWidth(HDC d){
    LOGPEN pen={0};GetObjectA(GetCurrentObject(d,OBJ_PEN),sizeof pen,&pen);
    POINT q[2]={{0,0},{pen.lopnWidth.x,0}};LPtoDP(d,q,2);
    return max(1,q[1].x-q[0].x);
}
static BOOL vectorPoints(HDC d,const POINT *q,int n,int stroke){
    static POINT pts[512];
    if(n>512){vectorError=1;return FALSE;}
    CopyMemory(pts,q,n*sizeof(POINT));LPtoDP(d,pts,n);
    geometry(pts,NULL,n,stroke?strokeWidth(d):0);return TRUE;
}
static BOOL vectorLineTo(HDC d,int x,int y){
    POINT q[2]={{0,0},{x,y}};GetCurrentPositionEx(d,q);MoveToEx(d,x,y,NULL);
    return vectorPoints(d,q,2,1);
}
#define TextOutW(D,X,Y,T,N) (vectorMode?(BeginPath(D),endOutline(D,TextOutW(D,X,Y,T,N),GLYPH_FILL)):TextOutW(D,X,Y,T,N))
#define TextOutA(D,X,Y,T,N) (vectorMode?(BeginPath(D),endOutline(D,TextOutA(D,X,Y,T,N),GLYPH_FILL)):TextOutA(D,X,Y,T,N))
#define Ellipse(D,X,Y,U,V) (vectorMode?(BeginPath(D),endOutline(D,Ellipse(D,X,Y,U,V),0)):Ellipse(D,X,Y,U,V))
#define Polygon(D,Q,N) (vectorMode?vectorPoints(D,Q,N,0):Polygon(D,Q,N))
#define Polyline(D,Q,N) (vectorMode?vectorPoints(D,Q,N,1):Polyline(D,Q,N))
#define LineTo(D,X,Y) (vectorMode?vectorLineTo(D,X,Y):LineTo(D,X,Y))



