"""Run both C binaries, verify all snapshots, embed a standalone demo."""
import json, os, re, shutil, subprocess, tempfile
from pathlib import Path
D = Path(__file__).resolve().parent
ROOT = D.parent
ASSETS = ROOT / 'presentation' / 'assets'
YO = ROOT / "test/asum.yo"
program = YO.read_bytes()
names = "rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14".split()
def packed(x):
    return json.dumps(x, ensure_ascii=False, separators=(',',':')).replace('<',r'\u003c')
def word(x):
    return '0x%X' % (x & ((1<<64)-1))

cc = os.environ.get("CC") or ("C:/mingw64/bin/gcc.exe" if Path("C:/mingw64/bin/gcc.exe").exists()
                              else shutil.which("gcc") or shutil.which("clang"))
if not cc:
    raise SystemExit('Set CC to a C11 compiler (gcc or clang).')
with tempfile.TemporaryDirectory() as tmp:
    def run(file,tag):
        exe = str(Path(tmp)/(tag+'.exe'))
        subprocess.run([cc,'-std=c11','-O2','cpu.c',str(file),'-o',exe],cwd=ROOT,check=True)
        return subprocess.run([exe],input=program,capture_output=True,timeout=10,check=True)
    normal = run('cpu_common.c','seq')
    traced = run(D/'trace.c','observe')
    states = json.loads(normal.stdout)
    if states != json.loads(traced.stdout):
        raise ValueError('Instrumented driver and original simulator diverged')
    initial, *steps = [json.loads(x) for x in traced.stderr.splitlines()]
if len(states)!=len(steps) or states[-1]['STAT']!=2:
    raise ValueError('Expected a complete trace ending in HLT')

listing = []
for raw in program.decode('utf-8-sig').splitlines():
    left, sep, src = raw.partition('|')
    if not sep or ':' not in left: continue
    addr, binary = left.strip().split(':')
    pc = int(addr,16)
    src = src.partition('#')[0].strip()
    label, colon, stmt = src.partition(':')
    if colon: listing.append([pc,label+':','label'])
    else: stmt = src
    stmt = re.sub(r',\s*',', ', ' '.join(stmt.split()))
    if stmt: listing.append([pc,stmt,'dir' if stmt.startswith('.') else 'ins'])
instructions = {pc:s for pc,s,k in listing if k=='ins'}
def snapshot(st):
    return dict(pc=st['PC'],cc=[st['CC'][f] for f in ('ZF','SF','OF')],
                regs=[word(st['REG'][n]) for n in names],stat=st['STAT'])
snaps = [dict(pc=initial['PC'],cc=initial['CC'],regs=list(map(word,initial['REG'])),stat=initial['STAT'])]
for idx,(t,s) in enumerate(zip(steps,states)):
    pc = snaps[-1]['pc']
    if pc not in instructions or t.get('next',pc)!=s['PC']:
        raise ValueError(f'Bad trace at step {idx+1}')
    after = snapshot(s)
    if t.get('cc',snaps[-1]['cc'])!=after['cc']: raise ValueError('CC mismatch')
    if t['i']==8 and s['MEM'].get(str(t['E']),0)!=t['P']: raise ValueError('Return address mismatch')
    for k in 'ABCEMP':
        if k in t: t[k]=word(t[k])
    snaps.append(after)
template=(D/'viewer.html.in').read_text(encoding='utf8')
diagrams=sorted(ASSETS.glob('0?-*.svg'))
if len(diagrams)!=6: raise ValueError('Expected six hardware diagrams')
svgs=[f.read_text(encoding='utf8') for f in diagrams]
deps=re.findall(r'data-from="([^"]+)" data-to="([^"]+)" data-vars="([^"]+)"',(ASSETS/'y86-seq.svg').read_text(encoding='utf8'))
data=dict(listing=listing,steps=steps,states=snaps,names=names,svgs=svgs,deps=deps)
html=template.replace('/*DEMO_DATA*/',packed(data))
out=D/'asum.html'
out.write_text(html,encoding='utf8')
print('Verified %d steps against original CPU. PC=0x%03X RAX=%s RSP=%s HLT' %
      (len(steps),s['PC'],after['regs'][0],after['regs'][4]))
print(' '.join('%03X'%v['pc'] for v in snaps[:-1]))
print(out)
