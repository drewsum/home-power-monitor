import json, sys, collections
def load(p):
    d = json.load(open(p, encoding='utf-8-sig'))
    c = collections.Counter()
    for sh in d['sheets']:
        for v in sh['violations']:
            if v['type'] == 'footprint_link_issues':
                continue
            items = tuple(sorted(i['description'] for i in v['items']))
            c[(sh['path'], v['type'], items)] += 1
    return c
old, new = load(sys.argv[1]), load(sys.argv[2])
print('old', sum(old.values()), 'new', sum(new.values()))
print('--- added')
for k, n in (new - old).items():
    print(n, k)
print('--- removed')
for k, n in (old - new).items():
    print(n, k)
