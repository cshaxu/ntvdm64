"""Read-only S22 discovery; unmatched exclusions are not silently discarded."""
from pathlib import Path
import argparse, collections, csv, difflib, hashlib, json, re, subprocess

ROOT = Path(__file__).resolve().parents[2]
parser=argparse.ArgumentParser(__doc__)
parser.add_argument('output',type=Path)
parser.add_argument('--source-root',type=Path,default=Path('O:/repos.external/winxpscodes'))
args=parser.parse_args()
XP = args.source_root
PIN = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89'
OUT = args.output.resolve()
if not OUT.is_relative_to((ROOT/'build').resolve()) or OUT.exists():
    parser.error('output must be fresh and inside this worktree build directory')
OUT.mkdir(exist_ok=False)
sha = lambda b: hashlib.sha256(b).hexdigest()

def git(root, *args):
    return subprocess.check_output(['git', '-C', str(root), *args])

tree = {}
by_blob = collections.defaultdict(list)
for record in git(XP, 'ls-tree', '-rz', PIN).split(b'\0'):
    if not record:
        continue
    meta, name = record.split(b'\t', 1)
    mode, kind, blob = meta.decode().split()
    if kind != 'blob':
        continue
    name = name.decode()
    tree[name.casefold()] = (name, blob)
    by_blob[blob].append(name)
