import sys, sx
p, x0, y0, x1, y1 = sys.argv[1], *map(float, sys.argv[2:6])
e = sx.parse(open(p, encoding='utf-8').read())
def inside(x, y):
    return x0 <= x <= x1 and y0 <= y <= y1
for it in e:
    if not isinstance(it, list):
        continue
    h = it[0]
    if h == 'wire':
        pts = [(float(a[1]), float(a[2])) for a in sx.find(it, 'pts')[1:]]
        if any(inside(*pt) for pt in pts):
            print('wire', pts)
    elif h in ('junction', 'no_connect', 'label', 'global_label', 'hierarchical_label', 'text'):
        x, y, r = sx.at(it)
        if inside(x, y):
            print(h, it[1] if h in ('label', 'global_label', 'hierarchical_label', 'text') else '', (x, y, r),
                  ('shape=' + sx.find(it, 'shape')[1]) if sx.find(it, 'shape') else '')
    elif h == 'symbol':
        x, y, r = sx.at(it)
        if inside(x, y):
            print('symbol', sx.find(it, 'lib_id')[1], sx.getprop(it, 'Value'), (x, y, r), 'mirror' if sx.find(it, 'mirror') else '')
# pin offsets
libs = sx.find(e, 'lib_symbols')
want = sys.argv[6:] if len(sys.argv) > 6 else []
for ls in sx.findall(libs, 'symbol'):
    if ls[1] in want:
        print('LIB', ls[1])
        for sub in sx.findall(ls, 'symbol'):
            for pin in sx.findall(sub, 'pin'):
                a = sx.find(pin, 'at')
                print('   pin', sx.find(pin, 'number')[1], sx.find(pin, 'name')[1], a[1:], pin[1])
