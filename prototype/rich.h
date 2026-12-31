/* Use Rich Edit for editing only. Persist a bounded set of Unicode runs. */
#include <richedit.h>
static HWND editor;
static RichLabel working;
static int accepted;
enum {RT_FACE=30,RT_STYLE,RT_SIZE,RT_SCALE,RT_SCALE_APPLY,RT_TEMPLATE,RT_ALIGN};
static int initialAlignment;
static int textGroupTop=-1,textGroupBottom;
static int readTextNumber(HWND w,int id,int limit){
    WCHAR b[20];GetDlgItemTextW(w,id,b,20);int n=0,i=0;
    for(;b[i];i++){if(b[i]<L'0'||b[i]>L'9'||n>limit)return 0;n=10*n+b[i]-L'0';}
    return n>=1&&n<=limit?n:0;
}

/* Store the block alignment in the first run's unused flag bits. Older
   scores have zero here. Staff labels default to flush right. */
enum {ALIGN_AUTO,ALIGN_LEFT,ALIGN_CENTER,ALIGN_RIGHT};
static int blockAlignment(const RichLabel *q){return (q->run[0].flags>>2)&3;}
static HFONT labelFont(const TextRun *r,int h){
    return CreateFontW(-h,0,0,0,r->flags&1?700:400,!!(r->flags&2),0,0,DEFAULT_CHARSET,
        OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,r->family);
}
/* Cache the last face at a fixed em. Pair lookup never crosses a line,
   font or size boundary. Missing tables leave normal advances intact. */
static int pairAdjustment(const TextRun *r,WCHAR left,WCHAR right){
    static TextRun last;
    static KERNINGPAIR pairs[16384];
    static DWORD count;
    if(!last.twips||((last.flags^r->flags)&3)||lstrcmpW(last.family,r->family)){
        last=*r;
        count=GetKerningPairsW(dc,16384,pairs);
        if(count>16384)count=0;
    }
    for(DWORD i=0;i<count;i++)
        if(pairs[i].wFirst==left&&pairs[i].wSecond==right)return pairs[i].iKernAmount;
    return 0;
}
typedef struct {int start,end,width,above,below,baseline;} LabelRow;
typedef struct {
    LabelRow rows[256];
    int dx[256],height[RUNS],width,count;
} LabelPlan;
static int rowOrigin(int align,int width,int line){
    return align==ALIGN_RIGHT?width-line:align==ALIGN_CENTER?(width-line)/2:0;
}
/* Lay out once in sixteenths of a logical unit. Use the same advances
   for hit bounds, preview, printer and vector outlines. */
