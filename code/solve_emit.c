/* Graham rearrangement (Erdos #475) exhaustive check for prime p.
   Every nonempty A subset of F_p^* : find order a_1..a_t with partial sums s_1..s_t distinct mod p.
   Symmetry: A ~ cA (c in F_p^*). Using primitive root g, A <-> bitmask over exponents,
   dilation = cyclic rotation; test only masks that are minimal among their rotations.
   Search: randomized greedy with restarts (deterministic RNG from mask,attempt), then exhaustive DFS fallback.
   Usage: solve p nthreads [certfile]  -- certfile gets "mask attempt" for sets needing attempt>0,
          and "mask D a1 a2 ..." for DFS-solved sets. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
typedef uint64_t u64;
static int p, n, ex[64];
static u64 FULL;
static int nth; static int emitall;
static FILE *cert; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
#define MAXATT 2000
static inline u64 rot(u64 m,int k){ return ((m>>k)|(m<<(n-k)))&FULL; }
static inline int canonical(u64 m){ for(int k=1;k<n;k++) if(rot(m,k)<m) return 0; return 1; }
static inline u64 rng(u64 *s){ u64 x=*s; x^=x<<13; x^=x>>7; x^=x<<17; return *s=x; }
static u64 seedof(u64 m,int a){ u64 z=m*0x9E3779B97F4A7C15ULL + (u64)a*0xBF58476D1CE4E5B9ULL + 0x94D049BB133111EBULL; z^=z>>31; z*=0xD6E8FEEB86659FD5ULL; z^=z>>29; return z?z:1; }
/* one greedy attempt; returns 1 and fills ord on success */
static int greedy(const int *el,int t,u64 m,int a,int *ord){
  u64 s=seedof(m,a); int used[64]={0}; u64 seen=0; int sum=0;
  for(int d=0; d<t; d++){
    int cand[64], c=0;
    for(int i=0;i<t;i++) if(!used[i]){ int ns=sum+el[i]; if(ns>=p) ns-=p; if(!(seen>>ns&1)) cand[c++]=i; }
    if(!c) return 0;
    int i=cand[rng(&s)%c]; used[i]=1; sum+=el[i]; if(sum>=p) sum-=p; seen|=1ULL<<sum; ord[d]=el[i];
  }
  return 1;
}
static long dfsnodes;
static int dfs(const int *el,int t,int d,int sum,u64 seen,u64 usedm,int *ord){
  if(d==t) return 1;
  for(int i=0;i<t;i++) if(!(usedm>>i&1)){
    int ns=sum+el[i]; if(ns>=p) ns-=p; if(seen>>ns&1) continue;
    dfsnodes++; ord[d]=el[i];
    if(dfs(el,t,d+1,ns,seen|1ULL<<ns,usedm|1ULL<<i,ord)) return 1;
  }
  return 0;
}
typedef struct { int id; long sets, att0, multi, dfsn, fail; long bysize[64]; long hist[12]; int maxatt; } W;
static void *work(void *arg){
  W *w=arg; int el[64], ord[64];
  /* masks with bit 0 set are enough? No: canonical (minimal rotation) masks of nonzero weight. Split range by stride. */
  for(u64 m=1+2*(u64)w->id; m<=FULL; m+=2*(u64)nth){ /* canonical masks are odd */
    if(w->id==0 && 0){ fprintf(stderr,"thread0 orbits %ld m %.4f\n",w->sets,(double)m/FULL); }
    if(!canonical(m)) continue;
    int t=0; for(int i=0;i<n;i++) if(m>>i&1) el[t++]=ex[i];
    w->sets++; w->bysize[t]++;
    int a, ok=0;
    for(a=0;a<MAXATT;a++) if(greedy(el,t,m,a,ord)){ ok=1; break; }
    if(ok){
      if(emitall){ pthread_mutex_lock(&mu); for(int i=0;i<t;i++) fprintf(cert,i?" %d":"%d",ord[i]); fprintf(cert,"\n"); pthread_mutex_unlock(&mu); }
      if(a==0) w->att0++; else { w->multi++; pthread_mutex_lock(&mu); if(cert && !emitall) fprintf(cert,"%llx %d\n",(unsigned long long)m,a); pthread_mutex_unlock(&mu); }
      int b=0; while((1<<b)<=a && b<11) b++; w->hist[b]++; if(a>w->maxatt) w->maxatt=a;
    } else {
      if(dfs(el,t,0,0,0,0,ord)){ w->dfsn++; pthread_mutex_lock(&mu); if(cert){ fprintf(cert,"%llx D",(unsigned long long)m); for(int i=0;i<t;i++) fprintf(cert," %d",ord[i]); fprintf(cert,"\n");} pthread_mutex_unlock(&mu); }
      else { w->fail++; pthread_mutex_lock(&mu); printf("COUNTEREXAMPLE? p=%d mask=%llx t=%d\n",p,(unsigned long long)m,t); fflush(stdout); pthread_mutex_unlock(&mu); }
    }
  }
  return 0;
}
int main(int argc,char**argv){
  p=atoi(argv[1]); nth=atoi(argv[2]); n=p-1; FULL=(n==64)?~0ULL:((1ULL<<n)-1);
  if(argc>3) cert=fopen(argv[3],"w");
  if(argc>4) emitall=1;
  int g; for(g=2;g<p;g++){ int x=1,ord=0; do{ x=x*g%p; ord++; }while(x!=1); if(ord==n) break; }
  ex[0]=1; for(int i=1;i<n;i++) ex[i]=ex[i-1]*g%p;
  struct timespec t0,t1; clock_gettime(CLOCK_MONOTONIC,&t0);
  pthread_t th[64]; W w[64]; memset(w,0,sizeof w);
  for(int i=0;i<nth;i++){ w[i].id=i; pthread_create(&th[i],0,work,&w[i]); }
  W T; memset(&T,0,sizeof T);
  for(int i=0;i<nth;i++){ pthread_join(th[i],0); T.sets+=w[i].sets; T.att0+=w[i].att0; T.multi+=w[i].multi; T.dfsn+=w[i].dfsn; T.fail+=w[i].fail; if(w[i].maxatt>T.maxatt) T.maxatt=w[i].maxatt; for(int k=0;k<64;k++) T.bysize[k]+=w[i].bysize[k]; for(int k=0;k<12;k++) T.hist[k]+=w[i].hist[k]; }
  clock_gettime(CLOCK_MONOTONIC,&t1);
  double sec=(t1.tv_sec-t0.tv_sec)+(t1.tv_nsec-t0.tv_nsec)/1e9;
  printf("p=%d g=%d orbits=%ld first_try=%ld retry=%ld dfs=%ld FAIL=%ld max_attempt=%d time=%.1fs\n",p,g,T.sets,T.att0,T.multi,T.dfsn,T.fail,T.maxatt,sec);
  printf("orbits by size:"); for(int k=1;k<=n;k++) printf(" %d:%ld",k,T.bysize[k]); printf("\n");
  printf("attempt histogram (bucket b: attempt< 2^b):"); for(int k=0;k<12;k++) printf(" %ld",T.hist[k]); printf("\n");
  if(cert) fclose(cert);
  return T.fail?2:0;
}
