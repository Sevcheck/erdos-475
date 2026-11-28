/* Independent check for Erdos #475, written separately from solve.c.
   No symmetry reduction: every nonempty subset of {1..p-1}, read as integers (bit x-1 means x in A).
   Search: greedy that prefers the step leaving the fewest onward options (Warnsdorff-style), random tie-breaks
   from a different generator (LCG), restarts, then plain exhaustive DFS. Every ordering found is re-checked
   from scratch by check_order() before it counts.  Usage: verify p nthreads */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
static int p, nth; static uint64_t LIM;
static int check_order(const int *o,int t,uint64_t mask){
  /* uses the elements exactly once, all nonzero mod p, partial sums pairwise distinct */
  uint64_t got=0; char hit[128]={0}; long s=0;
  for(int i=0;i<t;i++){ int x=o[i]; if(x<1||x>=p) return 0; if(got>>(x-1)&1) return 0; got|=1ULL<<(x-1);
    s=(s+x)%p; if(hit[s]) return 0; hit[s]=1; }
  return got==mask;
}
static int ex_dfs(const int *el,int t,int d,int s,char *hit,int *used,int *o){
  if(d==t) return 1;
  for(int i=0;i<t;i++) if(!used[i]){ int ns=(s+el[i])%p; if(hit[ns]) continue;
    used[i]=1; hit[ns]=1; o[d]=el[i];
    if(ex_dfs(el,t,d+1,ns,hit,used,o)) return 1; used[i]=0; hit[ns]=0; }
  return 0;
}
typedef struct{int id; long sets, ok, viaDFS, bad;} W;
static void *work(void *a){
  W *w=a; int el[64],o[64];
  for(uint64_t m=1+w->id; m<LIM; m+=nth){
    int t=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) el[t++]=x;
    w->sets++; int found=0; uint32_t r=(uint32_t)(m*2654435761u)^0x5bd1e995u;
    for(int att=0; att<4000 && !found; att++){
      char hit[128]={0}; int used[64]={0}; int s=0, d;
      for(d=0; d<t; d++){
        int best=-1, bestc=1000, ties=0;
        for(int i=0;i<t;i++) if(!used[i]){ int ns=(s+el[i])%p; if(hit[ns]) continue;
          int c=0; for(int j=0;j<t;j++) if(j!=i && !used[j]){ int nn=(ns+el[j])%p; if(!hit[nn] && nn!=ns) c++; }
          if(d==t-1) c=0;
          /* Warnsdorff on even attempts, uniform random on odd attempts */
          if(att&1) c=0;
          r=r*1664525u+1013904223u;
          if(c<bestc){bestc=c;best=i;ties=1;} else if(c==bestc){ ties++; if((r>>8)%ties==0) best=i; } }
        if(best<0) break;
        used[best]=1; s=(s+el[best])%p; hit[s]=1; o[d]=el[best];
      }
      if(d==t) found=1;
    }
    if(!found){ char hit[128]={0}; int used[64]={0}; if(ex_dfs(el,t,0,0,hit,used,o)){ found=1; w->viaDFS++; } }
    if(found && check_order(o,t,m)) w->ok++;
    else { w->bad++; printf("NO VALID ORDERING FOUND p=%d set_mask=%llx\n",p,(unsigned long long)m); fflush(stdout); }
  }
  return 0;
}
int main(int c,char**v){
  p=atoi(v[1]); nth=atoi(v[2]); LIM=1ULL<<(p-1);
  struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a);
  pthread_t th[64]; W w[64]={0};
  for(int i=0;i<nth;i++){ w[i].id=i; pthread_create(&th[i],0,work,&w[i]); }
  long S=0,OK=0,D=0,B=0; for(int i=0;i<nth;i++){ pthread_join(th[i],0); S+=w[i].sets; OK+=w[i].ok; D+=w[i].viaDFS; B+=w[i].bad; }
  clock_gettime(CLOCK_MONOTONIC,&b);
  printf("verify p=%d subsets=%ld verified=%ld via_dfs=%ld unresolved=%ld time=%.1fs\n",p,S,OK,D,B,(b.tv_sec-a.tv_sec)+(b.tv_nsec-a.tv_nsec)/1e9);
  return B?2:0;
}
