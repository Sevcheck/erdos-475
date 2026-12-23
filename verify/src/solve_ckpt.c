/* Graham rearrangement (Erdos #475) exhaustive check for prime p, resumable version of solve.c.
   Same method: one set per dilation orbit (minimal rotation of the exponent mask), randomized greedy
   with restarts (deterministic seeds), exhaustive DFS fallback, COUNTEREXAMPLE if neither finds an order.
   Differences from solve.c:
     - greedy uses value bitmasks (sum set = rotation of the unused-element mask), O(t) per attempt;
       candidate order is by value, so attempt counts differ from solve.c;
     - every ordering found by greedy is re-checked from scratch (permutation of A, partial sums distinct);
     - the mask range is cut into chunks handed out dynamically; each finished chunk is appended to a
       checkpoint file with its statistics, and a rerun with the same file skips finished chunks.
   Usage: solve_ckpt p nthreads checkpointfile
   Needs p <= 61 and a CPU with BMI2 (pdep). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <immintrin.h>
typedef uint64_t u64;
static int p, n, ex[64], CH;
static u64 FULL, PM, NCH;
static int nth;
static FILE *ck; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static unsigned char *done; static u64 next_chunk = 0, chunks_done = 0, chunks_total_todo = 0;
static struct timespec T0;
#define MAXATT 2000
static inline u64 rot(u64 m,int k){ return ((m>>k)|(m<<(n-k)))&FULL; }
static inline int canonical(u64 m){ for(int k=1;k<n;k++) if(rot(m,k)<m) return 0; return 1; }
static inline u64 rng(u64 *s){ u64 x=*s; x^=x<<13; x^=x>>7; x^=x<<17; return *s=x; }
static u64 seedof(u64 m,int a){ u64 z=m*0x9E3779B97F4A7C15ULL + (u64)a*0xBF58476D1CE4E5B9ULL + 0x94D049BB133111EBULL; z^=z>>31; z*=0xD6E8FEEB86659FD5ULL; z^=z>>29; return z?z:1; }
static inline u64 rotp(u64 x,int s){ return s? (((x<<s)|(x>>(p-s)))&PM) : x; } /* x as set of residues, add s */
/* one greedy attempt on value mask V (|V|=t); fills ord with values */
static int greedy(u64 V,int t,u64 m,int a,int *ord){
  u64 s=seedof(m,a), U=V, seen=0; int sum=0;
  for(int d=0; d<t; d++){
    u64 valid = rotp(U,sum) & ~seen;
    int c=__builtin_popcountll(valid);
    if(!c) return 0;
    int k=(int)(rng(&s)%(u64)c);
    int ns=__builtin_ctzll(_pdep_u64(1ULL<<k, valid));
    int v=ns-sum; if(v<0) v+=p;
    U&=~(1ULL<<v); seen|=1ULL<<ns; sum=ns; ord[d]=v;
  }
  return 1;
}
/* independent check: ord[0..t-1] is a permutation of V and partial sums are distinct mod p */
static int check(u64 V,int t,const int *ord){
  u64 used=0, seen=0; int sum=0;
  for(int d=0; d<t; d++){
    int v=ord[d]; if(v<1||v>=p) return 0;
    if(!(V>>v&1) || (used>>v&1)) return 0; used|=1ULL<<v;
    sum=(sum+v)%p; if(seen>>sum&1) return 0; seen|=1ULL<<sum;
  }
  return used==V;
}
static int dfs(const int *el,int t,int d,int sum,u64 seen,u64 usedm,int *ord){
  if(d==t) return 1;
  for(int i=0;i<t;i++) if(!(usedm>>i&1)){
    int ns=sum+el[i]; if(ns>=p) ns-=p; if(seen>>ns&1) continue;
    ord[d]=el[i];
    if(dfs(el,t,d+1,ns,seen|1ULL<<ns,usedm|1ULL<<i,ord)) return 1;
  }
  return 0;
}
typedef struct { long sets, att0, multi, dfsn, fail, badcheck; long bysize[64]; long hist[12]; int maxatt; } S;
static void addS(S *a,const S *b){ a->sets+=b->sets; a->att0+=b->att0; a->multi+=b->multi; a->dfsn+=b->dfsn; a->fail+=b->fail; a->badcheck+=b->badcheck; if(b->maxatt>a->maxatt) a->maxatt=b->maxatt; for(int k=0;k<64;k++) a->bysize[k]+=b->bysize[k]; for(int k=0;k<12;k++) a->hist[k]+=b->hist[k]; }
static void *work(void *arg){
  (void)arg; int el[64], ord[64];
  for(;;){
    u64 c;
    pthread_mutex_lock(&mu);
    while(next_chunk<NCH && done[next_chunk]) next_chunk++;
    c=next_chunk; if(c<NCH) next_chunk++;
    pthread_mutex_unlock(&mu);
    if(c>=NCH) break;
    S w; memset(&w,0,sizeof w);
    u64 lo=c<<CH, hi=(c+1)<<CH; if(hi>FULL+1) hi=FULL+1;
    /* A canonical mask with bit n-1 set has bit n-1 set in every rotation, so it is FULL: in the upper half
       of the range only FULL needs testing. */
    if(lo >= (1ULL<<(n-1))){ lo = FULL; if(lo>=hi) lo=hi; }
    for(u64 m=lo|1; m<hi; m+=2){ /* canonical masks are odd */
      if(!canonical(m)) continue;
      int t=0; u64 V=0; for(int i=0;i<n;i++) if(m>>i&1){ el[t++]=ex[i]; V|=1ULL<<ex[i]; }
      w.sets++; w.bysize[t]++;
      int a, ok=0;
      for(a=0;a<MAXATT;a++) if(greedy(V,t,m,a,ord)){ ok=1; break; }
      if(ok && !check(V,t,ord)){ ok=0; w.badcheck++; }
      if(ok){
        if(a==0) w.att0++; else w.multi++;
        int b=0; while((1<<b)<=a && b<11) b++; w.hist[b]++; if(a>w.maxatt) w.maxatt=a;
      } else {
        if(dfs(el,t,0,0,0,0,ord) && check(V,t,ord)) w.dfsn++;
        else { w.fail++; pthread_mutex_lock(&mu); fprintf(ck,"X %llx %d\n",(unsigned long long)m,t); fflush(ck);
               printf("COUNTEREXAMPLE? p=%d mask=%llx t=%d\n",p,(unsigned long long)m,t); fflush(stdout); pthread_mutex_unlock(&mu); }
      }
    }
    pthread_mutex_lock(&mu);
    fprintf(ck,"C %llu %ld %ld %ld %ld %ld %ld %d",(unsigned long long)c,w.sets,w.att0,w.multi,w.dfsn,w.fail,w.badcheck,w.maxatt);
    for(int k=1;k<=n;k++) fprintf(ck," %ld",w.bysize[k]);
    for(int k=0;k<12;k++) fprintf(ck," %ld",w.hist[k]);
    fprintf(ck,"\n"); fflush(ck);
    done[c]=1; chunks_done++;
    if(chunks_done%256==0){ struct timespec t1; clock_gettime(CLOCK_MONOTONIC,&t1);
      fprintf(stderr,"chunks %llu/%llu this run, %.0fs\n",(unsigned long long)chunks_done,(unsigned long long)chunks_total_todo,(t1.tv_sec-T0.tv_sec)+(t1.tv_nsec-T0.tv_nsec)/1e9); }
    pthread_mutex_unlock(&mu);
  }
  return 0;
}
int main(int argc,char**argv){
  if(argc<4){ fprintf(stderr,"usage: solve_ckpt p nthreads checkpointfile\n"); return 1; }
  p=atoi(argv[1]); nth=atoi(argv[2]); n=p-1;
  if(p<3||p>61||nth<1||nth>64){ fprintf(stderr,"bad args\n"); return 1; }
  FULL=(1ULL<<n)-1; PM=(1ULL<<p)-1;
  CH = n>16 ? n-16 : 0; NCH=(FULL+1)>>CH;
  done=calloc(NCH,1);
  int g; for(g=2;g<p;g++){ int x=1,o=0; do{ x=x*g%p; o++; }while(x!=1); if(o==n) break; }
  ex[0]=1; for(int i=1;i<n;i++) ex[i]=ex[i-1]*g%p;
  S T; memset(&T,0,sizeof T); long prior=0; double prior_sec=0;
  char hdr[128]; snprintf(hdr,sizeof hdr,"H p=%d g=%d CH=%d NCH=%llu\n",p,g,CH,(unsigned long long)NCH);
  FILE *in=fopen(argv[3],"r");
  if(in){
    char line[4096]; int hok=0;
    while(fgets(line,sizeof line,in)){
      size_t L=strlen(line); if(!L||line[L-1]!='\n') break; /* torn last line */
      if(line[0]=='H'){ if(strcmp(line,hdr)) { fprintf(stderr,"checkpoint header mismatch\n"); return 1; } hok=1; }
      else if(line[0]=='R'){ double s; if(sscanf(line,"R %lf",&s)==1) prior_sec+=s; }
      else if(line[0]=='X'){ printf("COUNTEREXAMPLE? (from checkpoint) %s",line); }
      else if(line[0]=='C'){
        S w; memset(&w,0,sizeof w); unsigned long long c; char *q=line+1; int nr; long v[80]; int cnt=0;
        if(sscanf(q,"%llu%n",&c,&nr)!=1) continue; q+=nr;
        while(cnt<80 && sscanf(q,"%ld%n",&v[cnt],&nr)==1){ q+=nr; cnt++; }
        if(cnt!=7+n+12 || c>=NCH || done[c]) continue;
        w.sets=v[0]; w.att0=v[1]; w.multi=v[2]; w.dfsn=v[3]; w.fail=v[4]; w.badcheck=v[5]; w.maxatt=(int)v[6];
        for(int k=1;k<=n;k++) w.bysize[k]=v[6+k];
        for(int k=0;k<12;k++) w.hist[k]=v[7+n+k];
        addS(&T,&w); done[c]=1; prior++;
      }
    }
    fclose(in);
    if(!hok && prior){ fprintf(stderr,"checkpoint has no header\n"); return 1; }
  }
  /* rewrite the file cleanly from what was read? keep it append-only; a torn line is simply redone */
  ck=fopen(argv[3],"a"); if(!ck){ perror("checkpoint"); return 1; }
  if(!prior){ fputs(hdr,ck); fflush(ck); }
  chunks_total_todo=NCH-prior;
  fprintf(stderr,"p=%d: %llu chunks, %ld already done, %llu to do, %d threads\n",p,(unsigned long long)NCH,prior,(unsigned long long)chunks_total_todo,nth);
  clock_gettime(CLOCK_MONOTONIC,&T0);
  pthread_t th[64];
  /* each worker accumulates into the checkpoint; totals are re-read from it at the end */
  for(int i=0;i<nth;i++) pthread_create(&th[i],0,work,0);
  for(int i=0;i<nth;i++) pthread_join(th[i],0);
  struct timespec t1; clock_gettime(CLOCK_MONOTONIC,&t1);
  double sec=(t1.tv_sec-T0.tv_sec)+(t1.tv_nsec-T0.tv_nsec)/1e9;
  fprintf(ck,"R %.1f\n",sec); fclose(ck);
  /* final totals: re-read whole checkpoint */
  memset(&T,0,sizeof T); memset(done,0,NCH); u64 nd=0; double tot=0;
  in=fopen(argv[3],"r"); char line[4096];
  while(fgets(line,sizeof line,in)){
    size_t L=strlen(line); if(!L||line[L-1]!='\n') continue;
    if(line[0]=='R'){ double s; if(sscanf(line,"R %lf",&s)==1) tot+=s; continue; }
    if(line[0]!='C') continue;
    S w; memset(&w,0,sizeof w); unsigned long long c; char *q=line+1; int nr; long v[80]; int cnt=0;
    if(sscanf(q,"%llu%n",&c,&nr)!=1) continue; q+=nr;
    while(cnt<80 && sscanf(q,"%ld%n",&v[cnt],&nr)==1){ q+=nr; cnt++; }
    if(cnt!=7+n+12 || c>=NCH || done[c]) continue;
    w.sets=v[0]; w.att0=v[1]; w.multi=v[2]; w.dfsn=v[3]; w.fail=v[4]; w.badcheck=v[5]; w.maxatt=(int)v[6];
    for(int k=1;k<=n;k++) w.bysize[k]=v[6+k];
    for(int k=0;k<12;k++) w.hist[k]=v[7+n+k];
    addS(&T,&w); done[c]=1; nd++;
  }
  fclose(in);
  if(nd!=NCH){ printf("INCOMPLETE p=%d chunks %llu/%llu\n",p,(unsigned long long)nd,(unsigned long long)NCH); return 3; }
  printf("p=%d g=%d orbits=%ld first_try=%ld retry=%ld dfs=%ld FAIL=%ld badcheck=%ld max_attempt=%d time=%.1fs\n",p,g,T.sets,T.att0,T.multi,T.dfsn,T.fail,T.badcheck,T.maxatt,tot);
  printf("orbits by size:"); for(int k=1;k<=n;k++) printf(" %d:%ld",k,T.bysize[k]); printf("\n");
  printf("attempt histogram (bucket b: attempt< 2^b):"); for(int k=0;k<12;k++) printf(" %ld",T.hist[k]); printf("\n");
  return T.fail?2:0;
}
