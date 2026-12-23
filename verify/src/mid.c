// Forced internal vertices of STRONG orderings (0,t1..tm all distinct), C subset of F_p^*, T = sum(C) != 0.
// y (not 0, not T) is forced if every strong ordering of C visits y. Classify forced sets vs the midpoint T/2.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint64_t u64;static int p,k,el[64];static u64 rs=88172645463325252ULL;
static inline u64 rng(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs;}
static long nodes,cap=400000000L;
static int greedy(u64 seen0){u64 seen=seen0;int used[64]={0},sum=0;for(int d=0;d<k;d++){int c=0,cand[64];for(int i=0;i<k;i++)if(!used[i]){int ns=(sum+el[i])%p;if(!(seen>>ns&1))cand[c++]=i;}if(!c)return 0;int i=cand[rng()%c];used[i]=1;sum=(sum+el[i])%p;seen|=1ULL<<sum;}return 1;}
static int dfs(int d,int sum,u64 seen,u64 used){if(d==k)return 1;if(++nodes>cap)return -1;for(int i=0;i<k;i++)if(!(used>>i&1)){int ns=(sum+el[i])%p;if(seen>>ns&1)continue;int r=dfs(d+1,ns,seen|1ULL<<ns,used|1ULL<<i);if(r)return r;}return 0;}
static int exists(u64 block){for(int a=0;a<3000;a++)if(greedy(block))return 1;nodes=0;return dfs(0,0,block,0);}
int main(int argc,char**argv){p=atoi(argv[1]);int g;for(g=2;g<p;g++){int x=1,o=0;for(int j=1;j<p;j++){x=x*g%p;if(x==1){o=j;break;}}if(o==p-1)break;}
 int pw[64];pw[0]=1;for(int j=1;j<p-1;j++)pw[j]=pw[j-1]*g%p;int n=p-1;u64 FULL=(1ULL<<n)-1;int inv2=(p+1)/2;
 long cls=0,noStrong=0,unres=0,none=0,onlyMid=0,midPlus=0,noMid=0,asym=0;long bysize[64]={0},midsize[64]={0};int shown=0;
 for(u64 m=1;m<=FULL;m++){int can=1;for(int r=1;r<n;r++){u64 rm=((m>>r)|(m<<(n-r)))&FULL;if(rm<m){can=0;break;}}if(!can)continue;
  k=0;int T=0;for(int j=0;j<n;j++)if(m>>j&1){el[k++]=pw[j];T=(T+pw[j])%p;}if(T==0)continue;cls++;bysize[k]++;
  int r0=exists(1ULL);if(r0<0){unres++;continue;}if(r0==0){noStrong++;continue;}
  u64 F=0;for(int y=1;y<p;y++){if(y==T)continue;int r=exists(1ULL|(1ULL<<y));if(r<0)unres++;else if(r==0)F|=1ULL<<y;}
  int mid=T*inv2%p; // T/2
  // reflection check: F closed under y -> T-y
  for(int y=1;y<p;y++)if(F>>y&1){int z=((T-y)%p+p)%p;if(!(F>>z&1))asym++;}
  if(!F)none++;else if(F==(1ULL<<mid)){onlyMid++;midsize[k]++;}else if(F>>mid&1)midPlus++;else noMid++;
  if(F&&shown<30){shown++;printf("C={");for(int i=0;i<k;i++)printf("%d%s",el[i],i<k-1?",":"");printf("} k=%d T=%d T/2=%d forced={",k,T,mid);for(int y=0;y<p;y++)if(F>>y&1)printf(" %d",y);printf(" }\n");}
 }
 printf("p=%d classes(T!=0)=%ld no-strong=%ld unresolved=%ld | forced: none %ld, exactly {T/2} %ld, T/2 plus others %ld, without T/2 %ld | reflection violations %ld\n",p,cls,noStrong,unres,none,onlyMid,midPlus,noMid,asym);
 printf("  sizes k with forced {T/2}:");for(int i=1;i<64;i++)if(midsize[i])printf(" k=%d:%ld/%ld",i,midsize[i],bysize[i]);printf("\n");}
