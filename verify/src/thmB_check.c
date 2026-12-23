// Verify Theorem B by its own construction: for prime p = 2r+1 and every D in 1..r-1, find a graceful permutation of
// [1..r] whose LAST |difference| is D (heuristic DFS: prefer far values, Walecki-like; random tie-breaks; restarts),
// build the Lemma-2 R-sequencing, scale so the window (d_{r-1}, r, -d_{r-1}) becomes {u,-u,w} for every class with
// a +- pair, and verify the resulting strong ordering of Z_p\{0,u,-u,w} directly.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long long rs=0x1234567ULL; static inline unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)(rs>>11);}
int p,r,a[1024],used[1024],du[1024],D,mode; long nodes,lim;
// build from the END backwards: a[r-1], a[r-2] with |a[r-1]-a[r-2]| = D, then extend leftwards
static int dfs(int k){ // k = number placed (placed at positions r-1, r-2, ..., r-k)
  if(k==r) return 1; if(++nodes>lim) return 0; int cur=a[r-k]; int cand[1024],nc=0;
  for(int v=1;v<=r;v++){ if(used[v])continue; int d=abs(v-cur); if(du[d])continue; if(k==1 && d!=D) continue; if(k>1 && d==D) continue; cand[nc++]=v; }
  // order: larger difference first, with random swaps
  if(mode==0){ for(int i=0;i<nc;i++) for(int j=i+1;j<nc;j++) if(abs(cand[j]-cur)>abs(cand[i]-cur)){int t=cand[i];cand[i]=cand[j];cand[j]=t;}
    for(int i=0;i+1<nc;i++) if(rnd()%4==0){int t=cand[i];cand[i]=cand[i+1];cand[i+1]=t;} }
  else if(mode==1){ for(int i=nc-1;i>0;i--){int j=rnd()%(i+1);int t=cand[i];cand[i]=cand[j];cand[j]=t;} }
  else { // prefer values that keep the largest unused difference reachable: far values first but random among top 3
    for(int i=0;i<nc;i++) for(int j=i+1;j<nc;j++) if(abs(cand[j]-cur)>abs(cand[i]-cur)){int t=cand[i];cand[i]=cand[j];cand[j]=t;}
    for(int i=0;i+2<nc;i++){int j=i+rnd()%3;int t=cand[i];cand[i]=cand[j];cand[j]=t;} }
  for(int i=0;i<nc;i++){ int v=cand[i],d=abs(v-cur); used[v]=1;du[d]=1;a[r-k-1]=v; if(dfs(k+1))return 1; used[v]=0;du[d]=0; } return 0; }
static int pw(long b,int e){long x=1;b%=p;while(e){if(e&1)x=x*b%p;b=b*b%p;e>>=1;}return (int)x;}
int main(int argc,char**argv){ int pmin=atoi(argv[1]),pmax=atoi(argv[2]);
 for(p=pmin;p<=pmax;p+=2){ int pr=1; for(int q=2;q*q<=p;q++) if(p%q==0) pr=0; if(!pr||p<19) continue; r=(p-1)/2;
  static int G[1024][1024]; int haveD[1024]; int failD=0; long totn=0;
  for(D=1;D<r;D++){ haveD[D]=0;
    if(D==r-1){ int lo=1,hi=r; for(int i=0;i<r;i++){ G[D][r-1-i]=(i%2==0)?lo++:hi--; } haveD[D]=1; continue; } // reversed Walecki
    if(D==r-2){ // forced ending ..., 1, r, 2 ; search the rest
      for(int rep=0;rep<400000&&!haveD[D];rep++){ mode=rep%3; if(rep>=60000) mode=1+rep%2; memset(used,0,sizeof(int)*(r+1)); memset(du,0,sizeof(int)*(r+1));
        a[r-1]=2;a[r-2]=r;a[r-3]=1; used[2]=used[r]=used[1]=1; du[r-2]=du[r-1]=1; nodes=0; lim=(mode==0?20L:200L)*r;
        if(dfs(3)){ haveD[D]=1; memcpy(G[D],a,sizeof(int)*r);} }
      if(!haveD[D]){ failD++; printf("  no graceful perm found with last |diff| D=%d (r=%d)\n",D,r);} continue; }
    for(int rep=0;rep<400000&&!haveD[D];rep++){ mode=rep%3; if(rep>=60000) mode=1+rep%2; memset(used,0,sizeof(int)*(r+1)); memset(du,0,sizeof(int)*(r+1));
      a[r-1]=1+rnd()%r; used[a[r-1]]=1; nodes=0; lim=(mode==0?20L:(rep<60000?200L:1000L))*r; if(dfs(1)){ haveD[D]=1; memcpy(G[D],a,sizeof(int)*r);} totn+=nodes; }
    if(!haveD[D]){ failD++; printf("  no graceful perm found with last |diff| D=%d (r=%d)\n",D,r);} }
  // verify every +- pair class {u,-u,w}: take u=1, w in 2..p-2 (w != +-1)
  long cls=0,ok=0,nod=0; int e[2048],seq[2048];
  for(int w=2;w<=p-2;w++){ cls++; int x=(long)r*pw(w,p-2)%p; int Dw = x<p-x?x:p-x; if(!haveD[Dw]){nod++;continue;}
    int *al=G[Dw]; int m=0; for(int i=0;i<r-1;i++) e[m++]=((al[i+1]-al[i])%p+p)%p; e[m++]=r; for(int i=r-2;i>=0;i--) e[m++]=((al[i]-al[i+1])%p+p)%p; e[m++]=p-r;
    long lam=(long)w*pw(r,p-2)%p; for(int i=0;i<m;i++) e[i]=e[i]*lam%p;
    int j=r-2; int n=0; for(int i=0;i<m-3;i++) seq[n++]=e[(j+3+i)%m];
    char inA[2048]={0},usedA[2048]={0},seen[2048]={0}; for(int v=1;v<p;v++) inA[v]=1; inA[1]=inA[p-1]=inA[w]=0;
    int good=(n==p-4); int s=0; seen[0]=1; for(int i=0;i<n&&good;i++){ int v=seq[i]; if(!inA[v]||usedA[v]) good=0; usedA[v]=1; s=(s+v)%p; if(seen[s]) good=0; seen[s]=1; }
    if(good) ok++; else printf("  VERIFY FAIL p=%d w=%d D=%d\n",p,w,Dw); }
  printf("p=%d r=%d: graceful perms found for %d of %d last-differences D (missing %d); +-pair classes {1,-1,w}: %ld, strong orderings built and verified %ld, no perm for D %ld\n",p,r,r-1-failD,r-1,failD,cls,ok,nod); fflush(stdout); } }
