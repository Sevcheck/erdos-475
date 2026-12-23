/* Graham rearrangement (Erdos #475): random and structured counterexample hunter for primes p <= 61.
   Written by Thomas Sevc with Claude (Anthropic) as collaborator, Dec 2026.

   This is NOT an exhaustive check. It samples sets A of nonzero residues mod p and tries to order each so
   that the partial sums s_1..s_t are pairwise distinct mod p. It is separate from solve.c / solve_ckpt.c,
   which it does not touch or replace.

   Sampling is stratified: for every set size k in [kmin, kmax] (default 13..p-4, the sizes not covered by
   the published results |A| <= 12 and |A| >= p-3) each ensemble gets a fixed quota:
     0 uniform    uniform random k-subset of {1..p-1}
     1 ap         every arithmetic progression of length k avoiding 0, up to dilation: the intervals
                  {b, ..., b+k-1}, 1 <= b <= p-k (complete list, quota ignored)
     2 ap_pert    an interval of length k with 1 to 3 elements swapped for random outside elements
     3 symmetric  S u (-S) (k/2 random pairs {x,-x}), plus one random element when k is odd
     4 coset      union of random cosets of a random multiplicative subgroup H (|H| a proper divisor of
                  p-1, |H| <= k), then random elements added or removed to reach size k
     5 gap2       two-dimensional progression {b + i + j*d}: random box shape and step d, trimmed or
                  topped up at random to size k (small sumset)
     6 zerosum    uniform random k-subset with sum = 0 mod p (rejection sampling), so s_t = 0
     7 adversary  hill climb from a uniform set: swap one element in and one out, keep the swap when the
                  greedy solver fails at least as often (fixed seeds, HC_ATT attempts per evaluation)

   Each set is solved by the same randomized greedy as solve_ckpt.c (up to MAXATT restarts, deterministic
   seeds), then randomized DFS restarts with a growing node limit, then a plain exhaustive DFS capped at
   CAP3 nodes. Every ordering is re-checked from scratch. Outcomes:
     solved          an ordering was found and re-checked
     UNRESOLVED      every phase hit its cap; the set is printed with its seed. NOT a counterexample.
     COUNTEREXAMPLE  the exhaustive DFS finished without finding an ordering (complete search)
   All randomness comes from (master seed, p, ensemble, k, index), so a run is reproducible and does not
   depend on the thread count.

   Usage:
     sample p [-s seed] [-u Q_uniform] [-q Q_struct] [-a Q_adversary] [-t threads] [-k kmin] [-K kmax]
              [-m maxatt] [-r cap2] [-x cap3] [-o failfile]
     sample -T modulus a1,a2,... [-z] [-m maxatt] [-r cap2] [-x cap3]
       solves one given set (any modulus <= 63). -z also forbids the partial sum 0 (s_0 = 0 counts as used);
       that makes sets with sum 0 impossible and is only a negative control for the COUNTEREXAMPLE path.
   Needs a CPU with BMI2 (pdep). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <immintrin.h>
typedef uint64_t u64;

#define NE 8
static const char *ENAME[NE] = {"uniform","ap","ap_pert","symmetric","coset","gap2","zerosum","adversary"};
#define HC_STEPS 150
#define HC_ATT 120

static int p, g, kmin, kmax, nth = 4, MAXATT = 2000, zero_forbidden = 0;
static long Qu = 1000, Qs = 200, Qa = 20;
static u64 PM, MASTER = 1;
static long CAP2 = 20000000, CAP3 = 200000000;
static int pw[64];          /* pw[e] = g^e mod p */
static FILE *ff;            /* failure file */
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;

