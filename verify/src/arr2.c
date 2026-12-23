/* arr2.c — faster version of arrangement.c (same search, same choice rule), plus an exact
   rational mode that records "witness primes".
   usage: arr2 m p [nodelimit]      p = prime  -> search over F_p (same as arrangement.c, use_y=1)
                                    p = 0      -> exact search over Q, prints every prime that could
                                                  make an F_p search differ from the Q search.
   Speedups vs arrangement.c: each node reduces each DISTINCT form once (<= 2^(m+1) forms instead of
   m! * ~m^2/2), permutations are bitmasks over form ids, so a permutation costs a few word ops.
   Choice rule is identical: first permutation in lexicographic order with the fewest options;
   a node's choice depends only on its subspace, so node counts must match arrangement.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#define MAXN 9
#define MAXF 512
#define W 8
typedef long long ll;
static int m, n, p, Y, nw;
static int nforms; static int fvec[MAXF][MAXN]; static int idx_of[MAXF];
static int nperm; static uint64_t (*pmask)[W];
static int nbad; static int bad[64][MAXN];
static int *inv_;
static int maxr=99; static long nodes=0, leaves=0, realleaves=0, nodelimit=0;
static double t0; static long lev[MAXN+1];
typedef struct { int r; int piv[MAXN]; int row[MAXN][MAXN]; } Sp;
/* ---------- witness primes (exact mode) ---------- */
#define WP_MAX 2000000
static unsigned char *wprime; static unsigned char *seenv; static long big_witness=0;
static void add_witness(ll g){ if(g<0) g=-g; if(g<=1) return;
  if(g<WP_MAX){ if(seenv[g]) return; seenv[g]=1; }
  ll x=g; for(ll d=2; d*d<=x; d++){ if(x%d==0){ if(d<WP_MAX) wprime[d]=1; else big_witness++; while(x%d==0) x/=d; } }
  if(x>1){ if(x<WP_MAX) wprime[x]=1; else { big_witness++; fprintf(stderr,"big witness prime %lld\n",x);} } }
static ll gcdll(ll a, ll b){ if(a<0)a=-a; if(b<0)b=-b; while(b){ ll t=a%b; a=b; b=t; } return a; }
/* ---------- memo ---------- */
static int KL; static size_t HS; static int64_t *H; static int16_t *pool; static size_t poolcap=0, poolused=0;
static void mkkey(Sp *E, int16_t *k){ memset(k,0,sizeof(int16_t)*KL); k[0]=E->r;
  for(int i=0;i<E->r;i++) for(int c=0;c<n;c++){ int v=E->row[i][c]; if(v>32767||v<-32768){fprintf(stderr,"key overflow\n");exit(2);} k[1+i*n+c]=(int16_t)v; } }
static uint64_t hk(int16_t *k){ uint64_t h=1469598103934665603ULL; for(int i=0;i<KL;i++){ h^=(uint16_t)k[i]; h*=1099511628211ULL; } return h^(h>>29); }
static void rehash(void){ size_t NS=HS?HS*2:(1u<<20); int64_t *NH=malloc(NS*sizeof(int64_t)); if(!NH){fprintf(stderr,"oom\n");exit(1);}
  for(size_t i=0;i<NS;i++) NH[i]=-1;
  for(size_t e=0;e<poolused;e++){ size_t i=hk(pool+e*KL)&(NS-1); while(NH[i]>=0) i=(i+1)&(NS-1); NH[i]=(int64_t)e; }
  free(H); H=NH; HS=NS; }
static int memo(Sp *E){ int16_t k[1+MAXN*MAXN]; mkkey(E,k); size_t i=hk(k)&(HS-1);
  while(H[i]>=0){ if(!memcmp(pool+H[i]*KL,k,sizeof(int16_t)*KL)) return 1; i=(i+1)&(HS-1);}
  if(poolused==poolcap){ poolcap=poolcap?poolcap*2:(1<<16); pool=realloc(pool,poolcap*KL*sizeof(int16_t)); if(!pool){fprintf(stderr,"oom\n");exit(1);} }
  memcpy(pool+poolused*KL,k,sizeof(int16_t)*KL); H[i]=(int64_t)poolused++;
  if(poolused*2>HS) rehash(); return 0; }
