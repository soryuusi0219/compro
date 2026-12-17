"""Run compro checks from a local checkout, with temporary build outputs only."""
from pathlib import Path
import argparse,subprocess,tempfile,sys,os,shutil,json
here=Path(__file__).resolve().parent
arg=argparse.ArgumentParser()
arg.add_argument("repo",type=Path,help="local soryuusi0219/compro checkout")
arg.add_argument("checks",nargs="*",help="source names without .cpp; default: all finding cases")
arg.add_argument("--extra",action="store_true",help="add API, memory, projection and large convolution smoke tests")
arg.add_argument("--bench",action="store_true",help="compare performance; binary variants built only in a temporary copy")
arg.add_argument("--aoj",action="store_true",help="run 704 generated checks on the 14 registered AOJ drivers")
args=arg.parse_args();repo=args.repo.resolve()
if not (repo/'library/math/matrix.hpp').exists():arg.error("not a compro checkout")
cxx=os.getenv('CXX','g++')
cases='field_sign xor plusmax int128det token lyndon ring_api graph_ring dmst readg lichao wave wave_bool beats_unsigned beats_int sps_int sps_comp gf2rect'.split()
ce={'readg','lyndon','wave_bool','names','minplus'}
san={'xor','dmst','beats_int','sps_int','sps_comp'}
opt={'projection','large','conv_bench','lu_bench','xor_bench','arena'}
def build(src,root,dest,flags):
    return subprocess.run([cxx,*flags,'-I'+str(root),'-I'+str(root/'third_party/ac-library'),str(src),'-o',str(dest)],text=True,capture_output=True,timeout=240)
def run(name,root,folder,gnu=False):
    src=here/'src'/(name+'.cpp')
    if src.parent != here/'src' or not src.is_file():raise ValueError(name)
    opts=['-std=gnu++20' if gnu else '-std=c++20']
    opts+=['-O2'] if name in opt else ['-O1','-D_GLIBCXX_ASSERTIONS','-fsanitize=undefined','-fno-sanitize-recover=all']
    exe=folder/name
    print(f'\n[{name}]',opts[0],flush=True)
    built=build(src,root,exe,opts)
    if built.returncode:
       print('CE (expected on audited commit)' if name in ce else 'CE (unexpected)')
       print('\n'.join(built.stderr.splitlines()[:7]))
       if name not in ce: raise RuntimeError(name)
       return
    p=subprocess.run([exe],input=b'A\0B C\n' if name=='token' else b'',capture_output=True,timeout=180)
    out=p.stdout.decode(errors='replace')
    if name=='plusmax':print((out.splitlines() or ['no mismatch'])[0],'; mismatch lengths:',len(out.splitlines()))
    else: print(out.rstrip())
    if p.stderr: print(p.stderr.decode(errors='replace').strip())
    if p.returncode and (name not in san or b'runtime error' not in p.stderr):raise RuntimeError((name,p.returncode))
def bench(d):
    alt=d/'candidate';shutil.copytree(repo/'library',alt/'library')
    def change(filename,pairs):
        path=alt/'library/math'/filename;s=path.read_text()
        for a,b in pairs:
            if s.count(a)!=1: raise RuntimeError('benchmark overlay mismatch: '+filename)
            s=s.replace(a,b)
        path.write_text(s)
    change('bitmatrix.hpp',[('''      for(int j = column+1; j < n; ++j) {
        if(result.matrix.get(column,j)) result.matrix.flip(row,j);
      }''','''      int b=(column+1)/64;
      if(b<blocks()) {
        auto *out=result.matrix.row_data(row);
        const auto *in=result.matrix.row_data(column);
        out[b]^=in[b]&(~block_type(0)<<((column+1)%64));
        for(++b;b<blocks();++b)out[b]^=in[b];
      }''')])
    change('convolution_bit_xor_general.hpp',[("for(int j = pop; j < stepC; ++j, tmp += tmp) c[i] += C[i * stepC + j] * tmp;", "for(int j = pop; j <= 2*pop; ++j) { c[i] += C[i * stepC + j] * tmp; if(j<2*pop) tmp += tmp; }"),("for(int l1 = 0; l1 <= k; ++l1) for(int l2 = 0; l2 <= k; ++l2)", "const int d = soryuusi::popcount(static_cast<unsigned>(i)); for(int l1 = 0; l1 <= d; ++l1) for(int l2 = 0; l2 <= d; ++l2)")])
    run('conv_bench',repo,d)
    for root in (repo,alt):
        print('CURRENT' if root==repo else 'TEMPORARY VARIANT',flush=True)
        for name in ('lu_bench','xor_bench','equiv'):run(name,root,d)
def aoj(d):
    files=sorted((repo/'verify/aoj/manifests').rglob('*.json'))
    if len(files)!=14: raise RuntimeError('AOJ manifest count changed')
    for path in files:
        src=(repo/json.loads(path.read_text())['source']).resolve()
        if not src.is_relative_to(repo/'verify/aoj') or src.suffix!='.cpp':raise RuntimeError(path)
        built=build(src,repo,d/src.stem,['-std=gnu++20','-O2'])
        if built.returncode:raise RuntimeError(built.stderr)
    subprocess.run([sys.executable,str(here/'aoj.py'),str(d)],check=True)
with tempfile.TemporaryDirectory(prefix='compro-audit-') as tmp:
    folder=Path(tmp)
    names=args.checks or ([] if args.bench or args.aoj else cases)
    if args.extra:names+=['names','minplus','arena','projection','large']
    for n in names:
        run(n,repo,folder)
        if n in ('wave','int128det'):run(n,repo,folder,True)
    if args.bench:bench(folder)
    if args.aoj:aoj(folder)

