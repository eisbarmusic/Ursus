/* Physical staff space in micrometres. The plate uses the house reference. */
static const int rastral[]={2300,1975,1850,1750,1625,1500,1375,1200,925};
static struct {
    int reference,plate,normalGap,tightGap,stem,beam,brace,hook,small,zoom,french;
} style={1750,900,4,3,35,5,11,2,75,10};
/* The default applies only to rows without a rastral override. */
static int specSpace(const SystemSpec *spec){
    int size=0;
    for(int i=0;i<spec->count;i++){
        int u=spec->ras[i]?spec->ras[i]:style.reference;
        size=max(size,u);
    }
    return size?size:style.reference;
}
static int sliceSpace(void){return specSpace(&cfg);}
static int layerGap=2,braceGap=1,subGap=10,labelGap=10,bracketGap=0;
static int staffSpace(int a){if(merged(a))a--;return cfg.ras[a]?cfg.ras[a]:style.reference;}
static int scaled(int a,int v){return MulDiv(v,staffSpace(a),sliceSpace());}
static int local(int a,int v){return MulDiv(v,sliceSpace(),staffSpace(a));}
static struct {int gap,snap,tip,belly,lift,tieInset,tieOffset,tieLift,tieStemGap;} penStyle;
static int incomingGap=50,outgoingGap=75; /* hundredths of local sp */
static int gracePercent=65,cuePercent=75,graceGap=10;
static int beamRestGap=4,tapeWidth=30,tapeHeight=15,defaultDash=75,defaultSpace=40,ottDash=100,ottSpace=50;
static int ledgerExtension=3,ledgerPercent=120;
static int graceBeamPercent=65,cueBeamPercent=75;
static int evenTuplets=1,grid=10,guides=1,referenceIndex=3;
static int runBalance=67,crossGap=6,interlockSigns=1;
static WCHAR textFamily[LF_FACESIZE]=L"Times New Roman";
static int textSize=10,tempoSize=12,expressionSize=10;
static int snapUnit(int v,int step){return step?MulDiv(v,1,step)*step:v;}
/* Snap the edited offset, never an untouched coordinate or a loaded score. */
static int gridMove(int origin,int delta){
    return delta?snapUnit(origin+delta,grid):origin;
}
static int gridArrow(int origin,int dir,int fallback){
    if(!grid)return origin+dir*fallback;
    int next=snapUnit(origin,grid);
    return (next-origin)*dir>0?next:next+dir*grid;
}
static int gridFloor(int n){return grid?n-((n%grid+grid)%grid):n;}
enum {HS_CHECK=-1,HS_RAS=-2,HS_INT=0,HS_SP=1,HS_FINE=2};
typedef struct {
    int page;const WCHAR *key,*label;int kind,minVal,maxVal,initial,*live;
} StyleField;
static const StyleField fields[]={
 {0,L"ReferenceRastral",L"Default rastral",HS_RAS,0,8,3,&referenceIndex},
 {0,L"PlateWidth",L"Default plate width",HS_SP,300,5000,900,&style.plate},
 {0,L"ChangeClefPercent",L"Change clef size",HS_INT,50,100,75,&style.small},
 {0,L"BraceWidth",L"Brace width",HS_SP,6,25,14,&style.brace},
 {7,L"BracketOverlap",L"Bracket overlap",HS_SP,0,10,7,&style.hook},
 {1,L"AccidentalGap",L"Normal accidental gap",HS_SP,1,15,4,&style.normalGap},
 {1,L"MinimumAccidentalGap",L"Minimum gap",HS_SP,0,15,3,&style.tightGap},
 {1,L"EvenTuplets",L"Space inner tuplet notes evenly",HS_CHECK,0,1,1,&evenTuplets},
 {2,L"StemLength",L"Stem length",HS_SP,20,70,35,&style.stem},
 {2,L"BeamThickness",L"Beam thickness",HS_SP,2,7,5,&style.beam},
 {2,L"BeamGap",L"Gap between beams",HS_SP,1,10,3,&penStyle.gap},
 {2,L"FrenchBeaming",L"French beaming",HS_CHECK,0,1,1,&style.french},
 {2,L"BeamSnap",L"Snap beams to staff lines when grid is off",HS_CHECK,0,1,1,&penStyle.snap},
 {3,L"SlurEndThickness",L"Tip thickness",HS_FINE,1,99,3,&penStyle.tip},
 {3,L"SlurCenterThickness",L"Center thickness",HS_FINE,1,99,30,&penStyle.belly},
 {3,L"SlurLift",L"Slur lift",HS_SP,1,60,15,&penStyle.lift},
 {4,L"TieInset",L"Horizontal inset",HS_SP,0,9,3,&penStyle.tieInset},
 {4,L"TieOffset",L"Vertical offset",HS_SP,0,25,4,&penStyle.tieOffset},
 {4,L"TieLift",L"Tie lift",HS_SP,1,30,7,&penStyle.tieLift},
 {4,L"TieStemGap",L"Tie stem gap",HS_SP,0,20,5,&penStyle.tieStemGap},
 {5,L"GracePercent",L"Grace note size",HS_INT,40,100,65,&gracePercent},
 {5,L"CuePercent",L"Cue size",HS_INT,40,100,75,&cuePercent},
 {5,L"GraceToNoteGap",L"Grace to note gap",HS_SP,0,50,10,&graceGap},
 {1,L"IncomingGap",L"After staff head",HS_FINE,0,500,50,&incomingGap},
 {1,L"OutgoingGap",L"Before right edge",HS_FINE,0,500,75,&outgoingGap},
 {6,L"TextSize",L"Text size",HS_INT,1,500,10,&textSize},
 {6,L"TempoSize",L"Tempo size",HS_INT,1,500,12,&tempoSize},
 {6,L"ExpressionSize",L"Expression size",HS_INT,1,500,10,&expressionSize},
 {7,L"BracketGap",L"Bracket extra gap",HS_SP,0,100,0,&bracketGap},
 {7,L"BracketLayerGap",L"Outer layer gap",HS_SP,0,100,2,&layerGap},
 {7,L"SubbracketGap",L"Subbracket gap",HS_SP,0,100,10,&subGap},
 {7,L"BraceGap",L"Brace gap",HS_SP,0,100,1,&braceGap},
 {0,L"StaffLabelGap",L"Staff label gap",HS_SP,0,200,10,&labelGap},
 {1,L"ShortRunBalance",L"Short-note balance",HS_INT,0,100,67,&runBalance},
 {1,L"VoiceCrossingOffset",L"Voice crossing offset",HS_SP,0,13,6,&crossGap},
 {1,L"InterlockAccidentals",L"Let accidentals share clear columns",HS_CHECK,0,1,1,&interlockSigns},
 {0,L"LedgerExtension",L"Ledger protrusion",HS_SP,0,10,3,&ledgerExtension},
 {0,L"LedgerThicknessPercent",L"Ledger thickness",HS_INT,50,300,120,&ledgerPercent},
 {5,L"GraceBeamPercent",L"Grace beam thickness",HS_INT,10,100,65,&graceBeamPercent},
 {5,L"CueBeamPercent",L"Cue beam thickness",HS_INT,10,100,75,&cueBeamPercent},
 {2,L"BeamRestGap",L"Minimum rest clearance",HS_SP,0,50,4,&beamRestGap},
 {8,L"LineDash",L"Line dash",HS_FINE,5,2000,75,&defaultDash},
 {8,L"LineSpace",L"Line gap",HS_FINE,5,2000,40,&defaultSpace},
 {8,L"OttavaDash",L"Ottava dash",HS_FINE,5,2000,100,&ottDash},
 {8,L"OttavaSpace",L"Ottava gap",HS_FINE,5,2000,50,&ottSpace},
 {8,L"TapeWidth",L"Tape width",HS_SP,1,5000,30,&tapeWidth},
 {8,L"TapeHeight",L"Tape height",HS_SP,1,5000,15,&tapeHeight}
};
#define FIELD_COUNT ((int)(sizeof fields/sizeof fields[0]))
typedef struct {int v[FIELD_COUNT];WCHAR family[LF_FACESIZE];} StyleValues;
static int activeModified,styleAttached;
static WCHAR activeStylePath[MAX_PATH],missingStyle[MAX_PATH];
static void styleValues(StyleValues *v,int defaults){
    for(int i=0;i<FIELD_COUNT;i++)v->v[i]=defaults?fields[i].initial:*fields[i].live;
    lstrcpynW(v->family,defaults?L"Times New Roman":textFamily,LF_FACESIZE);
}
static int badPair(const StyleValues *v){
    if(v->v[6]>v->v[5])return 6;
    if(v->v[13]>v->v[14])return 13;
    return -1;
}
static void installStyle(const StyleValues *v,const WCHAR *path){
    for(int i=0;i<FIELD_COUNT;i++)*fields[i].live=v->v[i];
    lstrcpynW(textFamily,v->family,LF_FACESIZE);
    style.reference=rastral[referenceIndex];
    activeModified=0;styleAttached=1;
    missingStyle[0]=0;lstrcpynW(activeStylePath,path,MAX_PATH);
}
static void fieldString(int i,int n,WCHAR *out){
    if(fields[i].kind==HS_FINE)wsprintfW(out,L"%d.%02d",n/100,n%100);
    else if(fields[i].kind==HS_SP)wsprintfW(out,L"%d.%d",n/10,n%10);
    else wsprintfW(out,L"%d",n);
}
static int fieldNumber(int i,const WCHAR *p,int *out){
    const StyleField *f=fields+i;
    int n=0,places=max(0,f->kind),digits=0;
    while(*p==' ')p++;
    while(*p>='0'&&*p<='9'){
        if(n>5000)return 0;
        n=n*10+*p++-'0';digits++;
    }
    if(places&&(*p=='.'||*p==',')){
        p++;
        while(*p>='0'&&*p<='9'){
            if(places){n=n*10+*p-'0';places--;}
            else if(*p!='0')return 0;
            digits++;p++;
        }
    }
    while(places-->0)n*=10;
    while(*p==' ')p++;
    if(*p||!digits||n<f->minVal||n>f->maxVal)return 0;
    *out=n;return 1;
}
/* A partial file inherits factory settings, never the preceding style. */
static int readStyleFile(const WCHAR *path,StyleValues *v,int *bad){
    WCHAR buf[64];int found=0;
    *bad=-1;styleValues(v,1);
    for(int i=0;i<FIELD_COUNT;i++){
        DWORD len=GetPrivateProfileStringW(L"Engraving",fields[i].key,L"\x1",buf,64,path);
        if(buf[0]==1)continue;
        if(len>=63||!fieldNumber(i,buf,v->v+i)){*bad=i;return 0;}
        found++;
    }
    *bad=badPair(v);
    DWORD len=GetPrivateProfileStringW(L"Engraving",L"TextFont",L"\x1",buf,64,path);
    if(buf[0]!=1){if(!len||len>=LF_FACESIZE)return 0;lstrcpyW(v->family,buf);found++;}
    return found&&*bad<0;
}
/* Write a complete Unicode INI beside the destination before replacing it. */
static int writeStyleFile(const WCHAR *path,const StyleValues *v){
    WCHAR dir[MAX_PATH],tmp[MAX_PATH],val[32];
    int n=lstrlenW(path);
    if(n>=MAX_PATH||badPair(v)>=0)return 0;
    while(n&&path[n-1]!='\\')n--;
    if(!n||n>MAX_PATH-15)return 0;
    lstrcpynW(dir,path,n+1);
    if(!GetTempFileNameW(dir,L"uhs",0,tmp))return 0;
    HANDLE file=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    int ok=file!=INVALID_HANDLE_VALUE;
    if(ok){
        static WCHAR data[2048];lstrcpyW(data,L"\xfeff[Engraving]\r\n");int pos=lstrlenW(data);
        for(int i=0;i<FIELD_COUNT;i++){
            fieldString(i,v->v[i],val);
            pos+=wsprintfW(data+pos,L"%s=%s\r\n",fields[i].key,val);
        }
        pos+=wsprintfW(data+pos,L"TextFont=%s\r\n",v->family);
        DWORD done;
        ok=WriteFile(file,data,pos*sizeof(WCHAR),&done,NULL)&&done==(DWORD)(pos*sizeof(WCHAR))&&FlushFileBuffers(file);
        CloseHandle(file);
    }
    if(ok)ok=MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(tmp);
    return ok;
}
static void settings(void){
    WCHAR path[MAX_PATH];int n=GetModuleFileNameW(NULL,path,MAX_PATH),bad;
    StyleValues v;styleValues(&v,1);installStyle(&v,L"");styleAttached=0;
    if(!n||n>=MAX_PATH)return;
    while(n&&path[n-1]!='\\')n--;
    if(n>MAX_PATH-20)return;
    lstrcpyW(path+n,L"Ursus.ini");
    int z=GetPrivateProfileIntW(L"View",L"ZoomPercent",100,path);
    if(z>=80&&z<=200)style.zoom=(z+5)/10;
    lstrcpyW(path+n,L"HouseStyle.ini");
    if(readStyleFile(path,&v,&bad)){installStyle(&v,path);styleAttached=0;}
    else if(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES)
        MessageBoxW(NULL,L"Could not read HouseStyle.ini. Using built-in settings.",L"Ursus",MB_ICONWARNING);
}



