/* Simultaneous native and incoming voices, including an arrival via
   each member of the destination pair. Alternate whole and split chords. */
static int testArrivals(HWND win,int split){
    clearSlices();cfg=initial;cfg.count=4;cfg.bars=2;cfg.gap=140;
    cfg.pair[0]=cfg.pair[2]=1;cfg.bass[2]=cfg.bass[3]=C_BA;
    cfg.line=1;cfg.group=1;cfg.layers[0]=(Group){0,3,1};
    cfg.join[0]=cfg.join[1]=cfg.join[2]=1;reset();
    for(int i=0;i<8;i++){
        int t=i*512;
        Event *top=&s.notes[0][t],*low=&s.notes[1][t],*incoming=&s.notes[2][t],*bass=&s.notes[3][t];
        top->dur=low->dur=incoming->dur=bass->dur=512;
        top->n=low->n=incoming->n=bass->n=1;
        top->stem=1;low->stem=i<4?1:-1;incoming->stem=i&1?1:-1;bass->stem=-1;
        top->p[0]=36-i%3;low->p[0]=i<4?29+i:35-i%2;bass->p[0]=19+i%4;
        incoming->p[0]=33+i%4;incoming->display[0]=-2+i%2;
        if(split){
            incoming->n=2;incoming->p[1]=24+i%3;
            if(i%3==0){top->n=2;top->p[1]=top->p[0]+1;top->accidental[1]=0xe262;}
        }
        if(i%2==0){low->accidental[0]=0xe260;incoming->accidental[0]=0xe261;}
        if(i%4==2)top->cue=1;
    }
    preview();s.staff=s.t=0;focusAt(0);zoom=10;panX=scrollY=follow=0;
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(!glyphErrors&&merged(1)&&merged(3));
    for(int t=0;t<4096;t+=512){
        CHECK(memberStaff(2,s.notes[2]+t,0)==0);
        CHECK(rhythmX[0][t]==rhythmX[2][t]&&rhythmX[1][t]==rhythmX[3][t]);
        for(int a=0;a<3;a++)for(int b=0;b<a;b++){
            int distance=stemDistance(a,b,t,stemPointsUp(a,t),stemPointsUp(b,t));
            CHECK(magnitude(xpos[a][t]-xpos[b][t])>=magnitude(distance));
        }
    }
    return 0;
}
/* Exercise mouse, keyboard, command entry, history and slice persistence
   against simultaneous attacks. Test offsets relative to the automatic fit. */
