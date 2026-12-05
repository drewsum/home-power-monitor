import sx, copy
from build_lib import *

root = load('home_power_monitor')
root_uuid = sx.find(root, 'uuid')[1]
sheets = sx.findall(root, 'sheet')
tmpl = next(s for s in sheets if sx.getprop(s, 'Sheetname') == '+3.3V Telemetry')
print(sx.dump(tmpl)[:1500])

def pages(s):
    out = []
    def walk(e):
        if isinstance(e, list):
            if e and e[0] == 'page':
                out.append(e)
            for x in e:
                walk(x)
    walk(s)
    return out

maxpage = max(int(p[1]) for s in sheets for p in pages(s))
existing = {sx.getprop(s, 'Sheetfile') for s in sheets}
new = []
for i, (name, file, y) in enumerate([('+1.2V ETH PSU', 'pos1p2_eth_psu.kicad_sch', 134.62),
                                      ('+1.2V ETH Telemetry', 'pos1p2_eth_telemetry.kicad_sch', 147.32)]):
    if file in existing:
        print('already present', file); continue
    s = copy.deepcopy(tmpl)
    x0, y0, _ = sx.at(s)
    sx.translate(s, 88.9 - x0, y - y0)
    sx.new_uuids(s)
    sx.setprop(s, 'Sheetname', name)
    sx.setprop(s, 'Sheetfile', file)
    for p in pages(s):
        p[1] = str(maxpage + 1 + i)
    for pin in sx.findall(s, 'pin'):
        s.remove(pin)
    new.append((file, sx.find(s, 'uuid')[1]))
    # insert after the last existing sheet block
    idx = max(root.index(x) for x in sx.findall(root, 'sheet'))
    root.insert(idx + 1, s)
save('home_power_monitor', root)

# point each sub-sheet's symbol instances at its new sheet path
for file, suid in new:
    name = file[:-10]
    sub = load(name)
    path = '/%s/%s' % (root_uuid, suid)
    cnt = 0
    for sym in sx.findall(sub, 'symbol'):
        inst = sx.find(sym, 'instances')
        for proj in sx.findall(inst, 'project'):
            proj[1] = 'home_power_monitor'
            for p in sx.findall(proj, 'path'):
                p[1] = path; cnt += 1
            # keep only one path entry per project
            ps = sx.findall(proj, 'path')
            for extra in ps[1:]:
                proj.remove(extra)
    save(name, sub)
    print(file, 'page', 'paths set:', cnt, path)
