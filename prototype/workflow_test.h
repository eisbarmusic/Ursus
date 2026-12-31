/* Exercise the full staff and bar limits without relying on a display
   large enough to put 52 staves on screen at once. */
static int testCapacity(void){
    clearSlices();cfg=initial;cfg.count=STAVES;cfg.bars=6;reset();
    int duration=WHOLE/16;
    for(int a=0;a<STAVES;a++)for(int t=0;t<endOf(a);t+=duration){
        Event *e=s.notes[a]+t;
        e->dur=duration;e->n=MAXNOTES;
        for(int j=0;j<MAXNOTES;j++)e->p[j]=18+(a+t/duration)%12+2*j;
        if(t%WHOLE==0)e->accidental[0]=0xe262;
    }
    Event *last=&s.notes[STAVES-1][6*WHOLE-duration];
    last->countGrace=MAX_GRACE;
    for(int g=0;g<MAX_GRACE;g++)last->grace[g]=(Grace){24+g,4,0,0,0};
    last->small[MAX_GRACE-1].dots=1;last->dotX[MAX_GRACE]=-20;
    routeMembers(last,1-STAVES,1u<<(MAXNOTES-1));
    DWORD size;Project *p=packSlice(&size);
    CHECK(p&&p->version==24&&p->count==STAVES*6*16&&validProject(p,size));
    unpackSlice(p);GlobalFree(p);
    CHECK(last->dotX[MAX_GRACE]==-20&&last->display[MAXNOTES-1]==1-STAVES);
    CHECK(last->n==MAXNOTES&&tail(STAVES-1)==6*WHOLE);
    clearSlices();return 0;
}
/* Temporary monochrome proof from the Windows print path for review. */
static int testArrivals(HWND win,int split);
static void studyProof(HWND win){
    static char row[600000];
    const char *alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int saveZoom=zoom;zoom=10;
    HDC screen=GetDC(win),dest=CreateCompatibleDC(screen);
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=1200;info.bmiHeader.biHeight=-1700;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HBITMAP bmp=CreateDIBSection(screen,&info,DIB_RGB_COLORS,(void **)&pixels,NULL,0);
    if(bmp){
        HGDIOBJ old=SelectObject(dest,bmp);
        PatBlt(dest,0,0,1200,1700,WHITENESS);
        HDC oldDC=dc;dc=dest;
        RECT r;GetClientRect(win,&r);
        int w=min(1200,r.right),h=min(800,r.bottom);
        syncControls(win,w);arrangeConsole(win,w,h);
        barW=barH=0;SetBkMode(dc,TRANSPARENT);scoreView(w,h);
        chrome(w,h);paintInspector(win,w,h);
        for(int i=4;i<COUNT_OF(buttons);i++)if(buttons[i].visible){
            DRAWITEMSTRUCT q={0};q.CtlType=ODT_BUTTON;q.CtlID=TOOL_BASE+buttons[i].id;
            q.hwndItem=buttons[i].control;q.hDC=dc;
            GetWindowRect(q.hwndItem,&q.rcItem);
            MapWindowPoints(NULL,win,(POINT *)&q.rcItem,2);drawCommandRow(&q);
        }
        dc=oldDC;
        for(int split=0;split<=1;split++){
            if(testArrivals(win,split))break;
            outputMusic(dest,1,1,110,900+split*420);
        }
        GdiFlush();
        int n=0;
        for(int y=0;y<1700;y++){
            int start=n;row[n++]=':';
            row[n++]=alphabet[y>>6];row[n++]=alphabet[y&63];
            int dark=0;
            for(int x=0;x<=1200;x++){
                int ink=x<1200&&((pixels[1200*y+x]>>8)&255)<178;
                if(ink!=dark){row[n++]=alphabet[x>>6];row[n++]=alphabet[x&63];dark=ink;}
            }
            if(n==start+3)n=start;
            if(n>590000)break;
        }
        row[n++]='\r';row[n++]='\n';
        DWORD bytes;WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),row,n,&bytes,NULL);
        SelectObject(dest,old);DeleteObject(bmp);
    }
    DeleteDC(dest);ReleaseDC(win,screen);zoom=saveZoom;
}
/* Original two-staff study. Use the editor's duration, command and
   selection paths, then exercise the packed score, not just the canvas. */
