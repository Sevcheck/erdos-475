// Which complement-3 classes of Z_p (p = 2r+1 prime) lie in a 3-window (=> strong form) or a 4-window
// (=> Graham form) of an R-sequencing from: (L) HOS Lemma 4.1 applied to ALL graceful permutations of [1..r];
// (M) multiplicative period-k sequencings v_{i+1} = h_{i mod k} v_i, k in {1,2} (all multipliers).
// Also checks HOS Lemma 4.5 (first |difference| D of a graceful permutation) for this r.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int p,r,a[64],used[64],dused[64],inv_[1024]; int *cls; char *S_L,*G_L,*S_M,*G_M; int ncls; char firstD[64]; long ngr;
static int key(int x,int y,int z){return (x*p+y)*p+z;}
static void sort3(int*v){int x; if(v[0]>v[1]){x=v[0];v[0]=v[1];v[1]=x;} if(v[1]>v[2]){x=v[1];v[1]=v[2];v[2]=x;} if(v[0]>v[1]){x=v[0];v[0]=v[1];v[1]=x;}}
static int clsof(int x,int y,int z){ int v[3]={x,y,z}; sort3(v); return cls[key(v[0],v[1],v[2])]; }
static void windows(int *e,int m,char *S,char *G){ // e cyclic edges length m
  for(int i=0;i<m;i++){ int e0=e[i],e1=e[(i+1)%m],e2=e[(i+2)%m],e3=e[(i+3)%m];
    S[clsof(e0,e1,e2)]=1; G[clsof(e0,e1,e2)]=1; G[clsof(e0,e1,e3)]=1; G[clsof(e0,e2,e3)]=1; G[clsof(e1,e2,e3)]=1; } }
static void dfs(int k){ if(k==r){ ngr++; firstD[abs(a[1]-a[0])]=1; int e[128],m=0;
    for(int i=0;i<r-1;i++) e[m++]=((a[i+1]-a[i])%p+p)%p; e[m++]=r; for(int i=r-2;i>=0;i--) e[m++]=((a[i]-a[i+1])%p+p)%p; e[m++]=p-r;
    windows(e,m,S_L,G_L); return; }
  for(int v=1;v<=r;v++){ if(used[v])continue; int d=abs(v-a[k-1]); if(dused[d])continue; used[v]=1;dused[d]=1;a[k]=v; dfs(k+1); used[v]=0;dused[d]=0;} }
int main(int argc,char**argv){ for(p=atoi(argv[1]);p<=atoi(argv[2]);p+=2){ int pr=1; for(int d=2;d*d<=p;d++) if(p%d==0) pr=0; if(!pr||p<11) continue; r=(p-1)/2;
  cls=malloc(sizeof(int)*p*p*p); for(int i=0;i<p*p*p;i++) cls[i]=-1; ncls=0;
  for(int x=1;x<p;x++)for(int y=x+1;y<p;y++)for(int z=y+1;z<p;z++){ if(cls[key(x,y,z)]>=0) continue; for(int m=1;m<p;m++){ int v[3]={x*m%p,y*m%p,z*m%p}; sort3(v); cls[key(v[0],v[1],v[2])]=ncls; } ncls++; }
  S_L=calloc(ncls,1);G_L=calloc(ncls,1);S_M=calloc(ncls,1);G_M=calloc(ncls,1); memset(firstD,0,sizeof firstD); ngr=0;
  for(int s=1;s<=r;s++){memset(used,0,sizeof used);memset(dused,0,sizeof dused);used[s]=1;a[0]=s;dfs(1);}
  // multiplicative k=1,2: cycle v_0=1, v_{i+1}=h_{i%2} v_i ; check Hamiltonian on Z_p^* and edges distinct
  int e[1024],vis[1024],ed[1024];
  for(int h0=2;h0<p;h0++) for(int h1=2;h1<p;h1++){ memset(vis,0,sizeof(int)*p); memset(ed,0,sizeof(int)*p); int v=1,ok=1;
    for(int i=0;i<p-1;i++){ if(vis[v]){ok=0;break;} vis[v]=1; int h=(i%2)?h1:h0; int nv=v*h%p; int d=((nv-v)%p+p)%p; if(d==0||ed[d]){ok=0;break;} ed[d]=1; e[i]=d; v=nv; }
    if(ok && v==1) windows(e,p-1,S_M,G_M); }
  int sL=0,gL=0,sM=0,gM=0,sU=0,gU=0,zs=0; for(int c=0;c<ncls;c++){ sL+=S_L[c]; gL+=G_L[c]; sM+=S_M[c]; gM+=G_M[c]; sU+=S_L[c]|S_M[c]; gU+=G_L[c]|G_M[c]|S_L[c]|S_M[c]; }
  // zero-sum classes cannot be strong
  for(int y=2;y<p;y++){int z=(2*p-1-y)%p; if(z>y && z!=1){ if(clsof(1,y,z)>=0) ; }}
  int fd=0; for(int D=1;D<r;D++) if(!firstD[D]) {fd++;}
  printf("p=%d r=%d graceful=%ld classes=%d | strong 3-window: L=%d M=%d union=%d | Graham 4-window: L=%d M=%d union=%d | first-diff D missing:",p,r,ngr,ncls,sL,sM,sU,gL,gM,gU);
  for(int D=1;D<r;D++) if(!firstD[D]) printf(" %d",D); printf("\n");
  if(gU<ncls){ printf("  Graham-uncovered classes:"); int shown=0; for(int x=1;x<p;x++)for(int y=x+1;y<p;y++)for(int z=y+1;z<p;z++){int c=cls[key(x,y,z)]; if(c>=0&&!(G_L[c]|G_M[c])){ printf(" {%d,%d,%d}",x,y,z); G_L[c]=1; if(++shown>=12) goto done;}} done: printf("\n"); }
  fflush(stdout); free(cls);free(S_L);free(G_L);free(S_M);free(G_M);} }
