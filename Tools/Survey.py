"""Generate offline San Francisco centre lines, land parcels and topography.
Requires requests, pyshp, shapely>=2.1, Pillow, numpy. Input cache is not shipped.
Data sources and transformation notes are in Content/Data/MapCredits.txt.
"""
from pathlib import Path
import math,struct,requests,shapefile,random,io
import numpy as np
from PIL import Image
import shapely as geo
from shapely.geometry import LineString,box,Point
from shapely.ops import unary_union,linemerge
from functools import lru_cache
root=Path(__file__).resolve().parents[1]
raw=root/'Local'/'Survey'
raw.mkdir(parents=True,exist_ok=True)
def fetch(name,url):
    p=raw/name
    if not p.exists():
        data=requests.get(url,timeout=30)
        data.raise_for_status()
        p.write_bytes(data.content)
    return p
@lru_cache(None)
def tile(i,j):
    img=Image.open(fetch(f'{i}-{j}.png',f'https://elevation-tiles-prod.s3.amazonaws.com/terrarium/12/{i}/{j}.png'))
    arr=np.asarray(img,dtype=float)
    return arr[:,:,0]*256.+arr[:,:,1]+arr[:,:,2]/256.-32768.
def height(lon,lat):
    x=(lon+180.)/360.*1048576.-.5
    y=(1.-math.asinh(math.tan(math.radians(lat)))/math.pi)*524288.-.5
    i,j=int(x),int(y)
    def v(x,y):return tile(x//256,y//256)[y%256,x%256]
    return sum(v(i+a,j+b)*(1-abs(x-i-a))*(1-abs(y-j-b)) for a in (0,1) for b in (0,1))
# Anchor existing roads and landmarks to sample points. Map space is condensed.
lons=np.interp(range(21),[0,4,8,12,14,16,20],[-122.509,-122.478,-122.451,-122.43,-122.42,-122.411,-122.392])
lats=np.interp(range(15),[0,2,5,7,11,14],[37.808,37.802,37.793,37.778,37.754,37.735])
old=np.array([[max(0.,height(lon,lat)) for lat in lats] for lon in lons])
# The southern ward uses a metre-scale east/south projection anchored near Duboce Park.
west,north=-122.4402,37.7774
x0,y0=9600,1960
w,h=2600,2560
def local(p):return round(x0+88045*(p[0]-west),1),round(y0+110991*(north-p[1]),1)
def z(x,y):return height(west+(x-x0)/88045,north-(y-y0)/110991)
ground=np.array([[z(x,y) for x in range(x0,x0+w+1,20)] for y in range(y0,y0+h+1,20)])
for i in range(4):
    x=np.pad(ground,1,mode='edge')
    ground=(4*ground+x[:-2,1:-1]+x[2:,1:-1]+x[1:-1,2:]+x[1:-1,:-2])/8
ground=np.maximum(ground,5.75)
# Preserve the grades inland, round off steep blocks and blend edges down to the sea wall.
for j,i in np.ndindex(ground.shape):
    ground[j,i]=min(ground[j,i],6.+min(i,j,130-i,128-j)*2.75)
for _ in range(14):
    x=np.pad(ground,1,mode='edge')
    ground=np.minimum(ground,3.+np.minimum.reduce([x[:-2,1:-1],x[2:,1:-1],x[1:-1,2:],x[1:-1,:-2]]))
for i in range(3):
    x=np.pad(ground,1,mode='edge')
    ground=(4*ground+x[:-2,1:-1]+x[2:,1:-1]+x[1:-1,2:]+x[1:-1,:-2])/8
ground[[0,-1],:]=6
ground[:,[0,-1]]=6
def parts(obj,typ):
    if obj.is_empty:return
    if obj.geom_type==typ:yield obj
    elif hasattr(obj,'geoms'):
        for o in obj.geoms:yield from parts(o,typ)
def main():
    records=shapefile.Reader(str(fetch('SF.zip','https://www2.census.gov/geo/tiger/TIGER2024/ROADS/tl_2024_06075_roads.zip')))
    border=box(x0,y0,x0+w,y0+h)
    lines={}
    for feature in records.iterShapeRecords():
        name=feature.record.FULLNAME
        if feature.record.MTFCC not in ('S1400','S1200') or not name or name.endswith((' Aly',' Ter',' Pl',' Ct',' Way',' Ln',' Mews',' Stairs')):continue
        shape=feature.shape
        for path in parts(geo.geometry.shape(shape.__geo_interface__),'LineString'):
            clipped=LineString([local(p) for p in path.coords]).intersection(border)
            for line in parts(clipped,'LineString'):
                if line.length>5:lines.setdefault(name,[]).append(line)
    roads=[]
    for name,group in sorted(lines.items()):
        geom=unary_union(group)
        for line in parts(geom if geom.geom_type=='LineString' else linemerge(geom),'LineString'):
            if line.length<63:continue
            roads.append((name,line.simplify(.35)))
    # Perimeter and connection to existing routes. Align two bridges to original intersections.
    roads+=[('Mission Esplanade',LineString(border.exterior.coords))]
    roadspace=unary_union([l.buffer(7.6,quad_segs=3) for _,l in roads]).buffer(.8,quad_segs=2).buffer(-.8,quad_segs=2)
    land=box(x0-8,y0-8,x0+w+8,y0+h+8)
    islands=land.difference(roadspace)
    prisms=[];pavement=[];trees=[]
    rnd=random.Random(415)
    for parcel in parts(islands,'Polygon'):
        if parcel.area<22:continue
        park=parcel.area>53000 or (parcel.area>3900 and rnd.randrange(20)==0)
        for tri in parts(geo.constrained_delaunay_triangles(parcel.simplify(.36).segmentize(11)),'Polygon'):
            pts=list(tri.exterior.coords)[:3]
            pavement.append((*[v for p in pts for v in p],int(park)))
        if park:
            for _ in range(min(65,int(parcel.area//195))):
                a,b,c,d=parcel.bounds
                p=Point(rnd.uniform(a,c),rnd.uniform(b,d))
                if parcel.contains(p):trees.append((p.x,p.y))
            continue
        # Keep rectangle footprints inside each irregular block. Facades face the public street.
        corners=list(geo.orient_polygons(parcel.simplify(2.4)).exterior.coords)
        accepted=[]
        for a,b in sorted(zip(corners,corners[1:]),key=lambda e:-math.dist(*e)):
            length=math.dist(a,b)
            if length<12:continue
            u,v=(b[0]-a[0])/length,(b[1]-a[1])/length
            count=max(1,round(length/21))
            width=length/count-.4
            for k in range(count):
                x=a[0]+(k+.5)*u*length/count-v*5
                y=a[1]+(k+.5)*v*length/count+u*5
                for depth in (25.,14.,8.):
                    rect=geo.Polygon([(x+i*u-j*v,y+i*v+j*u) for i,j in [(-width/2,0),(width/2,0),(width/2,depth),(-width/2,depth)]])
                    if not parcel.contains(rect) or any(rect.intersects(other) for other in accepted):continue
                    accepted.append(rect)
                    prisms.append((x,y,v,-u,width,depth))
                    if k%3==1:trees.append((x+v*2.7,y-u*2.7))
                    break
    dest=root/'Content/Data/CitySurvey.bin'
    with dest.open('wb') as out:
        out.write(struct.pack('<5I',0x42524653,len(roads),len(pavement),len(prisms),len(trees)))
        for a in [old,ground]:out.write(a.astype('<f4').tobytes())
        geo.prepare(islands)
        for name,path in roads:
            points=list(path.segmentize(8).coords)
            label=name.encode('ascii',errors='ignore')[:39]
            out.write(struct.pack('<40sI',label,len(points)))
            out.write(np.asarray(points,dtype='<f4').tobytes())
            # A lamp needs a real sidewalk, even at diagonal junctions and on dual carriageways.
            xy=np.array(points)
            dx,dy=np.diff(xy,axis=0).T
            k=9.35/np.maximum(.01,np.hypot(dx,dy))
            x,y=xy[:-1].T
            right=geo.contains_xy(islands,x-dy*k,y+dx*k)
            left=geo.contains_xy(islands,x+dy*k,y-dx*k)
            kerbs=left & right
            flags=np.zeros(len(points),dtype='uint8')
            flags[:-1]=right
            if path.length>400:
                for i in range(3,len(kerbs)-2):
                    if kerbs[i] and kerbs[i+1] and not kerbs[i-1] and not kerbs[i-2]:
                        flags[i] |= 2
            out.write(flags.tobytes())
        for data in [pavement,prisms,trees]:out.write(np.asarray(data,dtype='<f4').tobytes())
    print('Roads, paving faces, buildings, trees',len(roads),len(pavement),len(prisms),len(trees))
    print('Heights',ground.min(),ground.max(),'core',old.max())
    for name,line in roads:
        if name in ('Valencia St','Market St','Mission St','16th St','Dolores St','Castro St','Church St','18th St','Guerrero St','20th St','S Van Ness Ave') and line.length>500:
            print(name,round(line.length),line.coords[0],line.coords[-1])
if __name__=='__main__':main()
