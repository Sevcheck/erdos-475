/* C port of arrangement.py (same algorithm; see the docstring there).
   usage: arrangement m use_y(0/1) p
   prints nodes, leaves, and for p <= #degenerate hyperplanes checks leaf points. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define MAXN 9
typedef struct { int r; int piv[MAXN]; int row[MAXN][MAXN]; } Sp;
static int m, n, p, usey, Y;
static int nperm, nf[6000]; static int (*F)[40][MAXN];
static int nbad; static int bad[64][MAXN];
static int inv_[100000];
static long nodes=0, leaves=0, realleaves=0;
/* memo: full keys (r, rows as uint16) stored in a pool, open-addressing table of indices */
static size_t HS = 1u<<25; static int64_t *H; static uint16_t *pool; static size_t poolcap=0, poolused=0, hcount=0;
static int keylen(void){ return 1+MAXN*MAXN; }
static void mkkey(Sp *E, uint16_t *k){ memset(k,0,sizeof(uint16_t)*keylen()); k[0]=E->r;
  for(int i=0;i<E->r;i++) for(int c=0;c<n;c++) k[1+i*MAXN+c]=(uint16_t)E->row[i][c]; }
static uint64_t hk(uint16_t *k){ uint64_t h=1469598103934665603ULL; for(int i=0;i<keylen();i++){ h^=k[i]; h*=1099511628211ULL; } return h; }
static int memo(Sp *E){ uint16_t k[1+MAXN*MAXN]; mkkey(E,k); size_t i=hk(k)&(HS-1);
  while(H[i]>=0){ if(!memcmp(pool+H[i]*keylen(),k,sizeof(uint16_t)*keylen())) return 1; i=(i+1)&(HS-1);}
  if(poolused==poolcap){ poolcap=poolcap?poolcap*2:(1<<16); pool=realloc(pool,poolcap*keylen()*sizeof(uint16_t)); if(!pool){fprintf(stderr,"oom\n");exit(1);} }
  memcpy(pool+poolused*keylen(),k,sizeof(uint16_t)*keylen()); H[i]=(int64_t)poolused++; hcount++;
  if(hcount>HS/2){fprintf(stderr,"hash full\n");exit(1);} return 0; }
static void reduce(Sp *E, const int *v, int *out){ memcpy(out,v,sizeof(int)*n);
  for(int i=0;i<E->r;i++){ int a=out[E->piv[i]]; if(a){ for(int k=0;k<n;k++){ out[k]=(out[k]-a*E->row[i][k])%p; if(out[k]<0) out[k]+=p; } } } }
static int iszero(const int *v){ for(int k=0;k<n;k++) if(v[k]) return 0; return 1; }
static void addrow(Sp *E, const int *rv, Sp *O){ /* rv already reduced by E, nonzero */
  int v[MAXN]; memcpy(v,rv,sizeof(int)*n); int pv=0; while(!v[pv]) pv++;
  int a=inv_[v[pv]]; for(int k=0;k<n;k++) v[k]=(int)((long)v[k]*a%p);
  *O=*E; for(int i=0;i<O->r;i++){ int b=O->row[i][pv]; if(b) for(int k=0;k<n;k++){ O->row[i][k]=(O->row[i][k]-b*v[k])%p; if(O->row[i][k]<0)O->row[i][k]+=p; } }
  /* insert sorted by pivot */
  int pos=O->r; while(pos>0 && O->piv[pos-1]>pv){ O->piv[pos]=O->piv[pos-1]; memcpy(O->row[pos],O->row[pos-1],sizeof(int)*MAXN); pos--; }
  O->piv[pos]=pv; memcpy(O->row[pos],v,sizeof(int)*n); O->r++; }
static int proportional(const int *rb, const int *rf){ int pv=0; while(!rf[pv]) pv++;
  long lam=(long)rb[pv]*inv_[rf[pv]]%p; for(int k=0;k<n;k++) if((lam*rf[k]-rb[k])%p) return 0; return 1; }
static int goodpoint(const int *x){ for(int b=0;b<nbad;b++){ long s=0; for(int k=0;k<n;k++) s+=bad[b][k]*x[k]; if(s%p==0) return 0;} return 1; }
static int leafhasgood(Sp *E){ int fr[MAXN],nfr=0; int isp[MAXN]={0}; for(int i=0;i<E->r;i++) isp[E->piv[i]]=1;
  for(int k=0;k<n;k++) if(!isp[k]) fr[nfr++]=k; long tot=1; for(int i=0;i<nfr;i++) tot*=p;
  int x[MAXN];
  for(long c=0;c<tot;c++){ long cc=c; memset(x,0,sizeof x); for(int i=0;i<nfr;i++){ x[fr[i]]=cc%p; cc/=p; }
    for(int i=0;i<E->r;i++){ long s=0; for(int j=0;j<nfr;j++) s+=(long)E->row[i][fr[j]]*x[fr[j]]; x[E->piv[i]]=(int)((p-(s%p))%p); }
    if(goodpoint(x)){ printf("  failure point (c..,y):"); for(int k=0;k<n;k++) printf(" %d",x[k]); printf("\n"); return 1; } }
  return 0; }
