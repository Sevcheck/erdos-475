/* Erdos #475 parity experiment, existence mode (for p where full enumeration is too big).
   For each zero-sum A in F_p^* (one rep per dilation class), each split A = Z1 u Z2
   (both zero-sum, Z1 holds A's smallest element), one split per orbit of the
   dilations that fix A (so counts are splits up to dilation):
   Q2/Q1: smallest R (4,6,8,...) such that some valid ordering of A has <= R cyclic runs
          AND restricts to valid orderings of Z1 and Z2 ("shuffle-valid"). Min linear runs
          over all rotations equals min cyclic runs. If none for any R, Q1 fails.
          Also smallest R over ALL valid orderings (no restriction), only searched when the
          shuffle-valid minimum is above 4.
   Q3: only for |Z1|,|Z2| both even (otherwise both parities follow from rotation):
          do shuffle-valid orderings of both inversion parities exist?
   Valid orderings of a zero-sum set are closed under rotation, and runs/shuffle-validity
   are rotation-invariant, so a[0] is fixed first. Node limit per search; misses reported.
   Usage: exist p part nparts [nodelimit]                                    */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef long long ll;
static int p,k,a[32]; static uint32_t Z; static int R, wantshuf; static ll nodes, lim; static int c1,c2;
static int parseen; static int parmode;
static int side0;
static int dfs(int d,uint32_t used,int sum,uint32_t sm,int s1,uint32_t m1,int s2,uint32_t m2,int cur,int ch,int inv,int seen2){
  if(++nodes>lim) return -1;
  if(d==k){
    int cyc=ch+(cur!=side0);
    if(cyc>R) return 0;
    if(parmode){ parseen|=1<<(inv&1); return parseen==3; }
    return 1; }
  for(int i=1;i<k;i++) if(!(used>>i&1)){
    int x=a[i], sd=(Z>>i)&1;
    int ns=(sum+x)%p; if(sm>>ns&1) continue; if(ns==0&&d<k-1) continue;
    int nch=ch+(sd!=cur); if(nch>R) continue;
    int ns1=s1,ns2=s2; uint32_t nm1=m1,nm2=m2;
    if(wantshuf){ if(sd){ns1=(s1+x)%p; if(m1>>ns1&1) continue; nm1|=1u<<ns1;} else {ns2=(s2+x)%p; if(m2>>ns2&1) continue; nm2|=1u<<ns2;} }
    int r=dfs(d+1,used|1u<<i,ns,sm|1u<<ns,ns1,nm1,ns2,nm2,sd,nch,inv+(sd?seen2:0),seen2+(sd?0:1));
    if(r) return r;
  }
  return 0;
}
static int search(int Rr,int shuf,int pm){ R=Rr; wantshuf=shuf; nodes=0; parmode=pm; parseen=0;
  side0=Z&1; int x=a[0]%p;
  int s1=0,s2=0; uint32_t m1=0,m2=0; if(side0){s1=x;m1=1u<<x;} else {s2=x;m2=1u<<x;}
  return dfs(1,1u,x,1u<<x,s1,m1,s2,m2,side0,0,0,side0?0:1); }
