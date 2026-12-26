/* The list follows the score within each ink family. Categories control
   future items too. Only individual differences are stored. */
static unsigned candidateIds[MAXMARK];
static int targetFamily;
static Mark coverageDraft;
static unsigned editedFamilies;
static int choosingCoverage;
static void addTarget(HWND list,unsigned key,const char *label){
    int i=(int)SendMessageA(list,LB_ADDSTRING,0,(LPARAM)label);
    if(i<0)return;
    SendMessageA(list,LB_SETITEMDATA,i,key);
    if(covers(choosingCoverage?&coverageDraft:marks+selected,key))SendMessageA(list,LB_SETSEL,1,i);
}
static void listTargets(HWND list,int family){
    unsigned mask=1u<<family;char line[128],pos[64];
    SendMessageA(list,LB_RESETCONTENT,0,0);
    for(int a=0;a<cfg.count;a++){
        if(mask==MASK_STAFF&&!merged(a)){
            wsprintfA(line,"Staff %s    Staff lines",staffName(a));
            addTarget(list,componentKey((StaffRef){0,a,SC_LINES,0}),line);
        }
        for(int i=0;i<staffCount;i++){
            StaffRef r=staffHits[i].ref;if(r.a!=a)continue;
            unsigned key=componentKey(r);
            if((key>>28)!=family+1)continue;
            addressAt(pos,a,staffHits[i].tick);
            wsprintfA(line,"%s    %s    #%d",pos,staffPartName(r),r.part?r.part:r.at+1);
            addTarget(list,key,line);
        }
        if(mask>=MASK_NOTE&&mask<=MASK_TUPLET)for(int t=0;t<endOf(a);t++){
            Event *e=&s.notes[a][t];if(!e->dur&&!e->countGrace)continue;
            addressAt(pos,a,t);
            for(int j=0;j<e->countGrace;j++){
                if(mask==MASK_NOTE||(mask==MASK_BEAM&&e->small[j].end)||(mask==MASK_SIGN&&e->grace[j].sign)){
                    wsprintfA(line,"%s    Grace %d",pos,j+1);
                    addTarget(list,objectKey(mask,a,t,mask==MASK_SIGN?MAXNOTES+j:j+1),line);
                }
            }
            if(!e->dur)continue;
            if((mask==MASK_NOTE&&e->n)||(mask==MASK_REST&&!e->n)||
               (mask==MASK_BEAM&&(e->beamEnd||e->beamEdge))||(mask==MASK_TUPLET&&e->actual&&!e->index)){
                wsprintfA(line,"%s    %s",pos,maskNames[family]);addTarget(list,objectKey(mask,a,t,0),line);
            }
            if(mask==MASK_TUPLET&&e->slot.n&&!e->slot.inside){
                wsprintfA(line,"%s    Inner tuplet",pos);addTarget(list,objectKey(mask,a,t,1),line);
            }
            if(mask==MASK_SIGN)for(int j=0;j<e->n;j++)if(e->accidental[j]){
                wsprintfA(line,"%s    Pitch %d",pos,e->p[j]);addTarget(list,objectKey(mask,a,t,j),line);
            }
        }
        for(int i=0;i<nmarks;i++){
            Mark *m=marks+i;
            if(m->a!=a||m->kind==TAPE||m->kind==SPACER||markMask(m->kind)!=mask)continue;
            addressAt(pos,a,m->t);
            wsprintfA(line,"%s    %s   #%d",pos,maskNames[family],i+1);
            addTarget(list,markKeyId(m)|candidateIds[i],line);
        }
    }
}
static INT_PTR CALLBACK targetProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INITDIALOG){
        SetWindowTextA(w,"Tape / individual objects");
        RECT rect={0,0,430,344};AdjustWindowRect(&rect,GetWindowLongA(w,GWL_STYLE),0);
        SetWindowPos(w,NULL,0,0,rect.right-rect.left,rect.bottom-rect.top,SWP_NOMOVE|SWP_NOZORDER);
        field(w,0,"STATIC","Select the objects to cover. Tape exemptions take priority.",10,8,410,0);
        HWND list=CreateWindowExA(WS_EX_CLIENTEDGE,"LISTBOX","",WS_VISIBLE|WS_CHILD|WS_TABSTOP|WS_VSCROLL|
            LBS_MULTIPLESEL|LBS_NOINTEGRALHEIGHT,10,33,410,259,w,(HMENU)45,GetModuleHandleA(NULL),NULL);
        SendMessageA(list,WM_SETFONT,(WPARAM)ui,0);
        field(w,43,"BUTTON","All",10,302,68,0);field(w,44,"BUTTON","None",85,302,68,0);
        field(w,IDOK,"BUTTON","OK",267,302,72,BS_DEFPUSHBUTTON);field(w,IDCANCEL,"BUTTON","Cancel",345,302,75,0);
        listTargets(list,targetFamily);return TRUE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    int id=LOWORD(wp);HWND list=GetDlgItem(w,45);
    if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(id==43||id==44){SendMessageA(list,LB_SETSEL,id==43,-1);return TRUE;}
    if(id!=IDOK)return FALSE;
    Mark *m=&coverageDraft;unsigned exceptions[64]={0},bit=1u<<targetFamily;
    int n=0,count=SendMessageA(list,LB_GETCOUNT,0,0),sel=SendMessageA(list,LB_GETSELCOUNT,0,0);
    int majority=sel>count/2;
    for(int j=0;j<64&&m->exceptions[j];j++)
        if((m->exceptions[j]>>28)!=targetFamily+1)exceptions[n++]=m->exceptions[j];
    for(int j=0;j<count;j++)if(!!SendMessageA(list,LB_GETSEL,j,0)!=majority){
        if(n==64){MessageBoxA(w,"Up to 64 exceptions per tape. Add a second tape for more.","Tape",MB_OK);return TRUE;}
        exceptions[n++]=SendMessageA(list,LB_GETITEMDATA,j,0);
    }
    editedFamilies|=bit;
    CopyMemory(m->exceptions,exceptions,sizeof exceptions);m->targets=(m->targets&~bit)|(majority?bit:0);
    EndDialog(w,1);return TRUE;
}
static void targetDialog(HWND win,int family){
    if(selected<0||marks[selected].kind!=TAPE)return;
    targetFamily=family;
    struct {DLGTEMPLATE dlg;WORD menu,cls,title;} form={0};
    form.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    form.dlg.cx=224;form.dlg.cy=184;
    DialogBoxIndirectParamA(GetModuleHandleA(NULL),&form.dlg,win,targetProc,0);
    SetFocus(win);InvalidateRect(win,NULL,FALSE);
}

