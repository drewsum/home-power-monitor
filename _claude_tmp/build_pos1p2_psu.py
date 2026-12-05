import sx, copy
from build_lib import *

psu = load('pos3p3_psu')
phy = load('ethernet_phy')
plib = sx.parse(open(r'..\hdw\project_lib\project_lib.kicad_sym', encoding='utf-8').read())
S = Sheet()

GND = (123.19, 99.06)          # psu GND template
P33 = (71.12, 66.04)           # psu +3.3V template
C10U = (60.96, 31.75)          # phy 10uF 0402 10V X5R
C10N = (106.68, 95.25)         # psu 10nF 0402 50V X7R
def gnd(x, y): S.sym(psu, *GND, x, y)

# ---- TPS7A92 (built from TLV70012 instance so fields match the project's style)
UX, UY = 114.3, 68.58
u = S.sym(phy, 88.9, 27.94, UX, UY, lib='project_lib:TLV70012_SOT353', lib_id='project_lib:TPS7A92',
          props={'Value': 'TPS7A92',
                 'Footprint': 'Package_DFN_QFN:Texas_S-PDSO-N10_EP1.2x2mm_ThermalVias',
                 'Datasheet': 'https://www.ti.com/lit/ds/symlink/tps7a92.pdf',
                 'Description': '2A, High-Accuracy, Low-Noise LDO Voltage Regulator, Adjustable, WSON-10 (DSK)',
                 'Digi-Key PN': '296-49018-1-ND'})
for k, (ox, oy) in {'Reference': (-6.35, -11.43), 'Value': (3.81, -11.43)}.items():
    a = sx.find(sx.prop(u, k), 'at'); a[1] = sx.num(UX + ox); a[2] = sx.num(UY + oy)
for k in ('Footprint', 'Datasheet', 'Description', 'Digi-Key PN'):
    p = sx.prop(u, k)
    a = sx.find(p, 'at'); a[1] = sx.num(UX); a[2] = sx.num(UY)
    if sx.find(p, 'hide') is None:
        p.insert(p.index(sx.find(p, 'effects')), [sx.Sym('hide'), sx.Sym('yes')])
    else:
        sx.find(p, 'hide')[1] = sx.Sym('yes')
for p in sx.findall(u, 'pin'):
    u.remove(p)
idx = u.index(sx.find(u, 'instances'))
for n in range(11, 0, -1):
    u.insert(idx, sx.parse('(pin "%d" (uuid "%s"))' % (n, U())))
IN, EN, SSC, NR = (104.14, 60.96), (104.14, 63.5), (104.14, 68.58), (104.14, 71.12)
OUT, FB, PG, UG = (124.46, 60.96), (124.46, 66.04), (124.46, 71.12), (114.3, 78.74)

# ---- input
S.sym(psu, *P33, 68.58, 58.42)
S.wire((68.58, 58.42), (68.58, 60.96))
S.sym(phy, *C10U, 68.58, 64.77); gnd(68.58, 68.58)
S.wire((68.58, 60.96), IN); S.junction(68.58, 60.96)
S.label(psu, 'POS3P3_RUN', 124.46, 60.96, 99.06, 63.5, 'POS1P2_RUN')
S.wire((99.06, 63.5), EN)
S.sym(psu, *C10N, 99.06, 74.93); gnd(99.06, 78.74)          # CNR/SS
S.wire(NR, (99.06, 71.12))
S.wire(SSC, (88.9, 68.58), (88.9, 78.74)); gnd(88.9, 78.74)  # SS_CTRL -> GND
gnd(*UG)

# ---- output path: OUT -> R1/CFF -> COUT x2 -> shunt -> load
XR1, XCFF, XC1, XC2 = 139.7, 154.94, 170.18, 185.42
SDX = 6.35                      # shunt block shift vs +3.3V PSU
S.wire(OUT, (XR1, 60.96), (XCFF, 60.96), (XC1, 60.96), (XC2, 60.96), (189.23 + SDX, 60.96))
for x in (XR1, XCFF, XC1, XC2):
    S.junction(x, 60.96)
