"""Read-only S22 discovery; unmatched exclusions are not silently discarded."""
from pathlib import Path
import argparse, collections, csv, difflib, hashlib, json, re, subprocess

sha = lambda b: hashlib.sha256(b).hexdigest()

def git(root, *args):
    return subprocess.check_output(['git', '-C', str(root), *args])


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


def changed_reference_pairs(original, reference, current, identity, records):
    if sha(reference) != identity['current_sha256'] or sha(original) != identity['original_sha256']:
        raise ValueError('reference original/source hash mismatch: '+identity['path'])
    # Unchanged bytes need no inherited mapping: retain ordinary discovery.
    return reference_error_pairs(original,reference,current,identity,records) if reference != current else {}

def retained_lines(source):
    return [(i,line) for i,line in enumerate(lines(source)) if line.strip() and
            not re.fullmatch(rb'[ \t]*#[ \t]*line[ \t]+[0-9]+[ \t]*(?:\r?\n)?',line)]


def witnessed_reference_pairs(original, reference, current, identity, records, load):
    """Recheck one immutable source witness, not a chain of trusted intervals."""
    if sha(reference) != identity['current_sha256'] or sha(original) != identity['original_sha256']:
        raise ValueError('reference original/source hash mismatch: '+identity['path'])
    plain=[]; result={}; witnesses={}; sources={}; groups=collections.defaultdict(list)
    for record in records:
        witness=record.get('witness')
        legacy=re.search(r'verified prior census/source ([0-9a-f]{40});',record.get('proof',''))
        if witness is None and 'verified prior census/source ' in record.get('proof','') and legacy is None:
            raise ValueError('invalid immutable witness proof')
        if witness is None and legacy is None:
            plain.append(record); continue
        revision=witness['commit'] if witness else legacy[1]
        if not re.fullmatch(r'[0-9a-f]{40}',revision):
            raise ValueError('invalid immutable witness commit')
        if revision not in sources:
            sources[revision]=load(revision,identity['path'])
        source=sources[revision]
        if witness and (witness['sha256'] != sha(source) or witness['original_sha256'] != sha(original)):
            raise ValueError('immutable witness hash mismatch')
        left,right=retained_lines(source),retained_lines(reference)
        if [v for _,v in left] != [v for _,v in right]:
            raise ValueError('witness/reference semantic mismatch')
        reverse={j:i for (i,_),(j,_) in zip(left,right)}
        old_error=reverse.get(record['current_error']-1)
        if old_error is None or (witness and witness['error'] != old_error+1):
            raise ValueError('witness error position mismatch')
        groups[revision].append(dict(record,current_error=old_error+1))
    for revision,saved in groups.items():
        source=sources[revision]
        source_identity=dict(identity,current_sha256=sha(source))
        # Re-establish original guard/anchor and body from Git, even if current
        # and reference bytes are identical and the diagnostic anchor is gone.
        reference_error_pairs(original,source,reference,source_identity,saved)
        pairs=reference_error_pairs(original,source,current,source_identity,saved)
        reverse={j:i for (i,_),(j,_) in zip(retained_lines(source),retained_lines(current))}
        for error,pair in pairs.items():
            if error in result: raise ValueError('duplicate reference exclusion')
            result[error]=pair
            witnesses[error]=dict(commit=revision,sha256=sha(source),
                original_sha256=sha(original),error=reverse[error]+1)
    for error,pair in changed_reference_pairs(original,reference,current,identity,plain).items():
        if error in result: raise ValueError('duplicate reference exclusion')
        result[error]=pair
    return result,witnesses

def reference_error_pairs(original, reference, current, identity, records):
    """Reuse existing proven arms only across blank/numeric-#line edits."""
    if sha(original) != identity['original_sha256'] or sha(reference) != identity['current_sha256']:
        raise ValueError('reference original/source hash mismatch: '+identity['path'])
    before, after = lines(reference), lines(current)
    left, right = retained_lines(reference), retained_lines(current)
    # Other changes cannot inherit proof; ordinary discovery remains responsible.
    if [v for _,v in left] != [v for _,v in right]:
        return {}
    positions = {i:j for (i,_),(j,_) in zip(left,right)}
    ul,ua=arms(original); rl,ra=arms(reference); cl,ca=arms(current)
    reference_logical=logical_lines(rl)
    result={}
    for record in records:
        old_error=record['current_error']-1
        if old_error not in positions or not re.match(rb'^\s*#\s*error\b',before[old_error]):
            raise ValueError('reference does not identify a retained #error')
        new_error=positions[old_error]
        pair=(record['original_start']-2,record['original_end'])
        if pair not in ua.values() or any(re.match(rb'^\s*#\s*error\b',v) for v in ul[pair[0]+1:pair[1]]):
            raise ValueError('reference is not an excludable original arm')
        def owner(source,branches,error):
            matches=[(a,b) for a,b in branches.values() if a<error<b and
                     [i for i in range(a+1,b) if source[i].strip() and
                      not re.match(rb'^\s*#\s*line\b',source[i])]==[error]]
            if len(matches)!=1:
                raise ValueError('reference #error body has no unique arm')
            return matches[0]
        old_arm=owner(rl,ra,old_error); new_arm=owner(cl,ca,new_error)
        if paired_guard(rl[old_arm[0]]) != paired_guard(ul[pair[0]]) or paired_guard(cl[new_arm[0]]) != paired_guard(ul[pair[0]]):
            raise ValueError('reference conditional guard mismatch')
        old_key=next(key for key,value in ra.items() if value==old_arm)
        proven=ua.get(old_key)
        anchors=[(a,b) for a,b in ua.values() if paired_guard(ul[a])==paired_guard(rl[old_arm[0]]) and
                 (a+1==reference_logical[old_arm[0]] or b+1==reference_logical[old_arm[1]] or a+2==reference_logical[old_error])]
        if len(set(anchors))==1:
            proven=anchors[0]
        elif len([1 for a,b in ua.values() if paired_guard(ul[a])==paired_guard(rl[old_arm[0]])])!=1:
            raise ValueError('reference source cannot disambiguate repeated original guard')
        if proven != pair:
            raise ValueError('reference record disagrees with its source proof')
        if new_error in result:
            raise ValueError('duplicate reference exclusion')
        result[new_error]=pair
    return result


