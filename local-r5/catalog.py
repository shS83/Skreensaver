from pathlib import Path
import xml.etree.ElementTree as ET
import sys,re
base=Path(sys.argv[1])/'scenes'
seen=set()
with open('catalog.h','w') as f:
 for xml in sorted(base.glob('*.xml')):
    for s in ET.parse(xml).iter('Scene'):
        name=s.get('id','')
        if s.findtext('Data/Type')!='scene' or not (base/s.findtext('Filename','')).is_file() or name in seen:continue
        assert re.fullmatch(r'[\w. -]+',name,re.ASCII)
        seen.add(name)
        print('{"%s","%s"},'%(name,xml.stem),file=f)
print(len(seen))
