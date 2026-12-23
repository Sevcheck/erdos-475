// Explicit Graham ordering of Z_n \ {0,1,-1} (n = 2r+1 odd) and strong ordering of Z_n\{0,1,-1,r},
// from the Walecki graceful permutation via HOS Lemma 4.1. Verifies for every odd n in a range.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ int nmin=atoi(v[1]),nmax=atoi(v[2]); long bad=0,cnt=0;
  for(int n=nmin;n<=nmax;n+=2){ if(n<7)continue; int r=(n-1)/2; int *al=malloc(sizeof(int)*(r+1)),*d=malloc(sizeof(int)*(r+1)),*seq=malloc(sizeof(int)*n);
    int lo=1,hi=r; for(int i=1;i<=r;i++){ al[i]=(i%2)?lo++:hi--; }      // Walecki 1, r, 2, r-1, ...
    for(int i=1;i<r;i++) d[i]=al[i+1]-al[i];                            // |d_i| = r-i, so |d_{r-1}| = 1
    if(abs(d[r-1])!=1){printf("n=%d walecki last diff %d\n",n,d[r-1]);bad++;continue;}
    int k=0; for(int i=r-2;i>=1;i--) seq[k++]=((-d[i])%n+n)%n; seq[k++]=n-r; for(int i=1;i<=r-2;i++) seq[k++]=((d[i])%n+n)%n; seq[k++]=r;
    char *u=calloc(n,1),*s=calloc(n,1); int ok=(k==n-3); int ps=0;
    for(int i=0;i<k&&ok;i++){ int a=seq[i]; if(a==0||a==1||a==n-1||u[a]) ok=0; u[a]=1; ps=(ps+a)%n; if(s[ps]) ok=0; s[ps]=1; if(i<k-1 && ps==0) ok=0; }
    if(ps!=0) ok=0; cnt++; if(!ok){bad++; printf("FAIL n=%d\n",n);}
    if(n==11||n==13){printf("n=%d ordering:",n);for(int i=0;i<k;i++)printf(" %d",seq[i]);printf("\n");}
    free(al);free(d);free(seq);free(u);free(s);}
  printf("odd n in [%d,%d], n>=7: checked %ld, failures %ld\n",nmin,nmax,cnt,bad); }
