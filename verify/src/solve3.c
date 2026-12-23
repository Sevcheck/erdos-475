// Complement-3 check for Erdos #475 (Graham form, and Alspach/strong form when sum != 0).
// For prime p, every A = Z_p \ {0,x,y,z} up to scaling: find an ordering with partial sums
// s_1..s_t distinct (mode G) or 0,s_1..s_t distinct (mode S). Randomized DFS with restarts,
// then simulated annealing fallback. Every found ordering is re-verified independently.
// Usage: solve3 pmin pmax mode(G|S) [seed]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static int p,t,strong,el[1024],used[1024],seen[1024],ord[1024]; static long nodes,lim;
static unsigned long long rs=88172645463325252ULL;
static inline unsigned rnd(void){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (unsigned)(rs>>11);}
static int dfs(int d,int s){ if(d==t) return 1; if(++nodes>lim) return 0;
  int st=rnd()%t;
  for(int q=0;q<t;q++){int i=(st+q)%t; if(used[i])continue; int ns=s+el[i]; if(ns>=p)ns-=p; if(seen[ns])continue;
    used[i]=1;seen[ns]=1;ord[d]=el[i]; if(dfs(d+1,ns))return 1; used[i]=0;seen[ns]=0;} return 0;}
static int cost(int *a){ static int cnt[1024]; memset(cnt,0,sizeof(int)*p); int s=0,c=0; if(strong)cnt[0]=1;
  for(int i=0;i<t;i++){s+=a[i]; if(s>=p)s-=p; if(cnt[s])c++; cnt[s]++;} return c;}
static int anneal(long iters){ int a[1024]; memcpy(a,el,sizeof(int)*t);
  for(int i=t-1;i>0;i--){int j=rnd()%(i+1);int x=a[i];a[i]=a[j];a[j]=x;}
  int c=cost(a); double T=2.0;
  for(long it=0;it<iters&&c>0;it++){ int i=rnd()%t,j=rnd()%t; if(i==j)continue; int x=a[i];a[i]=a[j];a[j]=x;
    int c2=cost(a); if(c2<=c || exp((c-c2)/T) > (rnd()%1000000)/1e6) c=c2; else {x=a[i];a[i]=a[j];a[j]=x;}
    T*=0.99995; if(T<0.05)T=0.05; }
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
      for(r=0;r<2000&&!ok;r++){ memset(used,0,sizeof(int)*t); memset(seen,0,sizeof(int)*p); if(strong)seen[0]=1; nodes=0; lim=20L*t; ok=dfs(0,0);}
      if(ok){dfsok++; if(r>maxr)maxr=r;}
      else { for(int k=0;k<50&&!ok;k++) ok=anneal(2000000); if(ok) saok++; }
      if(ok && !verify()){ printf("VERIFY FAILED p=%d {1,%d,%d}\n",p,y,z); ok=0; }
      if(!ok){ fail++; printf("NOT FOUND p=%d complement {1,%d,%d}\n",p,y,z); fflush(stdout);} }
    printf("p=%d mode=%c classes=%ld skipped_zero_sum=%ld dfs=%ld (max restarts %ld) anneal=%ld NOT_FOUND=%ld\n",p,strong?'S':'G',classes,skipped,dfsok,maxr,saok,fail); fflush(stdout); }
}
