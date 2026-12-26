/* All distances are in the reference staff's tenths of a space.
   Retain the established binary anchors. Interpolate once, without
   repeatedly rounding down odd durations between them. */
static int rhythmWeight(int ticks){
    int base=16,w=100;
    while(ticks>=base*2){w=w*8/5;base*=2;}
    return ticks<=base?w:w+w*3*(ticks-base)/(5*base);
}

typedef struct {
    int weight,minimum,protectedWidth,width,optical;
} SpacingSpring;

/* A spanning minimum is shared across intervening onsets. Adding only
   the deficit keeps earlier constraints valid, including overlapping ones. */
static void spanMinimum(SpacingSpring *v,int count,int distance){
    int target=distance;
    int active=0;
    for(int i=0;i<count;i++){distance-=v[i].minimum;if(v[i].weight)active++;}
    for(int i=0;i<count&&distance>0;i++)if(v[i].weight){
        int add=distance/active--;
        v[i].minimum+=add;distance-=add;
    }
    /* Preserve the span during compression without locking every interval
       to its full clearance. Allocate only within each spring's capacity. */
    int capacity=0;
    for(int i=0;i<count;i++){
        target-=v[i].protectedWidth;
        capacity+=v[i].minimum-v[i].protectedWidth;
    }
    for(int i=0;i<count&&target>0&&capacity>0;i++){
        int share=v[i].minimum-v[i].protectedWidth;
        int add=MulDiv(share,target,capacity);
        v[i].protectedWidth+=add;target-=add;capacity-=share;
    }
}

/* A tuplet can alternate between adjacent integer tick durations. Keep
   that run together but never regularize across a barline. */
static void balanceShortRuns(SpacingSpring *v,int n,const int *ticks,
    const unsigned char *signs,const unsigned char *rulesAt,int cap,int spare,int percent){
    if(!percent)return;
    int extra=0;
    for(int i=0;i<n;i++)v[i].optical=0;
    for(int i=0;i<n;){
        int end=i,peak=0,d=ticks[i+1]-ticks[i];
        while(end+1<n&&v[end].weight&&d<=128&&!rulesAt[ticks[end+1]]){
            int duration=ticks[end+1]-ticks[end];
            if(duration!=d&&(d<16||duration<d-1||duration>d+1))break;
            if(signs[ticks[end+1]])peak=max(peak,min(cap,v[end].minimum));
            end++;
        }
        for(int j=i;j<end;j++){
            v[j].optical=max(0,peak-v[j].minimum);
            extra+=v[j].optical;
        }
        i=end==i?i+1:end;
    }
    if(!extra)return;
    int budget=min(extra,spare*percent/100),used=0,last=0;
    for(int i=0;i<n;i++)if(v[i].optical){
        used+=v[i].optical;
        int edge=MulDiv(used,budget,extra);
        v[i].minimum+=edge-last;last=edge;
    }
}

/* Return the shortage at tight clearance. Preserve fixed slots and at
   least one unit of forward movement even if they exceed the plate. */
static int justifySprings(SpacingSpring *v,int n,int room){
    int minimum=0,protectedTotal=0,total=0;
    for(int i=0;i<n;i++){
        v[i].width=0;
        minimum+=v[i].minimum;protectedTotal+=v[i].protectedWidth;
        total+=v[i].weight;
    }
    if(room<minimum){
        int capacity=minimum-protectedTotal,budget=max(0,room-protectedTotal);
        int used=0,last=0;
        for(int i=0;i<n;i++){
            used+=v[i].minimum-v[i].protectedWidth;
            int edge=capacity?MulDiv(used,budget,capacity):0;
            v[i].width=v[i].protectedWidth+edge-last;
            last=edge;
        }
        return minimum-room;
    }
    /* Freeze springs whose share falls below their clearance. */
    int changed=1;
    while(changed&&total){
        changed=0;
        for(int i=0;i<n&&total;i++)if(!v[i].width&&
            MulDiv(room,v[i].weight,total)<v[i].minimum){
            v[i].width=v[i].minimum;
            room-=v[i].width;minimum-=v[i].width;total-=v[i].weight;
            changed=1;
        }
    }
    /* Cumulative rounding keeps the final edge exact. Reserve the remaining
       minima so rounding cannot steal a unit from a later spring. */
    int used=0,last=0;
    for(int i=0;i<n;i++)if(!v[i].width&&v[i].weight){
        used+=v[i].weight;minimum-=v[i].minimum;
        int edge=MulDiv(used,room,total);
        edge=min(room-minimum,max(last+v[i].minimum,edge));
        v[i].width=edge-last;last=edge;
    }
    return 0;
}
