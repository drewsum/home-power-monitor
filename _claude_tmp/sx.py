"""Minimal KiCad S-expression helpers (lossless for our purposes)."""
import re, uuid, math, copy

TOK = re.compile(r'\s*(\(|\)|"(?:[^"\\]|\\.)*"|[^\s()"]+)', re.S)

class Sym(str):
    pass

def parse(text):
    stack = [[]]
    pos = 0
    n = len(text)
    while pos < n:
        m = TOK.match(text, pos)
        if not m:
            if text[pos:].strip() == '':
                break
            raise ValueError('parse error at %d' % pos)
        t = m.group(1)
        pos = m.end()
        if t == '(':
            stack.append([])
        elif t == ')':
            e = stack.pop()
            stack[-1].append(e)
        elif t.startswith('"'):
            stack[-1].append(t[1:-1])  # keep KiCad escapes verbatim
        else:
            stack[-1].append(Sym(t))
    return stack[0][0]

def q(s):
    return '"' + s + '"'  # s is already KiCad-escaped

def dump(e, ind=0):
    if isinstance(e, list):
        if all(not isinstance(x, list) for x in e):
            return '(' + ' '.join(dump(x) for x in e) + ')'
        out = '('
        first = True
        for x in e:
            if isinstance(x, list):
                out += '\n' + '\t' * (ind + 1) + dump(x, ind + 1)
            else:
                out += ('' if first else ' ') + dump(x)
            first = False
        return out + '\n' + '\t' * ind + ')'
    if isinstance(e, Sym):
        return str(e)
    if isinstance(e, (int, float)):
        return fmt(e)
    return q(e)

def fmt(v):
    v = round(float(v), 4)
    s = ('%.4f' % v).rstrip('0').rstrip('.')
    return '0' if s in ('-0', '') else s

def head(e):
    return e[0] if isinstance(e, list) and e else None

def find(e, name):
    for x in e:
        if isinstance(x, list) and x and x[0] == name:
            return x
    return None

def findall(e, name):
    return [x for x in e if isinstance(x, list) and x and x[0] == name]

def prop(sym, name):
    for p in findall(sym, 'property'):
        if p[1] == name:
            return p
    return None

def getprop(sym, name):
    p = prop(sym, name)
    return p[2] if p else None

def setprop(sym, name, val):
    p = prop(sym, name)
    p[2] = val

def at(e):
    a = find(e, 'at')
    return float(a[1]), float(a[2]), (float(a[3]) if len(a) > 3 else 0.0)

def new_uuids(e):
    if isinstance(e, list):
        if e and e[0] == 'uuid':
            e[1] = str(uuid.uuid4())
        for x in e:
            new_uuids(x)

def translate(e, dx, dy):
    """Shift every (at x y ...) / (xy x y) / (start|end|center|mid) inside e."""
    if isinstance(e, list):
        if e and e[0] in ('at', 'xy', 'start', 'end', 'mid', 'center') and len(e) >= 3:
            try:
                e[1] = Sym(fmt(float(e[1]) + dx)); e[2] = Sym(fmt(float(e[2]) + dy))
            except ValueError:
                pass
            return
        for x in e:
            translate(x, dx, dy)

def num(v):
    return Sym(fmt(v))