static void rec(Sp *E){
  if(memo(E)) return; nodes++;
  int rb[64][MAXN]; for(int b=0;b<nbad;b++) reduce(E,bad[b],rb[b]);
  int bestcnt=1<<30, bestperm=-1; static int tmp[MAXN];
  int bestopts[40][MAXN]; int nbest=0;
  for(int q=0;q<nperm;q++){
    int opts[40][MAXN]; int no=0, killed=0;
    for(int f=0;f<nf[q];f++){ reduce(E,F[q][f],tmp); if(iszero(tmp)){killed=1;break;}
      int ok=1; for(int b=0;b<nbad;b++) if(proportional(rb[b],tmp)){ok=0;break;}
      if(ok){ memcpy(opts[no],tmp,sizeof(int)*n); no++; } }
    if(killed) continue;
    if(no<bestcnt){ bestcnt=no; bestperm=q; nbest=no; memcpy(bestopts,opts,sizeof(int)*MAXN*no); if(no==0) break; }
  }
  if(bestperm<0){ leaves++; if(p>nbad || leafhasgood(E)){ realleaves++;
      printf("  leaf rows:"); for(int i=0;i<E->r;i++){ printf(" ("); for(int k=0;k<n;k++) printf("%d%s",E->row[i][k],k<n-1?",":""); printf(")"); } printf("\n"); }
    return; }
  for(int o=0;o<nbest;o++){ Sp E2; addrow(E,bestopts[o],&E2); rec(&E2); }
}
int main(int argc,char**argv){
  m=atoi(argv[1]); usey=atoi(argv[2]); p=atoi(argv[3]); n=m+(usey?1:0); Y=m;
  for(int a=1;a<p;a++){ long r=1,b=a,e=p-2; while(e){ if(e&1) r=r*b%p; b=b*b%p; e>>=1;} inv_[a]=(int)r; }
  H=malloc(HS*sizeof(int64_t)); for(size_t i=0;i<HS;i++) H[i]=-1;
  /* degenerate hyperplanes */
  nbad=0; memset(bad,0,sizeof bad);
  for(int i=0;i<m;i++){ bad[nbad][i]=1; nbad++; }
  for(int i=0;i<m;i++) for(int j=i+1;j<m;j++){ bad[nbad][i]=1; bad[nbad][j]=p-1; nbad++; }
  for(int i=0;i<m;i++) bad[nbad][i]=1; nbad++;
  if(usey){ bad[nbad][Y]=1; nbad++; for(int i=0;i<m;i++) bad[nbad][i]=p-1; bad[nbad][Y]=1; nbad++; }
  /* permutations */
  int perm[MAXN]; for(int i=0;i<m;i++) perm[i]=i;
  F=malloc(sizeof(*F)*6000); nperm=0;
  while(1){
    int cnt=0;
    for(int i=0;i<=m;i++) for(int j=i+2;j<=m;j++){ int v[MAXN]={0}; for(int l=i;l<j;l++) v[perm[l]]=1;
      int dup=0; for(int c=0;c<cnt;c++) if(!memcmp(F[nperm][c],v,sizeof(int)*MAXN)) dup=1; if(!dup){ memcpy(F[nperm][cnt],v,sizeof(int)*MAXN); cnt++; } }
    if(usey) for(int i=1;i<m;i++){ int v[MAXN]={0}; for(int l=0;l<i;l++) v[perm[l]]=1; v[Y]=p-1; memcpy(F[nperm][cnt],v,sizeof(int)*MAXN); cnt++; }
    nf[nperm++]=cnt;
    int i=m-2; while(i>=0 && perm[i]>perm[i+1]) i--; if(i<0) break;
    int j=m-1; while(perm[j]<perm[i]) j--; int t=perm[i];perm[i]=perm[j];perm[j]=t;
    for(int a=i+1,b=m-1;a<b;a++,b--){t=perm[a];perm[a]=perm[b];perm[b]=t;}
  }
  Sp E0; memset(&E0,0,sizeof E0); rec(&E0);
  printf("m=%d y=%d p=%d nodes=%ld leaves=%ld real_failure_leaves=%ld nbad=%d\n",m,usey,p,nodes,leaves,realleaves,nbad);
  return 0; }