static void chooseFamily(int i,int on){
    unsigned bit=1u<<i;
    coverageDraft.targets=(coverageDraft.targets&~bit)|(on?bit:0);
    unsigned *ids=coverageDraft.exceptions;int n=0;
    for(int j=0;j<64&&ids[j];j++)if((ids[j]>>28)!=i+1)ids[n++]=ids[j];
    while(n<64)ids[n++]=0;
    editedFamilies&=~bit;
}
static int familyState(int i){
    for(int j=0;j<64&&coverageDraft.exceptions[j];j++)
        if((coverageDraft.exceptions[j]>>28)==i+1)return BST_INDETERMINATE;
    return (coverageDraft.targets>>i)&1;
}
static INT_PTR CALLBACK coverageProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    int n=COUNT_OF(maskNames);
    if(msg==WM_INITDIALOG){
        SetWindowTextA(w,"Tape coverage");
        RECT r={0,0,434,270};AdjustWindowRect(&r,GetWindowLongA(w,GWL_STYLE),0);
        SetWindowPos(w,NULL,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER);
        field(w,0,"STATIC","Check to cover. Use ... to choose individual objects.",12,10,410,0);
        for(int i=0;i<n;i++){
            int x=12+212*(i/6),y=36+29*(i%6);
            field(w,100+i,"BUTTON",i?maskNames[i]:"Staff && braces",x,y,153,BS_3STATE);
            field(w,200+i,"BUTTON","...",x+155,y,39,0);
        }
        field(w,0,"STATIC","Exempt objects always show through.",12,210,410,0);
        field(w,43,"BUTTON","All on",12,236,76,0);field(w,44,"BUTTON","All off",94,236,76,0);
        field(w,IDOK,"BUTTON","OK",258,236,78,BS_DEFPUSHBUTTON);
        field(w,IDCANCEL,"BUTTON","Cancel",342,236,78,0);
    }else if(msg==WM_COMMAND){
        int id=LOWORD(wp);
        if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
        if(id==IDOK){EndDialog(w,1);return TRUE;}
        if(id==43||id==44)for(int i=0;i<n;i++)chooseFamily(i,id==43);
        else if(id>=100&&id<100+n)chooseFamily(id-100,familyState(id-100)!=BST_CHECKED);
        else if(id>=200&&id<200+n)targetDialog(w,id-200);
        else return FALSE;
    }else return FALSE;
    for(int i=0;i<n;i++)CheckDlgButton(w,100+i,familyState(i));
    return TRUE;
}
static void coverageDialog(HWND win){
    if(selected<0||marks[selected].kind!=TAPE)return;
    unsigned next=newInkId();
    for(int i=0;i<nmarks;i++)candidateIds[i]=marks[i].inkId?marks[i].inkId:next++;
    if(next>=0x8000000u)return;
    Mark *m=marks+selected;coverageDraft=*m;coverageDraft.hidden=0;editedFamilies=0;
    struct {DLGTEMPLATE dlg;WORD menu,cls,title;} form={0};
    form.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    form.dlg.cx=226;form.dlg.cy=145;
    choosingCoverage=1;
    int ok=DialogBoxIndirectParamA(GetModuleHandleA(NULL),&form.dlg,win,coverageProc,0)==1;
    choosingCoverage=0;
    if(ok&&saveBatch(m->a)){
        for(int j=0;j<nmarks;j++)if((markMask(marks[j].kind)&editedFamilies)&&marks[j].kind!=TAPE)
            marks[j].inkId=candidateIds[j];
        m->targets=coverageDraft.targets;CopyMemory(m->exceptions,coverageDraft.exceptions,sizeof m->exceptions);
    }
    SetFocus(win);InvalidateRect(win,NULL,FALSE);
}
