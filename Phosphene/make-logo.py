"""Rebuild the bundled mesh with a TTF file (Space Grotesk Bold in this release).
Optional build dependencies: matplotlib, shapely >=2.1, numpy.
"""
import sys
import numpy as np
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
import shapely as sh
from shapely import affinity
from pathlib import Path

letters=TextPath((0,0),'Phosphene',size=1000,prop=FontProperties(fname=sys.argv[1]))
outline=sh.Polygon()
for ring in letters.to_polygons():
    outline=outline.symmetric_difference(sh.Polygon(ring).simplify(.88))
outline=affinity.skew(outline,xs=4)
l,b,r,t=outline.bounds
outline=affinity.translate(outline,-(l+r)/2,-(b+t)/2)
outline=affinity.scale(outline,1.81/(r-l),.68/(t-b),origin=(0,0))
outline=sh.orient_polygons(outline)
assert outline.is_valid and len(outline.geoms)==9
verts=[]
def add(p,z,n):
    x,y=p
    verts.append(((x+.906)*2824,(y+.423)*2824,*n,x,y,z))
for glyph in outline.geoms:
    for tri in sh.constrained_delaunay_triangles(glyph).geoms:
        a,b,c=sh.orient_polygons(tri).exterior.coords[:3]
        for p in (a,b,c):add(p,.5,(0,0,1))
        for p in (c,b,a):add(p,-.5,(0,0,-1))
    for loop in [glyph.exterior,*glyph.interiors]:
        points=np.array(loop.coords[:-1])
        edges=np.roll(points,-1,0)-points
        normals=edges[:,::-1]*[1,-1]
        normals/=np.linalg.norm(normals,axis=1)[:,None]
        for i,p in enumerate(points):
            def normal(j):
                n=normals[i]
                other=normals[j%len(points)]
                if n@other>.7:n=(n+other)/np.linalg.norm(n+other)
                return (*n,0)
            q=points[(i+1)%len(points)]
            for a,z,j in [(p,-.5,i-1),(q,-.5,i+1),(q,.5,i+1),(q,.5,i+1),(p,.5,i-1),(p,-.5,i-1)]:
                add(a,z,normal(j))
data=np.array(verts,dtype='<f4')
assert np.isfinite(data).all() and len(data)%3==0
data.tofile(Path(__file__).with_name('phosphene.t2n3v3'))
print(len(verts)//3,'triangles')
