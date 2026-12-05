import sx, copy
LIB = r'..\hdw\project_lib\project_lib.kicad_sym'
SRC = r'C:\Program Files\KiCad\10.0\share\kicad\symbols\Regulator_Linear.kicad_sym'
src = sx.parse(open(SRC, encoding='utf-8').read())
lib_txt = open(LIB, encoding='utf-8').read()
lib = sx.parse(lib_txt)
if any(s[1] == 'TPS7A92' for s in sx.findall(lib, 'symbol')):
    raise SystemExit('already present')
t = copy.deepcopy(next(s for s in sx.findall(src, 'symbol') if s[1] == 'TPS7A91'))
t[1] = 'TPS7A92'
for sub in sx.findall(t, 'symbol'):
    sub[1] = sub[1].replace('TPS7A91', 'TPS7A92')
sx.setprop(t, 'Value', 'TPS7A92')
sx.setprop(t, 'Footprint', 'Package_DFN_QFN:Texas_S-PDSO-N10_EP1.2x2mm_ThermalVias')
sx.setprop(t, 'Datasheet', 'https://www.ti.com/lit/ds/symlink/tps7a92.pdf')
sx.setprop(t, 'Description', '2A, High-Accuracy, Low-Noise LDO Voltage Regulator, Adjustable 0.8V-5.2V, WSON-10 2.5x2.5mm (DSK)')
sx.setprop(t, 'ki_keywords', 'LDO voltage regulator low noise adjustable 2A')
# hidden Digi-Key PN field, same shape as Datasheet
dk = copy.deepcopy(sx.prop(t, 'Datasheet'))
dk[1] = 'Digi-Key PN'; dk[2] = '296-49018-1-ND'
t.insert(t.index(sx.prop(t, 'Description')) + 1, dk)
# insert alphabetically-ish: right after TLV70012 symbol block keeps diffs local; just append before end
end = lib_txt.rstrip().rfind(')')
new_txt = lib_txt[:end].rstrip() + '\n\t' + sx.dump(t, 1) + '\n)\n'
assert sx.parse(new_txt)[:len(lib)] == lib
open(LIB, 'w', encoding='utf-8', newline='\n').write(new_txt)
lib = sx.parse(new_txt)
print('added TPS7A92; symbols now', len(sx.findall(lib, 'symbol')))
