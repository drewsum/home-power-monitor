import re, sx
STR = re.compile(r'"(?:[^"\\]|\\.)*"')
for n in ('pos3p3_psu', 'ethernet_phy', 'pos3p3_telemetry'):
    t = open(r'..\hdw\rev_a\home_power_monitor\%s.kicad_sch' % n, encoding='utf-8').read()
    d = sx.dump(sx.parse(t)) + '\n'
    print(n, 'strings identical:', STR.findall(t) == STR.findall(d), 'tokens identical:', sx.TOK.findall(t) == sx.TOK.findall(d))