static int testRuler(HWND win){
    clearSlices();cfg=piano;reset();paper=defaultPaper;style.reference=1750;
    for(int a=0;a<2;a++){
        s.t=0;s.staff=a;
        for(int j=0;j<8;j++)studyKey((a?22:34)+j%3,'6');
    }
    s.staff=0;s.t=0;focusAt(0);line(win,"ENG");
    zoom=10;grid=10;panX=scrollY=follow=0;
    SendMessageA(win,WM_COMMAND,TOOL_BASE+983,(LPARAM)findButton(983)->control);
    CHECK(columnMode&&!columnPart);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(columnCount>=2&&columnHits[0].t==0&&columnHits[0].part==0);
    int x=columnHits[0].x,y=columnHits[0].y;
    int base=xpos[0][0],next=xpos[0][512],rule=lines[0][1];
    LPARAM start=MAKELPARAM(x,y),end=MAKELPARAM(x+10,y);
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,start);CHECK(columnDrag);
    SendMessageA(win,WM_MOUSEMOVE,MK_LBUTTON,end);
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);CHECK(!columnDrag&&columnMode&&!columnOffset(0));
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,start);
    SendMessageA(win,WM_LBUTTONUP,0,end);
    CHECK(columnOffset(0)==40&&!columnDrag);
    SendMessageA(win,WM_PAINT,0,0);
    CHECK(xpos[0][0]==base+10&&xpos[1][0]==base+10&&rhythmX[1][0]==base+10);
    CHECK(xpos[0][512]==next&&lines[0][1]==rule);
    int grip=-1;
    for(int i=0;i<columnCount;i++)if(columnHits[i].part&&columnHits[i].a==0)grip=i;
    CHECK(grip>=0);
    x=columnHits[grip].x;y=columnHits[grip].y;
    SendMessageA(win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));CHECK(columnDrag&&columnPart);
    SendMessageA(win,WM_LBUTTONUP,0,MAKELPARAM(x-10,y));
    CHECK(s.notes[0]->xOffset==-40&&!s.notes[1]->xOffset&&columnOffset(0)==40);
    SendMessageA(win,WM_KEYDOWN,VK_HOME,0);focusColumn(0,0,0);
    SendMessageA(win,WM_KEYDOWN,VK_TAB,0);CHECK(columnPart&&s.staff==0);
    SendMessageA(win,WM_KEYDOWN,VK_RIGHT,0);CHECK(s.notes[0]->xOffset==10&&!s.notes[1]->xOffset);
    SendMessageA(win,WM_KEYDOWN,VK_HOME,0);CHECK(columnOffset(0)==40&&!s.notes[0]->xOffset);
    SendMessageA(win,WM_KEYDOWN,VK_TAB,0);CHECK(columnPart&&s.staff==1);
    grid=0;line(win,"XOF -0.425");CHECK(draft.notes[1]->xOffset==-17);
    grid=10;line(win,"XOF -0.425");CHECK(draft.notes[1]->xOffset==-17);
    line(win,"XOF -0.475");CHECK(draft.notes[1]->xOffset==-20);
    line(win,"XOF -0.5");CHECK(draft.notes[1]->xOffset==-20);
    line(win,"COL 0.525");CHECK(columnOffset(0)==20&&!columnPart);
    SendMessageA(win,WM_COMMAND,UNDO_EDIT,0);CHECK(columnOffset(0)==40);
    SendMessageA(win,WM_COMMAND,REDO_EDIT,0);CHECK(columnOffset(0)==20);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(rhythmX[1][0]==base+5);
    CHECK(xpos[1][0]==base&&xpos[0][0]==base+5);
    CHECK(adjacentColumn(0,1)&&s.t==512&&adjacentColumn(s.t,-1)&&!s.t);
    CHECK(!setSpacingX(0,0,0,3201)&&!setSpacingX(0,45,0,80));
    line(win,"RSP");layout(100,920);
    CHECK(columnOffset(0)==20&&xpos[0][0]==rhythmX[0][0]&&xpos[1][0]==rhythmX[0][0]-5);
    Positions *frozen=freezePositions();CHECK(frozen);
    int first=xpos[0][0];
    CHECK(restorePositions(frozen,50)&&xpos[0][0]==first+50&&xpos[1][0]==first+45);
    GlobalFree(frozen);
    switchWorkspace(win,VK_F3);CHECK(!columnMode&&columnOffset(0)==20);
    switchWorkspace(win,VK_F4);
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,file));
    CHECK(saveProject(file)&&slices[0].data->version==25);
    CHECK(openProject(file)&&DeleteFileW(file));
    CHECK(columnOffset(0)==20&&s.notes[1]->xOffset==-20);
    preview();focusColumn(0,0,0);collectRows();
    CHECK(setCell(P_COLUMN,0)&&!staffEdits.count);
    DWORD size;Project *p=packSlice(&size);CHECK(p&&p->version<25);GlobalFree(p);
    return 0;
}
static int testLabelZoom(void){
    static RichLabel q;
    q.count=2;lstrcpyW(q.chars,L"Allegro \x5FEB\x677F");
    q.run[0].twips=215;q.run[1].twips=190;q.run[1].start=8;
    lstrcpyW(q.run[0].family,L"Times New Roman");lstrcpyW(q.run[1].family,L"Arial");
    HDC old=dc;dc=CreateCompatibleDC(NULL);CHECK(dc);
    RECT first;
    for(int z=4;z<=32;z++){
        SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,10,10,NULL);SetViewportExtEx(dc,z,z,NULL);
        RECT r;richPass(&q,0,0,0,&r,0);
        if(z==4)first=r;
        CHECK(EqualRect(&first,&r)&&r.right>0);
        RECT bounds;drawRichCentered(&q,0,120,80,&bounds,1);
        CHECK(magnitude(bounds.right-12*z)<=1);
        drawRichCentered(&q,0,120,80,&bounds,0);
        CHECK(magnitude((bounds.left+bounds.right)/2-12*z)<=2);
    }
    static LabelPlan plan;
    q.count=1;lstrcpyW(q.chars,L"AV\r\rV");
    planLabel(&q,0,&plan);
    CHECK(plan.count==3&&plan.rows[1].width==0&&plan.rows[2].baseline>plan.rows[1].baseline);
    int pair=plan.rows[0].width;
    lstrcpyW(q.chars,L"A\rV");planLabel(&q,0,&plan);
    CHECK(pair<plan.rows[0].width+plan.rows[1].width);
    DeleteDC(dc);dc=old;
    return 0;
}
/* J. S. Bach, WTC I, Prelude in C, BWV 846, bars 1-4.
   Franz Kroll, Bach-Gesellschaft XIV (1866), printed p. 3, IMSLP 02206.
   Keep the upper two voices on the treble staff as in this edition. */
