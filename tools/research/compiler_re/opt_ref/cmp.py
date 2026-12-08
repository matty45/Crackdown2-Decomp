# py -I cmp.py BASE_perfile.txt NEW_perfile.txt : LTCG verdict changes per function (manifest entries only)
import re, sys


def perfile(path):
    res, src = {}, None
    for line in open(path, encoding='utf-8', errors='replace'):
        m = re.match(r'^(\S.*?\.(?:cpp|c))\s+\(', line)
        if m:
            src = m.group(1)
            continue
        m = re.match(r'^\s+([0-9A-F]{8})\s+\d+ bytes\s+plain (\S+)\s+ltcg (.{14}) (.*)$', line)
        if m:
            res[(src, m.group(1))] = (m.group(2), m.group(3).strip(), m.group(4).strip())
    return res


a, b = perfile(sys.argv[1]), perfile(sys.argv[2])
print('rows', len(a), len(b))
lost, gained, other = [], [], []
for k in sorted(set(a) & set(b)):
    la, lb = a[k][1], b[k][1]
    if la == lb:
        continue
    wip = '[work in progress]' in b[k][2]
    if la == 'EXACT':
        lost.append((k, la, lb, b[k][2], wip))
    elif lb == 'EXACT':
        gained.append((k, la, lb, b[k][2], wip))
    else:
        other.append((k, la, lb, b[k][2], wip))
for name, xs in (('LOST', lost), ('GAINED', gained), ('OTHER', other)):
    print('%s %d' % (name, len(xs)))
    for k, la, lb, sym, wip in xs:
        print('  %-50s %s %-14s -> %-14s %s' % (k[0][-50:], k[1], la, lb, sym[:80]))