static void studyKey(int pitch,int duration){
    s.pitch=pitch;key(duration,0);
}
static void studyRange(HWND win,int l,int r,const char *cmd){
    selectMark(-1);focusAt(0);anchor=l;s.t=r;line(win,cmd);
}
#include "column_test.h"
static int testStudy(HWND win){
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    static const int figure[]={0,2,4,3,1,5,4,2};
    static const int roots[]={0,-2,1,-1};
    clearSlices();paper=defaultPaper;style.reference=1750;cfg=piano;cfg.gap=100;reset();
    zoom=8;panX=scrollY=follow=0;
    for(int i=0;i<4;i++){
        if(i){line(win,"NXT");CHECK(setup==NEW_SYSTEM);line(win,"INP");}
        CHECK(!setup&&!s.preview&&sliceIndex==i&&cfg.count==2&&endOf(0)==2*WHOLE);
        int p=29+roots[i],b=p-13;
        Event *a=s.notes[0];
        line(win,"GRS");studyKey(p-2,'4');studyKey(p-1,'4');key(VK_ESCAPE,0);
        line(win,"TUP 5 3 2");
        studyKey(p,'5');studyKey(p+2,'5');studyKey(p+4,'5');
        CHECK(s.t==512&&a->countGrace==2);
        studyKey(p+5,'5');dot(100);studyKey(p+3,'4');
        for(int j=0;j<8;j++){
            if(j==2)key(VK_OEM_PLUS,0);
            if(j==5)key('R',0);
            studyKey(p+figure[(i+j)%8],'4');
        }
        CHECK(s.t==WHOLE);
        key(VK_TAB,0);studyKey(b+5,'6');studyKey(p,'6');studyKey(p+1,'6');key(VK_TAB,0);
        CHECK(a[WHOLE].n==3&&s.t==2560);
        for(int j=0;j<4;j++)studyKey(p+figure[(i+7-j)%8],'5');
        studyKey(p+2,'6');CHECK(s.t==2*WHOLE);
        s.staff=1;s.t=0;
        for(int j=0;j<8;j++)studyKey(b+figure[(7-j+i)%8],'5');
        studyKey(b,'6');key('R',0);key('5',0);studyKey(b+3,'5');studyKey(b-2,'7');
        CHECK(s.t==2*WHOLE);
        s.staff=0;s.t=0;focusAt(0);line(win,"ENG");CHECK(s.preview);
        spanKey(VK_LEFT,0);spanKey(VK_LEFT,1);line(win,"BEM");CHECK(a->small[0].end==1);
        studyRange(win,0,341,"BEM");studyRange(win,512,896,"BEM");
        studyRange(win,1024,1408,"BEM");studyRange(win,1536,1920,"BEM");
        studyRange(win,2560,3328,"BEM");
        CHECK(a->beamEnd==341&&a[1536].beamEnd==1920&&a[2560].beamEnd==3328);
        selectMark(-1);s.t=WHOLE;line(win,"SEL 1");line(win,"XST B");
        CHECK(memberStaff(0,a+WHOLE,0)==1&&memberStaff(0,a+WHOLE,1)==0);
        selectMark(-1);s.t=512;selectDots(0,s.t,0);dotKey(VK_RIGHT);dotKey(VK_ESCAPE);
        CHECK(a[512].dotX[0]>0);
        s.staff=1;studyRange(win,0,768,"BEM");studyRange(win,1024,1792,"BEM");
        /* Keep the two beams on the same side of this phrase. */
        s.staff=0;s.t=512;line(win,"SU");
        studyRange(win,0,896,"SLR");studyRange(win,1024,1920,i%2?"DIM":"CRE");
        selectMark(-1);s.t=0;line(win,i%2?"DYN mf":"DYN p");CHECK(nmarks==3);
        if(i==1)CHECK(marks[2].delta[0].y>0);
        selectMark(-1);s.t=0;key(VK_SPACE,0);
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        CHECK(!glyphErrors&&xpos[0][512]==xpos[1][512]&&lines[0][1]==lines[1][1]);
        /* Repeat with different relative staff sizes, including a plate
           too narrow for the preferred distances. Keep shared attacks
           aligned without discarding the routed chord or the dot nudge. */
        int dot=a[512].dotX[0],old0=cfg.ras[0],old1=cfg.ras[1];
        for(int size=0;size<9;size++){
            cfg.ras[0]=rastral[size];cfg.ras[1]=rastral[8-size];
            for(int width=400;width<=1200;width+=200){
                layout(100,100+width);
                CHECK(rhythmX[0][512]==rhythmX[1][512]&&lines[0][1]==lines[1][1]);
                CHECK(a[512].dotX[0]==dot&&memberStaff(0,a+WHOLE,0)==1);
                CHECK(xpos[0][512]<xpos[0][896]&&lines[0][1]<xpos[0][WHOLE]);
            }
        }
        cfg.ras[0]=old0;cfg.ras[1]=old1;
    }
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,file));
    CHECK(saveProject(file)&&openProject(file)&&DeleteFileW(file)&&sliceCount==4);
    preview();
    for(int pass=0;pass<2;pass++){
        for(int j=0;j<4;j++){
            int i=pass?3-j:j;CHECK(goSlice(i)&&s.preview);
            Event *a=s.notes[0];
            CHECK(nmarks==3&&a->p[0]==29+roots[i]&&a->small[0].end==1&&a[512].dotX[0]>0);
            CHECK(a[WHOLE].n==3&&memberStaff(0,a+WHOLE,0)==1&&a[1536].beamEnd==1920);
            for(int z=0;z<3;z++){
                zoom=z==0?4:z==1?11:24;panX=z==2?300:0;scrollY=follow=0;
                InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
                CHECK(!glyphErrors&&lines[0][1]==lines[1][1]);
            }
        }
    }
    /* Interrupt a dot edit via the workspace buttons. Change the pitch
       in Input, then visit Setup without finishing the engraving pass. */
    Event *a=s.notes[0];
    s.staff=0;s.t=512;s.pitch=a[512].p[0];int pitch=s.pitch,dx=a[512].dotX[0];
    selectDots(0,512,0);switchWorkspace(win,VK_F3);
    CHECK(!s.preview&&dotA<0&&s.t==512);
    moveMember(1);CHECK(a[512].p[0]==pitch+1);
    switchWorkspace(win,VK_F2);CHECK(setup);
    line(win,"GAP A 11");switchWorkspace(win,VK_F4);
    CHECK(cfg.gaps[0]==110);
    CHECK(s.preview&&!setup&&a[512].p[0]==pitch+1&&a[512].dotX[0]==dx);
    s.staff=0;s.t=WHOLE;line(win,"SEL 1");CHECK(chordStaff==0);
    switchWorkspace(win,VK_F5);CHECK(assembly&&chordStaff<0&&pageCount==1);
    /* Reorder the current system, repaint, return to the same chord. */
    CHECK(arrangeSlice(1,0));InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    switchWorkspace(win,VK_F4);
    CHECK(!assembly&&s.preview&&sliceIndex==1&&s.t==WHOLE&&s.staff==0&&a[512].p[0]==pitch+1);
    switchWorkspace(win,VK_F5);CHECK(arrangeSlice(0,0));
    selectSlice(win,2);switchWorkspace(win,VK_F3);
    CHECK(!assembly&&!s.preview&&sliceIndex==2&&a->p[0]==29+roots[2]);
    s.staff=1;s.t=512;s.pitch=s.notes[1][512].p[0];
    switchWorkspace(win,VK_F5);CHECK(assembly);
    CHECK(arrangeSlice(2,1)&&sliceCount==3);restorePage(win,0);CHECK(sliceCount==4);
    switchWorkspace(win,VK_F4);CHECK(s.staff==1&&s.t==512&&s.preview);
    line(win,"SLC 1");CHECK(sliceIndex==0&&a[512].p[0]==pitch+1);
    switchWorkspace(win,VK_F3);s.staff=0;s.t=512;s.pitch=pitch+1;moveMember(-1);
    switchWorkspace(win,VK_F2);line(win,"GAP A 10");switchWorkspace(win,VK_F4);
    CHECK(cfg.gaps[0]==100);
    CHECK(a[512].p[0]==pitch&&a[512].dotX[0]==dx);
    assemblyMode(win,1);CHECK(assembly&&pageCount==1);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    for(int i=1;i<4;i++)CHECK(selectedY(i)>selectedY(i-1)+systemHeight[i-1]);
    int formats[]={OUT_PDF,OUT_SVG,OUT_EPS};
    for(int i=0;i<3;i++){
        CHECK(GetTempFileNameW(folder,L"urs",0,file)&&exportScore(file,formats[i],0));
        HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        CHECK(f!=INVALID_HANDLE_VALUE&&GetFileSize(f,NULL)>4096);
        CloseHandle(f);CHECK(DeleteFileW(file));
    }
    assemblyMode(win,0);return 0;
}
