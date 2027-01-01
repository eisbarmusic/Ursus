/* Shared test-only entry point, compiled once per revision. All rhythms
   and pitches here are synthetic. No engraving offsets or manual spacing. */
static int spacingProof(void){
    static const int widths[]={720,720,790,580,460,675,675,720,780,780};
    static const int pattern[]={-3,-1,2,1,0,-2,1,3};
    for(int id=0;id<10;id++){
        clearSlices();paper=defaultPaper;cfg=initial;cfg.plate=widths[id];
        cfg.count=id==1?2:1;cfg.bars=(id>=2&&id<=5)||id==7?2:1;cfg.gap=64;
        if(id==1)cfg.bass[1]=1;
        reset();
        if(id==9){
#ifdef BAR_CAPACITY
            cfg.bars=12;cfg.rule[0][12]=BL_FINAL;
            for(int j=0;j<12;j++){
                Event *e=s.notes[0]+j*WHOLE;
                e->dur=WHOLE;e->n=1;e->p[0]=pitchCenter(0,0)+pattern[j%8];
            }
            addMark(STIMME,0,0,2*WHOLE,HAUPT,NULL);
            addMark(STIMME,0,3*WHOLE,6*WHOLE,NEBEN,NULL);
            addMark(STIMME,0,7*WHOLE,7*WHOLE,HAUPT,NULL);
            addMark(STIMME,0,9*WHOLE,9*WHOLE,NEBEN,NULL);
            addMark(STIMME,0,11*WHOLE,11*WHOLE,STIMME_END,NULL);
#else
            continue;
#endif
        }else if(id==8){
            /* Exercise the native line renderer with stems, chords, a
               label gap, both slopes and a reduced-size extension. */
            static const int pitches[]={0,-1,-3,3,2,-4,-2,1};
            for(int j=0;j<8;j++){
                Event *e=s.notes[0]+j*256;
                e->dur=256;e->n=1;e->p[0]=pitchCenter(0,0)+pitches[j];
                if(j==0||j==7){
                    e->n=4;
                    for(int k=0;k<4;k++)e->p[k]=pitchCenter(0,0)-5+3*k;
                }
            }
            addMark(ARP,0,0,0,0,NULL);
            addMark(LIN,0,0,768,0,"tr");
            addMark(GLI,0,256,512,0,NULL);
            addMark(GLI,0,512,768,0,"gliss.");
            addMark(GLI,0,1024,1280,0,NULL);
            addMark(ARP,0,1792,1792,0,NULL);
            addMark(LIN,0,1024,1792,0,"tr");marks[nmarks-1].cue=1;
        }else for(int a=0;a<cfg.count;a++){
            int d=a?128:id<=1?512:id>=6?512:256;
            for(int i=0;i<endOf(a)/d;i++){
                int t=i*d;
                Event *e=s.notes[a]+t;
                e->n=1;e->dur=d;
                if(!a&&((id<=1&&i==2)||(id==7&&i==4)))e->clef=2;
                int center=pitchCenter(a,t);
                e->p[0]=center+pattern[i%8];
                if(a&&i%4==0)e->beamEnd=t+3*d;
                if(id>=2&&id<=4){
                    if(i%4==0)e->beamEnd=t+3*d;
                    if(i==8){
                        e->n=3;e->p[0]=center-2;e->p[1]=center;e->p[2]=center+2;
                        e->accidental[0]=0xe262;e->accidental[1]=0xe261;e->accidental[2]=0xe260;
                    }
                }
                if(id==5){
                    e->p[0]=center-5+(i&1);
                    if(i==0||i==4||i==10||i==12)e->beamEnd=t+(i==4?5:i==10?1:3)*d;
                }
                if(id==6)e->p[0]=center+(i<2?-1:1)*(i==0||i==3?11:8);
            }
        }
        WCHAR path[64];wsprintfW(path,L"spacing-%d.pdf",id);
        preview();
        if(!exportScore(path,OUT_PDF,1))return 100+id;
    }
    return 0;
}