static inline u64 sm64(u64 z){ z+=0x9E3779B97F4A7C15ULL; z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL; z=(z^(z>>27))*0x94D049BB133111EBULL; return z^(z>>31); }
static inline u64 rng(u64 *s){ u64 x=*s; x^=x<<13; x^=x>>7; x^=x<<17; return *s=x; }
static inline u64 rbelow(u64 *s, u64 n){ return rng(s)%n; }
static u64 seedof(u64 m,int a){ u64 z=m*0x9E3779B97F4A7C15ULL + (u64)a*0xBF58476D1CE4E5B9ULL + 0x94D049BB133111EBULL; z^=z>>31; z*=0xD6E8FEEB86659FD5ULL; z^=z>>29; return z?z:1; }
static inline u64 rotp(u64 x,int s){ return s? (((x<<s)|(x>>(p-s)))&PM) : x; } /* residue set x shifted by +s */
static inline int pc(u64 x){ return __builtin_popcountll(x); }

/* one greedy attempt: next element chosen uniformly among those giving an unseen partial sum */
static int greedy(u64 V,int t,u64 seed,int *ord){
  u64 s=seed?seed:1, U=V, seen=zero_forbidden?1ULL:0; int sum=0;
  for(int d=0; d<t; d++){
    u64 valid = rotp(U,sum) & ~seen;
    int c=pc(valid);
    if(!c) return 0;
    int k=(int)(rng(&s)%(u64)c);
    int ns=__builtin_ctzll(_pdep_u64(1ULL<<k, valid));
    int v=ns-sum; if(v<0) v+=p;
    U&=~(1ULL<<v); seen|=1ULL<<ns; sum=ns; ord[d]=v;
  }
  return 1;
}
/* independent check: ord is a permutation of V and partial sums are pairwise distinct mod p */
static int check(u64 V,int t,const int *ord){
  u64 used=0, seen=zero_forbidden?1ULL:0; int sum=0;
  for(int d=0; d<t; d++){
    int v=ord[d]; if(v<1||v>=p) return 0;
    if(!(V>>v&1) || (used>>v&1)) return 0; used|=1ULL<<v;
    sum=(sum+v)%p; if(seen>>sum&1) return 0; seen|=1ULL<<sum;
  }
  return used==V;
}
/* DFS over remaining elements U, current sum, seen sums. Node budget in *budget; returns 1 found, 0 none, -1 budget hit.
   rs != NULL: candidates tried in random order (not exhaustive across restarts, but each call is a full DFS until budget). */
static int dfs(u64 U,int d,int t,int sum,u64 seen,int *ord,long *budget,u64 *rs){
  if(d==t) return 1;
  if(--*budget < 0) return -1;
  u64 valid = rotp(U,sum) & ~seen;     /* new sums reachable with an unused element */
  int c=pc(valid); if(!c) return 0;
  int cand[64], nc=0;
  while(valid){ int ns=__builtin_ctzll(valid); valid&=valid-1; cand[nc++]=ns; }
  if(rs) for(int i=nc-1;i>0;i--){ int j=(int)rbelow(rs,(u64)i+1); int x=cand[i]; cand[i]=cand[j]; cand[j]=x; }
  int hit=0;
  for(int i=0;i<nc;i++){
    int ns=cand[i]; int v=ns-sum; if(v<0) v+=p;
    ord[d]=v;
    int r=dfs(U&~(1ULL<<v),d+1,t,ns,seen|1ULL<<ns,ord,budget,rs);
    if(r==1) return 1;
    if(r<0) hit=1; if(*budget<0) return -1;
  }
  return hit?-1:0;
}

/* local search over orderings (simulated annealing): cost = number of partial sums that repeat an earlier one.
   Moves: swap two positions, or move one element to another position; half the time the first position is one whose
   partial sum collides. Restarts every LS_ROUND iterations. Returns 1 with a valid ordering in ord. */