def main():
    global batch

    ROOT = Path(__file__).resolve().parents[2]
    parser=argparse.ArgumentParser(__doc__)
    parser.add_argument('output',type=Path)
    parser.add_argument('--source-root',type=Path,default=Path('O:/repos.external/winxpscodes'))
    parser.add_argument('--reference-census',type=Path)
    parser.add_argument('--reference-revision')
    args=parser.parse_args()
    if bool(args.reference_census) != bool(args.reference_revision):
        parser.error('--reference-census and --reference-revision must be supplied together')
    XP = args.source_root
    PIN = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89'
    OUT = args.output.resolve()
    if not OUT.is_relative_to((ROOT/'build').resolve()) or OUT.exists():
        parser.error('output must be fresh and inside this worktree build directory')
    OUT.mkdir(exist_ok=False)
    sha = lambda b: hashlib.sha256(b).hexdigest()


    reference_files, reference_exclusions = {}, collections.defaultdict(list)
    reference_revision = None
    if args.reference_census:
        reference_revision = git(ROOT, 'rev-parse', '--verify', args.reference_revision+'^{commit}').decode().strip()
        for row in json.loads((args.reference_census/'files.json').read_text(encoding='utf-8')):
            if row['path'] in reference_files:
                raise ValueError('duplicate reference file: '+row['path'])
            reference_files[row['path']] = row
        for row in json.loads((args.reference_census/'exclusions.json').read_text(encoding='utf-8')):
            if row['path'] not in reference_files:
                raise ValueError('reference exclusion has no file identity: '+row['path'])
            reference_exclusions[row['path']].append(row)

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
        reference_pairs={}; reference_witnesses={}
        if path in reference_exclusions:
            identity=reference_files[path]
            if identity['original_blob'] != mapping[1]:
                raise ValueError('reference original blob mismatch: '+path)
            reference=git(ROOT,'show',reference_revision+':'+path)
            reference_pairs,reference_witnesses=witnessed_reference_pairs(
                original,reference,current,identity,reference_exclusions[path],
                lambda revision,name: git(ROOT,'show',revision+':'+name))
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
            if path=='src/mvdm-host/softpc.new/base/dos/emm_mngr.c' and cl[body[0]].strip()==b'#error Excluded unsupported non-NTVDM LIM writeback profile':
                nonexclusions.append(dict(path=path,current_error=body[0]+1,reason='local profile assertion; original writeback body remains selected for CCPU; no original body is masked'))
                used.add(body[0]); continue
            pair=ua.get(key); proof='exact conditional ancestry and arm ordinal'
            candidates=[(a,b) for a,b in ua.values() if paired_guard(ul[a])==paired_guard(cl[start]) and (a+1==logical[start] or b+1==logical[end] or a+2==logical[body[0]])]
            if len(set(candidates))==1:
                pair=candidates[0];proof='original arm guard (recorded profile alias permitted) and exact logical-line anchor; changed guard remains counted'
            if body[0] in reference_pairs:
                pair=reference_pairs[body[0]]
                proof='verified prior census/source '+reference_revision+'; identical source except blank/numeric #line edits; original arm and error-only shell rechecked'
            if pair is None:
                continue
            a,b=pair
            # Existing original #error checks are source, not exclusions.
            if any(re.match(rb'^\s*#\s*error\b',l) for l in ul[a+1:b]):
                used.add(body[0]); continue
            remove_u.update(range(a+1,b))
            remove_c.update(i for i in range(start+1,end) if not re.match(rb'^\s*#\s*line\b',cl[i])); used.add(body[0])
            exclusions.append(dict(path=path,original_start=a+2,original_end=b,current_error=body[0]+1,proof=proof+'; replacement body contains only error/line/blank'))
            if body[0] in reference_witnesses:
                witness=reference_witnesses[body[0]]
                exclusions[-1]['witness']=witness
                exclusions[-1]['proof']=exclusions[-1]['proof'].replace(reference_revision,witness['commit'])
        # Original diagnostic errors are retained source, not exclusion masks.
        for i in errors:
            if i not in used and any(guard(cl[i])==guard(l) for l in ul if re.match(rb'^\s*#\s*error\b',l)):
                used.add(i)
        if path in ('src/mvdm-host/softpc.new/host/src/sim32.c','src/mvdm-host/softpc.new/obj.vdm/ntvdm.c'):
            for i in errors:
                if i not in used:
                    nonexclusions.append(dict(path=path,current_error=i+1,reason='new local guard replaces original unconditional code; all omitted bytes remain counted and require S23 review'))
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


if __name__ == "__main__":
    main()
