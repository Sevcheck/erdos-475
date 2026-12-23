// Enumerate graceful permutations of [1..r] (|consecutive diffs| = {1..r-1}); record which
// unordered pairs {A,B} = {|d_{r-2}|,|d_{r-1}|} (last two abs diffs) occur, and which ordered signed
// pairs (d_{r-2}, d_{r-1}) occur up to global sign.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int r,a[64],used[64],dused[64]; long cnt; char pairU[64][64]; char pairS[64][64][2];
void dfs(int k){ if(k==r){cnt++; int d1=a[r-2]-a[r-3], d2=a[r-1]-a[r-2]; int A=abs(d1),B=abs(d2);
    pairU[A][B]=pairU[B][A]=1; pairS[A][B][(d1>0)==(d2>0)]=1; return;}
  for(int v=1;v<=r;v++){ if(used[v])continue; int d=abs(v-a[k-1]); if(dused[d])continue;
    used[v]=1;dused[d]=1;a[k]=v; dfs(k+1); used[v]=0;dused[d]=0;} }
int main(int c,char**v){ for(r=atoi(v[1]);r<=atoi(v[2]);r++){ memset(pairU,0,sizeof pairU); memset(pairS,0,sizeof pairS); cnt=0;
   for(int s=1;s<=r;s++){memset(used,0,sizeof used);memset(dused,0,sizeof dused);used[s]=1;a[0]=s;dfs(1);}
   int missU=0,missS=0; printf("r=%d graceful=%ld\n",r,cnt);
   printf("  missing unordered {A,B}:"); for(int A=1;A<r;A++)for(int B=A+1;B<r;B++) if(!pairU[A][B]){printf(" {%d,%d}",A,B);missU++;} printf("  (%d)\n",missU);
   printf("  missing ordered (A,B,same/opp) [A=|d_{r-2}|,B=|d_{r-1}|]:"); for(int A=1;A<r;A++)for(int B=1;B<r;B++) if(A!=B) for(int s=0;s<2;s++) if(!pairS[A][B][s]){printf(" (%d,%d,%s)",A,B,s?"same":"opp");missS++;} printf(" (%d)\n",missS); fflush(stdout);} }
