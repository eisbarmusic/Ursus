/* Inclusive onset selection. Reject a partial pattern before taking an undo slot. */
static int rangeEnd(int a,int l,int r){
    if(r==tail(a)&&r>l)r=previous(a,r);
    return r;
}
static int rangeCounts(int *events,int *labels){
    int count=0,a=s.staff,l=min(anchor,s.t),r=max(anchor,s.t);
    *events=*labels=0;
    if(!ranged())return 0;
    for(int t=l;t<=r;t++)if(s.notes[a][t].dur)(*events)++;
    for(int i=0;i<nmarks;i++){
        Mark *m=marks+i;
        if(m->a==a&&m->t>=l&&m->end<=r){count++;if(m->kind==WORDS)(*labels)++;}
    }
    return count;
}
static int decimal(const char *v);
static int prefix4(const char *v,const char *p){for(int i=0;i<4;i++)if(v[i]!=p[i])return 1;return 0;}
static int patternCommand(const char *v){
    int group=!lstrcmpA(v,"GRP")||!prefix4(v,"GRP ");
    if(!group&&lstrcmpA(v,"RPT")&&prefix4(v,"RPT "))return 0;
    int count=v[3]?decimal(v+4):group?3:1;
    if(!ranged()||(!group&&s.preview)||count<(group?2:1)||count>99){
        notice=group?"Select notes and use GRP 2 to GRP 99.":"Select a passage in Input. Use RPT 1 to RPT 99.";return 1;
    }
    int a=s.staff,l=min(s.t,anchor),r=rangeEnd(a,l,max(s.t,anchor));
    Event *row=s.notes[a];
    if(r<l||!row[l].dur||!row[r].dur||(row[l].slot.unit?slotStart(l,row+l)!=l:row[l].index)||(row[r].slot.unit?slotStop(r,row+r)!=r+row[r].dur:row[r].index+1<row[r].actual)||
       (beamOwner(a,l)>=0&&beamOwner(a,l)<l)){notice="Select complete events, beams and tuplets.";return 1;}
    int end=r+row[r].dur,len=end-l,first=l,n=0;
    for(int t=l;t<end;t+=row[t].dur){
        if(!row[t].dur||row[t].beamEnd>r){notice="Select a continuous passage with complete beams.";return 1;}
        if(group){
            if(written(row+t)>=WHOLE/4){
                notice="Each group needs consecutive short notes or rests.";return 1;
            }
        }
        n++;
    }
    if(group){
        if(n%count){notice="Selection must contain complete groups.";return 1;}
        if(!saveBatch(a))return 1;
        n=0;
        for(int t=l;t<end;t+=row[t].dur){
            row[t].beamEdge=row[t].beamEnd=0;row[t].adjustL=row[t].adjustR=0;
            if(!(n%count))first=t;
            if(!(++n%count))row[first].beamEnd=t;
        }
        if(s.preview)CopyMemory(draft.notes[a]+l,row+l,len*sizeof(Event));
        notice="Beam groups applied";return 1;
    }
    if(end+len*count>endOf(a)){notice="Not enough room after the selection.";return 1;}
    for(int t=end;t<end+len*count;t++)if(row[t].dur||row[t].clef||row[t].countGrace){
        notice="Repeat destination is occupied.";return 1;
    }
    for(int i=1;i<=count;i++)for(int t=l;t<end;t+=row[t].dur){
        int at=t+i*len,bar=barAt(&cfg,a,at),stop=barStart(&cfg,a,bar+1);
        if((row[t].barRest&&(at!=barStart(&cfg,a,bar)||at+row[t].dur!=stop))||at+row[t].dur>stop||
           (row[t].slot.unit?slotStop(at,row+t)>stop:row[t].actual&&!row[t].index&&at+row[t].normal*row[t].written>stop)){
            notice="A repeat would split an event, tuplet or beam.";return 1;
        }
    }
    if(!saveBatch(a))return 1;
    for(int i=1;i<=count;i++)for(int t=l;t<end;t+=row[t].dur){
        Event *e=row+t+i*len;*e=row[t];
        if(e->beamEnd||e->beamEdge)e->beamEnd+=i*len;
    }
    cancelSpan();s.t=end+len*count;s.aligned=s.chord=s.rest=0;notice="Passage repeated with beams";return 1;
}


