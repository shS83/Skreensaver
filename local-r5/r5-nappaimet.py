#!/usr/bin/env python3
"""Wine / Morphyre R5. Käynnistä local-r5-hakemistossa. Ei muuta R5:n tiedostoja."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import time
import xml.etree.ElementTree as ET

# R5 runs -js after its regular scripts. Use its own input callbacks and
# defer the cut until the new scene has finished loading.
HOOK = """
var omIds=@IDS@,omPos=0,omPending='',omFirst=true;
var omOldKey=typeof onKeyPress=='function'?onKeyPress:null;
var omOldFrame=typeof onFrame=='function'?onFrame:null;
sceneLocked=true;
function omFamily(id){return getSceneInfo(findSceneId(id),'SceneId');}
function omMove(d,family){
 var i=omPos,j;
 for(j=1;j<omIds.length;j++){
  i=(i+d+omIds.length)%omIds.length;
  if(family&&omFamily(omIds[i])==omFamily(omIds[omPos]))continue;
  omPos=i;
  omPending=omIds[i];
  renderSceneInitialise(omPending);
  return;
 }
 printOSD('No other preset');
}
onKeyPress=function(key){
 var k=String(key).toLowerCase();
 if(k=='q'||k=='escape'){exit();return;}
 if(k=='n'||k=='right')omMove(1,false);
 else if(k=='b'||k=='left')omMove(-1,false);
 else if(k=='down'||k=='m')omMove(1,true);
 else if(k=='up'||k=='v')omMove(-1,true);
 else if(k=='.')printOSD(renderSceneAt(0));
 else if(omOldKey)omOldKey(key);
};
onFrame=function(){
 if(omFirst){
  if(!omIds.length){
   var i,id;
   for(i=0;i<getScenes();i++){
    if(getSceneInfo(i,'Type')!='scene')continue;
    id=getSceneInfo(i,'id');
    if(id=='@START@')omPos=omIds.length;
    omIds.push(id);
   }
  }
  if(!omIds.length)return;
  omFirst=false;
  printOSD('R5 KEYS ON - '+omIds.length+' - '+omIds[omPos]);
 }
 if(omPending){
  if(renderScenesInitialised()){
   renderSceneRemoveAll();
   renderSceneInsert(omPending,-1);
   omPending='';
   printOSD(renderScenes()?renderSceneAt(0):'Load failed');
  }
  return;
 }
 if(omOldFrame)omOldFrame();
};
"""

def catalog(root):
    ids = {}
    for xml in sorted((root / 'scenes').glob('*.xml')):
        for s in ET.parse(xml).iter('Scene'):
            name = s.get('id', '')
            path = s.findtext('Filename', '').replace('\\', '/')
            if (s.findtext('Data/Type') == 'scene' and
                    (xml.parent / path).is_file() and re.fullmatch(r'[\w. -]+', name, re.ASCII)):
                ids[name] = s.findtext('Data/SceneId', xml.stem)
    return ids

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root', type=Path, help='R5.exe:n hakemisto')
    p.add_argument('--list', nargs='?', const='', metavar='HAKU', help='Näytä presetit')
    p.add_argument('--q-next', action='store_true', help='R5:n sulkeminen avaa seuraavan presetin')
    p.add_argument('ids', nargs='*', help='Yksi aloitusnimi tai useita kierrätettäviä nimiä')
    a = p.parse_args()
    bases = [Path.cwd(), Path(__file__).resolve().parent]
    roots = [a.root] if a.root else bases + [b/'local-r5' for b in bases]
    exe = next((r/n for r in roots for n in ('R5.exe','r5.exe') if (r/n).is_file()), None)
    if not exe:
        p.error('R5.exe puuttuu. Anna --root ~/Code/Skreensaver/local-r5')
    root = exe.resolve().parent
    db = catalog(root)
    if not db:
        p.error('Ei ladattavia presettejä')
    if a.list is not None:
        for name in db:
            if a.list.lower() in name.lower():
                print(name)
        return
    for name in a.ids:
        if name not in db:
            p.error('Tuntematon presetti '+name+' (katso --list)')
    start = a.ids[0] if a.ids else ('raytrace_purpleballs' if 'raytrace_purpleballs' in db else next(iter(db)))
    choices = list(dict.fromkeys(a.ids))
    cmd = ['wine', './'+exe.name, '-nonet', '-nosettings', '-noupdater', '-renderlist']
    def run(args):
        try:
            return subprocess.call(cmd+args, cwd=root, env={'WINEDEBUG':'-all', **os.environ})
        except FileNotFoundError:
            p.error('wine ei löydy PATHista')
    if not a.q_next:
        js = HOOK.replace('@START@',start).replace('@IDS@',repr(choices if len(choices)>1 else []))
        if len(js)>30000:
            p.error('Liian pitkä lista. Anna vain aloitusnimi koko valikoimalle.')
        print('R5-ikkunassa N/B vaihtaa presettiä, M/V ryhmää, piste näyttää nimen, Q lopettaa.',flush=True)
        return run([start, '-js', ' '.join(x.strip() for x in js.splitlines())])
    if len(choices)<2:
        # Visit one variant per family before continuing with later variants.
        families = {db[start]:start}
        for name, family in db.items():
            families.setdefault(family,name)
        choices = list(dict.fromkeys([*families.values(), *db]))
    print('Q tai ikkunan sulkeminen avaa seuraavan. Ctrl+C päätteessä lopettaa.',flush=True)
    i = 0
    while True:
        print(choices[i],flush=True)
        before = time.monotonic()
        rc = run([choices[i]])
        if rc or time.monotonic()-before < 1:
            print('R5 päättyi virheeseen tai alle sekunnissa. Pysäytetään kierto.',rc)
            return rc or 1
        i = (i+1)%len(choices)

if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:
        raise SystemExit(130)
