import sx, sys
from build_lib import load
for n in sys.argv[1:]:
    e = load(n)
    print('==', n)
    for s in sx.findall(e, 'symbol'):
        if sx.find(s, 'lib_id')[1].split(':')[1] in ('GND', '+3.3V', '+1.2V_ETH'):
            continue
        inst = sx.find(s, 'instances')
        paths = [(proj[1], p[1][-12:], sx.find(p, 'reference')[1]) for proj in sx.findall(inst, 'project') for p in sx.findall(proj, 'path')]
        print(' ', sx.getprop(s, 'Reference'), sx.getprop(s, 'Value'), paths)