static int testPrelude(HWND win){
    static const int pitches[4][5]={{28,30,32,35,37},{28,29,33,36,38},
                                    {27,29,32,36,38},{28,30,32,35,37}};
    clearSlices();paper=defaultPaper;style.reference=1750;cfg=piano;reset();
    beginSetup(win);line(win,"SYS 3 10 0");line(win,"CLF TR TR BA");
    line(win,"BAR 2");line(win,"VOI A B");line(win,"GAP A 12");
    line(win,"BLC ALL");line(win,"BRK A C BRC");line(win,"SBL");line(win,"INP");
    CHECK(!setup&&cfg.count==3&&cfg.pair[0]&&cfg.bars==2);
    for(int i=0;i<2;i++){
        if(i){line(win,"NXT");CHECK(setup==NEW_SYSTEM);line(win,"INP");}
        for(int a=0;a<3;a++){
            s.staff=a;s.t=0;
            for(int j=0;j<4;j++){
                const int *p=pitches[2*i+j/2];
                if(a==2)studyKey(p[0],'7');
                else if(a==1){
                    key('R',0);key('4',0);studyKey(p[1],'5');dot(100);studyKey(p[1],'6');
                }else{
                    key('R',0);key('5',0);
                    for(int k=0;k<6;k++)studyKey(p[2+k%3],'4');
                }
                CHECK(s.t==(j+1)*1024);
            }
        }
        s.staff=s.t=0;focusAt(0);line(win,"ENG");CHECK(merged(1)&&!merged(2));
        for(int t=0;t<2*WHOLE;t+=1024){
            s.staff=0;studyRange(win,t+256,t+384,"BEM");studyRange(win,t+512,t+896,"BEM");
            CHECK(s.notes[0][t+256].beamEnd==t+384&&s.notes[0][t+512].beamEnd==t+896);
            s.staff=1;s.pitch=s.notes[1][t+128].p[0];studyRange(win,t+128,t+512,"TIE");
        }
        CHECK(nmarks==4);selectMark(-1);s.staff=s.t=0;zoom=8;
        InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
        CHECK(!glyphErrors&&hitY[0]==hitY[1]&&hitY[2]>hitY[0]);
        for(int t=0;t<2*WHOLE;t+=1024){
            CHECK(rhythmX[0][t]==rhythmX[2][t]&&rhythmX[0][t+512]==rhythmX[1][t+512]);
            for(int k=3;k<8;k++)CHECK(xpos[0][t+k*128]>xpos[0][t+(k-1)*128]);
        }
    }
    assemblyMode(win,1);CHECK(assembly&&pageCount==1&&sliceCount==2);
    static WCHAR folder[MAX_PATH],file[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"urs",0,file));
    CHECK(exportScore(file,OUT_PDF,0)&&DeleteFileW(file));
    assemblyMode(win,0);switchWorkspace(win,VK_F4);
    zoom=7;panX=scrollY=0;s.staff=0;s.t=512;line(win,"COL");
    CHECK(columnMode);SendMessageA(win,WM_KEYDOWN,VK_TAB,0);
    InvalidateRect(win,NULL,FALSE);SendMessageA(win,WM_PAINT,0,0);
    CHECK(columnPart&&s.staff==0&&columnCount>0);
    SendMessageA(win,WM_KEYDOWN,VK_TAB,0);CHECK(columnPart&&s.staff==1);
    SendMessageA(win,WM_KEYDOWN,VK_ESCAPE,0);CHECK(!columnMode);
    return 0;
}
