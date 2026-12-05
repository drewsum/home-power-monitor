import sx
from build_lib import *

phy = load('ethernet_phy')
SYMS = {(88.9, 27.94), (88.9, 35.56), (105.41, 35.56), (60.96, 35.56), (60.96, 24.13),
        (105.41, 24.13), (128.27, 24.13), (105.41, 31.75), (60.96, 31.75)}
WIRES = [[(105.41, 24.13), (105.41, 25.4)], [(128.27, 24.13), (128.27, 25.4)], [(60.96, 25.4), (60.96, 27.94)],
         [(105.41, 25.4), (128.27, 25.4)], [(81.28, 25.4), (60.96, 25.4)], [(96.52, 25.4), (105.41, 25.4)],
         [(105.41, 25.4), (105.41, 27.94)], [(60.96, 24.13), (60.96, 25.4)]]
JUNCS = {(60.96, 25.4), (105.41, 25.4)}

def key(x, y):
    return (round(x, 2), round(y, 2))

SYMS = {key(*p) for p in SYMS}; JUNCS = {key(*p) for p in JUNCS}
WIRES = [{key(*a), key(*b)} for a, b in WIRES]
removed = []
keep = []
for it in phy:
    drop = False
    if isinstance(it, list) and it:
        h = it[0]
        if h == 'symbol' and key(*sx.at(it)[:2]) in SYMS:
            drop = True; removed.append(sx.find(it, 'lib_id')[1])
        elif h == 'junction' and key(*sx.at(it)[:2]) in JUNCS:
            drop = True; removed.append('junction')
        elif h == 'wire':
            pts = {key(float(a[1]), float(a[2])) for a in sx.find(it, 'pts')[1:]}
            if pts in WIRES:
                drop = True; removed.append('wire')
        elif h == 'global_label' and it[1] == 'POS1P2_RUN':
            drop = True; removed.append('POS1P2_RUN')
    if not drop:
        keep.append(it)
print(len(removed), sorted(removed))
assert len(removed) == 9 + 8 + 2 + 1, len(removed)

# drop TLV70012 from the symbol cache (no longer used on this sheet)
libs = sx.find(keep, 'lib_symbols')
for s in sx.findall(libs, 'symbol'):
    if s[1] == 'project_lib:TLV70012_SOT353':
        libs.remove(s)

S = Sheet()
S.text('+1.2V_ETH (VDDCR) is generated on the +1.2V ETH PSU sheet\\n(pos1p2_eth_psu.kicad_sch)', 50.8, 22.86)
keep.extend(S.items)
save('ethernet_phy', keep)
