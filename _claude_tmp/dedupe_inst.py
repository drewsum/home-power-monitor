import sx
from build_lib import load, save
for n in ('pos1p2_eth_psu', 'pos1p2_eth_telemetry'):
    e = load(n)
    fixed = 0
    for s in sx.findall(e, 'symbol'):
        inst = sx.find(s, 'instances')
        projs = sx.findall(inst, 'project')
        for extra in projs[1:]:
            inst.remove(extra); fixed += 1
        assert sx.find(sx.find(projs[0], 'path'), 'reference')[1].endswith('?'), sx.getprop(s, 'Reference')
    save(n, e)
    print(n, 'removed stale instance entries:', fixed)
