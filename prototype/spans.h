/* Endpoint selection is independent of whether it came from a key or a click. */
/* A zero mask selects the whole event. Keep the source address while
   choosing the other end of a tie, even for a reversed range. */
static int chordStaff=-1,chordTick;
static BYTE chordMask[LIMIT+1];
static unsigned selectedMembers(int a,int t){
    if(!s.preview||a!=chordStaff||a<0||t<0||t>=endOf(a))return 0;
    return chordMask[t]&((1u<<s.notes[a][t].n)-1);
}
static void clearMembers(void){if(chordStaff>=0)ZeroMemory(chordMask,sizeof chordMask);chordStaff=-1;}
static void cancelSpan(void){clearMembers();anchor=-1;anchorGrace=selecting=spanEdge=0;}
/* The insertion point after the last duration is not an onset. */
static int rangeStart(int a,int t){
    if(t>0&&!s.notes[a][t].dur&&t==tail(a)){
        int i=previous(a,t);
        if(i>=0)return i;
    }
    return t;
}
static void startFromTail(void){
    if(anchor>=0||graceAt())return;
    int t=rangeStart(s.staff,s.t);
    if(t!=s.t){s.t=t;if(s.notes[s.staff][t].n)s.pitch=s.notes[s.staff][t].p[0];}
}
static int beamRange(int a,int first,int last,int edge){
    if(first<0||(edge?first>last:first>=last)||last>=endOf(a))return 0;
    for(int t=first;t<=last;){
        Event *e=&s.notes[a][t];
        if(!e->dur||written(e)<=0||written(e)>=WHOLE/4)return 0;
        if(t==last)return 1;
        t+=e->dur;
    }
    return 0;
}
static int beamable(int a,int first,int last){
    return beamRange(a,first,last,first>=0&&first<endOf(a)&&s.notes[a][first].beamEdge);
}
static int beamOwner(int a,int t){
    for(int i=t;i>=0;i--)if((s.notes[a][i].beamEnd||s.notes[a][i].beamEdge)&&s.notes[a][i].beamEnd>=t)return i;
    return -1;
}
static void anchorHere(void){
    anchorGrace=graceAt();
    anchor=anchorGrace?s.t:rangeStart(s.staff,s.t);
}
static int hasSpan(void){
    return anchor>=0&&(anchor!=s.t||anchorGrace!=graceAt());
}
static int graceRange(void){return graceAt()||(anchor>=0&&anchorGrace);}
static int graceFirst(void){
    return anchor<s.t||(anchor==s.t&&anchorGrace&&(!graceAt()||anchorGrace<graceAt()));
}
static void commitBeam(void){
    if(graceRange()){
        Event *e=&s.notes[s.staff][s.t];
        int left=min(anchorGrace,graceAt())-1,right=max(anchorGrace,graceAt())-1;
        if(anchor!=s.t||left<0||left==right||right>=e->countGrace){
            notice="Choose two grace notes in one group.";return;
        }
        for(int j=left;j<=right;j++){
            if(e->small[j].trem<0||(j&&e->small[j-1].trem<0)){
                notice="Remove the tremolo pair before beaming.";return;
            }
            if(e->grace[j].level<3){notice="Choose eighth notes or shorter.";return;}
            int owner=graceOwner(e,j);
            if(owner>=0&&owner!=left){notice="Remove the overlapping beam with UNB first.";return;}
        }
        if(!saveBatch(s.staff))return;
        e->small[left].end=right;
        syncGrace();cancelSpan();notice="Beam applied";return;
    }
    int a=s.staff,l=min(anchor,s.t),r=max(anchor,s.t);
    if(spanEdge&&s.preview&&l>=0&&r<endOf(a)){
        /* Engrave fills the unused tail with temporary rests. Do not anchor
           a continuation to an event that will vanish on return to Input. */
        if(spanEdge>0)while(r>l&&!draft.notes[a][r].dur)r=previous(a,r);
        else while(l<r&&!draft.notes[a][l].dur&&s.notes[a][l].dur)l+=s.notes[a][l].dur;
    }
    if(!beamRange(a,l,r,spanEdge)){
        notice="Choose consecutive notes or rests shorter than a quarter on one staff.";return;
    }
    for(int i=l;i<=r;i+=s.notes[a][i].dur){
        int owner=beamOwner(a,i);
        if(owner>=0&&owner!=l){notice="Remove the overlapping beam with UNB first.";return;}
    }
    if(!saveBatch(a))return;s.notes[a][l].beamEdge=spanEdge;s.notes[a][l].beamReach=0;
    s.notes[a][l].beamEnd=r;s.notes[a][l].adjustL=s.notes[a][l].adjustR=0;
    if(s.preview)draft.notes[a][l]=s.notes[a][l];
    cancelSpan();notice="Beam applied";
}
static int graceCommand(const char *v){
    if(!graceRange())return 0;
    Event *e=&s.notes[s.staff][s.t];
    int g=graceAt(),j=g-1;
    if(!lstrcmpA(v,"BEM")){
        if(hasSpan())commitBeam();
        else if(g&&e->grace[j].level>=3){anchorHere();selecting=1;notice="Choose the other beam endpoint.";}
        else notice="Start on an eighth note or shorter.";
        return 1;
    }
    int unbeam=!lstrcmpA(v,"UNB"),flip=!lstrcmpA(v,"FLP"),cue=!lstrcmpA(v,"CUE");
    if(!unbeam&&!flip&&!cue&&lstrcmpA(v,"SU")&&lstrcmpA(v,"SD")&&lstrcmpA(v,"SO"))return 0;
    if(!g||(anchor>=0&&(!anchorGrace||anchor!=s.t||anchorGrace>e->countGrace))){
        notice="Select notes in one grace group.";return 1;
    }
    int lo=anchor<0?j:min(j,anchorGrace-1),hi=anchor<0?j:max(j,anchorGrace-1);
    if(!saveBatch(s.staff))return 1;
    int small=!e->grace[lo].cue;
    for(int i=lo;i<=hi;i++){
        if(cue){e->grace[i].cue=small;continue;}
        int owner=graceOwner(e,i);
        GraceEdit *q=e->small+(owner<0?i:owner);
        if(owner>=0)i=q->end;
        if(unbeam){
            if(owner>=0){e->graceBeamHidden&=~(1<<owner);for(int k=owner;k<=i;k++)e->small[k].cut=0;q->end=0;}
        }else q->stem=flip?(q->stem==2?1:2):v[1]=='U'?1:v[1]=='D'?2:0;
    }
    syncGrace();cancelSpan();notice="Selection updated";return 1;
}
static int inputCommand(const char *v){
    if(graceCommand(v))return 1;
    if(!lstrcmpA(v,"BEM"))startFromTail();
    int a=s.staff,t=s.t;
    Event *e=&s.notes[a][t];
    if(!lstrcmpA(v,"TUP DEL")){removeTuple();return 1;}
    if(!lstrcmpA(v,"TUP OFF")){tupletN=tupletD=0;notice="Tuplet entry cancelled";}
    else if(!lstrcmpA(v,"TUP")||(v[0]=='T'&&v[1]=='U'&&v[2]=='P'&&v[3]==' ')){
        if(lstrlenA(v)==9&&v[4]>='1'&&v[4]<='8'&&v[5]==' '&&v[6]>='2'&&v[6]<='9'&&
           (v[7]==':'||v[7]==' ')&&v[8]>='1'&&v[8]<='9'&&v[6]!=v[8]){
            makeTuple(16<<(v[4]-'1'),v[6]-'0',v[8]-'0');return 1;
        }
        if(lstrlenA(v)!=7||v[4]<'2'||v[4]>'9'||v[5]!=':'||v[6]<'1'||v[6]>'9'||v[4]==v[6]){
            notice="TUP 5 3 2 or TUP 5 3:2 for an eighth-note triplet.";return 1;
        }
        tupletN=v[4]-'0';tupletD=v[6]-'0';notice="Tuplet ready. Enter the first duration.";
    }else if(!lstrcmpA(v,"CHD")){if(s.chord)s.t+=e->dur;s.chord=!s.chord;}
    else if(!lstrcmpA(v,"BEM")){
        if(anchor>=0&&(anchor!=t||spanEdge))commitBeam();
        else if(e->dur&&written(e)<WHOLE/4){anchorHere();selecting=1;notice="Choose other endpoint and press Enter or double-click.";}
        else notice="Start on an eighth note or rest, or shorter.";
    }else if(!lstrcmpA(v,"UNB")){
        int owner=beamOwner(a,t);
        if(owner>=0){if(!saveBatch(a))return 1;for(int i=owner;i<=s.notes[a][owner].beamEnd;i++){
            s.notes[a][i].cut=0;if(s.preview)draft.notes[a][i].cut=0;
        }
        s.notes[a][owner].beamHidden=s.notes[a][owner].beamReach=s.notes[a][owner].beamEdge=s.notes[a][owner].beamEnd=0;if(s.preview)draft.notes[a][owner]=s.notes[a][owner];}
        cancelSpan();notice="Beam selection cleared";
    }else if(!lstrcmpA(v,"SU")||!lstrcmpA(v,"SD")||!lstrcmpA(v,"SO")){
        int direction=v[1]=='U'?1:v[1]=='D'?-1:0;
        if(e->n){
            int owner=beamOwner(a,t);if(owner<0)owner=t;
            if(!saveBatch(a))return 1;s.notes[a][owner].stem=direction;if(s.preview)draft.notes[a][owner]=s.notes[a][owner];
        }else stemMode=direction;
        notice=direction>0?"Stems up":direction<0?"Stems down":"Default stems";
    }else if(v[0]=='C'&&v[1]=='L'&&v[2]=='F'&&v[3]==' '){
        const char *arg=v+4;
        int next=arg[0]=='N'&&arg[1]=='E'&&arg[2]=='X'&&arg[3]=='T'&&arg[4]==' ';
        int id=clefNumber(arg+(next?5:0));
        if(id<0){notice="CLF TR / BA / AL / TE / PE / NONE";return 1;}
        if(next||t==endOf(a)){
            if(cfg.next[a].clef!=id){
                save();history[(head+63)%64].sigIndex=-2;
                cfg.next[a].clef=id;
            }
            notice=id?"Courtesy clef before final barline":"Courtesy clef removed";
            return 1;
        }
        save();e->clef=id;s.aligned=0;
        s.pitch=center(a);notice="Clef updated";
    }else return 0;
    return 1;
}
/* Keep the insertion tick real. Only the selection has a virtual end. */
static int outerOnset(int a,int side){
    int end=endOf(a);
    if(side>0)return previous(a,end);
    for(int i=0;i<end;i++)if(s.notes[a][i].dur)return i;
    return -1;
}
static int spanToEdge(int side){
    int a=s.staff,t=anchor>=0?anchor:rangeStart(a,s.t);
    if(graceRange()||t>=endOf(a)||!s.notes[a][t].dur)return 0;
    int edgeTime=outerOnset(a,side);if(edgeTime<0||edgeTime>=endOf(a))return 0;
    anchor=t;spanEdge=side;s.t=edgeTime;
    s.dots=s.rest=s.pendingSign=0;
    return 1;
}
static int spanKey(int k,int shift){
    if(k==VK_ESCAPE){cancelSpan();return 0;}
    if(k==VK_RETURN&&selecting==1){commitBeam();return 1;}
    if(k==VK_LEFT||k==VK_RIGHT){
        int a=s.staff,old=s.t;
        if(shift&&anchor<0)anchorHere();
        int side=k==VK_LEFT?-1:1;
        if(anchor>=0&&spanEdge){
            if(!shift&&!selecting)cancelSpan();
            else if(side!=spanEdge)spanEdge=0;
            return 1;
        }
        if(!shift&&!selecting)cancelSpan();
        int g=graceAt(),count=s.notes[a][old].countGrace;
        if(!graceMode&&((side<0&&count&&g!=1)||(side>0&&g))){
            int dest=side<0?(g?g-1:count):(g==count?0:g+1);
            focusAt(dest);
            if(!dest&&s.notes[a][old].n)s.pitch=s.notes[a][old].p[0];
            s.dots=s.rest=s.pendingSign=0;
            return 1;
        }
        if(anchor>=0&&!graceRange()&&(side<0?previous(a,old)<0:old>=outerOnset(a,1))&&spanToEdge(side))return 1;
        if(k==VK_LEFT){
            int p=previous(a,old);
            s.t=p<0?0:old<=p+s.notes[a][p].dur?p:p+s.notes[a][p].dur;
        }else if(old<tail(a)){
            if(s.notes[a][old].dur)s.t+=s.notes[a][old].dur;
            else{do{s.t++;}while(s.t<endOf(a)&&!s.notes[a][s.t].dur);}
        }
        Event *e=&s.notes[a][s.t];
        if(e->n)s.pitch=e->p[0];
        if(old!=s.t)focusAt(side>0&&!graceMode&&e->countGrace?1:0);
        s.dots=s.rest=s.pendingSign=0;
        notice=selecting?"Enter to apply the selected range. Esc cancels.":"";
        return 1;
    }
    if(k!=VK_SHIFT&&k!=VK_CONTROL)cancelSpan();
    return 0;
}
