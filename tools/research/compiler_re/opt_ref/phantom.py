# Phantom /GL callers for the /OPT:REF model. Each phantom is a root nothing calls (so c2 cannot propagate argument
# constants into the callee) that forwards its own parameters to one function, `count` times; c2 inlines nothing into
# phantoms. A kept function gets one IL reference; a callee CD2 references from n sites gets the references the model
# lacks (an /INCLUDE root or a native reference would cancel c2's once-referenced bonus outright, and also stop LTCG
# from dropping the callee's unused parameters, which CD2 did).
import re, sys, os, subprocess
sys.path.insert(0, os.path.join(os.getcwd(), 'tools'))
import verify_ltcg

DECL = re.compile(r'^(?:(public|private|protected): )?(?:(static|virtual) )?(?:(.*?) )?__cdecl (.+?)\((.*)\)( ?const ?)?$')


def split_top(s, sep):
    """s split at each sep outside <> and ()"""
    out, depth, cur, i = [], 0, '', 0
    while i < len(s):
        ch = s[i]
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        if depth == 0 and s.startswith(sep, i):
            out.append(cur)
            cur = ''
            i += len(sep)
            continue
        cur += ch
        i += 1
    out.append(cur)
    return out


def split_params(s):
    out = [x.strip() for x in split_top(s, ',') if x.strip()]
    return [] if out == ['void'] else out


def base_name(part):
    return part.split('<', 1)[0]


def call_text(mangled, count=1):
    """(return type, parameter declarations, body) of a phantom calling `mangled` directly count times, or None"""
    if mangled.startswith(('??_', '??__')):
        return None
    u = verify_ltcg.undecorated(mangled)
    m = DECL.match(u)
    if not m:
        return None
    access, kind, ret, name, params, const = m.groups()
    if '`' in name or 'operator ' in name.replace('operator new', '').replace('operator delete', '') and \
            not re.search(r'operator\W', name):
        return None
    if 'operator new' in name or 'operator delete' in name:
        return None
    args, decls = [], ['void *p']
    for i, t in enumerate(split_params(params)):
        if '(' in t or t == '...':
            return None
        decls.append('%s a%d' % (t, i))
        args.append('a%d' % i)
    parts = split_top(name, '::')
    rtype = re.sub(r'^(?:virtual|static) ', '', (ret or 'void').strip())
    ctor_or_dtor = len(parts) > 1 and (base_name(parts[-1]) == base_name(parts[-2]) or parts[-1].startswith('~'))
    if access and kind != 'static':
        cls = '::'.join(parts[:-1])
        call = '((%s%s *)p)->%s::%s(%s)' % ('const ' if const and const.strip() else '', cls, cls, parts[-1],
                                             ', '.join(args))
    else:
        call = '%s(%s)' % (name, ', '.join(args))
    if rtype == 'void' or ctor_or_dtor:
        return 'void', ', '.join(decls), ' '.join([call + ';'] * count)
    if count == 1:
        return rtype, ', '.join(decls), 'return ' + call + ';'
    return 'void', ', '.join(decls), ' '.join([call + ';'] * count)


def phantom_text(manglings, counts=None, tag=''):
    """(text to append to the model copy, [phantom function names], [names that need an /INCLUDE root])"""
    counts = counts or {}
    lines, roots, fallback = ['', '// ---- phantom callers (OPT:REF experiment)', '#pragma inline_depth(0)'], [], []
    k = 0
    for n in manglings:
        c = call_text(n, 1)
        if c is None:
            fallback.append(n)
            continue
        rtype, decls, body = c
        # one call per phantom, its result returned: c2 deletes a call whose result nothing uses when the callee has
        # no side effects, and merges identical calls
        for _ in range(counts.get(n, 1)):
            fn = 'VerifyLtcgPhantom%s%d' % (tag, k)
            k += 1
            lines.append('extern "C" %s %s(%s) { %s }  // %s' % (rtype, fn, decls, body, n))
            roots.append(fn)
    lines.append('#pragma inline_depth()')
    return '\n'.join(lines) + '\n', roots, fallback


def checked(src_text, phantom, roots, fallback, cl_cmd, path, env, tries=4):
    """Drop the phantom lines that do not compile (syntax check of the source plus the phantoms); a dropped phantom's
    function falls back to an /INCLUDE root. Returns (phantom text, roots, fallback)."""
    for _ in range(tries):
        open(path, 'w').write(src_text + phantom)
        r = subprocess.run(cl_cmd + ['/Zs', path], env=env, capture_output=True, text=True)
        if r.returncode == 0:
            return phantom, roots, fallback
        base = src_text.count('\n') + 1  # the file line of phantom line 0
        bad = set()
        for ln in re.findall(r'\((\d+)\) : (?:fatal )?error', r.stdout):
            ln = int(ln)
            if ln >= base:
                bad.add(ln - base)
        if not bad:
            break
        plines = phantom.split('\n')
        keep = []
        for i, l in enumerate(plines):
            if i in bad and l.startswith('extern "C"'):
                m = re.search(r' (VerifyLtcgPhantom\w+)\(.*//\s*(\S+)$', l)
                if m:
                    roots = [x for x in roots if x != m.group(1)]
                    fallback.append(m.group(2))
                continue
            keep.append(l)
        phantom = '\n'.join(keep)
    # still failing: no phantoms at all
    return '', [], fallback + re.findall(r'//\s*(\S+)$', phantom, re.M)