old = {r['path']: r for r in csv.DictReader((ROOT / 'docs/etc/evidence/t485-s1/host-mirror-census.csv').open(encoding='utf-8'))}
paths = git(ROOT, 'ls-files', '-z', 'src/mvdm-host', 'src/non-mvdm', 'src/mvdm-guest').decode().strip('\0').split('\0')
roots = ['src/mvdm-host', 'src/non-mvdm', 'src/mvdm-guest']
paths.sort(key=lambda p: (roots.index('/'.join(p.split('/')[:2])), p.casefold(), p))
batch = subprocess.Popen(['git', '-C', str(XP), 'cat-file', '--batch'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)

def blob_bytes(blob):
    batch.stdin.write((blob+'\n').encode()); batch.stdin.flush()
    header = batch.stdout.readline().split()
    assert header[1] == b'blob', header
    data = batch.stdout.read(int(header[2]))
    assert batch.stdout.read(1) == b'\n'
    return data

def lines(data):
    return re.findall(rb'[^\n]*\n|[^\n]+$', data)

def arms(data):
    source = lines(data)
    stack, counts, result = [], collections.Counter(), {}
    for i, line in enumerate(source):
        directive = re.match(rb'^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)', line)
        if not directive:
            continue
        op, tail = directive.groups()
        token = op + re.sub(rb'\s+', b'', re.sub(rb'/\*.*?\*/', b'', tail))
        if op in (b'if', b'ifdef', b'ifndef'):
            parent = tuple(frame['key'] for frame in stack)
            identity = (parent, token)
            nth = counts[identity]; counts[identity] += 1
            stack.append(dict(key=(token,nth,0), start=i))
        elif stack:
            frame = stack[-1]
            result[tuple(f['key'] for f in stack)] = (frame['start'], i)
            if op == b'endif':
                stack.pop()
            else:
                frame.update(key=(frame['key'][0],frame['key'][1],frame['key'][2]+1), start=i)
    return source, result

def guard(line):
    return re.sub(rb'\s+',b'',re.sub(rb'/\*.*?\*/|//.*',b'',line))

def paired_guard(line):
    # Pairing only: changed guards remain in the measured source diff.
    key=guard(line)
    aliases={b'#ifdefined(_X86_)&&!defined(CCPU)':b'#ifdef_X86_',
             b'#ifdefined(MONITOR)&&!defined(CPU_40_STYLE)':b'#ifdefMONITOR',
             b'#if!defined(i386)&&!defined(WOW_X86_GENERIC_CALL)':b'#ifndefi386'}
    return aliases.get(key,key).replace(b'&&!defined(MVDM_STANDALONE_SAS_VIDEO)',b'')

def logical_lines(source):
    result=[]; logical=1
    for line in source:
        result.append(logical)
        directive=re.match(rb'^\s*#\s*line\s+(\d+)',line)
        logical=int(directive[1]) if directive else logical+1
    return result

def operations(left, right):
    return [o for o in difflib.SequenceMatcher(None,left,right,autojunk=False).get_opcodes() if o[0]!='equal']

rows, points, exclusions, unresolved, metadata, nonexclusions = [], [], [], [], [], []
for index, path in enumerate(paths, 1):
    root = '/'.join(path.split('/')[:2])
    tail = path[len(root)+1:]
    expected = 'Source/XPSP1/NT/' + ('' if root=='src/non-mvdm' else 'base/mvdm/') + tail
    mapping = tree.get(expected.casefold())
    prior = old.get(path)
    if path in ('src/mvdm-host/README.md','src/non-mvdm/README.md'):
        metadata.append(dict(path=path,sha256=sha((ROOT/path).read_bytes()),role='project-owned mirror divergence register; not original source'))
        continue
    if prior and (prior['after_baseline'] != 'XP' or (mapping and prior['after_original_blob'] != mapping[1])):
        unresolved.append(dict(path=path, reason='ledger/path baseline disagreement', expected=mapping, prior=prior))
        continue
    if not mapping and prior and prior['after_original_blob'] in by_blob:
        candidates = by_blob[prior['after_original_blob']]
        mapping = (candidates[0], prior['after_original_blob']) if len(candidates)==1 else None
    if not mapping:
        unresolved.append(dict(path=path,reason='missing or ambiguous fixed original',expected=expected))
        continue
    original = blob_bytes(mapping[1]); current = (ROOT/path).read_bytes()
    row = dict(order=index,path=path,original_path=mapping[0],original_blob=mapping[1],original_sha256=sha(original),current_sha256=sha(current),byte_identical=original==current,prior_hash_matches=bool(prior and prior['after_sha256']==sha(current)))
    if original==current:
        row.update(raw_points=0,raw_lines=0,nonerror_points=0,nonerror_lines=0,exclusions=0,unresolved_exclusions=0)
        rows.append(row); continue
    ul, ua = arms(original); cl, ca = arms(current)
    logical=logical_lines(cl)
    raw = operations(ul,cl)
    row.update(raw_points=len(raw),raw_lines=sum(b-a+d-c for _,a,b,c,d in raw))
    remove_u, remove_c, used = set(),set(),set()
    errors = [i for i,l in enumerate(cl) if re.match(rb'^\s*#\s*error\b',l)]
    for key,(start,end) in ca.items():
        body = [i for i in range(start+1,end) if cl[i].strip() and not re.match(rb'^\s*#\s*line\b',cl[i])]
        if len(body)!=1 or body[0] not in errors:
            continue
        pair=ua.get(key); proof='exact conditional ancestry and arm ordinal'
        candidates=[(a,b) for a,b in ua.values() if paired_guard(ul[a])==paired_guard(cl[start]) and (a+1==logical[start] or b+1==logical[end] or a+2==logical[body[0]])]
        if len(set(candidates))==1:
            pair=candidates[0];proof='original arm guard (recorded profile alias permitted) and exact logical-line anchor; changed guard remains counted'
        if pair is None:
            continue
        a,b=pair
        # Existing original #error checks are source, not exclusions.
        if any(re.match(rb'^\s*#\s*error\b',l) for l in ul[a+1:b]):
            used.add(body[0]); continue
        remove_u.update(range(a+1,b))
        remove_c.update(i for i in range(start+1,end) if not re.match(rb'^\s*#\s*line\b',cl[i])); used.add(body[0])
        exclusions.append(dict(path=path,original_start=a+2,original_end=b,current_error=body[0]+1,proof=proof+'; replacement body contains only error/line/blank'))
    # Original diagnostic errors are retained source, not exclusion masks.
    for i in errors:
        if i not in used and any(guard(cl[i])==guard(l) for l in ul if re.match(rb'^\s*#\s*error\b',l)):
            used.add(i)
    if path in ('src/mvdm-host/softpc.new/host/src/sim32.c','src/mvdm-host/softpc.new/obj.vdm/ntvdm.c'):
        for i in errors:
            if i not in used:
                nonexclusions.append(dict(path=path,current_error=i+1,reason='new local guard replaces original unconditional code; all omitted bytes remain counted and require S23 review'))
                used.add(i)
    if path=='src/mvdm-host/softpc.new/base/dos/emm_mngr.c':
        for i in errors:
            if i not in used and cl[i].strip()==b'#error Excluded unsupported non-NTVDM LIM writeback profile':
                nonexclusions.append(dict(path=path,current_error=i+1,reason='new inner profile assertion; original writeback body remains under expanded outer guard; no original body is masked'))
                used.add(i)
    unmatched = [i+1 for i in errors if i not in used]
    if unmatched:
        unresolved.append(dict(path=path,reason='unpaired error directives',lines=unmatched))
    ui=[i for i in range(len(ul)) if i not in remove_u]; ci=[i for i in range(len(cl)) if i not in remove_c]
    ops=operations([ul[i] for i in ui],[cl[i] for i in ci])
    row.update(nonerror_points=len(ops),nonerror_lines=sum(b-a+d-c for _,a,b,c,d in ops),exclusions=sum(e['path']==path for e in exclusions),unresolved_exclusions=len(unmatched))
    for op,a,b,c,d in ops:
        points.append(dict(id='X%05d'%(len(points)+1),path=path,kind=op,original_line=ui[a]+1 if a<len(ui) else len(ul)+1,current_line=ci[c]+1 if c<len(ci) else len(cl)+1,removed=b-a,added=d-c,status='unreviewed',decision=None))
    rows.append(row)
    print(index,path,row['nonerror_points'],row['nonerror_lines'],len(unmatched),flush=True)
batch.stdin.close(); batch.wait()
for name,data in [('files',rows),('points',points),('exclusions',exclusions),('unresolved',unresolved),('metadata',metadata),('nonexclusions',nonexclusions)]:
    (OUT/(name+'.json')).write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8',newline='\n')
stats={}
for root in roots:
    selected=[r for r in rows if r['path'].startswith(root+'/')]
    stats[root]=dict(files=len(selected),byte_identical=sum(r['byte_identical'] for r in selected),nonerror_identical=sum(r['nonerror_points']==0 for r in selected),nonerror_points=sum(r['nonerror_points'] for r in selected),nonerror_lines=sum(r['nonerror_lines'] for r in selected))
summary=dict(head=git(ROOT,'rev-parse','HEAD').decode().strip(),pin=PIN,script_sha256=sha(Path(__file__).read_bytes()),input_ledger_sha256=sha((ROOT/'docs/etc/evidence/t485-s1/host-mirror-census.csv').read_bytes()),tracked=len(paths),measured=len(rows),metadata=len(metadata),unresolved=len(unresolved),missing_from_old=sorted(set(paths)-set(old)-{p for p in paths if p.startswith('src/mvdm-guest/')} - {r['path'] for r in metadata}),absent_from_tree=sorted(set(old)-set(paths)),counts=stats,status='unresolved masks remain counted' if unresolved else 'lexical census complete; semantic review and decisions remain pending')
(OUT/'summary.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(summary,indent=2),flush=True)
