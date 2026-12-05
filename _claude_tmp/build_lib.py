"""Shared helpers for building sheets from templates."""
import sx, copy, uuid

D = '..\\hdw\\rev_a\\home_power_monitor\\'

def load(name):
    return sx.parse(open(D + name + '.kicad_sch', encoding='utf-8').read())

def save(name, tree):
    txt = sx.dump(tree) + '\n'
    sx.parse(txt)
    open(D + name + '.kicad_sch', 'w', encoding='utf-8', newline='').write(txt.replace('\n', '\r\n'))

def U():
    return str(uuid.uuid4())

def close(a, b):
    return abs(a - b) < 0.01

class Sheet:
    def __init__(self):
        self.items = []

    def sym(self, src, x, y, nx, ny, lib=None, props=None, lib_id=None):
        for s in sx.findall(src, 'symbol'):
            sx_, sy, _ = sx.at(s)
            if close(sx_, x) and close(sy, y) and (lib is None or sx.find(s, 'lib_id')[1] == lib):
                break
        else:
            raise KeyError((x, y, lib))
        s = copy.deepcopy(s)
        sx.translate(s, nx - x, ny - y)
        sx.new_uuids(s)
        for k, v in (props or {}).items():
            if sx.prop(s, k) is None:
                p = copy.deepcopy(sx.prop(s, 'Datasheet')); p[1] = k; s.insert(s.index(sx.prop(s, 'Datasheet')) + 1, p)
            sx.setprop(s, k, v)
        if lib_id:
            sx.find(s, 'lib_id')[1] = lib_id
        self.items.append(s)
        return s

    def label(self, src, name, x, y, nx, ny, newname=None):
        for it in src:
            if isinstance(it, list) and it and it[0] in ('global_label', 'label', 'hierarchical_label') and it[1] == name:
                lx, ly, _ = sx.at(it)
                if close(lx, x) and close(ly, y):
                    break
        else:
            raise KeyError((name, x, y))
        it = copy.deepcopy(it)
        sx.translate(it, nx - x, ny - y)
        sx.new_uuids(it)
        if newname:
            it[1] = newname
        self.items.append(it)
        return it

    def region(self, src, x0, y0, x1, y1, dx, dy, rename=None, skip=()):
        rename = rename or {}
        ins = lambda x, y: x0 <= x <= x1 and y0 <= y <= y1
        for it in src:
            if not isinstance(it, list) or not it:
                continue
            h = it[0]
            if h == 'wire':
                pts = [(float(a[1]), float(a[2])) for a in sx.find(it, 'pts')[1:]]
                ok = all(ins(*p) for p in pts)
            elif h in ('junction', 'no_connect', 'label', 'global_label', 'symbol', 'text'):
                ok = ins(*sx.at(it)[:2])
                if h == 'symbol' and sx.find(it, 'lib_id')[1] in skip:
                    ok = False
            else:
                ok = False
            if ok:
                c = copy.deepcopy(it)
                sx.translate(c, dx, dy)
                sx.new_uuids(c)
                if h in ('label', 'global_label') and c[1] in rename:
                    c[1] = rename[c[1]]
                self.items.append(c)

    def wire(self, *pts):
        for a, b in zip(pts, pts[1:]):
            self.items.append(sx.parse('(wire (pts (xy %s %s) (xy %s %s)) (stroke (width 0) (type default)) (uuid "%s"))'
                                       % (sx.fmt(a[0]), sx.fmt(a[1]), sx.fmt(b[0]), sx.fmt(b[1]), U())))

    def junction(self, x, y):
        self.items.append(sx.parse('(junction (at %s %s) (diameter 0) (color 0 0 0 0) (uuid "%s"))' % (sx.fmt(x), sx.fmt(y), U())))

    def text(self, s, x, y):
        self.items.append(sx.parse('(text %s (exclude_from_sim no) (at %s %s 0) (effects (font (size 1.27 1.27)) (justify left top)) (uuid "%s"))'
                                   % (sx.q(s), sx.fmt(x), sx.fmt(y), U())))

    def lib_ids(self):
        return {sx.find(s, 'lib_id')[1] for s in self.items if s[0] == 'symbol'}


def lib_cache(lib_ids, *sources, extra=None):
    out = [sx.Sym('lib_symbols')]
    extra = extra or {}
    for lid in sorted(lib_ids):
        if lid in extra:
            out.append(extra[lid]); continue
        for src in sources:
            ls = sx.find(src, 'lib_symbols')
            hit = next((s for s in sx.findall(ls, 'symbol') if s[1] == lid), None)
            if hit:
                out.append(copy.deepcopy(hit)); break
        else:
            raise KeyError(lid)
    return out


def new_sheet(template, items, cache):
    head = []
    for it in template:
        if isinstance(it, list) and it[0] in ('version', 'generator', 'generator_version', 'uuid', 'paper', 'title_block'):
            head.append(copy.deepcopy(it))
    for h in head:
        if h[0] == 'uuid':
            h[1] = U()
    tail = [copy.deepcopy(it) for it in template if isinstance(it, list) and it[0] in ('sheet_instances', 'embedded_fonts')]
    return [sx.Sym('kicad_sch')] + head + [cache] + items + tail
