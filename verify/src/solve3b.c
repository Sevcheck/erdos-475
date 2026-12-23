// Complement-3 check for Erdos #475 (Graham form, and Alspach/strong form when sum != 0).
// For prime p, every A = Z_p \ {0,x,y,z} up to scaling: find an ordering with partial sums
// s_1..s_t distinct (mode G) or 0,s_1..s_t distinct (mode S). Randomized DFS with restarts,
// then simulated annealing fallback. Every found ordering is re-verified independently.
// Usage: solve3b pmin pmax mode(G|S) [seed]   (v2: fewer DFS restarts, annealing starts from a scaled primitive-root R-sequencing)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef RESTARTS
#define RESTARTS 300
#endif
static int p,t,strong,el[1024],used[1024],seen[1024],ord[1024]; static long nodes,lim;
static unsigned long long rs=88172645463325252ULL;
static inline unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)(rs>>11);}
static int dfs(int d,int s){ if(d==t) return 1; if(++nodes>lim) return 0;
  int st=rnd()%t;
  for(int q=0;q<t;q++){int i=(st+q)%t; if(used[i])continue; int ns=s+el[i]; if(ns>=p)ns-=p; if(seen[ns])continue;
    used[i]=1;seen[ns]=1;ord[d]=el[i]; if(dfs(d+1,ns))return 1; used[i]=0;seen[ns]=0;} return 0;}
static int cost(int *a){ static int cnt[1024]; memset(cnt,0,sizeof(int)*p); int s=0,c=0; if(strong)cnt[0]=1;
  for(int i=0;i<t;i++){s+=a[i]; if(s>=p)s-=p; if(cnt[s])c++; cnt[s]++;} return c;}
static int g_prim=0,g_for=0;
static int anneal(long iters){ int a[1024]; int j=0;
  if(g_for!=p){ g_prim=0; g_for=p; for(int g=2;g<p;g++){ int x=1,ok=1; for(int i=1;i<p-1;i++){ x=x*g%p; if(x==1){ok=0;break;} } if(ok){g_prim=g;break;} } }
  int lam=1+rnd()%(p-1); int x=lam;  // scaled geometric sequence lam*g^i
  for(int i=0;i<p-1;i++){ int inA=0; for(int k=0;k<t;k++) if(el[k]==x){inA=1;break;} if(inA) a[j++]=x; x=x*g_prim%p; }
  int rot=rnd()%t; int b[1024]; for(int i=0;i<t;i++) b[i]=a[(i+rot)%t]; memcpy(a,b,sizeof(int)*t);
  int c=cost(a); double T=1.0;
  for(long it=0;it<iters&&c>0;it++){ int i=rnd()%t,k=rnd()%t; if(i==k)continue; int save[1024];
    int mv=rnd()%2; if(mv==0){ int y=a[i];a[i]=a[k];a[k]=y; } else { memcpy(save,a,sizeof(int)*t); int y=a[i]; if(i<k){ memmove(a+i,a+i+1,sizeof(int)*(k-i)); a[k]=y;} else { memmove(a+k+1,a+k,sizeof(int)*(i-k)); a[k]=y; } }
    int c2=cost(a); if(c2<=c || exp((c-c2)/T) > (rnd()%1000000)/1e6) c=c2; else { if(mv==0){int y=a[i];a[i]=a[k];a[k]=y;} else memcpy(a,save,sizeof(int)*t); }
    T*=0.9999; if(T<0.08)T=0.08; }
  if(c==0){memcpy(ord,a,sizeof(int)*t);return 1;} return 0;}
static int verify(void){ static int sn[1024]; memset(sn,0,sizeof(int)*p); static int us[1024]; memset(us,0,sizeof(int)*p);
  int s=0; if(strong)sn[0]=1; for(int i=0;i<t;i++){int a=ord[i]; if(a<=0||a>=p||us[a])return 0; us[a]=1; for(int k=0;k<3;k++);
    s=(s+a)%p; if(sn[s])return 0; sn[s]=1;} return 1;}
static int isprime(int n){if(n<2)return 0;for(int d=2;d*d<=n;d++)if(n%d==0)return 0;return 1;}
static int inv(int a){int r=1,e=p-2;long b=a;while(e){if(e&1)r=(long)r*b%p;b=b*b%p;e>>=1;}return r;}
static void sort3(int*v){int x; if(v[0]>v[1]){x=v[0];v[0]=v[1];v[1]=x;} if(v[1]>v[2]){x=v[1];v[1]=v[2];v[2]=x;} if(v[0]>v[1]){x=v[0];v[0]=v[1];v[1]=x;}}
int main(int argc,char**argv){ int pmin=atoi(argv[1]),pmax=atoi(argv[2]); strong=(argv[3][0]=='S'); if(argc>4) rs^=strtoull(argv[4],0,10)*0x9E3779B97F4A7C15ULL;
  for(p=pmin;p<=pmax;p++){ if(!isprime(p)||p<7) continue; t=p-4; long classes=0,dfsok=0,saok=0,fail=0,skipped=0; long maxr=0;
    for(int y=2;y<p;y++) for(int z=y+1;z<p;z++){ int T[3]={1,y,z}; int canon=1;
      for(int k=1;k<3&&canon;k++){ int m=inv(T[k]); int v[3]={(long)T[0]*m%p,(long)T[1]*m%p,(long)T[2]*m%p}; sort3(v);
        if(v[1]<y || (v[1]==y && v[2]<z)) canon=0; }
      if(!canon) continue; classes++;
      if(strong && (1+y+z)%p==0){skipped++;continue;}
      int j=0; for(int a=1;a<p;a++) if(a!=1&&a!=y&&a!=z) el[j++]=a;
      int ok=0; long r;
      for(r=0;r<RESTARTS&&!ok;r++){ memset(used,0,sizeof(int)*t); memset(seen,0,sizeof(int)*p); if(strong)seen[0]=1; nodes=0; lim=20L*t; ok=dfs(0,0);}
      if(ok){dfsok++; if(r>maxr)maxr=r;}
      else { for(int k=0;k<200&&!ok;k++) ok=anneal(400000); if(ok) saok++; }
      if(ok && !verify()){ printf("VERIFY FAILED p=%d {1,%d,%d}\n",p,y,z); ok=0; }
      if(!ok){ fail++; printf("NOT FOUND p=%d complement {1,%d,%d}\n",p,y,z); fflush(stdout);} }
    printf("p=%d mode=%c classes=%ld skipped_zero_sum=%ld dfs=%ld (max restarts %ld) anneal=%ld NOT_FOUND=%ld\n",p,strong?'S':'G',classes,skipped,dfsok,maxr,saok,fail); fflush(stdout); }
}
