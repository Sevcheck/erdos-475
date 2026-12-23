/* Erdos #475 parity experiment, exact mode.
   For every zero-sum A in F_p^* (one rep per dilation class) and every split
   A = Z1 u Z2 (both zero-sum, nonempty, Z1 holds A's smallest element),
   enumerate ALL valid orderings sigma of A (partial sums s1..sk distinct) and record:
   - shuffle-valid: restrictions of sigma to Z1 and Z2 are valid orderings
   - runs: maximal blocks of Z1/Z2 elements (linear), and cyclic runs
   - inv = #(x in Z1, y in Z2, y before x); parity tallies
   Also (Q1 universal): for every pair of valid orderings (pi1,pi2) of Z1,Z2,
   does some interleaving (order-preserving) give a valid ordering of A?
   Enumeration uses rotation closure (A zero-sum): we enumerate sigma with a[0]
   first and expand the k rotations analytically.
   Usage: exact p kmax [univ=1]                                            */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef unsigned long long u64;
static int p, k, a[32], kmaxg, douniv;
static int nsplit; static uint32_t smask[200000];
/* per split stats */
static u64 nall[200000], nshuf[200000], parA[200000][2], parS[200000][2];
static int minA[200000], minS[200000];
static u64 runhistA[40], runhistS[40]; /* linear runs, over all sigma (rotations included) */
static int sigma[32];
static void record(void){
  for(int s=0;s<nsplit;s++){
    uint32_t z=smask[s];
    int sd[32]; int n1=0,n2=0;
    for(int i=0;i<k;i++){sd[i]=(z>>sigma[i])&1; if(sd[i])n1++; else n2++;}
    /* restrictions */
    uint32_t m1=0,m2=0; int s1=0,s2=0, ok=1;
    for(int i=0;i<k&&ok;i++){int x=a[sigma[i]];
      if(sd[i]){s1=(s1+x)%p; if(m1>>s1&1) ok=0; m1|=1u<<s1;}
      else {s2=(s2+x)%p; if(m2>>s2&1) ok=0; m2|=1u<<s2;}}
    int cr=0; for(int i=0;i<k;i++) if(sd[i]!=sd[(i+k-1)%k]) cr++;
    long inv=0; int c2=0; for(int i=0;i<k;i++){ if(sd[i]) inv+=c2; else c2++; }
    u64 pe=0,po=0;
    for(int r=0;r<k;r++){ /* rotation starting at r */
      int lr = cr + (sd[r]==sd[(r+k-1)%k]?1:0);
      if(inv&1) po++; else pe++;
      runhistA[lr]++; if(ok) runhistS[lr]++;
      /* move sigma[r] to end */
      if(sd[r]) inv+=n2; else inv-=n1;
    }
    nall[s]+=k; parA[s][0]+=pe; parA[s][1]+=po;
    if(cr<minA[s]) minA[s]=cr;
    if(ok){ nshuf[s]+=k; parS[s][0]+=pe; parS[s][1]+=po; if(cr<minS[s]) minS[s]=cr; }
  }
}
static u64 nvalid;
static void dfs(int d, uint32_t used, int sum, uint32_t sm){
  if(d==k){ nvalid++; record(); return; }
  for(int i=1;i<k;i++) if(!(used>>i&1)){
    int ns=(sum+a[i])%p; if(sm>>ns&1) continue;
    if(ns==0 && d<k-1) continue; /* final sum is 0, so 0 must be last */
    sigma[d]=i; dfs(d+1,used|1u<<i,ns,sm|1u<<ns);
  }
}
/* enumerate valid orderings of a subset (as list of values) */
static int vlist_n; static signed char *vlist; static int vcap;
static int sub[32], subn, tmp[32];
static void vdfs(int d, uint32_t used, int sum, uint32_t sm){
  if(d==subn){ if(vlist_n>=vcap){vcap=vcap?vcap*2:1024; vlist=realloc(vlist,(size_t)vcap*32);} memcpy(vlist+(size_t)vlist_n*32,tmp,0); for(int i=0;i<subn;i++) vlist[(size_t)vlist_n*32+i]=tmp[i]; vlist_n++; return; }
  for(int i=0;i<subn;i++) if(!(used>>i&1)){ int ns=(sum+sub[i])%p; if(sm>>ns&1) continue; tmp[d]=sub[i]; vdfs(d+1,used|1u<<i,ns,sm|1u<<ns); }
}
static signed char *L1,*L2; static int n1,n2,l1,l2;
static int mdfs(const signed char*P,const signed char*Q,int i,int j,int sum,uint32_t sm){
  if(i==l1&&j==l2) return 1;
  if(i<l1){int ns=(sum+P[i])%p; if(!(sm>>ns&1)) if(mdfs(P,Q,i+1,j,ns,sm|1u<<ns)) return 1;}
  if(j<l2){int ns=(sum+Q[j])%p; if(!(sm>>ns&1)) if(mdfs(P,Q,i,j+1,ns,sm|1u<<ns)) return 1;}
  return 0;
}
int main(int argc,char**argv){
  p=atoi(argv[1]); kmaxg=atoi(argv[2]); douniv=argc>3?atoi(argv[3]):1;
  int g=0; for(int c=2;c<p;c++){int x=1,ord=0; do{x=x*c%p;ord++;}while(x!=1); if(ord==p-1){g=c;break;}}
  int lg[64],pw[64]; {int x=1; for(int e=0;e<p-1;e++){pw[e]=x; lg[x]=e; x=x*g%p;}}
  int n=p-1;
  /* global aggregates */
  long nA=0,nS=0, Q1fail=0, univPairs=0, univFail=0, univSplitsAllOk=0, univSplits=0;
  long minAhist[40]={0}, minShist[40]={0}, minLess4=0;
  long parSplitBoth=0, parSplitOnly=0, parSplitNone=0, evenevenSplits=0, eeBoth=0;
  long biasZero=0, biasNonzero=0;
  for(uint32_t m=1;m<(1u<<n);m++){
    int kk=__builtin_popcount(m); if(kk<4||kk>kmaxg) continue;
    int s=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) s+=x; if(s%p) continue;
    /* canonical under dilation: log-space rotation */
    uint32_t lm=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) lm|=1u<<lg[x];
    int canon=1; for(int r=1;r<n;r++){ uint32_t rot=((lm>>r)|(lm<<(n-r)))&((1u<<n)-1);
      uint32_t mm=0; for(int e=0;e<n;e++) if(rot>>e&1) mm|=1u<<(pw[e]-1);
      if(mm<m){canon=0;break;} }
    if(!canon) continue;
    k=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) a[k++]=x;
    nsplit=0;
    for(uint32_t z=1; z<(1u<<k)-1; z+=2){ int t=0; for(int i=0;i<k;i++) if(z>>i&1) t+=a[i]; if(t%p==0) smask[nsplit++]=z; }
    if(!nsplit) continue;
    for(int i=0;i<nsplit;i++){nall[i]=nshuf[i]=parA[i][0]=parA[i][1]=parS[i][0]=parS[i][1]=0;minA[i]=minS[i]=99;}
    nvalid=0; sigma[0]=0; dfs(1,1u,a[0]%p,1u<<(a[0]%p));
    nA++;
    for(int i=0;i<nsplit;i++){
      nS++; int c1=__builtin_popcount(smask[i]), c2=k-c1;
      if(nshuf[i]==0){ Q1fail++; printf("Q1FAIL p=%d A={",p); for(int j=0;j<k;j++) printf("%d%s",a[j],j<k-1?",":""); printf("} Z1={"); for(int j=0;j<k;j++) if(smask[i]>>j&1) printf("%d,",a[j]); printf("} nvalid=%llu\n",nvalid*k);} 
      minAhist[minA[i]]++; if(nshuf[i]) minShist[minS[i]]++; if(minA[i]<4) minLess4++;
      if(nshuf[i]){ if(parS[i][0]&&parS[i][1]) parSplitBoth++; else parSplitOnly++; } else parSplitNone++;
      if(c1%2==0&&c2%2==0){ evenevenSplits++; if(parS[i][0]&&parS[i][1]) eeBoth++;
        if(nshuf[i]) { if(parS[i][0]==parS[i][1]) biasZero++; else biasNonzero++; } }
      if(minS[i]>4 && nshuf[i]) { printf("MINS>4 p=%d A={",p); for(int j=0;j<k;j++) printf("%d,",a[j]); printf("} Z1={"); for(int j=0;j<k;j++) if(smask[i]>>j&1) printf("%d,",a[j]); printf("} minS=%d minA=%d\n",minS[i],minA[i]); }
      if(douniv){
        /* all valid orderings of Z1, Z2 */
        subn=0; for(int j=0;j<k;j++) if(smask[i]>>j&1) sub[subn++]=a[j];
        vlist_n=0; vdfs(0,0,0,0); l1=subn; n1=vlist_n; L1=malloc((size_t)n1*32); memcpy(L1,vlist,(size_t)n1*32);
        subn=0; for(int j=0;j<k;j++) if(!(smask[i]>>j&1)) sub[subn++]=a[j];
        vlist_n=0; vdfs(0,0,0,0); l2=subn; n2=vlist_n; L2=malloc((size_t)n2*32); memcpy(L2,vlist,(size_t)n2*32);
        long f=0;
        for(int x=0;x<n1;x++) for(int y=0;y<n2;y++){ univPairs++; if(!mdfs(L1+(size_t)x*32,L2+(size_t)y*32,0,0,0,0)) f++; }
        univFail+=f; univSplits++; if(!f) univSplitsAllOk++;
        if(f) printf("UNIV p=%d k=%d |Z1|=%d |Z2|=%d pairs=%ld failing=%ld\n",p,k,l1,l2,(long)n1*n2,f);
        free(L1); free(L2);
      }
      printf("SPLIT A={"); for(int j=0;j<k;j++) printf("%d%s",a[j],j<k-1?",":""); printf("} Z1={"); { int f1=1; for(int j=0;j<k;j++) if(smask[i]>>j&1){printf(f1?"%d":",%d",a[j]); f1=0;} } printf("} ");
      printf("p=%d k=%d c1=%d c2=%d nall=%llu nshuf=%llu minA=%d minS=%d parS=%llu/%llu parA=%llu/%llu\n",p,k,c1,c2,nall[i],nshuf[i],minA[i],minS[i]==99?-1:minS[i],parS[i][0],parS[i][1],parA[i][0],parA[i][1]);
    }
    fflush(stdout);
  }
  printf("SUMMARY p=%d sets(dilation classes, |A|>=4, with a split)=%ld splits=%ld\n",p,nA,nS);
  printf("Q1: splits with no shuffle-valid ordering=%ld\n",Q1fail);
  if(douniv) printf("Q1univ: pairs=%ld failing pairs=%ld splits where every pair works=%ld/%ld\n",univPairs,univFail,univSplitsAllOk,univSplits);
  printf("Q2: splits with min runs<4: %ld\n  min runs over all valid sigma:",minLess4); for(int r=0;r<40;r++) if(minAhist[r]) printf(" %d:%ld",r,minAhist[r]);
  printf("\n  min runs over shuffle-valid sigma:"); for(int r=0;r<40;r++) if(minShist[r]) printf(" %d:%ld",r,minShist[r]);
  printf("\n  linear-run histogram all sigma:"); for(int r=0;r<40;r++) if(runhistA[r]) printf(" %d:%llu",r,runhistA[r]);
  printf("\n  linear-run histogram shuffle-valid:"); for(int r=0;r<40;r++) if(runhistS[r]) printf(" %d:%llu",r,runhistS[r]);
  printf("\nQ3: splits both parities among shuffle-valid=%ld, one parity only=%ld, no shuffle=%ld\n",parSplitBoth,parSplitOnly,parSplitNone);
  printf("  even/even splits=%ld, of which both parities=%ld; exact 50/50 tie=%ld, unequal=%ld\n",evenevenSplits,eeBoth,biasZero,biasNonzero);
  return 0;
}
