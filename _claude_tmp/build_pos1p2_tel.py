import sx, copy
from build_lib import *

tel = load('pos3p3_telemetry')
phy = load('ethernet_phy')
t = copy.deepcopy(tel)
sx.new_uuids(t)

# rename sense labels
n = 0
for it in t:
    if isinstance(it, list) and it and it[0] in ('global_label', 'label', 'hierarchical_label'):
        if it[1] in ('POS3P3_SNS+', 'POS3P3_SNS-'):
            it[1] = it[1].replace('POS3P3', 'POS1P2'); n += 1
assert n == 2, n

# INA231 VBUS (D1) ties to the measured rail: +3.3V -> +1.2V_ETH
vb = next(s for s in sx.findall(t, 'symbol')
          if sx.find(s, 'lib_id')[1] == 'project_lib:+3.3V' and close(sx.at(s)[0], 121.92) and close(sx.at(s)[1], 45.72))
sx.find(vb, 'lib_id')[1] = 'project_lib:+1.2V_ETH'
sx.setprop(vb, 'Value', '+1.2V_ETH')
libs = sx.find(t, 'lib_symbols')
if not any(s[1] == 'project_lib:+1.2V_ETH' for s in sx.findall(libs, 'symbol')):
    libs.append(copy.deepcopy(next(s for s in sx.findall(sx.find(phy, 'lib_symbols'), 'symbol') if s[1] == 'project_lib:+1.2V_ETH')))

# INA231 calibration note: Imax 2A (TPS7A92 rating), Rshunt 0.02 ohm
imax, rsh = 2.0, 0.02
clsb = imax / 2 ** 15
cal = int(0.00512 / (clsb * rsh))
note = next(it for it in t if isinstance(it, list) and it and it[0] == 'text' and 'Max Current' in it[1])
old = note[1]
note[1] = ('Max Current = %gA\\nRSHUNT = %g Ohm\\nCLSB = %.5EA\\nCAL Register = 0x%04X' % (imax, rsh, clsb, cal))
print('note:', old, '->', note[1])
save('pos1p2_eth_telemetry', t)
