"""Give every symbol instance in a COPY of the project a unique reference (for netlist checks only)."""
import sx, glob, os, sys
d = sys.argv[1]
i = 1
for f in glob.glob(os.path.join(d, '*.kicad_sch')):
    raw = open(f, encoding='utf-8', newline='').read()
    e = sx.parse(raw)
    for s in sx.findall(e, 'symbol'):
        inst = sx.find(s, 'instances')
        if inst is None:
            continue
        for proj in sx.findall(inst, 'project'):
            for p in sx.findall(proj, 'path'):
                r = sx.find(p, 'reference')
                if r and r[1].endswith('?') and not r[1].startswith('#'):
                    r[1] = r[1][:-1] + str(i); i += 1
                elif r and r[1].startswith('#'):
                    r[1] = r[1].rstrip('?') + str(i); i += 1
    open(f, 'w', encoding='utf-8', newline='').write(sx.dump(e) + '\n')
print('annotated', i - 1)