/* ---------- linear algebra ---------- */
/* mod p: rows in RREF, pivot entry 1. exact: rows primitive integer, pivot entry d>0, zeros at other pivots */
static int reduce(Sp *E, const int *v, int *out){ /* returns 1 if nonzero; out normalized */
  if(p){ for(int k=0;k<n;k++){ out[k]=v[k]%p; if(out[k]<0) out[k]+=p; }
    for(int i=0;i<E->r;i++){ int a=out[E->piv[i]]; if(a){ for(int k=0;k<n;k++){ out[k]=(int)((out[k]-(ll)a*E->row[i][k])%p); if(out[k]<0) out[k]+=p; } } }
    int pv=0; while(pv<n && !out[pv]) pv++; if(pv==n) return 0;
    int a=inv_[out[pv]]; for(int k=0;k<n;k++) out[k]=(int)((ll)out[k]*a%p); return 1; }
  ll w[MAXN]; for(int k=0;k<n;k++) w[k]=v[k];
  for(int i=0;i<E->r;i++){ ll a=w[E->piv[i]]; if(a){ ll d=E->row[i][E->piv[i]]; ll g=0;
      for(int k=0;k<n;k++){ w[k]=d*w[k]-a*E->row[i][k]; g=gcdll(g,w[k]); }
      if(g==0){ return 0; } if(g>1){ add_witness(g); for(int k=0;k<n;k++) w[k]/=g; } } }
  int pv=0; while(pv<n && !w[pv]) pv++; if(pv==n) return 0;
  int s=w[pv]<0?-1:1; for(int k=0;k<n;k++){ ll x=s*w[k]; if(x>2000000000LL||x<-2000000000LL){fprintf(stderr,"overflow\n");exit(2);} out[k]=(int)x; }
  return 1; }
static void addrow(Sp *E, const int *v, Sp *O){ /* v reduced+normalized, nonzero */
  int pv=0; while(!v[pv]) pv++;
  *O=*E;
  for(int i=0;i<O->r;i++){ int b=O->row[i][pv]; if(!b) continue;
    if(p){ for(int k=0;k<n;k++){ O->row[i][k]=(int)((O->row[i][k]-(ll)b*v[k])%p); if(O->row[i][k]<0) O->row[i][k]+=p; } }
    else { ll d=v[pv], g=0; ll t[MAXN]; for(int k=0;k<n;k++){ t[k]=d*O->row[i][k]-(ll)b*v[k]; g=gcdll(g,t[k]); }
      for(int k=0;k<n;k++){ t[k]/=g; if(t[k]>2000000000LL||t[k]<-2000000000LL){fprintf(stderr,"overflow\n");exit(2);} O->row[i][k]=(int)t[k]; }
      if(O->row[i][O->piv[i]]<0) for(int k=0;k<n;k++) O->row[i][k]=-O->row[i][k]; } }
  int pos=O->r; while(pos>0 && O->piv[pos-1]>pv){ O->piv[pos]=O->piv[pos-1]; memcpy(O->row[pos],O->row[pos-1],sizeof(int)*MAXN); pos--; }
  O->piv[pos]=pv; memcpy(O->row[pos],v,sizeof(int)*n); O->r++;
  if(!p) for(int i=0;i<O->r;i++) add_witness(O->row[i][O->piv[i]]); }
