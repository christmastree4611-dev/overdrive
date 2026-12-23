"""Central London extract for Overdrive. Requires networkx, scipy, shapely, requests, pyshp and numpy.
Contains Ordnance Survey data © Crown copyright and database right 2026.
OS OpenMap Local TQ and OS Terrain 50, Open Government Licence v3.0.
https://www.ordnancesurvey.co.uk/products/os-open-map-local
https://www.ordnancesurvey.co.uk/products/os-terrain-50
Place the TQ OpenMap Local ESRI shapefile and Terrain 50 GB ASCII archives
in Local as OpenMapLocal.zip and Terrain50.zip, or allow automatic download.
The checked-in derivative is independent of web access. New survey editions
may change road topology, so rerun the driving audit before publishing.
https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/
"""
from pathlib import Path
import io, zipfile, requests, shapefile, collections
import shapely as sh
import numpy as np
import networkx as nx
from scipy.ndimage import gaussian_filter
root=Path(__file__).resolve().parents[1]
cache=root/'Local'
cache.mkdir(exist_ok=True)
def read(product,file):
    dest=cache/(product+'.zip')
    if not dest.exists():
        resp=requests.get('https://api.os.uk/downloads/v1/products/'+product+'/downloads',timeout=50)
        resp.raise_for_status()
        url=next(e['url'] for e in resp.json() if e['fileName']==file)
        resp=requests.get(url,timeout=120)
        resp.raise_for_status()
        dest.write_bytes(resp.content)
    return zipfile.ZipFile(dest)
source=read('OpenMapLocal','opmplc_essh_tq.zip')
terrain=read('Terrain50','terr50_gagg_gb.zip')
bounds=(528500,177500,535000,183500)
box=sh.box(*bounds)
def rows(key):
    prefix=next(k[:-3] for k in source.namelist() if k.endswith('TQ_'+key+'.shp'))
    reader=shapefile.Reader(**{k:io.BytesIO(source.read(prefix+k)) for k in ('shp','dbf','shx')},encoding='latin1')
    out=[]
    for row in reader.iterShapeRecords(bbox=bounds):
        geom=sh.geometry.shape(row.shape).intersection(box)
        if not geom.is_empty:out.append((row.record.as_dict(),geom))
    return out
roads=rows('Road')
river=sh.union_all([p for r,p in rows('TidalWater') if p.area>10000])
buildings=rows('Building')
print(len(roads),len(buildings),river.area,collections.Counter(r['CLASSIFICA'] for r,p in roads))

graph=nx.Graph()
for d,p in roads:
    if d['CLASSIFICA'].split(',')[0] not in ('Primary Road','A Road','Minor Road','B Road'):continue
    for seg in sh.get_parts(p):
        if seg.length<.05: continue
        graph.add_edge(seg.coords[0],seg.coords[-1],p=seg,road=d['DISTNAME'],length=seg.length)
graph=graph.subgraph(max(nx.connected_components(graph), key=len)).copy()
def nearest(e,n):
    return min(graph,key=lambda xy:(xy[0]-e)**2+(xy[1]-n)**2)
def world(e,n):
    return (round(-8900+(e-531500)*.75,2),round((180500-n)*.75,2))

def route(*keys):
    nodes=[]
    for a,b in zip(keys,keys[1:]):
        for i,j in nx.utils.pairwise(nx.shortest_path(graph,nearest(*a),nearest(*b),weight='length')):
            c=graph[i][j]['p'].coords
            nodes.extend(c[:-1] if i==c[0] else c[:0:-1])
    nodes.append(nearest(*keys[-1]))
    unique=[];cycles=[]
    for j,n in enumerate(nodes):
        if n in unique:
            if len(unique)-unique.index(n)>2:cycles.append(unique[unique.index(n):]+[n])
            unique=unique[:unique.index(n)+1]
        else:unique.append(n)
    if keys[0]==keys[-1]:
        unique=max(cycles,key=lambda pts:sh.LineString(pts).length)
    return sh.LineString(unique).simplify(3.8,preserve_topology=False)
Westminster=(530300,179665)
Tower=(533650,179790)
NorthTower=(533460,180715)
Charing=(530010,180320)
SouthBank=(530920,179404)
Ludgate=(531580,181200)
Southwark=(531775,179983)
Liverpool=(533020,181505)
Piccadilly=(529500,180600)
# Boundary with the adjoining fictional race district.
East=(535000,180924)
racetracks=[
route(Westminster,SouthBank,Southwark,(531670,180770),(530450,180420),Westminster),
route(Tower,NorthTower,Liverpool,(532220,181466),Ludgate,(531645,180840)),
route(Charing,Westminster,SouthBank,(531810,179160),(533195,179396),Tower,NorthTower,Liverpool,(532220,181466),Ludgate,(531645,180840),(530460,180400),Charing),
route(Piccadilly,(528560,181010),(528550,181880),(530230,181460),Charing,Piccadilly)]
for line in racetracks:
    print(round(line.length*.75), [world(*p) for p in line.coords[:3]], world(*line.coords[-1]),line.is_simple)

# Retain the longest through streets, including connecting paths to the main circuits.
groups=collections.defaultdict(list)
for a,b,d in graph.edges(data=True):
    groups[d['road']].append(d['p'])