#define LS_ROUND 40000
static long CAPLS = 4000000;
static int ls_cost(const int *o,int t,int *sum,unsigned *stamp,unsigned *cur){
  unsigned st=++*cur; int c=0, s=0; if(zero_forbidden) stamp[0]=st;
  for(int i=0;i<t;i++){ s+=o[i]; if(s>=p) s-=p; sum[i]=s; if(stamp[s]==st) c++; else stamp[s]=st; }
  return c;
}
static int local_search(u64 V,int t,u64 seed,int *ord){
  int el[64], o[64], w[64], sum[64], col[64]; unsigned stamp[64]={0}, cur=0; u64 s=seed|1; int n=0;
  for(u64 x=V;x;x&=x-1) el[n++]=__builtin_ctzll(x);
  if(t<2){ ord[0]=el[0]; return 1; }
  for(long it=0; it<CAPLS; ){
    for(int i=0;i<t;i++) o[i]=el[i];
    for(int i=t-1;i>0;i--){ int j=(int)rbelow(&s,(u64)i+1); int x=o[i]; o[i]=o[j]; o[j]=x; }
    int c=ls_cost(o,t,sum,stamp,&cur);
    double T=1.5;
    for(int r=0; r<LS_ROUND && it<CAPLS; r++, it++){
      if(!c){ memcpy(ord,o,sizeof(int)*t); return 1; }
      if((r&1023)==0) T*=0.93;
      memcpy(w,o,sizeof(int)*t);
      int i, j;
      if(rng(&s)&1){ /* pick a colliding position */
        unsigned st=++cur; int nc=0, ss=0; if(zero_forbidden) stamp[0]=st;
        for(int q=0;q<t;q++){ ss+=o[q]; if(ss>=p) ss-=p; if(stamp[ss]==st) col[nc++]=q; else stamp[ss]=st; }
        i = nc? col[rbelow(&s,(u64)nc)] : (int)rbelow(&s,(u64)t);
      } else i=(int)rbelow(&s,(u64)t);
      j=(int)rbelow(&s,(u64)t-1); if(j>=i) j++;
      if(rng(&s)&1){ int x=w[i]; w[i]=w[j]; w[j]=x; }
      else { int x=w[i]; if(i<j){ memmove(w+i,w+i+1,sizeof(int)*(j-i)); } else { memmove(w+j+1,w+j,sizeof(int)*(i-j)); } w[j]=x; }
      int c2=ls_cost(w,t,sum,stamp,&cur);
      int dlt=c2-c;
      if(dlt<=0 || (double)(rng(&s)>>11)*(1.0/9007199254740992.0) < __builtin_exp(-dlt/T)){ memcpy(o,w,sizeof(int)*t); c=c2; }
    }
  }
  return 0;
}

enum { R_SOLVED=0, R_UNRES=1, R_CEX=2 };
typedef struct { int res, att, phase; long nodes; } Out;   /* phase 0 greedy, 1 local search, 2 random DFS, 3 exhaustive DFS */
static Out solve(u64 V){
  Out o={R_SOLVED,0,0,0}; int t=pc(V), ord[64];
  for(int a=0;a<MAXATT;a++) if(greedy(V,t,seedof(V,a),ord)){ if(check(V,t,ord)){ o.att=a; return o; } }
  o.att=MAXATT;
  if(CAPLS>0 && local_search(V,t,seedof(V,0x10ca1),ord) && check(V,t,ord)){ o.phase=1; return o; }
  u64 rs=seedof(V,0x5eed)|1; long used=0;
  for(long lim=10000; used<CAP2; lim*=2){
    if(lim>CAP2-used) lim=CAP2-used;
    long b=lim; int r=dfs(V,0,t,0,zero_forbidden?1ULL:0,ord,&b,&rs);
    used+=lim-(b<0?0:b);
    if(r==1 && check(V,t,ord)){ o.phase=2; o.nodes=used; return o; }
    if(r==0){ break; } /* a complete random-order DFS also certifies; fall through to the plain one anyway */
  }
  long b=CAP3; int r=dfs(V,0,t,0,zero_forbidden?1ULL:0,ord,&b,NULL);
  o.phase=3; o.nodes=used+(CAP3-(b<0?0:b));
  if(r==1 && check(V,t,ord)) return o;
  o.res = (r==0) ? R_CEX : R_UNRES;
  return o;
}

