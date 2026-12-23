/* Certificate checker for Erdos #475, independent of solve.c (no primitive root, no necklaces, no search).
   Reads orderings (one per line, residues mod p separated by spaces) on stdin. For each line checks:
   distinct residues in 1..p-1, partial sums s_1..s_t pairwise distinct mod p. Then marks the subsets
   c*A for every c = 1..p-1 (each is valid: multiply the ordering by c) in a bitmap of all 2^(p-1) subsets.
   Passes only if every nonempty subset of {1..p-1} is marked.  Usage: zcat file.gz | check_certs p */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
int main(int argc,char**argv){
  int p=atoi(argv[1]); uint64_t N=1ULL<<(p-1);
  uint8_t *bm=calloc(N/8+1,1); if(!bm){puts("alloc failed");return 3;}
  char line[1024]; long lines=0;
  while(fgets(line,sizeof line,stdin)){
    int o[64],t=0; char *q=line,*e;
    while(1){ long v=strtol(q,&e,10); if(e==q) break; if(t>=64){printf("BAD too long line %ld\n",lines+1);return 2;} o[t++]=(int)v; q=e; }
    if(!t){ printf("BAD empty line %ld\n",lines+1); return 2; }
    char seen[128]={0}, sums[128]={0}; long s=0;
    for(int i=0;i<t;i++){ if(o[i]<1||o[i]>=p||seen[o[i]]){printf("BAD element line %ld\n",lines+1);return 2;} seen[o[i]]=1;
      s=(s+o[i])%p; if(sums[s]){printf("BAD repeated partial sum line %ld\n",lines+1);return 2;} sums[s]=1; }
    for(int c=1;c<p;c++){ uint64_t m=0; for(int i=0;i<t;i++) m|=1ULL<<((long)c*o[i]%p-1); bm[m>>3]|=1<<(m&7); }
    lines++;
  }
  uint64_t cov=0; for(uint64_t m=1;m<N;m++) cov+=(bm[m>>3]>>(m&7))&1;
  int ok = (cov==N-1);
  printf("p=%d lines=%ld valid=all covered=%llu of %llu nonempty subsets -> %s\n",p,lines,(unsigned long long)cov,(unsigned long long)(N-1),ok?"PASS":"FAIL");
  return ok?0:1;
}