sides=sorted([l.simplify(2.8) for g,group in groups.items() if g for l in sh.get_parts(sh.line_merge(sh.MultiLineString(group)))],key=lambda l:-l.length)
# Each route terminates on the same street graph as the circuits.
link=route(East,NorthTower)
side=[link]
spine=sh.MultiLineString(racetracks)
for l in sides:
    if len(side)>=150:break
    if l.distance(spine)>920 or l.difference(spine.buffer(8)).length<120:continue
    side.append(l)
assert len(side)==150
streets=racetracks+side
# Solid river area fills map cutouts for bridges. Closed quays retain their true outline.
water=river.buffer(35).buffer(-35).simplify(3)
def tile(key):
    name=next(k for k in terrain.namelist() if '/'+key+'_' in k)
    with zipfile.ZipFile(io.BytesIO(terrain.read(name))) as f:
        return np.loadtxt(io.BytesIO(f.read(key.upper()+'.asc')),skiprows=5)
dem=np.block([[tile('tq28'),tile('tq38')],[tile('tq27'),tile('tq37')]])
dem=gaussian_filter(np.maximum(dem,3),1.9)
# Reduce crossfall differences where Tower Hill's adjacent carriageways merge into one road.
jj,ii=np.indices(dem.shape)
blend=np.exp(-((ii-266)**2+(jj-186)**2)/48.)
dem=dem*(1.-blend)+gaussian_filter(dem,2.4)*blend
z=dem[130:251,170:301]
# Smooth heights at road intersections, lifting the bridge decks above the tide.
z=np.rint(10*(5+z*.72)).astype(int)
data=root/'Source'/'Overdrive'/'IslandLondonData.inl'
with data.open('w',encoding='utf-8') as out:
    out.write('// Generated by Tools/LondonData.py. Contains Ordnance Survey data (c) Crown copyright and database right 2026.\n')
    def emit(name,arr):
        out.write('static constexpr int '+name+'[] = {\n')
        arr=np.array(arr,dtype=int).ravel()
        for j in range(0,len(arr),18):out.write(','.join(map(str,arr[j:j+18]))+',\n')
        out.write('};\n')
    emit('Heights',z)
    emit('Sizes',[len(l.coords) for l in streets])
    emit('Coords',[(round(x*10),round(y*10)) for l in streets for x,y in [world(e,n) for e,n in l.coords]])
    # River land mask at 12.5 m horizontal resolution, encoded in land bands.
    x=np.arange(bounds[0]+6.25,bounds[2],12.5)
    y=np.arange(bounds[3]-6.25,bounds[1],-12.5)
    bands=sh.contains_xy(water,x[None,:],y[:,None])
    emit('TideBits',np.packbits(bands,axis=1,bitorder='little'))
    bank=[]
    for p in sh.get_parts(water):
        for a,b in nx.utils.pairwise(p.exterior.coords):
            bank.append([round(v*10) for v in world(*a)+world(*b)])
    emit('Banks',bank)
    # Fit the survey's oriented building envelopes, reserving clear lanes for widened roads.
    idx=sh.STRtree(streets)
    parts=[p for _,p in buildings if 240<p.area<42000]
    rects=sh.minimum_rotated_rectangle(parts)
    parks=[(-9809,769,96),(-9494,382,58),(-8493,-480,79),(-7790,232,40),(-7540,-346,55)]
    blocks=[]
    for rect in rects:
        if rect.geom_type!='Polygon':continue
        c=rect.centroid;cx,cy=world(c.x,c.y)
        if any((cx-u)**2+(cy-v)**2<r*r for u,v,r in parks): continue
        d=c.distance(streets[idx.nearest(c)])
        if d>365 or d<25:continue
        a,b,h=map(lambda p:np.array(world(*p)),rect.exterior.coords[:3])
        u=b-a;w=np.linalg.norm(u);v=h-b;t=np.linalg.norm(v)
        factor=min(.89,96/max(w,t))
        u=u/w
        safe=None
        for f in [factor,factor*.81,factor*.66,factor*.48]:
            if min(w*f,t*f)<7:break
            clip=sh.affinity.scale(rect,xfact=f,yfact=f)
            if clip.distance(streets[idx.nearest(clip)])>18:
                safe=f;break
        if safe:
            blocks.append([round(10*cx),round(10*cy),round(10*w*safe),round(10*t*safe),round(u[0]*10000),round(u[1]*10000),round(d)])
    emit('Houses',blocks)
    print('Survey:',len(streets),len(blocks),len(bank),world(*link.coords[0]),round(sum(l.length for l in side)*.00075,1))

    furnishings=[]
    occupied=set()
    for i,street in enumerate(streets):
        if i>=5 and street.distance(spine)>210:continue
        for dist in np.arange(12,street.length,24 if i<5 else 57):
            center=street.interpolate(dist)
            heading=np.array(street.interpolate(dist+3).coords[0])-np.array(street.interpolate(dist-3).coords[0])
            ux,uy=heading/max(.001,np.linalg.norm(heading))
            for s in [-1,1]:
                p=sh.Point(center.x+uy*s*17,center.y-ux*s*17)
                x,y=world(p.x,p.y)
                cell=(round(x/14),round(y/14))
                if cell in occupied or water.distance(p)<3 or p.distance(streets[idx.nearest(p)])<14.9:continue
                if any((x-u)**2+(y-v)**2<r*r for u,v,r in parks):continue
                occupied.add(cell)
                furnishings.append([round(x*10),round(y*10),round(ux*s*1000),round(-uy*s*1000)])
    emit('Furniture',furnishings)
    print('Furniture',len(furnishings))