for x in (XC1, XC2):
    S.sym(phy, *C10U, x, 64.77); gnd(x, 68.58)
# feedback divider (sensed at the LDO output, ahead of the shunt)
S.sym(psu, 222.25, 95.25, XR1, 64.77, props={'Value': '4.99k', 'Digi-Key PN': '311-4.99KLRCT-ND'})
S.sym(psu, 48.26, 95.25, XR1, 85.09)                         # 10k
gnd(XR1, 88.9)
S.sym(psu, *C10N, XCFF, 64.77)                                # CFF 10nF
S.wire((XR1, 68.58), (XR1, 76.2), (XR1, 81.28))
S.wire((XCFF, 68.58), (XCFF, 76.2), (XR1, 76.2)); S.junction(XR1, 76.2)
S.wire(FB, (129.54, 66.04), (129.54, 81.28), (XR1, 81.28)); S.junction(XR1, 81.28)

# shunt + Telemetry kelvin taps, copied from +3.3V PSU (dy=+10.16)
S.region(psu, 186, 36, 203, 52, SDX, 10.16,
         rename={'POS3P3_SNS+': 'POS1P2_SNS+', 'POS3P3_SNS-': 'POS1P2_SNS-'})
# load side: 198.12 -> TP -> +1.2V_ETH -> PWR_FLAG
XTP, XPW, XFL = 215.9, 226.06, 238.76
S.wire((201.93 + SDX, 60.96), (XTP, 60.96), (XPW, 60.96), (XFL, 60.96))
S.junction(XTP, 60.96); S.junction(XPW, 60.96)
S.sym(psu, 222.25, 48.26, XTP, 58.42); S.wire((XTP, 58.42), (XTP, 60.96))
S.sym(phy, 105.41, 24.13, XPW, 58.42); S.wire((XPW, 58.42), (XPW, 60.96))
S.sym(psu, 242.57, 48.26, XFL, 58.42, lib='project_lib:PWR_FLAG'); S.wire((XFL, 58.42), (XFL, 60.96))

# ---- PGOOD buffer, copied from +3.3V PSU (node lands at 119.38,106.68)
S.region(psu, 40, 64, 72, 100, 48.26, 25.4,
         rename={'POS3P3_RUN': 'POS1P2_RUN', 'POS3P3_PGOOD': 'POS1P2_PGOOD'})
S.wire(PG, (127, 71.12), (127, 106.68), (119.38, 106.68))

# ---- sequencing: POS3P3_PGOOD -> 0R -> POS1P2_RUN
S.region(psu, 140, 138, 160, 146, -49.53, -2.54,
         rename={'POS12_PGOOD': 'POS3P3_PGOOD', 'POS3P3_RUN': 'POS1P2_RUN'})

S.text('+1.2V_ETH supplies the LAN8720A VDDCR core (PHY internal regulator\\n'
       'disabled by the LED1/REGOFF strap)\\n\\n'
       'VOUT = 0.8V x (1 + 4.99k / 10k) = 1.199V\\n'
       'SS_CTRL = GND: 6.2uA NR/SS charge, 10nF -> ~1.3ms soft start\\n'
       'Enabled from POS3P3_PGOOD, so +1.2V_ETH comes up after +3.3V\\n'
       'TPS7A92 has internal active output discharge when disabled', 147.32, 101.6)

# ---- assemble
tps = copy.deepcopy(next(s for s in sx.findall(plib, 'symbol') if s[1] == 'TPS7A92'))
tps[1] = 'project_lib:TPS7A92'
cache = lib_cache(S.lib_ids(), psu, phy, extra={'project_lib:TPS7A92': tps})
tree = new_sheet(psu, S.items, cache)
save('pos1p2_eth_psu', tree)
print('symbols:', sum(1 for i in S.items if i[0] == 'symbol'), 'libs:', sorted(S.lib_ids()))