static int goodpoint(const int *x){ for(int b=0;b<nbad;b++){ ll s=0; for(int k=0;k<n;k++) s+=(ll)bad[b][k]*x[k]; if(s%p==0) return 0;} return 1; }
static int leafhasgood(Sp *E){ int fr[MAXN],nfr=0; int isp[MAXN]={0}; for(int i=0;i<E->r;i++) isp[E->piv[i]]=1;
  for(int k=0;k<n;k++) if(!isp[k]) fr[nfr++]=k; ll tot=1; for(int i=0;i<nfr;i++) tot*=p;
  int x[MAXN];
  for(ll c=0;c<tot;c++){ ll cc=c; memset(x,0,sizeof x); for(int i=0;i<nfr;i++){ x[fr[i]]=(int)(cc%p); cc/=p; }
    for(int i=0;i<E->r;i++){ ll s=0; for(int j=0;j<nfr;j++) s+=(ll)E->row[i][fr[j]]*x[fr[j]]; x[E->piv[i]]=(int)((p-(s%p))%p); }
    if(goodpoint(x)) return 1; }
  return 0; }
static int vec_eq(const int *a,const int *b){ for(int k=0;k<n;k++) if(a[k]!=b[k]) return 0; return 1; }
static void rec(Sp *E){
  if(memo(E)) return; nodes++; lev[E->r]++; if(E->r>=maxr) return;
  if((nodes&((1<<18)-1))==0) fprintf(stderr,"  nodes=%ld memo=%zu t=%.0fs\n",nodes,poolused,(double)clock()/CLOCKS_PER_SEC-t0);
  if(nodelimit && nodes>=nodelimit){ printf("m=%d p=%d NODELIMIT nodes=%ld t=%.2fs\n",m,p,nodes,(double)clock()/CLOCKS_PER_SEC-t0); exit(0); }
  int rb[64][MAXN]; for(int b=0;b<nbad;b++){ if(!reduce(E,bad[b],rb[b])){ fprintf(stderr,"bad reduced to 0\n"); exit(3);} }
  uint64_t zm[W]={0}, om[W]={0}; static int red[10][MAXF][MAXN]; int dep=E->r; int (*rf)[MAXN]=red[dep];
  for(int f=0;f<nforms;f++){
    if(!reduce(E,fvec[f],rf[f])){ zm[f>>6]|=1ULL<<(f&63); continue; }
    int prop=0; for(int b=0;b<nbad;b++){ if(vec_eq(rb[b],rf[f])){ prop=1; break; }
      if(!p){ ll g=0; for(int a=0;a<n && g!=1;a++) for(int c=a+1;c<n && g!=1;c++) g=gcdll(g,(ll)rf[f][a]*rb[b][c]-(ll)rf[f][c]*rb[b][a]); add_witness(g); } }
    if(!prop) om[f>>6]|=1ULL<<(f&63);
  }
  int best=1<<30, bq=-1;
  for(int q=0;q<nperm;q++){ uint64_t *pm=pmask[q]; int kill=0, cnt=0;
    for(int w=0;w<nw;w++){ if(pm[w]&zm[w]){kill=1;break;} cnt+=__builtin_popcountll(pm[w]&om[w]); }
    if(kill) continue; if(cnt<best){ best=cnt; bq=q; if(cnt==0) break; } }
  if(bq<0){ leaves++; if(p==0 || p>nbad || leafhasgood(E)){ realleaves++;
      printf("  leaf rows:"); for(int i=0;i<E->r;i++){ printf(" ("); for(int k=0;k<n;k++) printf("%d%s",E->row[i][k],k<n-1?",":""); printf(")"); } printf("\n"); }
    return; }
  int opts[MAXF], no=0; for(int f=0;f<nforms;f++) if((pmask[bq][f>>6]>>(f&63))&1 && (om[f>>6]>>(f&63))&1) opts[no++]=f;
  for(int o=0;o<no;o++){ Sp E2; addrow(E,red[dep][opts[o]],&E2); rec(&E2); }
}
int main(int argc,char**argv){
  if(argc<3){ fprintf(stderr,"usage: arr2 m p [nodelimit]\n"); return 1; }
  m=atoi(argv[1]); p=atoi(argv[2]); if(argc>3) nodelimit=atol(argv[3]); if(argc>4) maxr=atoi(argv[4]); n=m+1; Y=m; KL=1+m*n;
  if(m<2||m>8){ fprintf(stderr,"m in 2..8\n"); return 1; }
  t0=(double)clock()/CLOCKS_PER_SEC;
  if(p){ inv_=calloc(p,sizeof(int)); for(int a=1;a<p;a++){ ll r=1,b=a,e=p-2; while(e){ if(e&1) r=r*b%p; b=b*b%p; e>>=1;} inv_[a]=(int)r; } }
  else { wprime=calloc(WP_MAX,1); seenv=calloc(WP_MAX,1); }
  rehash();
  int neg = p? p-1 : -1;
  nbad=0; memset(bad,0,sizeof bad);
  for(int i=0;i<m;i++){ bad[nbad][i]=1; nbad++; }
  for(int i=0;i<m;i++) for(int j=i+1;j<m;j++){ bad[nbad][i]=1; bad[nbad][j]=neg; nbad++; }
  for(int i=0;i<m;i++) bad[nbad][i]=1; nbad++;
  bad[nbad][Y]=1; nbad++; for(int i=0;i<m;i++) bad[nbad][i]=neg; bad[nbad][Y]=1; nbad++;
  /* exact mode needs bads normalized like reduce() output: first nonzero positive. (they are.) */
  /* distinct forms: id = S (sum form, |S|>=2) or (1<<m)+S (prefix-set minus y, 1<=|S|<=m-1) */
  for(int i=0;i<MAXF;i++) idx_of[i]=-1; nforms=0;
  int perm[MAXN]; for(int i=0;i<m;i++) perm[i]=i;
  long fact=1; for(int i=2;i<=m;i++) fact*=i; pmask=calloc(fact,sizeof(*pmask)); nw=(2*(1<<m)+63)/64; nperm=0;
  while(1){
    for(int i=0;i<=m;i++){ int S=0; for(int j=i+1;j<=m;j++){ S|=1<<perm[j-1]; if(j-i<2) continue;
        if(idx_of[S]<0){ idx_of[S]=nforms; memset(fvec[nforms],0,sizeof(int)*MAXN); for(int c=0;c<m;c++) if(S>>c&1) fvec[nforms][c]=1; nforms++; }
        int f=idx_of[S]; pmask[nperm][f>>6]|=1ULL<<(f&63); } }
    { int S=0; for(int i=1;i<m;i++){ S|=1<<perm[i-1]; int id=(1<<m)+S;
        if(idx_of[id]<0){ idx_of[id]=nforms; memset(fvec[nforms],0,sizeof(int)*MAXN); for(int c=0;c<m;c++) if(S>>c&1) fvec[nforms][c]=1; fvec[nforms][Y]=neg; nforms++; }
        int f=idx_of[id]; pmask[nperm][f>>6]|=1ULL<<(f&63); } }
    nperm++;
    int i=m-2; while(i>=0 && perm[i]>perm[i+1]) i--; if(i<0) break;
    int j=m-1; while(perm[j]<perm[i]) j--; int t=perm[i];perm[i]=perm[j];perm[j]=t;
    for(int a=i+1,b=m-1;a<b;a++,b--){t=perm[a];perm[a]=perm[b];perm[b]=t;}
  }
  nw=(nforms+63)/64;
  Sp E0; memset(&E0,0,sizeof E0); rec(&E0);
  printf("m=%d p=%d nodes=%ld leaves=%ld real_failure_leaves=%ld nbad=%d forms=%d perms=%d t=%.2fs\n",m,p,nodes,leaves,realleaves,nbad,nforms,nperm,(double)clock()/CLOCKS_PER_SEC-t0);
  printf("nodes by dimension of equations r:"); for(int r=0;r<=n;r++) printf(" %ld",lev[r]); printf("\n");
  if(!p){ printf("witness primes:"); for(long q=2;q<WP_MAX;q++) if(wprime[q]) printf(" %ld",q); printf("\nbig witness primes (>=%d): %ld\n",WP_MAX,big_witness); }
  return 0; }
