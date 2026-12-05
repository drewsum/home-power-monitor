import sx, sys
e = sx.parse(open(sys.argv[1], encoding='utf-8').read())
comps = {}
for c in sx.findall(sx.find(e, 'components'), 'comp'):
    comps[sx.find(c, 'ref')[1]] = (sx.find(c, 'value')[1], sx.find(sx.find(c, 'sheetpath'), 'names')[1])
want = ('POS1P2', '1.2V_ETH', 'POS3P3_PGOOD')
for n in sx.findall(sx.find(e, 'nets'), 'net'):
    name = sx.find(n, 'name')[1]
    nodes = sx.findall(n, 'node')
    refs = [(sx.find(x, 'ref')[1], sx.find(x, 'pin')[1]) for x in nodes]
    onsheet = any('ETH PSU' in comps[r][1] for r, _ in refs if r in comps)
    if any(w in name for w in want) or (onsheet and any(comps[r][0] == 'TPS7A92' for r, _ in refs if r in comps)):
        desc = sorted('%s.%s(%s)' % (r, p, comps.get(r, ('?', ''))[0]) for r, p in refs)
        print('%-28s %2d  %s' % (name, len(desc), ' '.join(desc[:14]) + (' ...' if len(desc) > 14 else '')))