/* ---------- generators: return a value mask with exactly k bits in 1..p-1 ---------- */
static u64 add_random(u64 V,int k,u64 *s){ u64 ALL=PM&~1ULL; while(pc(V)<k){ int x=1+(int)rbelow(s,(u64)p-1); V|=1ULL<<x; } (void)ALL; return V; }
static u64 trim_random(u64 V,int k,u64 *s){ while(pc(V)>k){ int i=(int)rbelow(s,(u64)pc(V)); V&=~(1ULL<<__builtin_ctzll(_pdep_u64(1ULL<<i,V))); } return V; }
static u64 fit(u64 V,int k,u64 *s){ V&=PM&~1ULL; return pc(V)<k? add_random(V,k,s) : trim_random(V,k,s); }
static u64 interval(int b,int k){ u64 V=0; for(int i=0;i<k;i++) V|=1ULL<<(b+i); return V; }  /* 1<=b, b+k-1<=p-1 */
static int ndiv, divs[64];
static int fails_in(u64 V,int t,int n){ int ord[64], f=0; for(int a=0;a<n;a++) if(!greedy(V,t,seedof(V,1000000+a),ord)) f++; return f; }

static u64 gen(int e,int k,long idx,u64 *s){
  switch(e){
  case 0: return add_random(0,k,s);
  case 1: return interval((int)idx+1,k);
  case 2: { int b=1+(int)rbelow(s,(u64)(p-k)); u64 V=interval(b,k); int r=1+(int)rbelow(s,3); if(r>k) r=k; if(r>p-1-k) r=p-1-k;
            u64 out=(PM&~1ULL)&~V; for(int i=0;i<r;i++){ V=trim_random(V,pc(V)-1,s); }
            while(pc(V)<k){ int i=(int)rbelow(s,(u64)pc(out)); int x=__builtin_ctzll(_pdep_u64(1ULL<<i,out)); V|=1ULL<<x; out&=~(1ULL<<x); }
            return V; }
  case 3: { u64 V=0; int h=(p-1)/2; while(pc(V)<2*(k/2)){ int x=1+(int)rbelow(s,(u64)h); V|=1ULL<<x | 1ULL<<(p-x); }
            if(k&1){ u64 out=(PM&~1ULL)&~V; int i=(int)rbelow(s,(u64)pc(out)); V|=1ULL<<__builtin_ctzll(_pdep_u64(1ULL<<i,out)); }
            return V; }
  case 4: { int c[64], nc=0; for(int i=0;i<ndiv;i++) if(divs[i]>=2 && divs[i]<=k) c[nc++]=divs[i]; if(!nc) c[nc++]=1;
            int d=c[rbelow(s,(u64)nc)], m=(p-1)/d;               /* H has order d, index m; coset j = {g^e : e = j mod m} */
            int want=k/d; if(want>m) want=m; u64 V=0, used=0;
            for(int i=0;i<want;){ int j=(int)rbelow(s,(u64)m); if(used>>j&1) continue; used|=1ULL<<j; i++;
              for(int e=j;e<p-1;e+=m) V|=1ULL<<pw[e]; }
            return fit(V,k,s); }
  case 5: { int L1=1+(int)rbelow(s,(u64)k), L2=(k+L1-1)/L1+(int)rbelow(s,2); int d=2+(int)rbelow(s,(u64)p-3); int b=(int)rbelow(s,(u64)p);
            u64 V=0; for(int j=0;j<L2;j++) for(int i=0;i<L1;i++) V|=1ULL<<(int)(((long)b+i+(long)j*d)%p);
            return fit(V,k,s); }
  case 6: { for(;;){ u64 V=add_random(0,k,s); int sum=0; for(u64 x=V;x;x&=x-1) sum+=__builtin_ctzll(x); if(sum%p==0) return V; } }
  case 7: { u64 V=add_random(0,k,s); int f=fails_in(V,k,HC_ATT);
            for(int st=0; st<HC_STEPS && k<p-1; st++){
              int i=(int)rbelow(s,(u64)k); u64 out=(PM&~1ULL)&~V; int j=(int)rbelow(s,(u64)pc(out));
              u64 W=(V&~(1ULL<<__builtin_ctzll(_pdep_u64(1ULL<<i,V)))) | (1ULL<<__builtin_ctzll(_pdep_u64(1ULL<<j,out)));
              int fw=fails_in(W,k,HC_ATT); if(fw>=f){ V=W; f=fw; } }
            return V; }
  }
  return 0;
}

