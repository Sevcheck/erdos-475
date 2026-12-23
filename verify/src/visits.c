// Unused-vertex checks. For each dilation-class rep A of F_p^*:
//  (a) AVOID: for every y != T=sum(A): is there a valid ordering whose visited set S={s_1..s_k} misses y?
//  (b) REACH: for every y: is there a valid ordering with y in S?  Compare with subset-sum set Sig*(A).
// Randomized greedy restarts first, exhaustive DFS fallback (node cap), unresolved reported.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
typedef uint64_t u64;
static int p,k,el[64];static u64 rs=88172645463325252ULL;
static inline u64 rng(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs;}
static long nodes,cap;
// mode 0: avoid y (y pre-blocked). mode 1: must visit y (success only if y in seen at end)
static int Y,MODE;
static int greedy(){u64 seen=MODE==0?(1ULL<<Y):0;int used[64]={0},sum=0;
 for(int d=0;d<k;d++){int c=0,cand[64];for(int i=0;i<k;i++)if(!used[i]){int ns=(sum+el[i])%p;if(!(seen>>ns&1))cand[c++]=i;}
  if(!c)return 0;int i=cand[rng()%c];used[i]=1;sum=(sum+el[i])%p;seen|=1ULL<<sum;}
 if(MODE==1&&!(seen>>Y&1))return 0;return 1;}
static int dfs(int d,int sum,u64 seen,u64 used){if(d==k)return MODE==0?1:((seen>>Y)&1);if(++nodes>cap)return -1;
 for(int i=0;i<k;i++)if(!(used>>i&1)){int ns=(sum+el[i])%p;if(seen>>ns&1)continue;int r=dfs(d+1,ns,seen|1ULL<<ns,used|1ULL<<i);if(r)return r;}return 0;}
static int decide(int mode,int y){MODE=mode;Y=y;for(int a=0;a<3000;a++)if(greedy())return 1;nodes=0;cap=200000000L;
 int r=dfs(0,0,mode==0?(1ULL<<y):0,0);return r;} // 1 yes, 0 no, -1 unresolved
int main(int argc,char**argv){p=atoi(argv[1]);int kmax=argc>2?atoi(argv[2]):p-1;int g;for(g=2;g<p;g++){int x=1,o=0;for(int j=1;j<p;j++){x=x*g%p;if(x==1){o=j;break;}}if(o==p-1)break;}
 int pw[64];pw[0]=1;for(int j=1;j<p-1;j++)pw[j]=pw[j-1]*g%p;int n=p-1;u64 FULL=(1ULL<<n)-1;
 long classes=0,avoidFail=0,avoidUnres=0,reachMismatch=0,reachUnres=0,zs=0;
 for(u64 m=1;m<=FULL;m++){if(__builtin_popcountll(m)>kmax)continue;int can=1;for(int r=1;r<n;r++){u64 rm=((m>>r)|(m<<(n-r)))&FULL;if(rm<m){can=0;break;}}if(!can)continue;
  k=0;int T=0;for(int j=0;j<n;j++)if(m>>j&1){el[k++]=pw[j];T=(T+pw[j])%p;}classes++;if(T==0)zs++;
  // subset sums (nonempty, as residues): bitset
  u64 sig=0;for(int i=0;i<k;i++){u64 sh=0;for(int y=0;y<p;y++)if(sig>>y&1)sh|=1ULL<<((y+el[i])%p);sig|=sh|(1ULL<<el[i]);}
  for(int y=0;y<p;y++){
   if(y!=T&&T!=0){int r=decide(0,y);if(r==0){avoidFail++;printf("AVOID-FAIL p=%d y=%d A={",p,y);for(int i=0;i<k;i++)printf("%d ",el[i]);printf("}\n");}if(r<0)avoidUnres++;}
   int inSig=(sig>>y)&1; int r=inSig?decide(1,y):0; // not a subset sum => cannot be a partial sum
   if(r<0)reachUnres++; else if(r!=inSig){reachMismatch++;if(reachMismatch<=15){printf("REACH: y=%d subsetsum=%d reachable=%d A={",y,inSig,r);for(int i=0;i<k;i++)printf("%d ",el[i]);printf("} T=%d\n",T);}}
  }}
 printf("p=%d (k<=%d) classes=%ld zero-sum=%ld | avoid-fail %ld unresolved %ld | reach mismatches %ld unresolved %ld\n",p,kmax,classes,zs,avoidFail,avoidUnres,reachMismatch,reachUnres);}
