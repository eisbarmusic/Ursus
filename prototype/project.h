/* .urs v4: little-endian prototype snapshots. Only occupied ticks are stored.
   Read into staging memory and validate before touching the active draft. */
#include <commdlg.h>
typedef struct {
    DWORD magic,version,checksum;
    int count,markCount,aligned;
    SystemSpec spec;
} Project;
typedef struct {int a,t;Event e;} Onset;
/* Versions 1 and 2 have the same fixed onset prefix. */
#define OLD_ONSET ((unsigned)FIELD_OFFSET(Onset,e.signX))
static unsigned onsetSize(unsigned version){return version<3?OLD_ONSET:version==3?FIELD_OFFSET(Onset,e.countGrace):sizeof(Onset);}
static unsigned markSize(unsigned version){return version==1?OLD_MARK_SIZE:version<4?FIELD_OFFSET(Mark,cue):sizeof(Mark);}
static DWORD checksum(Project *p,DWORD size){
    DWORD h=2166136261u;
    for(DWORD i=12;i<size;i++)h=(h^((BYTE *)p)[i])*16777619u;
    return h;
}
static int validMeter(int n,int d){return n>=1&&n<=16&&d>=1&&d<=32&&!(d&(d-1));}
static int validProject(Project *p,DWORD size){
    SystemSpec *c=&p->spec;
    if(p->magic!=0x31535255||(p->version<1||p->version>4)||p->count<0||p->count>STAVES*LIMIT||
       p->markCount<0||p->markCount>MAXMARK||
       size!=sizeof *p+p->count*onsetSize(p->version)+p->markCount*markSize(p->version)||
       checksum(p,size)!=p->checksum)return 0;
    if(c->count<1||c->count>STAVES||c->bars<1||c->bars>6||
       !validMeter(c->num,c->den)||c->group<0||c->group>GROUPS||
       c->keySig < -7||c->keySig>7||(unsigned)c->plate>5000||
       (unsigned)c->left>5000||(unsigned)c->right>5000||(unsigned)c->gap>5000)return 0;
    for(int j=0;j<c->group;j++){
        Group g=c->layers[j];
        if(g.top<0||g.bottom<=g.top||g.bottom>=c->count||g.kind<1||g.kind>2)return 0;
    }
    for(int a=0;a<STAVES;a++){
        if((unsigned)c->gaps[a]>5000||(unsigned)c->leftInset[a]>5000||
           (unsigned)c->rightInset[a]>5000||(c->ras[a]&&(c->ras[a]<100||c->ras[a]>10000)))return 0;
        for(int j=0;j<6;j++){
            Signature q=c->change[a][j];
            if(q.key>15||(q.num&&!validMeter(q.num,q.den)))return 0;
        }
        if(a<c->count&&barStart(c,a,c->bars)>LIMIT)return 0;
    }
    BYTE *o=(BYTE *)(p+1);
    int prev=-1,next=0;
    for(int i=0;i<p->count;i++){
        Onset record={0};unsigned bytes=onsetSize(p->version);
        CopyMemory(&record,o+i*bytes,bytes);
        int a=record.a,t=record.t;Event *e=&record.e;
        if(a<0||a>=c->count||a<prev||t<0||t>=barStart(c,a,c->bars)||(a==prev&&t<next)||
           t+e->dur>barStart(c,a,barAt(c,a,t)+1)||e->n>MAXNOTES||e->dots>4||
           e->clef>2||e->actual>9||e->normal>9||e->written>4096||
           (e->actual&&(!e->written||!e->normal||e->index>=e->actual))||
           (e->beamEnd&&(e->beamEnd<=t||e->beamEnd>=barStart(c,a,c->bars)))||
           (!e->dur&&((!e->clef&&!e->countGrace)||e->n||e->beamEnd)))return 0;
        if(e->countGrace>MAX_GRACE||e->cue>1)return 0;
        for(int j=0;j<e->countGrace;j++){
            Grace *g=e->grace+j;
            if(g->pitch>60||g->level>7||g->sign>5||g->slash>1||g->cue>1)return 0;
        }
        for(int j=0;j<e->n;j++)if(e->p[j]>60||e->signX[j]<-3200||e->signX[j]>3200)return 0;
        prev=a;next=t+max(1,e->dur);
    }
    for(int i=0;i<p->markCount;i++){
        Mark *m=(Mark *)((o+p->count*onsetSize(p->version))+i*markSize(p->version));
        if(p->version>=4&&(unsigned)m->cue>1)return 0;
        if(p->version>=2){
            RichLabel *q=&m->rich;
            if(q->count<0||q->count>RUNS||q->chars[255])return 0;
            for(int j=0;j<q->count;j++){
                TextRun *r=&q->run[j];
                if(r->start<0||r->start>=lstrlenW(q->chars)||r->family[LF_FACESIZE-1]||
                   r->twips<20||r->twips>10000||(j?r->start<=q->run[j-1].start:r->start!=0))return 0;
            }
        }
        if(m->a<0||m->a>=c->count||m->t<0||m->end<m->t||
           m->end>=barStart(c,m->a,c->bars)||m->kind<SLUR||m->kind>(p->version==1?ORNAMENT:DIMIN)||
           (m->side!=1&&m->side!=-1)||m->text[sizeof m->text-1])return 0;
        for(int j=0;j<=4;j++)if(m->delta[j].x < -50000||m->delta[j].x>50000||
            m->delta[j].y < -50000||m->delta[j].y>50000)return 0;
    }
    return 1;
}
static int saveProject(const WCHAR *path){
    Score *src=s.preview?&draft:&s;
    int count=0,version=2;
    for(int a=0;a<cfg.count;a++)for(int t=0;t<endOf(a);t++)
        if(src->notes[a][t].dur||src->notes[a][t].clef||src->notes[a][t].countGrace){
            Event *e=&src->notes[a][t];count++;
            for(int j=0;j<e->n;j++)if(e->signX[j])version=max(3,version);
            if(e->cue||e->countGrace)version=4;
        }
    for(int i=0;i<nmarks;i++)if(marks[i].cue)version=4;
    DWORD size=sizeof(Project)+count*onsetSize(version)+nmarks*markSize(version);
    Project *p=GlobalAlloc(GPTR,size);if(!p)return 0;
    p->magic=0x31535255;p->version=version;p->count=count;p->spec=cfg;
    p->aligned=src->aligned;p->markCount=nmarks;
    BYTE *o=(BYTE *)(p+1);
    for(int a=0;a<cfg.count;a++)for(int t=0;t<endOf(a);t++){
        Event *e=&src->notes[a][t];
        if(e->dur||e->clef||e->countGrace){Onset item={a,t,*e};CopyMemory(o,&item,onsetSize(version));o+=onsetSize(version);}
    }
    for(int i=0;i<nmarks;i++){CopyMemory(o,marks+i,markSize(version));o+=markSize(version);}
    p->checksum=checksum(p,size);
    WCHAR tmp[MAX_PATH];int ok=0;
    if(validProject(p,size)&&lstrlenW(path)<MAX_PATH-5){
        lstrcpyW(tmp,path);lstrcatW(tmp,L".tmp");
        HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f!=INVALID_HANDLE_VALUE){
            DWORD done;
            ok=WriteFile(f,p,size,&done,NULL)&&done==size&&FlushFileBuffers(f);
            CloseHandle(f);
            ok=ok&&MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
            if(!ok)DeleteFileW(tmp);
        }
    }
    GlobalFree(p);return ok;
}
static int openProject(const WCHAR *path){
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    DWORD high=0,size=GetFileSize(f,&high),done;
    Project *p=(!high&&size>=sizeof(Project)&&size<=sizeof(Project)+STAVES*LIMIT*sizeof(Onset)+
                MAXMARK*sizeof(Mark))?GlobalAlloc(GPTR,size):NULL;
    int ok=p&&ReadFile(f,p,size,&done,NULL)&&done==size&&validProject(p,size);
    CloseHandle(f);
    if(ok){
        cfg=p->spec;setup=0;reset();dotStaff=-1;s.aligned=p->aligned;
        BYTE *o=(BYTE *)(p+1);
        for(int i=0;i<p->count;i++){
            Onset item={0};unsigned bytes=onsetSize(p->version);
            CopyMemory(&item,o+i*bytes,bytes);s.notes[item.a][item.t]=item.e;
        }
        nmarks=p->markCount;
        for(int i=0;i<nmarks;i++){
            ZeroMemory(marks+i,sizeof(Mark));
            CopyMemory(marks+i,(o+p->count*onsetSize(p->version))+i*markSize(p->version),markSize(p->version));
            if(p->version>=2)continue;
            for(int j=0;j<5;j++){marks[i].delta[j].x*=4;marks[i].delta[j].y*=4;}
        }
        s.t=tail(0);s.pitch=center(0);notice="Project opened in Input";
    }
    if(p)GlobalFree(p);
    return ok;
}
static void projectDialog(HWND win,int saving){
    if(saving&&setup){MessageBoxA(win,"Finish setup with INP or DONE before saving.","Ursus",MB_OK);return;}
    HMODULE lib=LoadLibraryW(L"comdlg32.dll");
    typedef BOOL (WINAPI *Picker)(LPOPENFILENAMEW);
    Picker pick=lib?(Picker)GetProcAddress(lib,saving?"GetSaveFileNameW":"GetOpenFileNameW"):NULL;
    WCHAR path[MAX_PATH]={0};
    OPENFILENAMEW dlg={0};dlg.lStructSize=OPENFILENAME_SIZE_VERSION_400W;
    dlg.hwndOwner=win;dlg.lpstrFile=path;dlg.nMaxFile=MAX_PATH;
    dlg.lpstrFilter=L"Ursus project (*.urs)\0*.urs\0";dlg.lpstrDefExt=L"urs";
    dlg.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(saving?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!pick)MessageBoxA(win,"File dialog unavailable.","Ursus",MB_OK);
    else if(pick(&dlg)){
        if(saving){
            if(saveProject(path))notice="Project saved";
            else MessageBoxA(win,"Could not save. Try a different file name or folder.","Ursus",MB_ICONERROR);
        }else if(MessageBoxA(win,"Replace the current draft with the selected project?","Ursus",MB_YESNO|MB_DEFBUTTON2)==IDYES){
            if(openProject(path)){SetWindowTextA(entry,"");SetFocus(win);}
            else MessageBoxA(win,"Unreadable or incompatible Ursus project. Current draft retained.","Ursus",MB_ICONERROR);
        }
        InvalidateRect(win,NULL,FALSE);
    }
    if(lib)FreeLibrary(lib);
}
