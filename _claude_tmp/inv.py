import sys, sx
for p in sys.argv[1:]:
    e = sx.parse(open(p, encoding='utf-8').read())
    print('=====', p)
    for s in sx.findall(e, 'symbol'):
        lib = sx.find(s, 'lib_id')[1]
        if lib.split(':')[1].startswith(('GND',)):
            continue
        x, y, r = sx.at(s)
        extra = [k for k in s if not isinstance(k, list)]
        flags = {h: sx.find(s, h)[1] for h in ('dnp', 'in_bom', 'on_board', 'exclude_from_sim') if sx.find(s, h)}
        props = {p[1]: p[2] for p in sx.findall(s, 'property') if p[1] not in ('Reference', 'Datasheet', 'Description')}
        vs = sx.find(s, 'variants') or sx.find(s, 'variant')
        print(f'{lib:32s} ({x},{y},{int(r)}) {flags} {props}', ('VAR:' + sx.dump(vs).replace(chr(10), ' ').replace(chr(9), '')) if vs else '')