/* ---------- work units and statistics ---------- */
typedef struct { unsigned char e, k; int idx; } Unit;
static Unit *units; static long nunits, next_unit = 0;
typedef struct { long n, first, phase1, phase2, phase3, unres, cex, hist[13]; int maxatt; long maxnodes; } St;
static St *stats;  /* [NE][64] per thread */
static void addst(St *a,const St *b){ a->n+=b->n; a->first+=b->first; a->phase1+=b->phase1; a->phase2+=b->phase2; a->phase3+=b->phase3; a->unres+=b->unres; a->cex+=b->cex;
  for(int i=0;i<13;i++) a->hist[i]+=b->hist[i]; if(b->maxatt>a->maxatt) a->maxatt=b->maxatt; if(b->maxnodes>a->maxnodes) a->maxnodes=b->maxnodes; }

static void *work(void *arg){
  St *S=(St*)arg;
  for(;;){
    long u=__atomic_fetch_add(&next_unit,1,__ATOMIC_RELAXED); if(u>=nunits) break;
    Unit U=units[u];
    u64 seed=sm64(MASTER ^ ((u64)p<<48) ^ ((u64)U.e<<40) ^ ((u64)U.k<<32) ^ (u64)(unsigned)U.idx); if(!seed) seed=1;
    u64 s=seed; u64 V=gen(U.e,U.k,U.idx,&s);
    if(pc(V)!=U.k || (V&1) || (V&~PM)){ fprintf(stderr,"generator bug e=%d k=%d\n",U.e,U.k); exit(4); }
    Out o=solve(V);
    St *x=&S[U.e*64+U.k]; x->n++;
    if(o.res==R_SOLVED){
      if(o.phase==0){ if(o.att==0) x->first++; int b=0; while((1<<b)<=o.att && b<12) b++; x->hist[b]++; if(o.att>x->maxatt) x->maxatt=o.att; }
      else { if(o.phase==1) x->phase1++; else if(o.phase==2) x->phase2++; else x->phase3++; x->maxatt=MAXATT; if(o.nodes>x->maxnodes) x->maxnodes=o.nodes; }
    } else {
      if(o.res==R_CEX) x->cex++; else x->unres++;
      pthread_mutex_lock(&mu);
      const char *tag = o.res==R_CEX ? "COUNTEREXAMPLE" : "UNRESOLVED";
      printf("%s p=%d ens=%s k=%d idx=%d seed=%016llx mask=%016llx nodes=%ld\n",tag,p,ENAME[U.e],U.k,U.idx,(unsigned long long)seed,(unsigned long long)V,o.nodes);
      if(ff){ fprintf(ff,"%s p=%d ens=%s k=%d idx=%d seed=%016llx mask=%016llx nodes=%ld\n",tag,p,ENAME[U.e],U.k,U.idx,(unsigned long long)seed,(unsigned long long)V,o.nodes); fflush(ff); }
      fflush(stdout); pthread_mutex_unlock(&mu);
    }
  }
  return 0;
}

static int parse_set(const char *str,u64 *V){ *V=0; const char *q=str; while(*q){ char *e; long v=strtol(q,&e,10); if(e==q) return 0;
  v%=p; if(v<0) v+=p; if(v==0) return 0; *V|=1ULL<<v; q=e; if(*q==',') q++; } return 1; }