static void planLabel(const RichLabel *q,int a,LabelPlan *plan){
    ZeroMemory(plan,sizeof *plan);
    int n=lstrlenW(q->chars),state=SaveDC(dc);
    SetMapMode(dc,MM_TEXT);
    LabelRow *row=plan->rows;plan->count=1;
    for(int i=0;i<q->count;i++){
        const TextRun *r=q->run+i;
        int end=i+1<q->count?q->run[i+1].start:n;
        int h=plan->height[i]=max(1,MulDiv(r->twips,4064000,1440*(a<0?PAGE_SCALE:staffSpace(a))));
        HFONT metric=labelFont(r,1024);
        HGDIOBJ old=SelectObject(dc,metric);
        TEXTMETRICW tm={0};GetTextMetricsW(dc,&tm);
        int above=MulDiv(tm.tmAscent,h,1024),below=MulDiv(tm.tmDescent+tm.tmExternalLeading,h,1024);
        for(int j=r->start;j<end;){
            row->above=max(row->above,above);row->below=max(row->below,below);
            if(q->chars[j]=='\r'||q->chars[j]=='\n'){
                row->end=j++;
                if(q->chars[j-1]=='\r'&&q->chars[j]=='\n')j++;
                row++;plan->count++;row->start=j;
                if(j==n){row->above=above;row->below=below;}
                continue;
            }
            int start=j;
            while(j<end&&q->chars[j]!='\r'&&q->chars[j]!='\n')j++;
            int extents[256]={0},kern=0,offset=0;
            SIZE sz;
            GetTextExtentExPointW(dc,q->chars+start,j-start,0x7fffffff,NULL,extents,&sz);
            for(int k=start;k<j;k++){
                if(k+1<j)kern+=pairAdjustment(r,q->chars[k],q->chars[k+1]);
                int next=MulDiv(extents[k-start]+kern,h,1024);
                plan->dx[k]=next-offset;offset=next;
            }
            row->width+=offset;
            plan->width=max(plan->width,row->width);
        }
        SelectObject(dc,old);DeleteObject(metric);
    }
    row->end=n;
    for(int i=1;i<plan->count;i++){
        row=plan->rows+i;
        row->baseline=row[-1].baseline+row[-1].below+row->above;
    }
    RestoreDC(dc,state);
}
static void labelBlock(RichLabel *q,int a,int x,int y,RECT *bounds,int draw,int anchor){
    static LabelPlan plan;
    planLabel(q,a,&plan);
    int align=blockAlignment(q);
    if(!align)align=anchor==1?ALIGN_RIGHT:anchor==0?ALIGN_CENTER:ALIGN_LEFT;
    LabelRow *last=plan.rows+plan.count-1;
    int width=MulDiv(plan.width,1,16),top=MulDiv(plan.rows[0].above,1,16);
    int bottom=MulDiv(last->baseline+last->below,1,16);
    if(anchor>=-1){
        x-=anchor<0?0:anchor?width:width/2;
        y+=(top-bottom)/2;
    }else{
        if(anchor==-2)x-=rowOrigin(align,width,0);
        y+=5;
    }
    SetRect(bounds,x,y-top,x+width,y+bottom);
    if(!draw)return;
    int state=SaveDC(dc);
    SetTextAlign(dc,TA_LEFT|TA_BASELINE);SetTextColor(dc,INK);SetBkMode(dc,TRANSPARENT);
    ScaleWindowExtEx(dc,16,1,16,1,NULL);
    for(int j=0;j<plan.count;j++){
        LabelRow *row=plan.rows+j;
        int pos=x*16+rowOrigin(align,plan.width,row->width);
        for(int i=0;i<q->count;i++){
            TextRun *r=q->run+i;
            int first=max(r->start,row->start);
            int end=i+1<q->count?min(row->end,q->run[i+1].start):row->end;
            if(first>=end)continue;
            HFONT font=labelFont(r,plan.height[i]);
            HGDIOBJ prev=SelectObject(dc,font);
            if(vectorMode)BeginPath(dc);
            BOOL ok=ExtTextOutW(dc,pos,y*16+row->baseline,0,NULL,q->chars+first,end-first,plan.dx+first);
            if(vectorMode)endOutline(dc,ok,GLYPH_FILL);
            SelectObject(dc,prev);DeleteObject(font);
            for(int k=first;k<end;k++)pos+=plan.dx[k];
        }
    }
    RestoreDC(dc,state);LPtoDP(dc,(POINT *)bounds,2);
}
static void richPass(RichLabel *q,int a,int x,int y,RECT *bounds,int draw){
    labelBlock(q,a,x,y,bounds,draw,-2);
}
static void drawRich(RichLabel *q,int a,int x,int y,RECT *bounds){richPass(q,a,x,y,bounds,1);}
static void drawRichCentered(RichLabel *q,int a,int x,int y,RECT *bounds,int right){
    labelBlock(q,a,x,y,bounds,1,right);
}
static void selectText(int start,int end){
    SendMessageW(editor,EM_SETSEL,start,end);
}
static void formatScope(TextRun *r,WPARAM scope){
    CHARFORMATW fmt={0};fmt.cbSize=sizeof fmt;
    fmt.dwMask=CFM_FACE|CFM_SIZE|CFM_BOLD|CFM_ITALIC|CFM_CHARSET;
    fmt.dwEffects=r->flags&3;fmt.yHeight=r->twips;fmt.bCharSet=DEFAULT_CHARSET;
    lstrcpynW(fmt.szFaceName,r->family,LF_FACESIZE);
    SendMessageW(editor,EM_SETCHARFORMAT,scope,(LPARAM)&fmt);
}
static void formatText(TextRun *r){formatScope(r,SCF_SELECTION);}
static void readFormat(TextRun *r){
    CHARFORMATW fmt={0};fmt.cbSize=sizeof fmt;
    SendMessageW(editor,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&fmt);
    r->flags=fmt.dwEffects&3;r->twips=fmt.yHeight>0?fmt.yHeight:200;
    lstrcpynW(r->family,fmt.szFaceName,LF_FACESIZE);
}
/* Use native rich-edit positions. WM_GETTEXT expands line breaks
   to CRLF and makes all later selection offsets disagree. */
