import sys, pathlib, xml.etree.ElementTree as ET
root=pathlib.Path(sys.argv[1]); out=pathlib.Path(sys.argv[2])
with out.open('w') as f:
 for scene in ('oscilloscope','simple_tunnel','cube_spectrum','trees'):
  for node in ET.parse(root/'scenes'/f'{scene}.xml').getroot().findall('Scene'):
   d=node.find('Data'); fields=['BgTexture','FgTexture','Texture','Bump','BgColour','MaskColour']
   print(scene,node.attrib['id'],*(d.findtext(k) or '-' for k in fields),sep='\t',file=f)