int main(int argc,char**argv){
  p=atoi(argv[1]); int part=atoi(argv[2]), np=atoi(argv[3]); lim=argc>4?atoll(argv[4]):200000000LL;
  uint32_t only=argc>5?(uint32_t)atoll(argv[5]):0; int sp=argc>6?atoi(argv[6]):0, nsp=argc>7?atoi(argv[7]):1; ll zi=0;
  int g=0; for(int c=2;c<p;c++){int x=1,o=0; do{x=x*c%p;o++;}while(x!=1); if(o==p-1){g=c;break;}}
  int lg[64],pw[64]; {int x=1; for(int e=0;e<p-1;e++){pw[e]=x; lg[x]=e; x=x*g%p;}}
  int n=p-1; ll idx=0;
  ll nsets=0,nspl=0, hs[40]={0}, ha[40]={0}, q1fail=0, unres=0, ee=0, eeboth=0, eeone=0, eeunres=0;
  for(uint32_t m=1;m<(1u<<n);m++){
    int kk=__builtin_popcount(m); if(kk<4) continue;
    int s=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) s+=x; if(s%p) continue;
    uint32_t lm=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) lm|=1u<<lg[x];
    int canon=1; for(int r=1;r<n;r++){ uint32_t rot=((lm>>r)|(lm<<(n-r)))&((1u<<n)-1);
      uint32_t mm=0; for(int e=0;e<n;e++) if(rot>>e&1) mm|=1u<<(pw[e]-1); if(mm<m){canon=0;break;} }
    if(!canon) continue;
    if(only){ if(m!=only) continue; } else if((idx++)%np!=part) continue;
    k=0; for(int x=1;x<p;x++) if(m>>(x-1)&1) a[k++]=x;
    fprintf(stderr,"SET idx=%lld k=%d mask=%u\n",idx-1,k,m);
    /* stabilizer of A under dilation: list multipliers c with cA=A, as index permutations */
    int nst=0; static int perm[32][32];
    { int idxof[64]; for(int j=0;j<k;j++) idxof[a[j]]=j;
      for(int c=1;c<p;c++){ int ok=1; for(int j=0;j<k&&ok;j++) if(!(m>>(((a[j]*c)%p)-1)&1)) ok=0;
        if(ok){ for(int j=0;j<k;j++) perm[nst][j]=idxof[(a[j]*c)%p]; nst++; } } }
    uint32_t full=(k==32)?0xffffffffu:((1u<<k)-1);
    int any=0;
    for(uint32_t z=1; z<(1u<<k)-1; z+=2){ int t=0; for(int i=0;i<k;i++) if(z>>i&1) t+=a[i]; if(t%p) continue;
      if(nst>1){ uint32_t zc=full&~z, mn=z<zc?z:zc, key=mn;
        for(int c=1;c<nst;c++){ uint32_t im=0; for(int j=0;j<k;j++) if(z>>j&1) im|=1u<<perm[c][j]; uint32_t ic=full&~im; if(im<key)key=im; if(ic<key)key=ic; }
        if(key!=mn) continue; }
      if((zi++)%nsp!=sp) continue; if(only && zi%2000==0) fprintf(stderr,"split %lld\n",zi);
      any=1; nspl++; Z=z; c1=__builtin_popcount(z); c2=k-c1;
      int ms=-1, ma=-1, r;
      for(int Rr=4;Rr<=k;Rr+=2){ r=search(Rr,1,0); if(r==1){ms=Rr;break;} if(r<0){ms=-2;break;} }
      if(ms==4) ma=4;
      else { for(int Rr=4;Rr<=k;Rr+=2){ r=search(Rr,0,0); if(r==1){ma=Rr;break;} if(r<0){ma=-2;break;} } }
      if(ms>0) hs[ms]++; if(ma>0) ha[ma]++;
      if(ms==-1) q1fail++; if(ms==-2||ma==-2) unres++;
      if(ms!=4 || ma!=4){ printf("NOTE p=%d A={",p); for(int j=0;j<k;j++) printf("%d,",a[j]); printf("} Z1={"); for(int j=0;j<k;j++) if(z>>j&1) printf("%d,",a[j]); printf("} minShuf=%d minAll=%d\n",ms,ma); }
      if(c1%2==0&&c2%2==0 && ms>0){ ee++; r=search(k,1,1); if(r==1) eeboth++; else if(r==0){ eeone++; printf("ONEPAR p=%d k=%d A={",p,k); for(int j=0;j<k;j++) printf("%d,",a[j]); printf("} Z1={"); for(int j=0;j<k;j++) if(z>>j&1) printf("%d,",a[j]); printf("} parity=%s\n",parseen==1?"even":"odd"); } else { eeunres++; printf("UNRES-PARITY p=%d k=%d A={",p,k); for(int j=0;j<k;j++) printf("%d,",a[j]); printf("} Z1={"); for(int j=0;j<k;j++) if(z>>j&1) printf("%d,",a[j]); printf("} seen=%d\n",parseen); } }
    }
    if(any) nsets++;
    fflush(stdout);
  }
  printf("SUMMARY p=%d part=%d/%d sets=%lld splits=%lld Q1fail=%lld unresolved=%lld\n",p,part,np,nsets,nspl,q1fail,unres);
  printf("MINSHUF"); for(int r=0;r<40;r++) if(hs[r]) printf(" %d:%lld",r,hs[r]); printf("\n");
  printf("MINALL"); for(int r=0;r<40;r++) if(ha[r]) printf(" %d:%lld",r,ha[r]); printf("\n");
  printf("EVENEVEN splits=%lld both=%lld oneonly=%lld unresolved=%lld\n",ee,eeboth,eeone,eeunres);
  return 0;
}
