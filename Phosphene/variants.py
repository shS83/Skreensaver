import sys, pathlib, xml.etree.ElementTree as ET
root=pathlib.Path(sys.argv[1]); name=sys.argv[2]
if name=="true_raytrace":
    for theme in ("violet","aurora","solar"): print(name+"_"+theme)
    sys.exit(0)
for p in (root/'scenes'/f'{name}.xml',root/'scenes'/f'{name}_morphyre.xml'):
    if p.exists():
        for s in ET.parse(p).getroot().iter('Scene'):
            if s.findtext('Filename','').endswith('/'+name+'.pur3s') and s.get('id'): print(s.get('id'))