static int editorText(WCHAR *out){
    GETTEXTEX get={256*sizeof(WCHAR),GT_DEFAULT,1200,NULL,NULL};
    int n=(int)SendMessageW(editor,EM_GETTEXTEX,(WPARAM)&get,(LPARAM)out);
    if(n<0||n>255)return 0;
    out[n]=0;return n;
}
static int collectLabel(void){
    ZeroMemory(&working,sizeof working);
    int n=editorText(working.chars);
    if(!n)return 0;
    for(int i=0;i<n;i++){
        TextRun r={0};r.start=i;
        selectText(i,i+1);readFormat(&r);
        if(r.twips<20||r.twips>10000)return 0;
        if(working.count){
            TextRun *prev=working.run+working.count-1;
            if(prev->flags==r.flags&&prev->twips==r.twips&&!lstrcmpW(prev->family,r.family))continue;
        }
        if(working.count>=RUNS)return 0;
        working.run[working.count++]=r;
    }
    HWND align=GetDlgItem(GetParent(editor),RT_ALIGN);
    int choice=align?(int)SendMessageW(align,CB_GETCURSEL,0,0):initialAlignment;
    if(choice>=0&&choice<=3)working.run[0].flags|=choice<<2;
    return 1;
}
static void chooseTextFont(HWND owner){
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *Choose)(LPCHOOSEFONTW);
    Choose pick=lib?(Choose)GetProcAddress(lib,"ChooseFontW"):NULL;
    TextRun r={0};readFormat(&r);
    LOGFONTW lf={0};lstrcpyW(lf.lfFaceName,r.family);
    HDC screen=GetDC(owner);
    lf.lfHeight=-MulDiv(r.twips,GetDeviceCaps(screen,LOGPIXELSY),1440);ReleaseDC(owner,screen);
    lf.lfWeight=r.flags&1?700:400;lf.lfItalic=!!(r.flags&2);lf.lfCharSet=DEFAULT_CHARSET;
    CHOOSEFONTW cf={0};cf.lStructSize=sizeof cf;cf.hwndOwner=owner;cf.lpLogFont=&lf;
    cf.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_LIMITSIZE;cf.nSizeMin=1;cf.nSizeMax=500;
    if(pick&&pick(&cf)){
        r.flags=(lf.lfWeight>=600)+2*!!lf.lfItalic;r.twips=2*cf.iPointSize;
        lstrcpyW(r.family,lf.lfFaceName);formatText(&r);
    }
    if(lib)FreeLibrary(lib);
    SetFocus(editor);
}
static void insertMusic(int id){
    static const WCHAR symbols[]={0xe260,0xe261,0xe262,0xe1d5,0xe1d7};
    WCHAR str[]={symbols[id],0};
    DWORD a=0,b=0;SendMessageW(editor,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
    TextRun prev={0},musicRun={0};readFormat(&prev);
    musicRun.twips=400;
    MultiByteToWideChar(CP_ACP,0,face,-1,musicRun.family,LF_FACESIZE);
    SendMessageW(editor,EM_REPLACESEL,TRUE,(LPARAM)str);
    selectText(a,a+1);formatText(&musicRun);selectText(a+1,a+1);formatText(&prev);SetFocus(editor);
}
static int readPointSize(HWND w){
    WCHAR b[24];GetDlgItemTextW(w,RT_SIZE,b,24);
    WCHAR *p=b;int n=0,digits=0;
    while(*p>=L'0'&&*p<=L'9'){if(n>500)return 0;n=n*10+*p++-L'0';digits++;}
    int val=n*100;if(*p==L'.'){p++;int place=10;while(*p>=L'0'&&*p<=L'9'&&place){val+=(*p++-L'0')*place;place/=10;}}
    return !*p&&digits&&val>=100&&val<=50000&&val%5==0?val/5:0;
}
static void applyTextAttribute(HWND win,int id){
    CHARFORMATW f={0};f.cbSize=sizeof f;
    if(id==RT_FACE){
        f.dwMask=CFM_FACE;GetDlgItemTextW(win,RT_FACE,f.szFaceName,LF_FACESIZE);
        if(!f.szFaceName[0])return;
    }else if(id==RT_STYLE){
        int i=SendDlgItemMessageW(win,RT_STYLE,CB_GETCURSEL,0,0);
        if(i<0)return;f.dwMask=CFM_BOLD|CFM_ITALIC;f.dwEffects=i;
    }else{
        int n=readPointSize(win);
        if(!n){MessageBoxW(win,L"Use a point size from 1 to 500.",L"Ursus",MB_OK);return;}
        f.dwMask=CFM_SIZE;f.yHeight=n;
    }
    SendMessageW(editor,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
    SetFocus(editor);
}
static int scaleText(int percent){
    DWORD a=0,b=0;SendMessageW(editor,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
    if(a==b||b>255)return 0;
    int sizes[256];
    for(DWORD j=a;j<b;j++){
        TextRun r={0};selectText(j,j+1);readFormat(&r);
        int n=MulDiv(r.twips,percent,100);
        if(n<20||n>10000){selectText(a,b);return 0;}
        sizes[j-a]=n;
    }
    for(DWORD j=a;j<b;){
        DWORD end=j+1;while(end<b&&sizes[end-a]==sizes[j-a])end++;
        selectText(j,end);
        CHARFORMATW f={0};f.cbSize=sizeof f;f.dwMask=CFM_SIZE;f.yHeight=sizes[j-a];
        SendMessageW(editor,EM_SETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);j=end;
    }
    selectText(a,b);return 1;
}
static void textTemplate(HWND win){
    int i=SendDlgItemMessageW(win,RT_TEMPLATE,CB_GETCURSEL,0,0);
    static const WCHAR *examples[]={L"Allegro",L"cresc.",L"dim.",L"poco"};
    if(i<0||i>3)return;
    selectText(0,-1);TextRun r={0};r.twips=20*(i?expressionSize:tempoSize);
    r.flags=i?2:1;lstrcpyW(r.family,textFamily);
    SendMessageW(editor,EM_REPLACESEL,TRUE,(LPARAM)examples[i]);
    selectText(0,-1);formatText(&r);SetFocus(editor);
}
static int CALLBACK fontItem(const LOGFONTW *f,const TEXTMETRICW *tm,DWORD type,LPARAM ptr){
    HWND combo=(HWND)ptr;
    if(f->lfFaceName[0]!=L'@'&&SendMessageW(combo,CB_FINDSTRINGEXACT,-1,(LPARAM)f->lfFaceName)==CB_ERR)
        SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)f->lfFaceName);
    return 1;
}
static HWND textControl(HWND w,const WCHAR *cls,const WCHAR *name,int id,DWORD flags,int x,int y,int width,int height){
    HWND h=CreateWindowW(cls,name,WS_VISIBLE|WS_CHILD|flags,x,y,width,height,w,(HMENU)(UINT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(h,WM_SETFONT,(WPARAM)ui,TRUE);return h;
}
static const struct {const WCHAR *label,*base,*result;} accents[]={
    {L"á",L"acegiklmnoprsuwyzACEGIKLMNOPRSUWYZ",L"áćéǵíḱĺḿńóṕŕśúẃýźÁĆÉǴÍḰĹḾŃÓṔŔŚÚẂÝŹ"},
    {L"à",L"aeinouwyAEINOUWY",L"àèìǹòùẁỳÀÈÌǸÒÙẀỲ"},
    {L"â",L"aceghijosuwyzACEGHIJOSUWYZ",L"âĉêĝĥîĵôŝûŵŷẑÂĈÊĜĤÎĴÔŜÛŴŶẐ"},
    {L"ä",L"aehiotuwxyAEHIOUWXY",L"äëḧïöẗüẅẍÿÄËḦÏÖÜẄẌŸ"},
    {L"ã",L"aeinouvyAEINOUVY",L"ãẽĩñõũṽỹÃẼĨÑÕŨṼỸ"},
    {L"å",L"auwyAU",L"åůẘẙÅŮ"},
    {L"č",L"acdeghijklnorstuzACDEGHIKLNORSTUZ",L"ǎčďěǧȟǐǰǩľňǒřšťǔžǍČĎĚǦȞǏǨĽŇǑŘŠŤǓŽ"},
    {L"ā",L"aegiouyAEGIOUY",L"āēḡīōūȳĀĒḠĪŌŪȲ"},
    {L"ă",L"aegiouAEGIOU",L"ăĕğĭŏŭĂĔĞĬŎŬ"},
    {L"ė",L"abcdefghmnoprstwxyzABCDEFGHIMNOPRSTWXYZ",L"ȧḃċḋėḟġḣṁṅȯṗṙṡṫẇẋẏżȦḂĊḊĖḞĠḢİṀṄȮṖṘṠṪẆẊẎŻ"},
    {L"ő",L"ouOU",L"őűŐŰ"},
    {L"ç",L"cdeghklnrstCDEGHKLNRST",L"çḑȩģḩķļņŗşţÇḐȨĢḨĶĻŅŖŞŢ"},
    {L"ą",L"aeiouAEIOU",L"ąęįǫųĄĘĮǪŲ"}
};
static int accentLetter(int id){
    DWORD a=0,b=0;SendMessageW(editor,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
    if(a==b&&a)a--;
    WCHAR buf[256];int n=editorText(buf);
    if(b!=a+1||b>(DWORD)n)return 0;
    for(int i=0;accents[id].base[i];i++)if(accents[id].base[i]==buf[a]){
        TextRun fmt={0};selectText(a,b);readFormat(&fmt);
        WCHAR letter[]={accents[id].result[i],0};
        SendMessageW(editor,EM_REPLACESEL,TRUE,(LPARAM)letter);
        selectText(a,b);formatText(&fmt);selectText(b,b);return 1;
    }
    return 0;
}
static void textControls(HWND win){
    textControl(win,L"STATIC",L"Accents",0,0,12,268,62,22);
    static HFONT accentFont;
    if(!accentFont)accentFont=CreateFontW(-25,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Arial");
    for(int j=0;j<13;j++){
        HWND b=textControl(win,L"BUTTON",accents[j].label,60+j,WS_TABSTOP,77+j*41,262,39,38);
        if(accentFont)SendMessageW(b,WM_SETFONT,(WPARAM)accentFont,TRUE);
    }
    HWND align=textControl(win,L"COMBOBOX",L"",RT_ALIGN,WS_TABSTOP|CBS_DROPDOWNLIST,412,58,147,139);
    static const WCHAR *choices[]={L"Auto align",L"Left",L"Center",L"Right"};
    for(int j=0;j<4;j++)SendMessageW(align,CB_ADDSTRING,0,(LPARAM)choices[j]);
    SendMessageW(align,CB_SETCURSEL,initialAlignment,0);
    textControl(win,L"STATIC",L"Font",0,0,12,12,190,18);
    textControl(win,L"STATIC",L"Style",0,0,212,12,110,18);
    textControl(win,L"STATIC",L"Size (pt)",0,0,330,12,70,18);
    textControl(win,L"STATIC",L"Scale (%)",0,0,412,12,78,18);
    HWND f=textControl(win,L"COMBOBOX",L"",RT_FACE,WS_TABSTOP|CBS_DROPDOWN|CBS_SORT|WS_VSCROLL,12,32,190,210);
    HDC h=GetDC(win);LOGFONTW lf={0};lf.lfCharSet=DEFAULT_CHARSET;
    EnumFontFamiliesExW(h,&lf,(FONTENUMPROCW)fontItem,(LPARAM)f,0);ReleaseDC(win,h);
    SetWindowTextW(f,textFamily);SendMessageW(f,CB_LIMITTEXT,LF_FACESIZE-1,0);
    HWND st=textControl(win,L"COMBOBOX",L"",RT_STYLE,WS_TABSTOP|CBS_DROPDOWNLIST,212,32,110,150);
    static const WCHAR *styles[]={L"Regular",L"Bold",L"Italic",L"Bold italic"};
    for(int j=0;j<4;j++)SendMessageW(st,CB_ADDSTRING,0,(LPARAM)styles[j]);
    SendMessageW(st,CB_SETCURSEL,0,0);
    HWND size=textControl(win,L"COMBOBOX",L"",RT_SIZE,WS_TABSTOP|CBS_DROPDOWN|WS_VSCROLL,330,32,70,180);
    for(int i=6;i<=24;i++){WCHAR b[8];wsprintfW(b,L"%d",i);SendMessageW(size,CB_ADDSTRING,0,(LPARAM)b);}
    WCHAR b[16];wsprintfW(b,L"%d",textSize);SetWindowTextW(size,b);
    HWND scale=textControl(win,L"COMBOBOX",L"",RT_SCALE,WS_TABSTOP|CBS_DROPDOWN,412,32,70,170);
    static const WCHAR *scales[]={L"50",L"75",L"90",L"100",L"110",L"125",L"150",L"200"};
    for(int j=0;j<8;j++)SendMessageW(scale,CB_ADDSTRING,0,(LPARAM)scales[j]);
    SetWindowTextW(scale,L"100");
    textControl(win,L"BUTTON",L"Scale",RT_SCALE_APPLY,WS_TABSTOP,492,32,65,24);
    textControl(win,L"BUTTON",L"Set font",40,WS_TABSTOP,12,58,91,22);
    textControl(win,L"BUTTON",L"Set style",41,WS_TABSTOP,212,58,110,22);
    textControl(win,L"BUTTON",L"Set size",42,WS_TABSTOP,330,58,70,22);
    HWND tm=textControl(win,L"COMBOBOX",L"",RT_TEMPLATE,WS_TABSTOP|CBS_DROPDOWNLIST,12,226,190,150);
    static const WCHAR *templates[]={L"Tempo (Allegro)",L"cresc.",L"dim.",L"poco"};
    for(int j=0;j<4;j++)SendMessageW(tm,CB_ADDSTRING,0,(LPARAM)templates[j]);
    textControl(win,L"BUTTON",L"Use template",43,WS_TABSTOP,212,226,110,24);
}
static void updateTextControls(HWND win){
    if(!GetDlgItem(win,RT_FACE)||!IsWindow(editor))return;
    CHARFORMATW f={0};f.cbSize=sizeof f;SendMessageW(editor,EM_GETCHARFORMAT,SCF_SELECTION,(LPARAM)&f);
    SetDlgItemTextW(win,RT_FACE,(f.dwMask&CFM_FACE)?f.szFaceName:L"");
    SendDlgItemMessageW(win,RT_STYLE,CB_SETCURSEL,(f.dwMask&(CFM_BOLD|CFM_ITALIC))==(CFM_BOLD|CFM_ITALIC)?f.dwEffects&3:-1,0);
    WCHAR b[20]={0};if(f.dwMask&CFM_SIZE){if(f.yHeight%20)wsprintfW(b,L"%d.%02d",f.yHeight/20,(f.yHeight%20)*5);else wsprintfW(b,L"%d",f.yHeight/20);}
    SetDlgItemTextW(win,RT_SIZE,b);
}
static LRESULT CALLBACK textProc(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NOTIFY&&((NMHDR *)lp)->hwndFrom==editor&&((NMHDR *)lp)->code==EN_SELCHANGE)updateTextControls(win);
    if(msg==WM_COMMAND){
        int id=LOWORD(wp);
        if(id>=60&&id<73){
            if(!accentLetter(id-60))MessageBeep(MB_ICONEXCLAMATION);
            SetFocus(editor);return 0;
        }
        if(id>=40&&id<=42){applyTextAttribute(win,RT_FACE+id-40);return 0;}
        if(id==RT_SCALE_APPLY){
            int scale=readTextNumber(win,RT_SCALE,1000);
            if(!scale||!scaleText(scale))MessageBoxW(win,L"Select text and use a percentage that keeps sizes within 1-500 pt.",L"Ursus",MB_OK);
            SetFocus(editor);return 0;
        }
        if(id==43){textTemplate(win);return 0;}

        if(id==10){chooseTextFont(win);return 0;}
        if(id>=11&&id<=15){insertMusic(id-11);return 0;}
        if(id==IDOK||id==IDCANCEL){
            if(id==IDOK&&!collectLabel()){
                MessageBoxW(win,L"Enter text using up to 24 formatting runs and 1 to 500 pt.",L"Ursus",MB_OK);return 0;
            }
            accepted=id==IDOK;DestroyWindow(win);return 0;
        }
    }
    return DefWindowProcW(win,msg,wp,lp);
}
static HWND makeEditor(HWND win,Mark *m){
    static HMODULE mod;
    static const WCHAR *cls=L"RICHEDIT50W";
    if(!mod){mod=LoadLibraryW(L"Msftedit.dll");if(!mod){mod=LoadLibraryW(L"riched20.dll");cls=L"RichEdit20W";}}
    if(!mod)return NULL;
    initialAlignment=m&&m->rich.count?blockAlignment(&m->rich):0;
    editor=CreateWindowExW(WS_EX_CLIENTEDGE,cls,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|
        ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_VSCROLL|WS_HSCROLL|ES_NOHIDESEL,12,90,600,88,win,(HMENU)20,NULL,NULL);
    if(!editor)return NULL;
    SendMessageW(editor,EM_LIMITTEXT,255,0);
    TextRun def={0};def.twips=textSize*20;lstrcpyW(def.family,textFamily);
    formatScope(&def,SCF_DEFAULT);
    formatScope(&def,SCF_ALL);
    if(m&&m->rich.count){
        RichLabel *q=&m->rich;
        SetWindowTextW(editor,q->chars);
        for(int i=0;i<q->count;i++){
            selectText(q->run[i].start,i+1<q->count?q->run[i+1].start:-1);
            formatText(q->run+i);
        }
    }else if(m)SetWindowTextA(editor,m->text);
    selectText(0,-1);
    if(!m||!m->rich.count)formatText(&def);
    return editor;
}
static int editRichDialog(HWND owner,Mark *initial){
    WNDCLASSW wc={0};wc.lpfnWndProc=textProc;wc.lpszClassName=L"UrsusText";
    wc.hInstance=GetModuleHandleW(NULL);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    wc.hCursor=LoadCursorA(NULL,IDC_ARROW);RegisterClassW(&wc);
    RECT rc;GetWindowRect(owner,&rc);
    HWND win=CreateWindowExW(WS_EX_DLGMODALFRAME,wc.lpszClassName,L"Ursus - Text",
        WS_CAPTION|WS_SYSMENU|WS_POPUP,rc.left+40,rc.top+80,634,368,owner,NULL,wc.hInstance,NULL);
    if(!win||!makeEditor(win,initial)){
        if(win)DestroyWindow(win);
        MessageBoxA(owner,"Windows Rich Edit is unavailable.","Ursus",MB_ICONERROR);return 0;
    }
    static const WCHAR *names[]={L"Font and size...",L"Flat",L"Natural",L"Sharp",L"Quarter",L"Eighth",L"Apply",L"Cancel"};
    for(int j=0;j<8;j++){
        HWND btn=CreateWindowW(L"BUTTON",names[j],WS_CHILD|WS_VISIBLE|WS_TABSTOP|(j==6?BS_DEFPUSHBUTTON:0),
            j>=6?424+(j-6)*96:j?151+92*(j-1):12,j>=6?226:188,j?88:132,30,
            win,(HMENU)(UINT_PTR)(j==6?IDOK:j==7?IDCANCEL:10+j),wc.hInstance,NULL);
        SendMessageW(btn,WM_SETFONT,(WPARAM)ui,TRUE);
    }
    textControls(win);SendMessageW(editor,EM_SETEVENTMASK,0,ENM_SELCHANGE);updateTextControls(win);accepted=0;EnableWindow(owner,FALSE);ShowWindow(win,SW_SHOW);SetFocus(editor);
    if(!initial){
        TextRun start={0};start.twips=20*textSize;lstrcpyW(start.family,textFamily);
        selectText(0,0);formatText(&start);updateTextControls(win);
    }
    MSG msg;
    while(IsWindow(win)&&GetMessageW(&msg,NULL,0,0)>0){
        if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_ESCAPE||msg.wParam==VK_RETURN)){
            HWND focus=GetFocus();int id=GetDlgCtrlID(focus),parentId=GetDlgCtrlID(GetParent(focus));
            if(msg.wParam==VK_RETURN&&focus==editor&&!(GetKeyState(VK_CONTROL)&0x8000)){
                TranslateMessage(&msg);DispatchMessageW(&msg);continue;
            }
            if(msg.wParam==VK_RETURN&&parentId>=RT_FACE&&parentId<=RT_SCALE)id=parentId;
            if(msg.wParam==VK_RETURN&&(id==RT_FACE||id==RT_SIZE||id==RT_STYLE||id==RT_SCALE)){
                SendMessageW(win,WM_COMMAND,id==RT_SCALE?RT_SCALE_APPLY:40+id-RT_FACE,0);continue;
            }
            SendMessageW(win,WM_COMMAND,msg.wParam==VK_ESCAPE?IDCANCEL:IDOK,0);continue;
        }
        if(!IsDialogMessageW(win,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    EnableWindow(owner,TRUE);SetActiveWindow(owner);SetFocus(owner);
    return accepted;
}
static void textDialog(HWND owner){
    int index=selected>=0&&(marks[selected].kind==WORDS||marks[selected].kind==STAFFLABEL)?selected:-1;
    if(textGroupTop>=0){index=-1;for(int i=0;i<nmarks;i++)if(marks[i].kind==STAFFLABEL&&marks[i].a==textGroupTop&&marks[i].code==textGroupBottom){index=i;break;}}
    if(index<0&&((textGroupTop<0&&!s.notes[s.staff][s.t].dur)||nmarks>=MAXMARK)){
        notice="Select a note or rest for the text.";InvalidateRect(owner,NULL,FALSE);return;
    }
    if(editRichDialog(owner,index<0?NULL:marks+index)&&saveBatch(index<0?s.staff:marks[index].a)){
        if(index<0&&textGroupTop>=0){
            index=nmarks++;Mark *m=marks+index;ZeroMemory(m,sizeof *m);
            m->kind=STAFFLABEL;m->a=textGroupTop;m->code=textGroupBottom;m->side=-1;
        }else if(index<0)index=addMark(WORDS,s.staff,s.t,s.t,0,NULL);
        if(index>=0&&index<nmarks){marks[index].rich=working;selectMark(index);}
    }
    InvalidateRect(owner,NULL,FALSE);
}
static void staffLabelDialog(HWND owner,int a,int b){
    if(setup){
        int i=0;
        while(i<setupCount&&(setupMarks[i].kind!=STAFFLABEL||setupMarks[i].a!=a||setupMarks[i].code!=b))i++;
        if(i==MAXMARK){lstrcpyA(feedback,"Mark limit reached.");return;}
        if(editRichDialog(owner,i==setupCount?NULL:setupMarks+i)){
            Mark *m=setupMarks+i;
            if(i==setupCount){
                ZeroMemory(m,sizeof *m);m->kind=STAFFLABEL;m->a=a;m->code=b;m->side=-1;setupCount++;
            }
            m->rich=working;labelsChanged=1;
        }
        return;
    }
    textGroupTop=a;textGroupBottom=b;textDialog(owner);textGroupTop=-1;
}

