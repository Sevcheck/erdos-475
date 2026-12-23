// For each dilation class A of subsets of F_p^*: valid?, r(A)={a: R(A\a)>0}, U(A)={a: exists valid sigma of A with sigma\a valid}
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint64_t u64;
int p, el[64], k;
// strong ordering search on set given by array
static int strong_dfs(int *e,int n,int used,int s,u64 vis){
  if(__builtin_popcount(used)==n) return 1;
  for(int i=0;i<n;i++) if(!(used>>i&1)){int t=(s+e[i])%p; if(vis>>t&1) continue;
    if(strong_dfs(e,n,used|1<<i,t,vis|1ULL<<t)) return 1;}
  return 0;
}
static int weak_dfs(int *e,int n,int used,int s,u64 vis){
  if(__builtin_popcount(used)==n) return 1;
  for(int i=0;i<n;i++) if(!(used>>i&1)){int t=(s+e[i])%p; if(vis>>t&1) continue;
    if(weak_dfs(e,n,used|1<<i,t,vis|1ULL<<t)) return 1;}
  return 0;
}
int ai; // index of a
static int two_dfs(int used,int sf,u64 vf,int sn,u64 vn){
  if(used==(1<<k)-1) return 1;
  for(int i=0;i<k;i++) if(!(used>>i&1)){
    int tf=(sf+el[i])%p; if(vf>>tf&1) continue;
    if(i==ai){ if(two_dfs(used|1<<i,tf,vf|1ULL<<tf,sn,vn)) return 1; }
    else { int tn=(sn+el[i])%p; if(vn>>tn&1) continue;
      if(two_dfs(used|1<<i,tf,vf|1ULL<<tf,tn,vn|1ULL<<tn)) return 1; }
  }
  return 0;
}
int main(int argc,char**argv){
  p=atoi(argv[1]); int kmax=argc>2?atoi(argv[2]):p-1;
  int n=p-1; long tot[64]={0},valid[64]={0},hist_r[64][64]={{0}},hist_u[64][64]={{0}},blockedA[64]={0};
  long viol[64]={0}; int shown_r[64]={0},shown_u[64]={0};
  for(u64 m=1;m<(1ULL<<n);m++){
    k=__builtin_popcountll(m); if(k>kmax) continue;
    // canonical under dilation
    int canon=1;
    for(int l=2;l<p&&canon;l++){u64 im=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) im|=1ULL<<((x*l%p)-1); if(im<m) canon=0;}
    if(!canon) continue;
    k=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) el[k++]=x;
    tot[k]++;
    if(!weak_dfs(el,k,0,0,0)) { printf("COUNTEREXAMPLE p=%d\n",p); continue;}
    valid[k]++;
    int r=0,u=0; int rset[64],uset[64];
    for(int i=0;i<k;i++){
      int e2[64],c=0; for(int j=0;j<k;j++) if(j!=i) e2[c++]=el[j];
      rset[i]=strong_dfs(e2,c,0,0,1ULL); r+=rset[i];
      ai=i; uset[i]= rset[i]?1:two_dfs(0,0,0,0,0); u+=uset[i];
      if(!uset[i]) blockedA[k]++;
    }
    hist_r[k][r]++; hist_u[k][u]++; {int S=0;for(int i=0;i<k;i++)S+=el[i];S%=p; int TinA=0; for(int i=0;i<k;i++) if(el[i]==S) TinA=1; if(r!=k-TinA){viol[k]++; printf("VIOL r=%d k=%d\n",r,k);} for(int i=0;i<k;i++) if(!rset[i] && el[i]!=S) printf("VIOL2\n");}
    if(k>=3 && r==1 && shown_r[k]<2){shown_r[k]++; printf("r=1 k=%d A={",k); for(int i=0;i<k;i++)printf("%d%s",el[i],i<k-1?",":""); int S=0;for(int i=0;i<k;i++)S+=el[i]; printf("} sum=%d r-elt=",S%p); for(int i=0;i<k;i++) if(rset[i])printf("%d",el[i]); printf(" U={"); for(int i=0;i<k;i++) if(uset[i])printf("%d ",el[i]); printf("}\n");}
    if(k>=3 && u==2 && shown_u[k]<2){shown_u[k]++; printf("|U|=2 k=%d A={",k); for(int i=0;i<k;i++)printf("%d%s",el[i],i<k-1?",":""); printf("} U={"); for(int i=0;i<k;i++) if(uset[i])printf("%d ",el[i]); printf("}\n");}
  }
  for(int kk=1;kk<=kmax&&kk<p;kk++){ printf("p=%d k=%d classes=%ld valid=%ld  r-hist:",p,kk,tot[kk],valid[kk]);
    for(int j=0;j<=kk;j++) if(hist_r[kk][j]) printf(" %d:%ld",j,hist_r[kk][j]);
    printf("  |U|-hist:"); for(int j=0;j<=kk;j++) if(hist_u[kk][j]) printf(" %d:%ld",j,hist_u[kk][j]);
    printf(" viol=%ld",viol[kk]); printf("  (a,A) pairs with a outside U: %ld\n",blockedA[kk]);}
}
