typedef struct {int a,t,left,right,g;POINT p[2];} BeamHit;
static BeamHit hits[512];
static int hitCount,dragging,originY,originL,originR,beamMouseX,beamDragX;
static int virtualHandle(void){
    if(editA<0||editGrace||!editSide)return 0;
    return s.notes[editA][editT].beamEdge==(editSide==1?-1:1);
}
static int autoL,autoR,baseL,baseR;
static void rememberBeam(int a,int t,int l,int r){
    baseL=l;baseR=r;
    if(editA==a&&editT==t&&!editGrace){autoL=l;autoR=r;}
}
static int snapOffset(int value,int natural,int step){
    int v=natural+value,closest=v,cost=100;
    if(grid||!penStyle.snap||magnitude(v)>40+style.beam)return value;
    for(int i=-40;i<=40;i+=20)for(int j=-1;j<=1;j++){
        int q=i+j*style.beam,d=magnitude(v-q);
        if(step&&step*(q-v)<0)continue;
        if(d<cost){closest=q;cost=d;}
    }
    return closest-natural;
}
static void recordBeam(int a,int t,int x1,int y1,int x2,int y2){
    if(!s.preview||setup||hitCount>=512)return;
    BeamHit *h=&hits[hitCount++];
    h->g=0;h->a=a;h->t=t;h->left=baseL;h->right=baseR;
    h->p[0].x=x1;h->p[0].y=y1;h->p[1].x=x2;h->p[1].y=y2;
    LPtoDP(dc,h->p,2);
}
static void handles(void){
    for(int i=0;i<hitCount;i++)if(hits[i].a==editA&&hits[i].t==editT&&hits[i].g==editGrace){
        for(int j=0;j<2;j++){
            POINT p=hits[i].p[j];
            box(p.x-4,p.y-4,9,9,TEAL);
            if(editSide&&editSide!=j+1)box(p.x-2,p.y-2,5,5,PAPER);
        }
    }
}
static void chooseBeam(int i,int side){
    BeamHit *h=&hits[i];
    if(editA!=h->a||editT!=h->t||editGrace!=h->g){
        editA=h->a;editT=h->t;editGrace=h->g;
        focusGrace=0;
        if(editGrace){s.staff=editA;s.t=editT;focusAt(editGrace);cancelSpan();}
        editL=s.notes[editA][editT].adjustL;editR=s.notes[editA][editT].adjustR;
        if(editGrace){
            GraceEdit *p=s.notes[editA][editT].small;
            editL=p[editGrace-1].tip;editR=p[p[editGrace-1].end].tip;
        }
    }
    editSide=side;autoL=h->left;autoR=h->right;
    notice="Beam    Tab selects handles    Up/Down moves    Release to apply    Esc cancels a drag";
}
static int hitBeam(int x,int y){
    for(int i=0;i<hitCount;i++){
        POINT *p=hits[i].p;
        if(x<p[0].x-7||x>p[1].x+7)continue;
        int at=p[0].y+MulDiv(x-p[0].x,p[1].y-p[0].y,max(1,p[1].x-p[0].x));
        if(magnitude(y-at)>9)continue;
        chooseBeam(i,magnitude(x-p[0].x)<8?1:magnitude(x-p[1].x)<8?2:0);
        beamMouseX=x;beamDragX=s.notes[editA][editT].beamReach;originY=y;originL=editL;originR=editR;
        return 1;
    }
    return 0;
}
static void adjustBeam(int left,int right,int delta){

    /* Beam endpoints are stored in twentieths. Use the nearest
       representable multiple of the grid for the finer eighth-space step. */
    int step=grid%2?grid:grid/2;
    if(!delta)return;
    if(editSide!=2)editL=max(-80,min(80,snapUnit(left+delta,step)));
    if(editSide!=1)editR=max(-80,min(80,snapUnit(right+delta,step)));
}
static void commitBeamPosition(void){
    if(editA<0||!s.preview)return;
    Event *e=&s.notes[editA][editT];
    if(editGrace){
        int j=editGrace-1,r=e->small[j].end;
        if(!r||r>=e->countGrace)return;
        if(editL==e->small[j].tip&&editR==e->small[r].tip)return;
        if(!saveBatch(editA))return;
        e->small[j].tip=editL;e->small[r].tip=editR;
        CopyMemory(draft.notes[editA][editT].small,e->small,sizeof e->small);
        return;
    }
    if(editL!=e->adjustL)editL=snapOffset(editL,autoL,0);
    if(editR!=e->adjustR)editR=snapOffset(editR,autoR,0);
    int reach=dragging&&virtualHandle()?beamDragX:e->beamReach;
    if(editL==e->adjustL&&editR==e->adjustR&&reach==e->beamReach)return;
    if(!saveBatch(editA)){editL=e->adjustL;editR=e->adjustR;return;}
    e->adjustL=editL;e->adjustR=editR;e->beamReach=reach;
    draft.notes[editA][editT]=*e;
    notice="Beam moved    Ctrl+Z to undo";
}
static int editBeamKey(int k,int shift){
    if(!s.preview||setup)return 0;
    if(editA>=0&&!editGrace&&(k==VK_LEFT||k==VK_RIGHT)){
        Event *owner=&s.notes[editA][editT];
        if(owner->beamEdge&&editSide==(owner->beamEdge<0?1:2)){
            if(saveBatch(editA)){
                owner->beamReach=max(-120,min(120,gridMove(owner->beamReach,(k==VK_LEFT?-1:1)*(shift?40:grid?grid:10))));
                draft.notes[editA][editT]=*owner;
            }
            return 1;
        }
    }
    if((k==VK_LEFT||k==VK_RIGHT)&&hitCount){
        int i=0;
        while(i<hitCount&&(hits[i].a!=editA||hits[i].t!=editT||hits[i].g!=editGrace))i++;
        chooseBeam(i==hitCount?(k==VK_RIGHT?0:hitCount-1):(i+hitCount+(k==VK_RIGHT?1:-1))%hitCount,0);
        return 1;
    }
    if(editA<0)return 0;
    if(k==VK_TAB)editSide=(editSide+(shift?2:1))%3;
    else if(k==VK_UP||k==VK_DOWN){
        int step=k==VK_UP?-1:1;
        adjustBeam(editL,editR,step*(grid?max(shift?10:0,grid%2?grid:grid/2):shift?10:2));
        if(editSide!=2)editL=snapOffset(editL,autoL,step);
        if(editSide!=1)editR=snapOffset(editR,autoR,step);
        commitBeamPosition();
    }
    else if(k==VK_HOME){if(editSide!=2)editL=0;if(editSide!=1)editR=0;commitBeamPosition();}
    else if(k==VK_RETURN){
        commitBeamPosition();editA=-1;
    }else if(k==VK_ESCAPE){
        if(dragging){editL=originL;editR=originR;}
        else if(editSide)editSide=0;
        else{editA=-1;noteFocus=1;}
        notice="";
    }
    else if(k==VK_F3){editA=-1;return 0;}
    else return 0;
    return 1;
}
