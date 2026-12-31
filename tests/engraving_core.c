/* Standalone C99 checks. No Windows SDK, music fonts or window handles. */
#include <assert.h>
#include <stdio.h>
#include "../prototype/engraving_core.h"

static unsigned seed=846;
static unsigned sample(unsigned n){
    seed=1664525u*seed+1013904223u;
    return (seed>>8)%n;
}

static void columns(void){
    UrsusColumnWork work;
    UrsusVoice v[URSUS_VOICES]={0};
    int x[URSUS_VOICES],again[URSUS_VOICES];
    assert(!ursusColumns(v,URSUS_VOICES+1,&work,x));
    v[0].count=URSUS_HEADS+1;assert(!ursusColumns(v,1,&work,x));
    for(int trial=0;trial<10000;trial++){
        int n=trial%100==0?URSUS_VOICES:2+sample(7);
        for(int i=0;i<n;i++){
            UrsusVoice *p=v+i;
            p->count=1+sample(URSUS_HEADS);p->home=i;p->up=sample(2);
            p->crossGap=6;p->dots=6*sample(4);p->stemless=sample(8)==0;
            for(int k=0;k<2;k++)for(int l=0;l<2;l++)p->headClearance[k][l]=14+5*k+13*l;
            for(int h=0;h<p->count;h++)
                p->heads[h]=(UrsusHead){sample(4),20+2*h+(int)sample(2),(int)sample(2),5};
        }
        assert(ursusColumns(v,n,&work,x));
        assert(ursusColumns(v,n,&work,again));
        for(int i=0;i<n;i++){
            assert(x[i]>=0&&x[i]==again[i]);
            for(int j=0;j<i;j++){
                int d=ursusDistance(v+j,v+i),actual=x[i]-x[j];
                assert((actual<0?-actual:actual)>=(d<0?-d:d));
            }
        }
    }
}

static void springs(void){
    SpacingSpring s[64];
    int ticks[65];unsigned char signs[8193]={0},rules[8193]={0};
    for(int i=0;i<=64;i++){ticks[i]=128*i;signs[ticks[i]]=i%3==1;rules[ticks[i]]=i%16==0;}
    for(int trial=0;trial<20000;trial++){
        int n=2+sample(63),room=sample(3200),sum=0,required=0,protectedSum=0;
        for(int j=0;j<n;j++){
            int w=sample(5)?rhythmWeight(16<<sample(7)):0;
            int m=w?1+sample(40):0;
            s[j]=(SpacingSpring){w,m,w?1+(int)sample(m):0,0,0};
        }
        s[0].weight=100;s[0].minimum=10;s[0].protectedWidth=2;
        spanMinimum(s,n,72);
        balanceShortRuns(s,n,ticks,signs,rules,30,40,75);
        int shortfall=justifySprings(s,n,room);
        for(int j=0;j<n;j++){
            assert(s[j].width>=s[j].protectedWidth);
            if(!shortfall)assert(s[j].width>=s[j].minimum);
            sum+=s[j].width;required+=s[j].minimum;protectedSum+=s[j].protectedWidth;
        }
        assert(shortfall==spMax(0,required-room));
        assert(sum==spMax(room,protectedSum));
    }
}

int main(void){
    int x;
    assert(ursusWorkspace("SET",0)==URSUS_SETUP&&ursusWorkspace("SET",1)==URSUS_STAY);
    assert(ursusWorkspace("ASM",0)==ursusWorkspace("LAY",1));
    assert(ursusWorkspace("ENGRAVE",1)==URSUS_ENGRAVE&&ursusWorkspace("INP",1)==URSUS_INPUT);
    assert(ursusSpacingCommand("COL").op==URSUS_RULER);
    assert(ursusSpacingCommand("COL -0.125").value==-5);
    assert(ursusSpacingCommand("XOF 80").op==URSUS_EVENT_X);
    assert(ursusSpacingCommand("XOF -80.025").op==URSUS_BAD_OFFSET);
    assert(ursusSpacingCommand("COLOR").op==URSUS_OTHER);
    assert(ursusGroupKind("BRC3")==ursusGroupKind("BRACE3"));
    assert(ursusGroupKind("BRK")==2&&ursusGroupKind("SBK")==7);
    assert(readOffset("-.025",&x)&&x==-1);
    assert(!readOffset("80.0001",&x)&&!readOffset("1.1.1",&x));
    UrsusSign sign[]={{0,31,1,17,18},{0,30,1,17,18},{1,31,1,17,18},{0,35,1,17,18}};
    int cols[4];
    assert(ursusSigns(sign,4,cols,0,100)==3);
    assert(ursusSigns(sign,4,cols,1,70)==2);
    columns();springs();
    puts("Passed 10000 column configurations and 20000 spring configurations.");
    return 0;
}