int main(int argc,char**argv){
  if(argc<2){ fprintf(stderr,"usage: see header of sample.c\n"); return 1; }
  const char *failfile=NULL, *testset=NULL; int ki=-1, Ki=-1;
  int ai=1;
  if(!strcmp(argv[1],"-T")){ if(argc<4) return 1; p=atoi(argv[2]); testset=argv[3]; ai=4; if(p<2||p>63){ fprintf(stderr,"modulus must be 2..63\n"); return 1; } }
  else { p=atoi(argv[1]); ai=2; if(p<5||p>61){ fprintf(stderr,"p must be a prime 5..61\n"); return 1; }
         for(int d=2; d*d<=p; d++) if(p%d==0){ fprintf(stderr,"p must be prime\n"); return 1; } }
  for(int i=ai;i<argc;i++){
    const char *f=argv[i];
    if(!strcmp(f,"-z")){ zero_forbidden=1; continue; }
    if(i+1>=argc){ fprintf(stderr,"missing value for %s\n",f); return 1; }
    const char *v=argv[++i];
    if(!strcmp(f,"-s")) MASTER=strtoull(v,0,0); else if(!strcmp(f,"-u")) Qu=atol(v); else if(!strcmp(f,"-q")) Qs=atol(v);
    else if(!strcmp(f,"-a")) Qa=atol(v); else if(!strcmp(f,"-t")) nth=atoi(v); else if(!strcmp(f,"-k")) ki=atoi(v);
    else if(!strcmp(f,"-K")) Ki=atoi(v); else if(!strcmp(f,"-m")) MAXATT=atoi(v); else if(!strcmp(f,"-r")) CAP2=atol(v);
    else if(!strcmp(f,"-x")) CAP3=atol(v); else if(!strcmp(f,"-l")) CAPLS=atol(v); else if(!strcmp(f,"-o")) failfile=v;
    else { fprintf(stderr,"unknown flag %s\n",f); return 1; }
  }
  PM=(p==64)?~0ULL:((1ULL<<p)-1);
  if(testset){
    u64 V; if(!parse_set(testset,&V)){ fprintf(stderr,"bad set (elements must be nonzero mod %d)\n",p); return 1; }
    Out o=solve(V);
    printf("mod %d set=%s size=%d%s: %s (greedy attempts %d, phase %d, dfs nodes %ld)\n",p,testset,pc(V),zero_forbidden?" [zero sum forbidden]":"",
      o.res==R_SOLVED?"solved":o.res==R_CEX?"COUNTEREXAMPLE (complete search)":"UNRESOLVED (cap hit)",o.att,o.phase,o.nodes);
    return o.res;
  }
  if(nth<1||nth>64) nth=4;
  kmin = ki>0? ki : 13; kmax = Ki>0? Ki : p-4;
  if(kmin<1) kmin=1; if(kmax>p-1) kmax=p-1;
  if(kmin>kmax){ fprintf(stderr,"empty size window %d..%d\n",kmin,kmax); return 1; }
  for(g=2;g<p;g++){ int x=1,o=0; do{ x=x*g%p; o++; }while(x!=1); if(o==p-1) break; }
  pw[0]=1; for(int i=1;i<p-1;i++) pw[i]=pw[i-1]*g%p;
  for(int d=1; d<p-1; d++) if((p-1)%d==0) divs[ndiv++]=d;   /* proper divisors; d=1 only used when no other fits */
  /* units */
  long cap=0; for(int k=kmin;k<=kmax;k++) cap += Qu + (p-k) + Qs*5 + Qa;
  units=malloc(sizeof(Unit)*(size_t)(cap+1));
  for(int k=kmin;k<=kmax;k++) for(int e=0;e<NE;e++){
    long q = e==0? Qu : e==1? (long)(p-k) : e==7? Qa : Qs;
    if(e==6 && (k==1 || k==p-2)) q=0;   /* no zero-sum set of these sizes exists */
    for(long i=0;i<q;i++){ units[nunits].e=(unsigned char)e; units[nunits].k=(unsigned char)k; units[nunits].idx=(int)i; nunits++; }
  }
  if(failfile){ ff=fopen(failfile,"a"); if(!ff){ perror(failfile); return 1; } }
  printf("sample p=%d g=%d seed=%llu sizes %d..%d quotas uniform=%ld struct=%ld adversary=%ld (ap: all intervals) maxatt=%d capls=%ld cap2=%ld cap3=%ld threads=%d units=%ld\n",
    p,g,(unsigned long long)MASTER,kmin,kmax,Qu,Qs,Qa,MAXATT,CAPLS,CAP2,CAP3,nth,nunits);
  fflush(stdout);
  stats=calloc((size_t)nth*NE*64,sizeof(St));
  struct timespec T0,T1; clock_gettime(CLOCK_MONOTONIC,&T0);
  pthread_t th[64]; for(int i=0;i<nth;i++) pthread_create(&th[i],0,work,stats+(size_t)i*NE*64);
  for(int i=0;i<nth;i++) pthread_join(th[i],0);
  clock_gettime(CLOCK_MONOTONIC,&T1);
  double sec=(T1.tv_sec-T0.tv_sec)+(T1.tv_nsec-T0.tv_nsec)/1e9;
  St T[NE][64]; memset(T,0,sizeof T);
  for(int i=0;i<nth;i++) for(int e=0;e<NE;e++) for(int k=0;k<64;k++) addst(&T[e][k],&stats[((size_t)i*NE+e)*64+k]);
  St tot; memset(&tot,0,sizeof tot); St byk[64]; memset(byk,0,sizeof byk); St bye[NE]; memset(bye,0,sizeof bye);
  for(int e=0;e<NE;e++) for(int k=kmin;k<=kmax;k++){ addst(&tot,&T[e][k]); addst(&byk[k],&T[e][k]); addst(&bye[e],&T[e][k]); }
  printf("\n# per ensemble: sets first_try greedy_retry local_search dfs_random dfs_exhaustive UNRESOLVED COUNTEREXAMPLE max_attempt max_dfs_nodes\n");
  for(int e=0;e<NE;e++){ St *x=&bye[e]; printf("E %-9s %9ld %9ld %9ld %5ld %4ld %4ld %4ld %4ld %5d %ld\n",ENAME[e],x->n,x->first,x->n-x->first-x->phase1-x->phase2-x->phase3-x->unres-x->cex,x->phase1,x->phase2,x->phase3,x->unres,x->cex,x->maxatt,x->maxnodes); }
  printf("\n# per size k: sets first_try local_search dfs_random dfs_exhaustive UNRESOLVED COUNTEREXAMPLE max_attempt\n");
  for(int k=kmin;k<=kmax;k++){ St *x=&byk[k]; printf("K %2d %8ld %8ld %5ld %4ld %4ld %4ld %4ld %5d\n",k,x->n,x->first,x->phase1,x->phase2,x->phase3,x->unres,x->cex,x->maxatt); }
  printf("\n# attempt histogram over greedy-solved sets (bucket b: attempt < 2^b, b=0..12)\nH");
  for(int b=0;b<13;b++) printf(" %ld",tot.hist[b]); printf("\n");
  printf("\n# per ensemble and k: max greedy attempt (rows = ensemble, columns = k %d..%d)\n",kmin,kmax);
  for(int e=0;e<NE;e++){ printf("M %-9s",ENAME[e]); for(int k=kmin;k<=kmax;k++) printf(" %d",T[e][k].maxatt); printf("\n"); }
  printf("\nTOTAL p=%d sets=%ld first_try=%ld local_search=%ld dfs_random=%ld dfs_exhaustive=%ld UNRESOLVED=%ld COUNTEREXAMPLE=%ld max_attempt=%d time=%.1fs rate=%.0f sets/s\n",
    p,tot.n,tot.first,tot.phase1,tot.phase2,tot.phase3,tot.unres,tot.cex,tot.maxatt,sec,tot.n/sec);
  if(ff) fclose(ff);
  return tot.cex? 2 : tot.unres? 3 : 0;
}
