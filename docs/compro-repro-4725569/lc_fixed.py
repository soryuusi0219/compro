"""Replay Library Checker fixed files for trusted, pinned local copies. No network."""
from pathlib import Path
import argparse,collections,csv,hashlib,json,os,shutil,subprocess,tempfile,tomllib
from concurrent.futures import ThreadPoolExecutor

cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument("repo",type=Path)
cli.add_argument("lc",type=Path,help="library-checker-problems checkout")
cli.add_argument("--target",help="for example library_checker/convolution_mod")
cli.add_argument("--bin-dir",type=Path,help="use existing trusted executables named after source file stems")
cli.add_argument("-j",type=int,choices=range(1,9),default=2)
args=cli.parse_args()
here=Path(__file__).resolve().parent
repo,lc=args.repo.resolve(),args.lc.resolve()
for path,rev in [(repo,"4725569d544c87e5080d1ebb4f21e4cc2c813dba"),(lc,"9e8d25b9fe1b8eac878b3e3b6a9d205a06b6f653")]:
    if subprocess.check_output(['git','-C',str(path),'rev-parse','HEAD'],text=True).strip()!=rev:
        cli.error(f"checkout revision differs: {path.name}; see README.txt")
def read_csv(file):
    with (here/file).open(encoding='utf-8-sig',newline='') as f:return list(csv.reader(f))[1:]
def sha(data):return hashlib.sha256(data).hexdigest()
def under(directory,relative):
    dest=(directory/relative).resolve()
    if not dest.is_relative_to(directory):raise ValueError(relative)
    return dest
targets={row[0]:row[2] for row in read_csv("targets.csv")}
jobs=collections.defaultdict(list)
for target,problem,filename,method,expected,_ in read_csv("lc-fixed.csv"):
    if not args.target or args.target==target:
        jobs[problem].append((target,filename,expected))
if not jobs:cli.error("No matching target in lc-fixed.csv")
cxx=os.getenv("CXX","g++")
def one(problem):
    d=under(lc,problem);config=tomllib.loads((d/'info.toml').read_text())
    hashes=json.loads((d/'hash.json').read_text())
    counts=collections.Counter()
    with tempfile.TemporaryDirectory(prefix='lc-fixed-') as folder:
        work=Path(folder);programs={}
        def prepare_checker():
            if (work/'judge').exists():return
            # Generate params only inside a throwaway copy, never in the checkout.
            p=work/problem
            shutil.copytree(d,p)
            shutil.copytree(lc/'common',work/'common')
            (p/'params.h').write_text(''.join(f"#define {key} "+('(long long)' if isinstance(val,int) else '')+json.dumps(val)+'\n' for key,val in config.get('params',{}).items()))
            for src,dst in [(p/'sol/correct.cpp','ans'),(under(p,config.get('checker','checker.cpp')),'judge')]:
                subprocess.run([cxx,'-O0','-std=gnu++17','-I'+str(work/'common'),'-I'+str(p),str(src),'-o',str(work/dst)],check=True,cwd=work,timeout=180)
        def output(exe):
            return subprocess.run([str(exe)],input=data,capture_output=True,check=True,cwd=work,timeout=20).stdout
        for target,name,expect in jobs[problem]:
            src=under(repo/'build/expanded',targets[target])
            if src not in programs:
                if args.bin_dir:
                    programs[src]=args.bin_dir.resolve()/src.stem
                else:
                    if not src.is_file():raise FileNotFoundError("First run make expand-verify: "+str(src))
                    exe=work/("driver"+str(len(programs)))
                    subprocess.run([cxx,'-std=gnu++20','-O2','-pipe','-I'+str(repo),'-I'+str(repo/'third_party/ac-library'),str(src),'-o',str(exe)],check=True,cwd=work,timeout=240)
                    programs[src]=exe
            i=under(d/'gen',name);data=i.read_bytes()
            if not sha(data)==expect==hashes[name]:raise ValueError('input hash mismatch '+str(i))
            ref=hashes[i.stem+'.out']
            got=output(programs[src])
            if sha(got)==ref:status='HASH'
            elif sha(got.rstrip()+b'\n')==ref:status='HASH_NL'
            else:
                prepare_checker()
                ans=work/(i.stem+'.ans')
                if not ans.exists():ans.write_bytes(output(work/'ans'))
                if sha(ans.read_bytes())!=ref:raise ValueError('reference hash mismatch '+str(i))
                (work/'actual.out').write_bytes(got)
                check=subprocess.run([str(work/'judge'),str(i),str(work/'actual.out'),str(ans)],cwd=work,capture_output=True,timeout=20)
                if check.returncode:raise ValueError((problem,target,name,check.stderr[:300]))
                status='CHECKER'
            counts[status]+=1
        print(problem,sum(counts.values()),flush=True)
    return counts
with ThreadPoolExecutor(max_workers=args.j) as pool:
    counts=sum(pool.map(one,sorted(jobs)),collections.Counter())
print("OK",len(jobs),sum(counts.values()),dict(counts))

