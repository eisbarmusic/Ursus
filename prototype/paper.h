/* Physical dimensions are hundredths of a millimetre. Convert only at layout.
   The score coordinate system uses tenths of a reference space. */
#define MAX_SLICES 256
typedef struct {int width,height,left,top,right,bottom;} Paper;
typedef struct {int shift,breakBefore;} Placement;
static Paper paper={21000,29700,1800,2000,1800,2000},savedPaper;
static Placement placements[MAX_SLICES];
static int assembly,renderSlice,assemblyPage,pageCount;
static int pageOf[MAX_SLICES],nominalY[MAX_SLICES],systemHeight[MAX_SLICES];
static HWND sliceList;
static int listDirty=1;
static const Paper defaultPaper={21000,29700,1800,2000,1800,2000};
static int physical(int mm){return MulDiv(mm,100,style.reference);}
static int usableWidth(void){return physical(paper.width-paper.left-paper.right);}
static int usableHeight(void){return physical(paper.height-paper.top-paper.bottom);}
static int validPaper(Paper p){
    return p.width>=5000&&p.height>=5000&&p.width<=150000&&p.height<=150000&&
        (unsigned)p.left<=150000&&(unsigned)p.right<=150000&&(unsigned)p.top<=150000&&(unsigned)p.bottom<=150000&&
        p.width-p.left-p.right>=5000&&p.height-p.top-p.bottom>=5000;
}
typedef struct {const char *code,*label;int w,h;} PaperSize;
static const PaperSize formats[]={
    {"A0","A0",84100,118900},{"A1","A1",59400,84100},{"A2","A2",42000,59400},
    {"A3","A3",29700,42000},{"A4","A4",21000,29700},{"A5","A5",14800,21000},{"A6","A6",10500,14800},
    {"B0","ISO B0",100000,141400},{"B1","ISO B1",70700,100000},{"B2","ISO B2",50000,70700},
    {"B3","ISO B3",35300,50000},{"B4","ISO B4",25000,35300},{"B5","ISO B5",17600,25000},{"B6","ISO B6",12500,17600},
    {"LETTER","US Letter  8.5 x 11 in",21590,27940},{"LEGAL","US Legal  8.5 x 14 in",21590,35560},
    {"TABLOID","US Tabloid  11 x 17 in",27940,43180},{"LEDGER","US Ledger  17 x 11 in",43180,27940},
    {"CONCERT","Concert  9 x 12 in",22860,30480},{"OCTAVO","Choral octavo  6.75 x 10.5 in",17145,26670},
    {"SCORE","Score  10 x 13 in",25400,33020},{"PART","Part  10 x 12.5 in",25400,31750},
};
#define NFORMATS ((int)(sizeof formats/sizeof *formats))
static int mmValue(const char *p){
    int n=0;if(*p<'0'||*p>'9')return -1;
    while(*p>='0'&&*p<='9'){n=n*10+*p++-'0';if(n>1500)return -1;}
    n*=100;
    if(*p=='.'){
        p++;
        for(int j=10;j&&*p>='0'&&*p<='9';j/=10)n+=(*p++-'0')*j;
    }
    return *p&&lstrcmpiA(p,"MM")?-1:n;
}
static void mmString(char *v,int n){
    wsprintfA(v,"%d.%02d",n/100,n%100);
    int len=lstrlenA(v);if(v[len-1]=='0')v[--len]=0;if(v[len-1]=='0')v[len-2]=0;
}
static int pageAction(HWND win,const char *v);
static void pageDialog(HWND win);
static void sliceDialog(HWND win);
static void assemblyMode(HWND win,int enter);
static void assemblyStatus(char *b);

