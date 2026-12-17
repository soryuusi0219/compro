from pathlib import Path
import itertools,random,sys,subprocess,collections
R=random.Random(20261217)
A=R.randrange; S=R.sample
checks=collections.Counter()
B=Path(sys.argv[1])
def run(target_stem,data,expected):
    got=subprocess.run([str(B.resolve()/target_stem)],input=data,text=True,capture_output=True,timeout=3,check=True).stdout.split()
    exp=list(map(str,expected))
    if got!=exp:raise AssertionError((target_stem,data,exp,got))
    checks[target_stem]+=1
# Six range-update or query drivers: distinct indexing conventions.
for k in range(32):
 for kind,stem in enumerate(['range_add_range_sum_lazy_segtree_template','range_assign_range_min_lazy_segtree_template','range_assign_range_sum_lazy_segtree_template','range_min_segtree_template','range_sum_bit_2d','range_sum_segtree_2d']):
    n=A(1,100); q=200; inf=2147483647
    a=[inf if kind in (1,3) else 0]*n;ini=int(kind in (0,4,5))
    data=f'{n} {q}\n';expected=[]
    for t in range(q):
        x,y=sorted([A(n),A(n)])
        if A(2) and t+1<q:
            val=A(10000)
            if kind<3:
                data+=f'0 {x+ini} {y+ini} {val}\n'
                for i in range(x,y+1):a[i]=a[i]+val if kind==0 else val
            else:
                data+=f'0 {x+ini} {val}\n'
                a[x]=val if kind==3 else a[x]+val
        else:
            data+=f'1 {x+ini} {y+ini}\n'
            expected.append((min if kind in (1,3) else sum)(a[x:y+1]))
    run(stem,data,expected)
for k in range(64):
 n=A(2,8); E=[(i,j) for i in range(n) for j in range(n) if i!=j]
 G=S(E,A(1,len(E)+1));m=len(G)
 W=[(i,j,A(-8,13))for i,j in G]; source=A(n)
 inf=10**9
 d=[[0 if i==j else inf for j in range(n)] for i in range(n)]
 for i,j,v in W:d[i][j]=v
 for z,i,j in itertools.product(range(n),repeat=3):
    if max(d[i][z],d[z][j])<inf:d[i][j]=min(d[i][j],d[i][z]+d[z][j])
 neg=any(d[source][i]<inf and d[i][i]<0 for i in range(n))
 run('bellman_ford',f'{n} {m} {source}\n'+''.join(f'{i} {j} {v}\n' for i,j,v in W),['NEGATIVE','CYCLE'] if neg else ['INF' if x==inf else x for x in d[source]])
 adj=[[j for i,j in G if i==x] for x in range(n)]
 dd=[0]+[-1]*(n-1);que=[0]
 for x in que:
    for y in adj[x]:
        if dd[y]<0:dd[y]=dd[x]+1;que.append(y)
 run('bfs_dijkstra_1',f'{n}\n'+''.join(f'{i+1} {len(a)} '+ ' '.join(str(j+1)for j in a)+'\n' for i,a in enumerate(adj)),itertools.chain.from_iterable(enumerate(dd,1)))
 H=[(i,j,A(1,30)) for i,j in G]
 best=min(sum(c for u,v,c in H if mask>>u&1 and not mask>>v&1) for mask in range(1,1<<(n-1),2))
 for stem in ('max_flow','minimum_cut_lattice'):
    run(stem,f'{n} {m}\n'+''.join(f'{i} {j} {v}\n' for i,j,v in H),[best])
 L=''.join(R.choice('LR')for i in range(n)); C=[A(1,40) for i in range(n)]
 P=[(i,j,A(1,50)) for i,j in G if i<j]
 best=min(sum(c for i,c in enumerate(C) if (mask>>i&1)==(L[i]=='L'))+sum(c for i,j,c in P if mask>>i&1 and not mask>>j&1) for mask in range(1<<n))
 run('project_selection',f'{n} {len(P)}\n{L}\n'+' '.join(map(str,C))+'\n'+''.join(f'{i+1} {j+1} {v}\n' for i,j,v in P),[best])
 M=[(i,j,A(1,4),A(0,6))for i,j in G if i<j][:7];f=A(1,5)
 best=inf
 for flows in itertools.product(*(range(c+1)for _,_,c,_ in M)):
    net=[0]*n;cost=0
    for (i,j,cap,w),x in zip(M,flows):
        net[i]+=x;net[j]-=x; cost+=x*w
    if net==[f]+[0]*(n-2)+[-f]:best=min(best,cost)
 for stem in ('min_cost_flow','min_cost_flow_modified'):
    run(stem,f'{n} {len(M)} {f}\n'+''.join(f'{i} {j} {c} {v}\n'for i,j,c,v in M),[-1 if best==inf else best])
 words=set();data='160\n';expect=[]
 for t in range(160):
    word=''.join(R.choice('ACGT')for j in range(A(1,8)))
    if A(2):data+='insert '+word+'\n'; words.add(word)
    else:data+='find '+word+'\n';expect.append('yes' if word in words else 'no')
 run('dictionary_trie',data,expect)
for k,v in sorted(checks.items()):print(k,v)
print('OK',len(checks),sum(checks.values()))
