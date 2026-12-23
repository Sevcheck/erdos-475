# Theorem B via the short route: from Theorem A's cyclic Graham ordering of Z_n\{0,±1}, delete each edge w and check the
# rest (cyclic order, starting after w) is a strong ordering of Z_n\{0,±1,w}. All odd n in range, every w.
import sys
lo,hi=int(sys.argv[1]),int(sys.argv[2]); bad=0; cnt=0
for n in range(lo,hi+1,2):
    r=(n-1)//2; eps=lambda j:(-1)**(r-j)
    seq=[eps(j)*j%n for j in range(2,r)]+[(-r)%n]+[(-eps(j)*j)%n for j in range(r-1,1,-1)]+[r]
    m=len(seq)
    for k in range(m):
        w=seq[k]; path=[seq[(k+1+i)%m] for i in range(m-1)]
        s=0; seen={0}; ok=sorted(path)==sorted(set(range(1,n))-{1,n-1,w})
        for a in path:
            s=(s+a)%n
            if s in seen: ok=False; break
            seen.add(s)
        cnt+=1; bad+= (not ok)
print(f"odd n in [{lo},{hi}]: {cnt} deletions checked, failures {bad}")
