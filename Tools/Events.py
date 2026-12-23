"""Curated Port Aurora routes. Run from any folder to regenerate the human-editable JSON catalog."""
import json, math
from pathlib import Path
events=[]
def event(title,group,vehicle,desc='',*,gates=None,road=None,mode=0,laps=1,closed=False,**extra):
    e=dict(title=title,group=group,vehicle=vehicle,description=desc,mode=mode,laps=laps,closed=closed,**extra)
    if gates is not None:e['gates']=gates
    if road is not None:e['road']=road
    events.append(e)
def street(title,vehicle,desc,points,closed=True,laps=2,mode=0,group=0):
    gates=[]
    for x,y,*vehicleChange in points:
        gates.append([x,y,4.055,16,*vehicleChange])
    event(title,group,vehicle,desc,gates=gates,closed=closed,laps=laps,mode=mode)
street('Sunset Mile','apex','Full throttle along the seafront. Watch the final bend.',[(-2120,-600),(-1300,-600),(-800,-600),(-400,-600),(0,-600),(600,-600),(800,-600),(800,-200),(800,200),(400,200)],False,1)
street('Neon Blocks','orbit','A compact sprint between the towers.',[(-320,-400),(0,-400),(400,-400),(400,200),(0,200),(-400,200),(-400,-400)])
street('The Grid','dart','Four blocks. Tight apexes. Keep your line.',[(-110,-200),(200,-200),(200,0),(400,0),(400,200),(-200,200),(-200,-200)],True,3)
event('Beltway Express',0,'flux','A lap around the island at maximum speed.',road=16,closed=True)
event('Club Aurora GP',0,'arrow','Two laps of the airport circuit in single seaters.',road=33,closed=True,laps=2)
event('Eastport Nights',0,'volt','Follow the cranes through the container terminal.',road=32,closed=True,laps=2)
street('Night Courier','talon','From the western approach to the test track.',[(-2320,0),(-1200,0),(-800,0),(-400,0),(-400,-600),(0,-600),(800,-600),(800,0),(1350,0),(2260,0)],False,1)
street('Mainline','comet','Five kilometres of uninterrupted straight line speed.',[(-2420,0),(-1550,0),(-800,0),(0,0),(800,0),(1560,0),(2340,0)],False,1,3)
street('Quarter Cut','nova','The classic 402 metre launch test.',[(1060,0),(1261,0),(1462,0)],False,1,3)
street('Pedal District','courier','A short loop around the plaza.',[(60,0),(200,0),(200,200),(0,200),(0,0)],True,1)
def part(kind,length=140,angle=0,bank=0,width=22,car=None):
    p=dict(type=kind,length=length,width=width,angle=angle,bank=bank)
    if car:p['vehicle']=car
    return p
def stunt(name,car,desc,*seq,group=1,mode=0,origin=(-1590,-590,285),yaw=0,width=22):
    parts=[part('Straight',155,width=width)]
    defaults=dict(Loop=303,Roll=410,Jump=185,Boost=55,Wall=432,Tube=285,Pipe=235,Float=205,Slow=60,Straight=125)
    for p in seq:
        if isinstance(p,str): p=part(p,defaults.get(p,145),width=width)
        parts.append(p)
    parts.append(part('Straight',220,width=width))
    event(name,group,car,desc,mode=mode,parts=parts,origin=origin,yaw=yaw)
def turn(deg,length=285,tilt=34):return part('Curve',length,deg,math.copysign(tilt,deg))
def rise(deg,length=206):return part('Climb' if deg>0 else 'Dive',length,abs(deg))
def swap(car,length=168):return part('Straight',length,car=car)
stunt('Skyline Inversion','apex','Hit the boost, stay straight through the loop, then clear the gap.','Boost','Loop','Straight','Tube','Boost','Jump')
stunt('Sidewinder','flux','Two wall rides and an inverted barrel roll.','Boost','Wall','Roll','Straight','Wall')
stunt('Vortex','arrow','A double corkscrew into a banked switchback.','Boost','Roll','Tube','Roll',turn(130,580,48),'Pipe')
stunt('Breakwater','rift','Dive towards the sea and launch over open water.',rise(-33,490),'Jump','Pipe','Boost','Loop',origin=(-1800,-1450,345))
stunt('Ion Channel','comet','Follow the tube into the magnetic loop.','Tube','Boost',part('Loop',385),'Wall','Boost','Tube')
stunt('Halo Run','talon','An elevated motorcycle sprint across the city.','Boost','Loop','Straight','Jump','Roll')
stunt('River of Light','volt','Ride a half pipe and slingshot back across the coast.','Pipe',turn(170,675,48),rise(15),'Tube','Wall','Roll',origin=(-1200,-1450,218))
stunt('Orbital Drop','behemoth','Race monster trucks down a 600 metre descent.',rise(-39,1160),'Boost','Jump','Pipe','Loop',origin=(-2300,200,815))
stunt('High Roller','nova','Two loops with a high speed landing between them.','Boost','Loop','Jump','Straight','Boost','Loop')
stunt('Cloud Nine','apex','A rising spiral over the airport and a line of boosters.',part('Helix',1280,360,44),'Boost','Tube','Roll','Jump')
stunt('Thread the Needle','spark','A narrow platform with no guardrails.',part('Beam',178,width=7),'Boost','Loop',part('Beam',285,width=7),mode=1)
stunt('Over the Limit','flux','Three launches and a pair of short recovery zones.','Boost','Jump','Straight','Jump','Straight','Jump','Slow',origin=(-2050,-810,345))
event('Afterburner Bay',2,'apex','Supercar to jet to speedboat. Dive towards the pink sea gate.',gates=[
    [-2260,-800,4.055,16],[-1910,-800,4.055,17],[-1520,-800,4.055,18,'shrike'],[-900,-986,106,105],[-120,-1250,170,136],[690,-1540,138,114],[1310,-1690,52,115,'surge'],[1610,-1680,0,47],[1920,-1630,0,48],[2370,-1480,0,58]])
event('Runway Riptide',2,'nova','Muscle, stunt plane, jet ski and rotorcraft.',gates=[
    [-2320,0,4.05,17],[-1950,0,4.05,19,'corvus'],[-1430,-340,100,94],[-900,-840,155,120],[-350,-1510,47,112,'mist'],[0,-1850,0,56],[490,-1910,0,59,'halo'],[675,-1750,63,63],[700,-1330,105,74],[750,-890,100,70]])
event('Sound Barrier',2,'surge','Leave the marina, fly across the strait and dive beneath the waves.',gates=[
    [-2200,-1270,0,38],[-1870,-1270,0,39],[-1500,-1320,0,47,'shrike'],[-470,-1550,156,165],[480,-1640,105,160],[1370,-1850,24,128,'trench'],[1650,-1890,-6,44],[1960,-1980,-14,44],[2430,-1980,-4,54]])
stunt('Six Speeds','apex','Six machines, one sky road. Watch for the violet gates.',swap('arrow'),'Loop',swap('talon'),'Pipe',swap('comet'),'Jump',swap('behemoth'),'Wall',swap('rift'),'Tube',group=2)
stunt('Pocket Rocket','spark','Kart to rocket car to formula racer.',swap('comet'),'Boost','Roll','Loop',swap('arrow'),'Jump',group=2)
stunt('Weight Shift','hammer','Ride a tube in a truck and a loop on a motorcycle.','Tube',swap('talon'),'Boost','Loop',swap('nova'),'Wall',group=2)
street('Rush Hour','dart','A quick-change dash between the downtown avenues.',[(-720,-400),(-200,-400,'orbit'),(400,-400),(400,0,'talon'),(400,400),(0,400,'behemoth'),(-600,400),(-800,400,'arrow'),(-800,-400)],True,1,group=2)
street('Incoming','mesa','Face oncoming rivals down the runway.',[(-2220,0),(-1630,0),(-1040,0),(-1630,0),(-2230,0)],False,1,4,3)
street('Wrong Way','hammer','Turn around at each end of the proving strip.',[(1100,0),(1680,0),(2280,0),(1850,0),(1350,0),(1150,0),(1640,0),(2310,0)],False,1,4,3)
street('Switchblade','apex','A new vehicle at every violet gate.',[(-2210,-600),(-1620,-600,'?'),(-980,-600,'?'),(-400,-600,'?'),(200,-600,'?'),(800,-600,'?'),(1310,-600,'?'),(2120,-600)],False,1,5,3)
stunt('Random Access','flux','Every lap of the track changes your ride.',swap('?'),'Boost','Loop',swap('?'),'Tube',swap('?'),'Wall',swap('?'),'Roll',group=3,mode=5)
street('Hot Fuse','comet','Stay above 43 km/h. Five seconds under the limit ends the run.',[(-2150,0),(-1210,0),(-600,0),(0,0),(600,0),(1200,0),(2210,0)],False,1,6,3)
street('Last Light','orbit','Last place drops out at each lap.',[(-110,-400),(400,-400),(400,200),(-400,200),(-400,-400)],True,4,7,3)
def ocean(title,car,points,closed=False,mode=0):
    event(title,5,car,'Take the buoys in order across Aurora Strait.',gates=[[x,y,0,39 if car=='mist' else 54] for x,y in points],closed=closed,mode=mode)
event('Cloudline',4,'shrike','Thread the high rings from west to east.',gates=[[-2740,-800,140,104],[-1700,-760,175,124],[-600,-610,229,124],[480,-285,231,124],[1640,0,158,125],[2980,230,113,125]])
event('Mountain Air',4,'corvus','Climb over Mirador, then descend into the basin.',gates=[[-2390,850,105,86],[-1610,940,133,86],[-980,1200,207,91],[-140,1300,324,98],[640,1200,285,94],[1530,800,150,94],[2240,520,79,80]])
event('Rotor Rush',4,'halo','Use Q and E to manage height above the rooftops.',gates=[[-1410,-650,88,64],[-950,-570,134,70],[-380,-480,202,67],[0,-295,219,66],[400,-80,169,66],[920,50,98,67]])
event('Wings Out',4,'corvus','Leave the runway and climb above the city.',gates=[[-2320,0,4.08,30],[-1830,0,57,76],[-1250,0,112,81],[-615,0,211,97],[165,0,237,103],[1090,0,162,91],[2360,0,72,89]])
ocean('Blue Ribbon','surge',[(-2200,-1410),(-1510,-1440),(-1000,-1720),(-440,-1810),(40,-1610),(610,-1380),(1320,-1290),(2010,-1370)])
ocean('Buoy Club','mist',[(-850,-1400),(-550,-1400),(-285,-1660),(-470,-1940),(-960,-1920),(-1190,-1730),(-1070,-1500)],True)
ocean('East Channel','surge',[(3320,-1760),(3460,-1060),(3480,-151),(3300,520),(3280,1310),(3620,2210)])
event('Below Zero',5,'trench','Submerge with Q and surface with E.',gates=[[-1600,-1920,-5,42],[-1060,-1920,-22,42],[-480,-2020,-34,42],[180,-2130,-27,42],[980,-2020,-8,40]])
for title,car,road,desc in [('Mirador Ascent','rift',29,'Climb the winding mountain pass.'),('Pine Needle','thorn',30,'Thread a dirt bike through the western forest.'),('Dust Devils','nomad',31,'Two laps of the eastern badlands.')]:
    event(title,6,car,desc,road=road,closed=road!=29,laps=1 if road==29 else 2)
event('Cone Drill',7,'orbit','Alternate the cones in the test centre.',mode=1,gates=[[1048,140,4.04,7]]+[[1100+i*43,140+(4 if i%2==0 else -4),4.04,5] for i in range(17)]+[[1850,140,4.04,7]])
event('Skid School',7,'oni','Hold a slide between the marked rings.',mode=2,closed=True,laps=2,gates=[[round(1290+84*math.cos(i*math.pi/8),2),round(340+84*math.sin(i*math.pi/8),2),4.04,14] for i in range(16)])
event('Terminal Velocity',7,'flux','Push for a new top speed.',mode=8,gates=[[-2320,-800,4,15],[-800,-800,4,15],[800,-800,4,15],[2290,-800,4,15]])
# The breakaway series is authored with the same parts available to players.
stunt('Cross Traffic','apex','Read the moving blocks, then cut back to the open lane.',part('Sweeper',196),part('Slalom',245),'Gantry',part('Sweeper',231,91),'Boost','Loop')
stunt('Slipstream Alley','flux','A sweep, a windmill, then a high velocity tunnel.','Tunnel','Windmill','Boost','Spinner','Gantry','Sweeper','Wall')
stunt('Domino Effect','rift','The road drops away behind you. Keep moving.','Drop','Gantry','Drop','Climb','Boost','Jump','Drop')
stunt('Crosswind','comet','Time three giant rotating arms over open water.',part('Windmill',208),part('Windmill',178,70),part('Windmill',212,135),'Boost','Jump',origin=(-920,-1650,126))
stunt('Swerve School','spark','Use the whole road to dodge the blocks.',part('Slalom',200),turn(49),part('Slalom',173),'Boost','Tunnel','Sweeper')
stunt('Reactor Core','rail','Magnetic roll, opposing rotors, and one last loop.','Boost','Roll','Spinner','Tunnel',part('Spinner',224,134),'Loop')
stunt('Tidal Surge','arrow','Run along the sea cliff as the bridge falls away.','Boost','Wall','Drop',rise(-18),'Tube','Jump','Windmill',origin=(-2250,-1580,166))
stunt('Century Spiral','apex','Three stacked turns above the runway.',part('Helix',2450,1080,55),'Gantry','Boost','Tube',rise(-25,515),'Roll',origin=(-1450,40,318))
stunt('Momentum','talon','Stay on the beam and thread the wall of light.',part('Beam',209,width=12),'Gantry','Tube','Wall','Straight',part('Beam',202,width=11),'Drop')
stunt('Icebreaker','bunker','A heavyweight charge through the tunnels.','Tunnel','Gantry','Boost','Loop','Barrier','Drop','Pipe',width=30)
stunt('Sunburn','feather','A wildlife sprint over the eastern basin.',part('Spline',450,65,24),turn(-91,475,38),'Boost','Jump','Gantry','Roll',origin=(1050,1430,330))
stunt('Night Drive','oni','Banked S curves at roof height.',turn(68,319),turn(-146,550),turn(80,303),'Tube','Gantry','Drop',origin=(-1110,-200,224))
stunt('Loose Cannon','nova','Long collapse run with a blind landing.',rise(29,331),'Drop','Boost',part('Jump',246),rise(-15,535),'Spinner')
stunt('Apex Predator','flux','Keep the boost alive through a high speed helix.','Boost','Loop',part('Helix',1730,370,52),'Gantry','Roll','Boost','Jump')
stunt('Underpass','dart','A chain of short tunnels under the cloud layer.','Tunnel',turn(69),'Tunnel',turn(-125,495),'Tunnel','Boost','Jump','Straight','Drop')
stunt('Last Ledge','coyote','Parachute-equipped dragster on the falling highway.','Boost','Drop','Drop','Gantry','Boost','Jump',part('Straight',390),'Slow')
stunt('Bank Switch','volt','Alternating turns and twisting banks above the harbour.',part('Spline',486,80,25),'Wall',part('Spline',391,-63,14),rise(-21),'Windmill','Boost','Pipe')
stunt('Grand Finale','apex','Fly the length of the island in a signature stunt marathon.','Boost','Loop','Tube','Roll','Wall','Drop','Tunnel','Boost','Jump',turn(165,730,51),'Gantry','Sweeper','Loop',rise(19),'Wall','Boost','Roll','Pipe','Drop','Jump',origin=(-2370,-550,295))
# Downtown, coast and mixed-class festival events.
for imported in json.loads((Path(__file__).with_name('CoastRoutes.json')).read_text(encoding='utf8')):
    craft={'Small Hours':'dartfish','Ocean Relay':'arrowhead','Westward':'orca','Southern Gyre':'pincer','Siren Passage':'breaker'}
    imported['vehicle']=craft.get(imported['title'],imported['vehicle'])
    events.append(imported)
event('Above the City',0,'coyote','Take the elevated coastal road. Deploy the chute after the line.',road=41,mode=3)
event('Vector Cup',0,'spark','A quick three-lap kart cup at the proving ground.',road=44,closed=True,laps=3)
street('Shift Change','pulse','Bring the ambulance through five wide junctions.',[(-520,600),(400,600),(400,200),(0,200),(0,-600),(600,-600),(600,0),(1400,0)],False,1)
street('Stay Gold','lumina','A cafe racer through the tight downtown grid.',[(420,200),(800,200),(800,600),(200,600),(200,400),(400,400),(400,200)])
street('Rose Line','rivet','Street racing trucks on wide turns and long straights.',[(-720,-600),(800,-600),(800,600),(-800,600),(-800,-600)],True,2)
street('The Long Lunch','gelato','An ice cream truck shootout through the shopping district.',[(110,-400),(600,-400),(600,-200),(0,-200),(0,-400)],True,1)
street('Waterfront Classic','nova','A seafront lap through the arts district.',[(-680,-600),(600,-600),(600,400),(-200,400),(-200,0),(-800,0),(-800,-600)],True,3)
street('Downhill Delivery','parcel','Deliver on two wheels without cutting across the park.',[(700,600),(0,600),(0,200),(-400,200),(-400,0),(-200,0),(-200,-400)],False,1)
street('Interstate','continental','Heavy tractor units on the southern expressway.',[(-800,1050),(-800,1600),(-800,1800),(0,1800),(800,1800),(800,1050),(800,600)],False,1)
street('Bike Messenger','sprint','A short, technical bicycle challenge around the garden quarter.',[(0,345),(0,600),(400,600),(400,400),(200,400),(200,200),(0,200)],True,1)

# Transforms mix water, road and air, with gate sizes matched to approach speed.
event('Slip Below',2,'mist','Race a jet ski, dive in a research sub, then break the surface.',gates=[
    [-2300,-1570,0,39],[-1990,-1640,0,41],[-1580,-1800,0,33,'fathom'],[-1280,-1930,-15,35],[-860,-2000,-22,36,'sonar'],[-570,-2030,-9,37,'surge'],[70,-2060,0,48],[590,-1970,0,51]])
event('Coast Guard',2,'orca','Launch a helicopter from the patrol boat and land as a jet ski.',gates=[
    [3310,1280,0,46],[3400,660,0,46],[3530,130,0,51,'halo'],[3480,-250,90,76],[3210,-750,119,84],[2790,-1520,27,91,'mist'],[2380,-1650,0,51],[1870,-1540,0,56]])
event('Falling Star',2,'corvus','A high altitude plane change followed by a hydroplane landing.',gates=[
    [-3440,-1930,174,94],[-2740,-1730,215,99],[-1870,-1350,252,116,'shrike'],[-740,-1220,222,141],[410,-1330,126,139],[1710,-1570,31,121,'arrowhead'],[2290,-1610,0,85],[2980,-1590,0,71]])
event('Triathlon',2,'sprint','Bicycle to superbike to jet, then a boat dash for the line.',gates=[
    [1940,-800,4,16],[1710,-800,4,17,'talon'],[1100,-800,4,18],[440,-800,4,19,'pylon'],[-300,-1070,142,126],[-1270,-1400,175,138],[-2160,-1580,56,138,'skiff'],[-2580,-1650,0,49],[-2900,-1780,0,54]])
stunt('Freight Elevator','swift','A van enters the tunnel. A loaded dump truck leaves it.','Tunnel',swap('atlas'),'Drop',swap('rail'),'Loop',swap('hammer'),'Gantry','Pipe',group=2,width=28)
stunt('Tiny Giants','tiptoe','Tiny bikes, giant tyres and a whole lot of air.',swap('behemoth'),'Boost','Jump',swap('spark'),'Tube',swap('ranch'),'Roll',swap('apex'),'Loop',group=2)
stunt('Emergency Landing','marshal','A sprint for the emergency services.',swap('pulse'),'Tunnel',swap('engine'),'Sweeper',swap('signal'),'Gantry',swap('marshal'),'Drop',group=2,width=28)
street('Assembly Line','barley','Trade a tractor for a forklift, then work up to a race truck.',[(1040,0),(1190,0,'jack'),(1390,0,'rivet'),(1830,0,'rail'),(2260,0)],False,1,group=2)

# Multiplayer-focused race formats, also playable with a local grid.
street('Reverse Rush','rivet','Meet the return lane head on.',[(-1900,-600),(-800,-600),(0,-600),(800,-600),(1750,-600),(600,-600),(-800,-600),(-1820,-600)],False,1,4,3)
street('Double Shift','gelato','Boxy vans and a pair of turnarounds.',[(1120,0),(1660,0),(2110,0),(1650,0),(1240,0),(1850,0)],False,1,4,3)
street('Redline Lottery','talon','The next gate could give you a truck.',[(-680,-400),(200,-400,'?'),(600,-400),(600,200,'?'),(0,200,'?'),(-800,200),(-800,-400,'?')],True,2,5,3)
street('Lime Team','volt','Teammates share their finishing points.',[(60,400),(800,400),(800,-400),(0,-400),(0,400)],True,2,10,3)
street('Cold Pursuit','oni','Break away from the interceptors before the finish.',[(-1980,0),(-1600,0),(-1015,0),(-860,0),(-400,0),(-400,600),(200,600),(800,600),(800,0),(1410,0),(2160,0)],False,1,11,3)
street('Heavy Metal','behemoth','Monster trucks and karts share one narrow run.',[(1170,0),(1710,0),(2250,0),(1760,0),(1060,0)],False,1,12,3)
street('Static Shock','vault','Armoured vans trade pulses across the city.',[(-400,100),(-400,600),(400,600),(400,-400),(-400,-400)],True,2,9,3)
stunt('Last Chance','flux','Keep above the minimum through the booster run.','Boost','Tunnel','Pipe','Gantry','Loop','Boost','Wall',group=3,mode=6)
stunt('Aftershock','apex','Boost, defend and survive a weapon-enabled sprint.','Boost','Tube','Roll','Windmill','Gantry','Jump',group=3,mode=9)
# Short precision trials and solo personal bests.
event('Stopwatch Club',7,'arrow','One flying start circuit against the clock.',road=33,closed=True,mode=1)
event('No Margin',7,'lance','A drag bike and the full length of Cobalt Flyover.',road=41,mode=8)
event('Balancing Act',7,'crest','Stay in the centre channel to the end of the pipe.',road=45,mode=1)
event('Arrow Avenue',7,'volt','Beat the clock on the proving ground handling course.',road=44,closed=True,mode=1)
event('Spin Cycle',7,'nova','Connect the marked corners in a controlled drift.',gates=[
    [1130,265,4.06,10],[1210,265,4.06,10],[1330,280,4.06,12],[1390,345,4.06,12],[1330,403,4.06,10],[1220,367,4.06,12],[1160,403,4.06,11],[1100,376,4.06,12]],closed=True,laps=2,mode=2)
event('Freight Slalom',7,'atlas','A narrow weaving test for the big rigs.',gates=[[1090+75*i,280+(-1)**i*14,4.08,11] for i in range(7)],mode=1)
stunt('Needlepoint','talon','Run the thin orange rail above town.',part('Beam',330,width=6),turn(62),part('Beam',220,width=7),group=7,mode=1)
stunt('Roundabout','mistral','Keep a scooter upright through the sweeping arms.','Boost','Spinner','Pipe','Spinner',group=7,mode=1)
stunt('Torque Test','barley','A farmers climb with a change of gradient.',rise(26,165),rise(31,155),'Gantry',rise(-16),'Sweeper',group=7,mode=1)
stunt('Perfect Drop','nomad','Take the first jump square to line up the second.','Boost','Jump','Straight','Jump','Gantry',part('Beam',115,width=8),group=7,mode=1)
stunt('Zero Hour','rail','A solo magnetic gauntlet.',part('Roll',319),'Wall','Gantry',part('Roll',300),'Loop',group=7,mode=1)
stunt('Rimshot','spark','Land the kart on the narrow causeway.','Boost','Jump',part('Beam',135,width=7),'Tube',part('Beam',152,width=6),group=7,mode=1)
stunt('Counterweight','metro','A transit bus through staggered roadblocks.',part('Slalom',410),'Straight','Sweeper',part('Barrier',235,53),group=7,mode=1,width=28)
stunt('Wormhole','rift','Attack both sides of the tunnel.',part('Spline',595,50,18),'Tunnel',turn(-112,535),'Tunnel','Loop',group=7,mode=1)
stunt('Acrobat','tiptoe','Mini bike, full sized loop.',part('Boost',62),'Loop','Pipe','Gantry',group=7,mode=1)
stunt('Fast Forward','coyote','Build speed across an extreme descent.',rise(-41,810),'Boost',part('Straight',470),origin=(-2270,-750,505),group=7,mode=8)
stunt('No Brakes','rivet','A sprint with a spiral descent and collapsing road.',part('Helix',1050,-350,-40),rise(-26),'Drop','Gantry',group=7,mode=1)
event('Island Hopper',4,'gull','Skim the water between the coastal islands.',gates=[
    [-3010,-1770,55,67],[-2320,-1880,76,78],[-1770,-2120,95,73],[-1090,-2280,77,79],[-450,-2270,61,69],[80,-2020,43,63],[640,-1670,84,73],[1330,-1520,49,66]])
event('Heavy Lift',4,'lifter','Climb above the runway and drop down to Eastport.',gates=[
    [-1790,-330,100,92],[-1010,-450,163,89],[-410,-535,242,87],[240,-610,247,89],[1020,-580,205,83],[1710,-430,136,77],[2250,-130,85,80],[2750,0,49,82]])
event('Jet Stream',4,'vector','Sustained afterburner run south of the island.',gates=[
    [-5350,2260,242,163],[-3780,2350,281,177],[-1810,2450,171,177],[-80,2400,97,160],[1910,2100,202,191],[3770,1560,316,190],[5480,950,195,172]])
event('Stairway',4,'swiftwing','A biplane climb over the mountain spine.',gates=[
    [-740,-2520,100,65],[-660,-1800,143,75],[-592,-1060,187,87],[-420,-190,235,89],[-134,630,261,99],[157,1210,309,97],[495,1870,202,91],[670,2600,98,81]])
event('Freight Route',4,'colossus','Guide a cargo plane through the wide golden corridor.',gates=[
    [3950,-1310,307,150],[2770,-1350,297,162],[1490,-1160,269,156],[130,-1050,194,143],[-1100,-1070,164,128],[-2550,-1230,130,139],[-3520,-1660,111,123]])
event('Ace of Spades',4,'airfoil','Sweep across the city and descend past the wind farm.',gates=[
    [-2320,-600,80,84],[-1410,-540,141,97],[-610,-230,227,104],[136,105,234,99],[760,760,217,108],[1320,1510,160,110],[2050,2050,75,87],[2890,2390,62,89]])
event('Cedar Headwall',6,'thorn','Pick a line through the pines and carry speed over the crest.',road=49)
event('Kestrel Crossing',6,'rift','A six kilometre rally stage across the high trestle.',road=50)
event('Gale Caldera',6,'nomad','Hold the outside bank around the volcanic rim.',road=51,closed=True,laps=2)
event('Sunstone Classic',6,'ranch','Tuck into the berms of the desert island circuit.',road=52,closed=True,laps=2)
event('Baywater Dash',6,'mantis','Three laps on the sand. Brake early for the coastal switchback.',road=53,closed=True,laps=3)
# Launch pads encode horizontal speed and vertical impulse in metres per second.
event('Eightfold',2,'apex','Eight machines. Launch a powerboat off the beltway, glide down and finish on monster tyres.',gates=[
    [-2310,-800,4.06,19],[-2010,-800,4.06,18],[-1790,-800,4.06,21,'shrike'],
    [-1260,-800,127,110],[-640,-800,105,95],[-70,-800,32,61,'talon'],
    [254,-800,4.06,19],[690,-800,4.06,20],[1000,-800,4.06,21,'surge',[76,36]],
    [1460,-1280,0,64],[1810,-1600,0,67],[2210,-1750,0,58,'halo'],
    [2440,-1440,84,74],[2470,-1020,103,74],[2350,-690,56,68],[2110,-600,26,47,'arrow'],
    [1830,-600,4.05,17],[1470,-600,4.05,19,'',[62,42]],[1210,-600,89,40,'canopy'],
    [1080,-600,47,34],[995,-600,15,29,'behemoth'],[790,-600,4.06,23],[400,-600,4.06,21],[20,-600,4.06,19]])
event('Pressure Drop',2,'pylon','Dive off the north coast, switch submarines below the waves, then escape in a jet ski.',gates=[
    [-2980,-1540,125,89],[-2520,-1760,194,103],[-1880,-1910,120,114],[-1250,-1980,49,105,'fathom'],
    [-910,-2070,-13,33],[-710,-2050,-24,22,'sonar'],[-440,-1970,-34,22],[-240,-1880,-21,25],
    [15,-1810,-10,21,'mist'],[390,-1650,0,49],[770,-1520,0,47],[1140,-1490,0,38]])
event('Stack Rush',1,'apex','Leap the gaps between container stacks on the Eastport skyway.',gates=json.loads(Path(__file__).with_name('StackGates.json').read_text()),closed=True,laps=2)
event('Embankment Speedway',0,'wildfire','Slipstream the pack at full throttle through two steep banked turns.',road=58,closed=True,laps=3)
event('Mistral Trial',0,'rift','Thread both hangars before braking for a tight airfield chicane.',road=59,closed=True,laps=2)
def arena(name,mode,car,desc,x,y,z):
    event(name,3,car,desc,mode=mode,gates=[[x,y,z,18],[x+100,y,z,18]])
arena('Last Deck',13,'ranch','Push rivals over the edge. The platform shrinks as you fight.',-460,-1750,320)
arena('Crown Chase',14,'rift','Hold the centre of a moving zone. Push rivals away from the beacon.',2820,1040,310)
arena('Striker Stadium',15,'volt','Two teams, one giant ball. Shoot for the opposite goal.',1250,-1010,280)
arena('The Crusher',16,'rivet','Strike with the front bumper. Be the last vehicle still running.',-1130,520,335)
event('Sunken Arcade',5,'trench','Dive through the stone arches past a wreck and bioluminescent coral.',closed=True,laps=1,gates=[[-2630, 2700, -9, 29], [-2400, 2690, -15, 30], [-2160, 2700, -25, 29], [-1940, 2800, -34, 29], [-1790, 3020, -33, 28], [-1750, 3250, -27, 31], [-1890, 3450, -17, 30], [-2130, 3530, -15, 29], [-2390, 3480, -22, 29], [-2590, 3320, -32, 28], [-2720, 3080, -35, 28], [-2710, 2890, -24, 30]])
# The arch corridor narrows at depth. Keep the visible hoop and trigger inside it.
for gate in events[-1]['gates']:
    gate[3]=min(gate[3],16)
event('Twin Span',0,'apex','Race from the Embankment oval across two open-water bridges to the central Mistral shelter.',gates=[[2476.0,2860.0,20.05,15.5],[2466.51,2764.89,22.17,15.5],[2424.36,2676.13,26.2,15.5],[2366.39,2600.31,30.49,15.5],[2300.66,2528.89,34.35,15.5],[2238.84,2457.5,36.08,15.5],[2174.5,2382.46,36.56,15.5],[2110.69,2307.83,36.11,15.5],[2046.57,2236.9,34.53,15.5],[2014.52,2198.4,32.93,15.5],[1989.29,2159.27,30.81,15.5],[1965.88,2116.17,27.91,15.5],[1949.25,2072.03,24.65,15.5],[1944.05,2026.51,21.26,15.5],[1950.6,1978.03,17.6,15.5],[1964.13,1932.97,13.9,15.5],[1984.53,1890.17,9.44,15.5],[2013.0,1853.87,5.32,15.5],[2050.98,1825.51,4.06,15.5],[2094.69,1807.98,4.05,15.5],[2140.76,1802.52,4.05,15.5],[2170,1800,4.05,15.5],[2320,1800,4,18],[2382.31,1792.98,4,18],[2441.49,1772.27,4,18],[2494.58,1738.91,4,18],[2538.91,1694.58,4,18],[2572.27,1641.49,4,18],[2592.98,1582.31,4,18],[2600.0,1520.0,4,18],[2600.0,1400.0,4.05,15.5],[2604.61,1353.7,4.05,15.5],[2617.04,1309.35,4.12,15.5],[2639.47,1267.64,4.51,15.5],[2669.91,1232.26,5.36,15.5],[2707.45,1204.35,6.56,15.5],[2750.0,1180.0,8.5,15.5],[2794.8,1159.73,11.62,15.5],[2838.15,1144.13,15.04,15.5],[2931.36,1113.42,21.23,15.5],[3023.23,1086.27,26.56,15.5],[3113.96,1059.81,30.77,15.5],[3208.1,1031.57,33.89,15.5],[3299.54,1004.14,35.99,15.5],[3391.56,976.53,36.97,15.5],[3483.43,948.97,36.5,15.5],[3577.18,920.85,34.62,15.5],[3667.64,893.71,31.89,15.5],[3762.41,865.21,28.18,15.5],[3857.53,836.46,23.01,15.5],[3951.44,808.28,17.56,15.5],[4044.89,782.81,12.21,15.5],[4144.0,780.0,9.69,15.5],[4238.93,779.76,9.69,15.5],[4357,780,9.69,15.5]])
event('Cedar Lift',1,'apex','Reach 116 km/h on the striped bridge lane. Keep the throttle down as it rises.',tag='lift',gates=[
    [-2230,2031,4.1,9],[-1980,2031,8.8,7],[-1770,2031,13.45,7],[-1570,2031,14,7],[-905,2031,14,19],[-650,2031,14,16]])
street('The Jade Express','orbit','Beat the eastbound tram to Neon Park. Take the harbour detour and return under the tracks within 96 seconds.',
    [(-700,200),(-400,200),(-400,0),(-400,-400),(0,-400),(400,-400),(400,0),(400,200),(500,200)],False,1,17,7)
street('Coral Connector','talon','Beat the westbound train to Civic on two wheels. The 86 second schedule includes two station stops.',
    [(700,200),(600,200),(600,400),(200,400),(200,0),(0,0),(-200,0),(-200,200),(-300,200)],False,1,17,7)
def relay(name,vehicle,desc,legs):
    gates=[]
    for i,leg in enumerate(legs):
        for j,(x,y) in enumerate(leg):
            gate=[x,y,4.055,15.5]
            if i and not j:gate+=['baton']
            gates.append(gate)
    event(name,3,vehicle,desc,gates=gates,mode=18)
relay('Runway Relay','apex','A four kilometre sprint. Pass the baton seven times. Hold the arrows on your side to launch your teammate.',[
    [(-1950,0)], [(-1450,0)], [(-950,0)], [(-450,0)], [(50,0)], [(550,0)], [(1050,0)], [(1550,0),(2050,0)]])
relay('Switchboard','savant','Thread the downtown blocks. Line up for each exchange on the straight.',[
    [(-770,-400),(-400,-400)], [(-400,-90),(-400,200)], [(-55,200),(200,200)], [(200,-120),(200,-600)],
    [(594,-600),(800,-600)], [(800,-205),(800,0)], [(475,0),(0,0)], [(0,-240),(0,-400),(-300,-400)]])
relay('Full Circuit','volt','Eight legs connect the coast and the southern avenues. A clean pass gives a faster rolling start.',[
    [(-1820,-600),(-800,-600)], [(-190,-600),(400,-600)], [(670,-600),(800,-600)], [(800,-280),(800,0)],
    [(320,0),(-200,0)], [(-200,280),(-200,600)], [(-530,600),(-800,600)], [(-800,150),(-800,-400),(-800,-600),(-1100,-600)]])
def pursuit(name,vehicle,tag,description,points):
    event(name,3,vehicle,description,mode=19,tag=tag,gates=[[x,y,4.055,17] for x,y in points])
pursuit('Lights Out','saber','hunt','Run down the courier. Stay within 19 m and tap F to pulse the runner ahead.',
    [(-2130,0),(-1180,0),(-600,0),(0,0),(400,0),(400,400),(800,400),(800,-200),(800,-600),(1350,-600),(2050,-600)])
pursuit('Blue Shift','volt','escape','Take the coast road, evade the interceptors and escape. Tap F to jam their capture signal.',
    [(1930,-600),(1020,-600),(600,-600),(200,-600),(200,-200),(-400,-200),(-600,-200),(-600,200),(-800,200),(-800,0),(-1600,0)])
event('Sandstorm Patrol',3,'tempest','Chase a buggy through the Kestrel crossing. Use F for a pulse and box it in.',road=50,mode=19,tag='rural')
event('Coastwatch',3,'orca','Keep your patrol boat on the tail of a jet sprint boat. Use F when lined up behind it.',mode=19,tag='marine',
    gates=[[-1150,-1470,0,48],[-720,-1510,0,54],[-320,-1650,0,57],[60,-1780,0,57],[450,-1830,0,58],[960,-1790,0,62],[1300,-1680,0,50],[1650,-1630,0,61],[1930,-1830,0,64]])
event('Roofline Grand Prix',1,'apex','Two laps on a banked deck above downtown. Follow the mint lane at the split.',road=63,closed=True,laps=2)
event('Copper Gap',1,'volt','Stay in the copper lane and jump the rooftop gap. Settle before the left bend.',road=65,closed=True,laps=2)
event('Upward Mobility',7,'orbit','A solo climb from street level to the rooftop ring. Keep a tight line into the merge.',road=64,mode=1)
# Paired sprints. Each competitor runs the course specific to their machine.
def showdown(name,land,other,description,route,sky,group=3):
    if isinstance(route,int):
        base=dict(road=route)
    elif group==5:
        base=dict(gates=[[x,y,0,48] for x,y in route])
    else:
        base=dict(gates=[[x,y,4.055,17] for x,y in route])
    event(name,group,land,description,**base,mode=20,challenger=other,chase=sky)
showdown('Fly Past','orbit','kestrel','Switch between the airport straight and a low pass over the infield.',
    [(-2080,0),(-1650,0),(-1180,0),(-600,0),(0,0),(400,0),(800,0),(1220,0),(1590,0),(2040,0)],
    [[-1360,0,68,36],[-1090,34,86,44],[-870,40,130,51],[-435,35,170,55],[0,0,192,51],[390,-22,168,53],[790,-16,140,46],[1240,22,118,43],[1660,15,82,38],[2040,0,44,34]])
showdown('Over the Top','volt','halo','Run the city switchbacks or bank a helicopter through the skyline.',
    [(-1850,-600),(-800,-600),(-400,-600),(-400,-200),(0,-200),(400,-200),(400,-600),(800,-600),(1450,-600),(1880,-600)],
    [[-1850,-600,57,55],[-1380,-775,97,58],[-840,-965,141,63],[-450,-367,201,87],[-150,64,221,79],[250,238,219,87],[665,-166,180,74],[1070,-543,114,65],[1460,-657,92,51],[1880,-600,55,53]])
showdown('Shore Leave','arrowhead','puffin','A racing boat against a seaplane above the north shore.',
    [(-1140,-1450),(-810,-1350),(-400,-1360),(-20,-1540),(370,-1780),(720,-1840),(1050,-1700),(1475,-1650),(1910,-1850)],
    [[-975,-1450,60,54],[-660,-1640,85,57],[-160,-1760,89,62],[330,-1660,57,54],[880,-1500,98,57],[1440,-1690,137,64],[1910,-1850,70,54]],5)
def tidal_elevation(x):
    def smooth(a,b):
        u=max(0,min(1,(x-a)/(b-a)))
        return u*u*(3-2*u)
    return round(12+14*smooth(-3470,-2890)+7*smooth(-1360,-850)+9*smooth(-240,560)-16*smooth(890,1950),3)
def rebound(name,first,desc,y,legs):
    gates=[]
    for x,*change in legs:
        height=tidal_elevation(x) if y==-2401 else 4.055
        gates.append([x,y,height,17,*change])
    event(name,3,first,desc,gates=gates,mode=4,tag='rebound')
rebound('Return Ticket','sextant','Hit the violet gates at speed to reverse direction. Six wheels, two wheels, four wheels.',0,
    [(-2120,),(-1625,),(-1095,'talon'),(-1580,),(-2160,'ravenna'),(-1315,),(-995,)])
rebound('Tall Order','temper','Trade your drift kart for a monster truck, then a delivery van and a racing kart.',0,
    [(1090,),(1500,),(2220,'behemoth'),(1790,),(1190,'gelato'),(1720,),(2250,'spark'),(1730,),(1055,)])
rebound('Change Machine','nova','A new machine every crossing. Dodge your rivals through the Sable tunnel.',-2401,
    [(1790,),(2330,),(3130,'?'),(2480,),(1860,'?'),(2760,),(3690,'?'),(3000,),(2190,'?'),(2950,),(3950,)])
event('North Sound Unlimited',7,'igniter','An uninterrupted 7.85 km across open water. Find the highest speed you can hold.',road=66,mode=8)
event('Sable Express',0,'circuit','A standing start across the sound with a flat-out tunnel finish.',road=66)
showdown('Supersonic','flux','tundra','Stay flat over the sea bridge or take a jet through a string of coastal arcs.',66,
    [[-3814,-2401,160,93],[-3070,-3040,265,114],[-1600,-3520,340,132],[-240,-3020,251,107],[1050,-1540,185,112],[2450,-1310,305,107],[3430,-1850,172,96],[4040,-2401,126,85]])
# Track props are local to their parent piece and follow its banking and pitch.
def obj(kind,at=.5,side=0,color='Aqua',**args):
    return dict(type=kind,at=at,side=side,color=color,**args)
def deck(*items,length=225,width=24,kind='Straight',angle=0,bank=0,car=None):
    return part(kind,length,angle,bank,width,car)|dict(objects=list(items))
def marquees(color):
    return [obj('Arch',.08,color=color),obj('Flags',.26,-12.8,color),obj('Flags',.26,12.8,color),obj('Beacon',.76,-12.5,color),obj('Beacon',.76,12.5,color)]
stunt('Night Market','brio','Follow the lit arches. Duck through the swinging loads and dodge the freight.',
    deck(*marquees('Cherry'),obj('Refill',.51,0,'Gold',scale=1.7)),
    deck(obj('Crate',.3,4.2,'Gold'),obj('Crate',.31,7.1,'Gold'),obj('Crate',.78,-4.9,'Gold')),
    deck(obj('Arrow',.48,-12.4,'Lime'),kind='Curve',angle=67,bank=28,length=295),
    deck(obj('Beacon',.27,12.6,'Purple'),obj('Pendulum',.65,0,'Cherry',rate=1.1),length=235),
    deck(*marquees('Ice'),obj('Boost',.54,-2.4,'Aqua',scale=1.25)),
    'Tube',deck(obj('Rotor',.39,0,'Ember',scale=.81,rate=.74),obj('Repair',.87,3,'Lime',scale=1.2),length=305),width=24)
stunt('Spring Tide','orbit','Land three short trampoline hops. Save the boost for the final tube.',
    *[deck(obj('Hoop',.84,0,tint),obj('Bounce',.25,0,tint,scale=2.42,rate=v),length=266) for tint,v in [('Gold',.73),('Cherry',.92),('Purple',1.1)]],
    'Tube',deck(*marquees('Lime')),mode=1,group=7,origin=(-1560,-1510,228))
stunt('Wind Tunnel','sextant','Read the floor arrows. Crosswinds push you towards the outer blocks.',
    deck(obj('Crosswind',.28,-2,'Ice',scale=2.9,rate=1.45),obj('Divider',.60,6,'Ember')),
    deck(obj('Crosswind',.31,2,'Ice',scale=2.9,rate=-1.35),obj('Divider',.66,-6,'Ember')),
    'Wall',deck(obj('Brake',.27,4,'Ember',scale=1.9),obj('Boost',.28,-4,'Aqua',scale=1.9),obj('Hoop',.76,0,'White')),
    turn(-82,316,36),deck(*marquees('Aqua')),'Pipe',width=24)
stunt('House Lights','crosstalk','A night slalom across the strait. Find the lit lanes before they swing shut.',
    *[deck(obj('Beacon',.42,sign*12.3,tint),obj('Beacon',.42,-sign*12.3,tint),obj('Pendulum',.53,sign*2,tint,rate=rate,phase=phase),obj('Arch',.88,color=tint),length=203)
       for sign,tint,rate,phase in [(1,'Purple',.57,45),(-1,'Ice',.81,-60),(1,'Aqua',1,0),(-1,'Gold',1.24,90)]],
    mode=1,group=7,origin=(-1680,-1840,224),width=24)
event('Frostline Pass',6,'tempest','Climb from the sea bridge to a snowy summit. Watch your speed on the exposed bends.',road=71)
event('Powder Loop',6,'bracken','Take a snowmobile through the timber and drift out onto the lake.',road=72,closed=True,laps=2)
event('Cold Front',7,'rift','Link long slides on the ice oval. Keep some steering in reserve for the exit.',road=73,mode=2,closed=True,laps=2)
def quarter(r=152,hand=1,bank=25,width=25):
    k=round(r*.55228475,3)
    shape=part('Bezier',round(math.pi*r*.5,3),bank=hand*bank,width=width)
    shape['handles']=[[k,0,0],[r,round(hand*(r-k),3),0],[r,r*hand,0]]
    return shape
def crest(length,height,hand=1):
    return part('Bezier',length*1.1,bank=hand*19,width=25)|dict(handles=[[length*.35,0,0],[length*.61,hand*65,height],[length,hand*65,height]])
def circuit(name,vehicle,desc,parts,origin,laps=2):
    event(name,1,vehicle,desc,origin=origin,parts=parts,closed=True,laps=laps,version=2)
circuit('Lantern Club','sextant','A banked oval above the marina. Chase the lane lit by teal arches.',
    [deck(*marquees('Aqua'),length=340,width=25),quarter(),quarter(),
     deck(*marquees('Cherry'),obj('Boost',.51,0,'Gold',scale=1.4),length=340,width=25),quarter(),quarter()],[-1120,-1520,147],3)
circuit('Silk Road','crosstalk','Sweep over the crests and dive into the banked hairpins.',
    [deck(*marquees('Gold'),length=245,width=25),crest(380,35),crest(355,-35,-1),quarter(140),quarter(140),
     deck(*marquees('Purple'),length=245,width=25),crest(380,-32),crest(355,32,-1),quarter(140),quarter(140)],[650,450,310],2)
def plunge(length,angle,bank,color='Ice',width=28):
    return deck(*[obj('Arch',p,color=color if i%2 else 'White') for i,p in enumerate((.035,.17,.23,.29,.5,.67,.83,.94))],
                length=length,width=width,kind='Plunge',angle=angle,bank=bank)
def canyon(length,color,width=28):
    return deck(obj('Flags',.19,-width*.5-.5,color),obj('Flags',.19,width*.5+.5,color),
                obj('Hoop',.39,color=color,scale=1.42),obj('Arch',.84,color=color),
                length=length,kind='Jump',width=width)
stunt('Freefall Express','flux','Descend 2,137 metres from the cloud deck and fly over a 250 m gap. Keep straight at the lip.',
    'Boost',plunge(2750,70,0),'Boost',canyon(954,'Gold'),deck(*marquees('Cherry'),length=290,width=28),
    width=28,origin=(-2170,-1570,2355))
stunt('Falling Stars','firefly','Two dives. Two enormous jumps. Hit the rocket before the second launch.',
    plunge(1190,66,12,'Gold'),'Boost',canyon(650,'Ember'),'Straight',plunge(1190,66,-18,'Cherry'),
    'Boost',canyon(800,'Purple'),width=28,origin=(-1780,-130,2080))
stunt('Deep End','swerve','Hold the magnetic line as the ramp tilts through seventy-eight degrees. Finish on a loop.',
    plunge(2480,78,42,'Lime'),'Straight','Boost',part('Loop',483,width=28),'Wall',
    width=28,origin=(-1760,430,2320))
stunt('Reentry','willet','Fold your wings for a dive over town. Change to a buggy, then a magnetic kart for the wall.',
    plunge(1860,58,8,'Purple'),swap('firefly'),'Boost',canyon(725,'Cherry'),swap('swerve'),'Boost','Roll','Wall',
    group=2,width=28,origin=(-2090,-860,1580))
stunt('Air Show','savant','Score the cleanest landings. Hold handbrake and roll over each gap, then release for the catch.',
    'Boost',canyon(342,'Aqua'),'Straight','Boost',canyon(501,'Purple'),'Straight','Boost',canyon(712,'Gold'),
    mode=21,group=7,width=28,origin=(-1560,-1230,335))
stunt('Velvet Rope','talon','Fly a superbike off three ramps. Try a backflip on the final launch.',
    'Boost',canyon(335,'Cherry'),'Straight',turn(-34,236,19),'Boost',canyon(428,'Aqua'),'Straight','Boost',canyon(590,'Ice'),
    mode=21,group=7,width=28,origin=(-1740,-230,285))
stunt('Showboat','arrow','Three machines, three jumps. Stack style points with clean rotations.',
    'Boost',canyon(487,'Lime'),swap('talon',226),'Boost',canyon(455,'Ice'),swap('firefly',208),'Boost',canyon(863,'Purple'),
    mode=21,group=2,width=28,origin=(-1320,-2070,248))
stunt('Skywriter','firefly','Ride a 1.3 km drop and launch across the bay. Bring it down on all four wheels.',
    plunge(1860,58,0,'Cherry'),'Boost',canyon(1152,'Ember'),deck(*marquees('Purple'),length=280,width=28),
    mode=21,group=7,width=28,origin=(-1920,-1680,1520))
# Short indoor routes through the plant and exhibition hall.
def flat(pairs,r=10.5):
    return [[x,y,4.13,r] for x,y in pairs]
def orbit(start,stop):
    return flat([(round(459+20*math.cos(math.radians(a)),3),round(-59+20*math.sin(math.radians(a)),3))
                 for a in range(start,stop+1,30)],6.6)
mill=flat([(-400,151),(-427,151),(-439,152),(-447,159),(-449,172),(-449,200),(-449,227),
           (-447,241),(-439,248),(-426,249),(-400,249)],8.9)
event('Graveyard Shift',7,'spark','A timed run between the old assembly sheds. Slow before you see the white roof.',
    gates=flat([(-400,-128),(-400,0),(-400,92),(-400,129)])+mill+flat([(-400,282),(-400,380),(-400,400),(-530,400)]),mode=1)
event('Orbit Hall',7,'temper','Run four laps around the planet. Slide the rear without touching the plinth.',
    gates=orbit(180,540),mode=2,closed=True,laps=4)
event('Spinning Top',7,'amp','Enter the exhibition hall northbound, loop the planet, then blast back onto Civic Street.',
    gates=flat([(100,0),(250,0),(397,0),(427,0),(447.6,0),(447.6,-23),(442,-43)],8.9)
            +orbit(180,720)+flat([(476,-43),(470.4,-24),(470.4,0),(501,0),(600,0),(770,0)],8.9),mode=1)
event('Factory Seconds',0,'dart','Duck through West Mill and back onto the tram boulevard. The second entrance is tighter than it looks.',
    gates=flat([(-400,45),(-400,98),(-400,130)])+mill+flat([(-400,280),(-400,376),(-400,400),(-372,400),(-237,400),
          (-200,400),(-200,362),(-200,50),(-200,0),(-235,0),(-370,0),(-400,0)]),closed=True,laps=2)
event('Skis Out',6,'frazil','Thread the woods on one front ski. Lean gently on the frozen lake.',road=72,closed=True,laps=2)
event('Copperhead Run',6,'dervish','Open the throttle in the sandrail between the sandstone formations.',road=52)
event('Tail Whip',7,'kiln','Hold the slide switch and bring both rear axles around on the lake.',road=73,mode=2,closed=True,laps=2)
stunt('Double Decker','rampart','A monster bus on a rolling platform. Watch the roof when you go upside down.',
    'Boost',part('Loop',457,width=34),'Straight',part('Roll',608,width=34),'Straight',part('Jump',334,width=34),width=34)
event('Live Wire',0,'harmonic','Carry momentum through the last turns of the banked rooftop circuit.',road=63,closed=True,laps=3)
# Timed precision flying, one wing angle in degrees per gate including the grid.
event('Ribbon Dance',4,'panache','Match the lit wingtips. Hold Left or Right for the marked bank, release to level. Fly through the middle.',
    gates=[[-2140+470*i,-1350,198,55] for i in range(10)], mode=1,tag='airshow',
    bankTargets=[0,0,45,0,-45,45,90,0,-90,0])
event('Inside Out',4,'panache','Pass the gold marker over your canopy. Hold either roll key to turn upside down. The last four gates are close.',
    gates=[[x,-1675,level,46] for x,level in [(-2180,265),(-1740,260),(-1270,246),(-774,219),(-225,201),(204,190),(688,190),
           (1080,190),(1420,190),(1700,190),(1970,190),(2260,190),(2510,190)]],
    mode=1,tag='airshow',bankTargets=[0,-45,-90,180,90,0,180,0,90,45,-45,-90,0])
event('High Voltage',4,'swallowtail','Follow the expressway at jet speed. Hold the air brake through the double inversion.',
    gates=[[x,-2360,365,96] for x in [-4090,-3000,-2150,-1500,-860,-70,720,1370,2070,2750,3340,4090]],
    mode=1,tag='airshow',bankTargets=[0,0,45,90,0,-90,180,0,180,45,-45,0])
event('Skimming Stones',4,'gannet','Launch on floats and fly low over the Sound. Follow the coast to a finish just above the sea.',
    gates=[[-2089,-1490,.52,43],[-1460,-1490,72,67],[-552,-1660,116,85],[349,-1760,146,82],[1470,-1660,118,95],
    [2134,-1450,85,82],[2650,-1120,125,83],[3060,-714,90,88],[3410,31,11,77]])
event('Slip Road',0,'orbit','Climb out over the water on Tidal Link. Check your mirrors at the fork.',road=75)
event('Spiral Jetty',0,'talon','Rise a hundred metres above Sable Cay and carry speed down the long banked exit.',road=76)
event('Airside Descent',7,'nova','Time your run between the bridge and the airport. Let the car settle before you turn.',road=77,mode=1)
event('Tidal Marathon',0,'flux','A 13 km lap around the Sound. Use the bridge straights to draft and the junctions to pass.',road=78,closed=True,laps=2)
# Working airports, one-wheel delivery and an ice sailing regatta.
event('Cabin Pressure',0,'pinwheel','Open the rocket on the straight through six flight sheds. Pass on the outside of the lane lights.',
    gates=flat([(-2284,-370),(-2120,-370),(-1940,-370),(-1760,-370),(-1580,-370),(-1400,-370),(-1206,-370)],16.2),mode=3)
def taxi_loop(r=14.4):
    return flat([(-2005,-175),(-2005,-264),(-2005,-318),(-2002,-348),(-1991,-363),(-1973,-370),(-1871,-370),
                 (-1720,-370),(-1681,-368),(-1663,-358),(-1655,-341),(-1655,-286),(-1655,-198),(-1655,-142),(-1659,-115),
                 (-1673,-101),(-1698,-96),(-1850,-96),(-1950,-96),(-1986,-100),(-2000,-113),(-2005,-135)],r)
event('Red Eye',0,'orrery','Take the one-wheeler from apron to hangar and back. Two laps on one wheel.',
    gates=taxi_loop(13),closed=True,laps=2)
event('Baggage Claim',2,'spark','Make every pick-up. Kart to quad to gyro wheel and back on the apron.',
    gates=[p+[swap] if swap else p for i,p in enumerate(taxi_loop()) for swap in [{5:'ranch',11:'orrery',17:'spark'}.get(i)]],closed=True,laps=2)
event('Fresh Breeze',6,'linnet','Sail the ice yacht around the frozen lake. Use the handbrake to spill wind before the turns.',road=73,closed=True,laps=2)
event('Flying Colours',4,'panache','Race a formation over the city. Bank with the lights, fly inside the arrows. Smoke is optional.',
    gates=[[-2210+445*i,y,z,70] for i,(y,z) in enumerate([(-172,222),(-172,225),(-152,234),(-108,252),(-92,269),
      (-92,271),(-92,271),(-118,261),(-155,241),(-171,223),(-182,202)])],
    tag='airshow',bankTargets=[0,0,45,55,0,90,0,-45,-65,-35,0])
event('Scissor Wing',4,'swallowtail','Stay in formation through a series of knife-edge passes. The inverted gates carry the highest risk.',
    gates=[[3900-761*i,y,z,108] for i,(y,z) in enumerate([(235,369),(235,369),(170,381),(135,381),(145,386),(195,396),
          (238,408),(254,409),(235,409),(200,397),(200,388),(160,385)])],
    tag='airshow',bankTargets=[0,0,40,90,0,-50,-70,0,180,45,180,0])
event('Full Steam',5,'marguerite','Thread the old river steamer around a pair of hairpins. Swing the bow well before the turn.',
    closed=True, gates=[[x,y,0,33] for x,y in [(-1870,-1490),(-1630,-1490),(-1540,-1540),(-1510,-1620),(-1570,-1710),
             (-1670,-1745),(-1830,-1725),(-1940,-1750),(-2050,-1704),(-2094,-1610),(-2020,-1511)]])
event('Rooster Tail',5,'marlin','Rocket down the Sound. Aim between the channel markers and fly over the chop.',
    gates=[[x,y,0,54] for x,y in [(-2430,-2040),(-1880,-1950),(-1060,-1870),(-390,-1620),(130,-1500),
                 (670,-1580),(1300,-1980),(1810,-2070),(2180,-1880),(2370,-1420)]])
event('Colour Dive',5,'pearl','Slip down the reef wall. Use descent and ascent to follow the deep rings below the arch.',
    gates=[[-2720,2995,-23,13],[-2710,2890,-23,13],[-2632,2706,-14,13],[-2400,2690,-15,13],
           [-2160,2700,-25,13],[-1940,2800,-34,13],[-1800,3024,-27,13],[-1784,3239,-5,14]])
event('Wind Dancer',7,'oni','Stay close to the turbine. Hold the slide around Skybank for three laps.',closed=True,laps=3,mode=2,
    gates=[[round(-906-36.5*math.sin(i*math.pi/8),3),round(-948+36.5*math.cos(i*math.pi/8),3),4.138,12] for i in range(16)])
event('Prism Run',0,'iridium','Take the new bridge into Lumen Bay in an electric hypercar. Brake early before the entrance.',road=79)
event('Lumen Heights',0,'okapi','Climb above the cable and dive past the harbor. Trailing throttle will rotate the mid-engine hatch.',road=80,closed=True,laps=2)
event('Neon Harbor',0,'sorrel','Cut through the waterfront blocks in a compact turbo. Keep it spooled between corners.',road=81,closed=True,laps=3)
event('Last Gondola',7,'talon','Launch from the upper station. Beat the cable car down Cutwater in 46 seconds.',road=82,mode=17,tag='gondola')
event('Daybreak',4,'aster','Fire the burners and steer the balloon down to the harbor. Watch the cables and rooftops.',
    gates=[[4910,3010,250,49],[4710,2990,244,49],[4490,2950,219,49],[4250,2930,162,49],[4020,2890,128,49],[3777,2850,94,49]])
event('First Lift',4,'rook','Take the paramotor over the harbor and follow the coastline back to the bridge.',
    gates=[[4030,3640,165,52],[3875,3550,124,52],[3680,3380,112,52],[3580,3180,101,50],[3580,2930,90,45],
      [3690,2670,103,52],[3840,2490,123,55],[4100,2440,114,58],[4390,2430,158,52]])
event('Rescue Flight',4,'omen','Fly the helicopter across the strait to the hills. Leave room to flare over the final ridge.',
    gates=[[980,540,189,89],[1620,645,155,82],[2260,902,107,80],[2880,1350,113,75],[3490,2070,140,87],
          [3810,2670,156,80],[4370,2980,165,71],[4820,3240,215,70],[5050,3170,184,61]])
event('Crash Crew',0,'citadel','Fire tenders take the long route to the airfield. Use the full width of the final bend.',road=77)
event('Moto Patrol',7,'lark','Beat the dispatch clock around the highline. Look far ahead for the downhill right.',road=63,mode=1,closed=True,laps=1)
event('Long Load',0,'cardinal','A standing start with twelve metres of trailer behind you. Straighten before boosting.',tag='haul',mode=3,
    gates=[[x,0,4.05,17] for x in (1100,1270,1480,1790,2120)])
event('Dock Delivery',0,'continental','Haul a sealed container past the cranes. Give the trailer room at each corner.',tag='haul',road=32,closed=True)
event('Oversize',7,'hammer','Master the art of a late turn-in. Keep the rear axles off the inner kerbs.',tag='haul',mode=1,
    gates=[[x,y,4.05,19] for x,y in [(-170,0),(0,0),(400,0),(400,200),(800,200),(800,600),(400,600),(200,600),(200,200),(0,200),(-150,200)]])
event('Road to the Deep',2,'gulper','Run down the marina slip. Drive into the sea, then follow the rings down in the Pearl.',gates=[
    [3930,3248,14.05,14],[3800,3248,14.05,14],[3700,3248,7.61,14],[3620,3248,0,18,'marlin'],[3460,3250,0,36],
    [3400,3525,0,45],[3190,3750,0,43],[2860,3920,0,45,'pearl'],[2470,3995,-13,28],[2170,3975,-24,26],
    [1920,3900,-30,30],[1710,3770,-16,29],[1500,3610,-4,32]])
event('Wake Runner',5,'mudlark','Take the floating quad down the slipway and race around the harbour buoys.',
    gates=[[3920,3248,14.05,14],[3730,3248,11,14],[3620,3248,0,18],[3470,3240,0,31],[3390,3180,0,28],[3360,3090,0,28],
    [3390,2960,0,30],[3520,2920,0,30],[3590,2970,0,30],[3590,3100,0,26],[3520,3180,0,28],[3420,3200,0,29]])
event('Rocket Post',4,'ember','Skim above the observation decks in a personal jetpack. Ascend into the high rings with E.',
    gates=[[3924,3210,173,22],[4040,3215,201,28],[4180,3220,226,26],[4275,3180,221,22],[4340,3110,203,24],[4300,2990,184,21],
    [4210,2920,149,20],[4060,2900,118,23],[3960,2900,85,20]])
event('Top Deck',0,'panorama','Two-storey sightseeing buses race through the lights. Scrub speed before the final hairpin.',road=81,closed=True)
event('Paper Round',7,'portage','Ride the loaded cargo bike through a quick series of right-angle deliveries. Clip the kerbs at your peril.',
    mode=1,gates=[[x,y,4.05,10] for x,y in [(-376,-400),(-200,-400),(-200,-200),(0,-200),(0,0),(200,0),(200,200),(0,200),(-126,200)]])
event('Mud Current',6,'granite','Let the electric quad slide on turn-in. Feed in power as the trail opens up.',road=30)
event('Light the Fuse',0,'matchlock','Line up the drag bike and watch the front tyre. Try to keep the wheelie low.',mode=3,
      gates=[[x,0,4.05,18] for x in (-2200,-2030,-1800,-1440,-1180,-970)])
event('Mach Corridor',4,'orison','Run the supersonic liner through two rising arcs above the clouds. Hold boost between the bends.',
      gates=[[-8510,4100,520,321],[-6390,4060,680,319],[-4270,3690,890,353],[-2150,2940,1100,331],[0,1940,1240,355],
        [2190,850,1150,321],[4350,-10,970,331],[6760,-630,805,310],[9120,-780,740,321]])
event('Freight Forward',2,'continental','Take the transport aircraft from the approach, cross the bay and deliver the truck to the strip.',
      gates=[[-2210,-800,4.05,17],[-1970,-800,4.05,18,'mastodon'],[-1420,-800,114,105],[-830,-800,181,127],[-240,-800,154,125],
        [460,-800,69,88],[1170,-800,34,58,'hammer'],[1730,-800,4.05,18],[2240,-800,4.05,17]])
event('Slot Racer',4,'flit','Use the micro jet to cut a fast line along the northeast cliffs. Squeeze the air brake at the bend.',
      gates=[[-4720,-2710,290,104],[-3780,-2560,238,86],[-3020,-2190,197,86],[-2500,-1840,163,97],[-1640,-1550,145,108],
         [-810,-1510,121,107],[120,-1750,107,91],[930,-2190,137,105],[1870,-2670,184,114]])
stunt('Short Circuit','granite','Quad to microcar, microcar to monowheel. Keep the centre through the corkscrew.',
      'Boost','Pipe',swap('spark'),turn(80,320,42),'Boost','Roll',swap('orrery',205),'Boost','Tube','Float',group=2,origin=(1890,2200,381))
# Speed alone is not the win condition. The ring and touchdown feed time penalties.
for i,(title,vehicle,speed,distance) in enumerate([('Soft Touch','nova',150,75),('Bullseye','talon',210,193),('Stratosphere','apex',260,320)]):
    y=240+i*96
    event(title,7,vehicle,f'Launch at {speed} km/h. Thread the ring and land on the {distance} m bullseye before racing to the finish.',
        mode=1,tag='landing',gates=[[x,y,4.05,r] for x,r in ((1100,12),(1410,14),(1570,13),(2310,26))])
# Pearl Pier festival. The parade grid starts on the pier between the display cars.
street('Pearl Parade','parade','Ease off on the narrow pier. Accelerate along the waterfront before winding through the city.',[
    (160,-1154),(160,-960),(160,-860),(157,-826),(145,-808),(110,-800),(-400,-800),(-800,-800),(-800,-600),
    (-400,-600),(-400,-200),(0,-200),(0,-400),(400,-400),(400,-600),(800,-600),(1420,-600)],False,1)
event('Dust and Thunder',6,'sirocco','Follow the enduro pack into the caldera. The bikes can take the loose inside line.',road=51)
relay('Post Haste','dynamo','Exchange board trackers on the avenues. Accelerate along the markers and aim for the matching arrow.',[
    [(-790,-600),(-400,-600),(-400,-400)], [(-125,-400),(200,-400),(200,0)],[(490,0),(800,0),(800,200)],
    [(400,200),(0,200),(0,0),(-310,0)]])
event('Candy Floss',4,'taffy','Switch on your smoke and trace two ribbons around the towers. Climb with E and descend with Q.',
    gates=[[1120,-1120,64,26],[1300,-1000,81,32],[1360,-850,108,26],[1340,-701,138,26],[1220,-585,124,27],
           [1030,-593,107,28],[930,-718,83,30],[955,-875,62,30],[1090,-996,87,26],[1230,-1130,87,28],
           [1290,-1300,88,26],[1180,-1400,114,25],[1010,-1420,96,30],[870,-1330,82,25],[790,-1180,78,23]])
event('Stone Skipper',4,'vesper','Fall over the bay in a powered wingsuit. Feather W to hold the low pass. Use F on the climb.',
    gates=[[-2160,-1610,312,32],[-1960,-1580,266,33],[-1760,-1540,222,33],[-1580,-1430,181,31],[-1410,-1320,145,35],
        [-1190,-1260,106,31],[-970,-1260,66,35],[-775,-1340,28,31],[-575,-1480,24,31],[-350,-1520,45,32],
        [-173,-1600,88,32],[25,-1730,130,35],[238,-1820,145,37],[410,-1970,162,42]])
event('Walk on Water',5,'wavecrest','Let the wheels fold on the slipway. Cross both wakes before returning to the marina by the same ramp.',
    gates=[[3940,3248,14.05,13],[3810,3248,14.05,13],[3710,3248,8.4,14],[3620,3248,0,16],[3490,3248,0,24],
        [3390,3300,0,36],[3330,3510,0,34],[3320,3725,0,38],[3420,3930,0,36],[3610,4010,0,34],[3760,3920,0,38],
        [3790,3780,0,35],[3670,3590,0,33],[3460,3530,0,29],[3320,3415,0,35],[3290,3290,0,34],[3390,3235,0,27],
        [3550,3248,0,25],[3620,3248,0,17],
        [3690,3248,6.85,15],[3800,3248,14.05,14],[3944,3248,14.05,14]])
stunt('Low Pressure','vacua','Engage the suction fan through the climbing esses. Hold the centre when the floor releases.',
    turn(115,395,50),'Drop',turn(-159,504,60),'Wall','Pipe',turn(185,566,57),'Drop','Boost','Loop','Tunnel',origin=(-1960,710,426),width=26)
event('Tilt Shift',4,'skylance','Sweep the north sound at jet speed. Switch to rotor flight with F to tighten the last approach.',
    gates=[[-5510,-1640,273,146],[-4200,-1940,222,145],[-2980,-2080,175,144],[-1560,-2050,157,145],
        [-320,-1700,184,141],[890,-1490,140,131],[1870,-1450,105,110],[2510,-1600,82,89],
        [2960,-1840,82,91],[3250,-2210,69,91],[3270,-2640,68,85],[3020,-3010,72,78]])
street('Heads of State','ironclad','Two head-on passes between the city and the testing pads. Keep your side through each reversing gate.',[
    (-1830,-600),(-1140,-600),(-400,-600),(400,-600),(1100,-600),(1890,-600, 'savile'),(1320,-600),(400,-600),
    (-390,-600),(-1260,-600),(-2070,-600,'ironclad'),(-1250,-600),(-400,-600),(240,-600)],False,1,4,3)
events[-1]['tag']='rebound'
stunt('Double Vision','savile','Thread a pair of intertwining coils over Lumen, then aim down the tube into the finish.',
    'Boost',part('Helix',1430,420,45,26),'Tube','Boost',part('Helix',1430,-420,-45,26),'Roll','Tunnel',turn(-97,423,53),
    origin=(2080,2040,520),width=26)
stunt('Cut Glass','arcade','A rooftop scooter time trial. Balance on the ridge and pick your moment to ride through the pendulums.',
    part('Beam',87,width=7),deck(obj('Pendulum',.5,0,'Cherry',rate=.76),length=154,width=14),part('Pipe',141,width=13),
    part('Curve',188,-75,-24,width=15),part('Straight',86,width=15),part('Beam',125,width=8.5),'Boost',part('Jump',190,width=12),
    deck(obj('Pendulum',.39,-2.1,'Gold',rate=.72),obj('Pendulum',.77,2.55,'Lime',rate=.92),length=235,width=14),
    mode=1,group=7,origin=(-750,-740,213),width=14)
showdown('Water Wings','arrowhead','vesper','Race at foil height or dive through a wingsuit slalom. Meet at the flare in the west.',
    [(2090,-1860),(1590,-1800),(1030,-1580),(520,-1440),(-30,-1530),(-660,-1570),(-1300,-1770),(-1760,-1940),(-2170,-2010)],
    [[2090,-1860,275,45],[1860,-1790,224,46],[1570,-1710,165,40],[1280,-1670,115,38],[1040,-1700,89,39],
     [750,-1570,103,41],[480,-1410,147,42],[175,-1330,155,50],[-170,-1410,130,42],[-440,-1630,78,45],
     [-770,-1840,88,44],[-1150,-1760,129,44],[-1390,-1680,138,45],[-1610,-1720,116,40],[-1870,-1950,72,40],[-2170,-2010,36,37]],5)
event('Last in Line',3,'hawthorn','The last car across the line goes out every lap. Draft on the long straight before committing to the inside.',
    road=58,closed=True,laps=6,mode=7)
stunt('Hard Landing','clockmaker','Take the spray rig into a tunnel and emerge as a missile car. Land the final drop in a skid loader.',
    'Boost',swap('firefly',200),'Tunnel','Boost',plunge(1340,68,18,'Cherry'),'Boost',canyon(725,'Ember'),
    'Straight',swap('trowel',90),deck(*marquees('Lime'),length=103,width=24),group=2,width=26,origin=(-1080,1950,1600))
stunt('Rotor Gap','vacua','Build a combo over the big drop. Land the final trick between the turbines.',
    plunge(1330,67,-15,'Gold'),'Boost',canyon(866,'Purple'),'Straight',part('Windmill',178,width=28),
    part('Straight',165,width=33),'Boost',canyon(510,'Lime',38),deck(*marquees('Gold'),length=211,width=38),part('Windmill',176,width=32),
    mode=21,group=7,width=28,origin=(3250,4290,1560),yaw=180)
stunt('Off the Rails','vacua','Blind vehicle changes before the two wall rides. Keep the tyres against the magnetic strips.',
    'Boost',swap('?'),'Wall',turn(72,365,39),'Gantry',swap('?'),'Tunnel','Boost','Loop',swap('?'),'Wall',
    turn(-93,354,29),swap('?'),'Boost','Jump',group=3,mode=5,width=25,origin=(-2420,-1300,518))
event('Aurora Unlimited',2,'wavecrest','Take six machines across both islands. Retract the wheels, skim the waves and fly back to the city.',
    gates=[[3915,3248,14.05,13],[3800,3248,14.05,13],[3700,3248,7.61,14],[3620,3248,0,18],[3460,3250,0,35],
        [3400,3525,0,45],[3190,3750,0,46],[2860,3920,0,47,'marlin'],[2470,3995,0,47],[2070,3975,0,48],
        [1660,3840,0,54],[1280,3640,0,52,'flit'],[610,3170,161,130],[-330,2550,349,152],[-1430,1940,540,165],
        [-2400,1220,624,172],[-3040,410,523,168],[-3280,-465,388,149],[-3190,-1110,282,106,'vesper'],
        [-3040,-1325,235,56],[-2860,-1470,190,43],[-2640,-1490,153,43],[-2440,-1420,116,41],[-2270,-1320,91,42,'taffy'],
        [-2060,-1200,76,57],[-1880,-1090,92,55],[-1700,-940,70,54],[-1520,-800,39,45,'vacua'],
        [-1230,-800,4.055,18],[-800,-800,4.055,18],[-200,-800,4.055,19],[150,-800,4.055,19],[800,-800,4.055,18],
        [1300,-800,4.055,20],[2150,-800,4.055,19]])
event('Northern Exposure',6,'thistle','Cross the high trestle into Whitepine in a rally ute. Watch for ice at the far end.',road=88)
event('Treeline',6,'rosette','Climb to the 555 m summit in a light rally coupe. Save the boost for the upper bends.',road=89)
event('Whitepine Winter GP',6,'molten','Two snow laps through the village in an electric rallycross car. Straighten up before the trestle.',road=90,closed=True,laps=2)
event('Double Freeze',6,'bracken','Ride a pair of frozen lakes. Be ready for the change in grip between snow and ice.',road=91,closed=True,laps=2)
event('Deck Shuffle',0,'amp','Thread a kart through four decks of the Northstar ferry. Brake early for the stacked hairpins and drive off the banking.',
    road=94,closed=True,laps=2,tag='decks',roadGateRadius=11.5,roadGateStep=22)
event('Flood Alert',2,'rosette','Drop into the storm channel in a rally coupe and change into a Mist XP at the waterline. Carve through the waves.',
    road=97,roadGateStep=35,roadGateRadius=15,roadExit=[[2744,2008,.12,10,'mist'],[2744,2110,0,22],[2744,2270,0,23],[2660,2420,0,26],
    [2480,2460,0,29],[2330,2380,0,24],[2180,2425,0,26],[2105,2560,0,24],[1900,2640,0,32],[1550,2650,0,35]])
event('Pump and Run',0,'talon','Lean the superbike across both spillway bridges. Roll out of the throttle before each crest.',
    road=99,roadGateStep=35,roadGateRadius=15)
event('Cross Stitch',7,'oni','Switch direction through the figure of eight. Use F and steer to slide, straighten to bank the chain.',
    gates=[[round(1288+88*math.sin(i*math.pi/16),2),round(335+53*math.sin(i*math.pi/8),2),4.04,11] for i in range(32)],mode=22,closed=True,laps=2)
event('Concrete Surf',7,'breakaway','Drift down the spillway. Stay low through the overpasses and aim for the banked outer lines.',
    road=97,roadGateStep=29,roadGateRadius=14,mode=22)
event('Thin Ice',7,'ashima','A drift battle on the frozen oval. Make the gate sideways and hold the line through each sweeping exit.',
    road=73,roadGateStep=29,roadGateRadius=14,mode=22,closed=True,laps=2)
event('Velodrome',7,'crosstalk','The lights mark the drift zone high above the city. Link both halves of each bend and keep clear of the railing.',
    parts=[deck(*marquees('Gold'),length=122,width=21),quarter(73),quarter(73),deck(*marquees('Cherry'),length=122,width=21),quarter(73),quarter(73)],
    origin=[-715,504,217],mode=22,closed=True,laps=3,version=2)
event('Rock Shift',7,'ore','Drive any three boulders through the yellow grate at Basalt Yard. Use the wide blade and avoid resets for gold.',
    mode=1,tag='quarry',gates=[[-2308,-3150,9.06,7],[-2204,-3150,9.06,12]])
event('Closing Time',7,'inchworm','Clear all eight rocks then park in the green starting bay. Pivot with the tracks and keep the scoop down.',
    mode=1,tag='quarry',gates=[[-2308,-3150,9.06,7],[-2204,-3150,9.06,12]])
event('Basalt Ring',0,'thistle','Cross the crest at the basalt kilns. Two fast laps of the quarry rim with a hairpin above the bay.',
    road=101,roadGateStep=37,roadGateRadius=14,closed=True,laps=2)
event('Spiral Cut',6,'molten','Ride the gravel ledge to the pit floor. Keep a spare strip of road on the downhill side.',
    road=102,roadGateStep=37,roadGateRadius=15)
event('Riptide',2,'nova','Drive straight off the teal ramp. Take the Vector through the sea gates and drop into a racing catamaran.',
    gates=[[2320,814,8.20,14],[2410,814,8.20,13],[2518,814,4.045,14],[2600,814,4.045,12],[2680,814,6.4,13],[2765,814,22,18,'vector'],
    [3220,906,121,104],[3660,1170,199,136],[4020,1490,160,117],[4370,1740,103,92],[4690,1840,31,84,'pincer'],
    [4920,1840,0,34],[5120,1810,0,42],[5290,1710,0,43],[5400,1530,0,44],[5410,1290,0,50],[5320,1050,0,42]])
event('Cirrus Switch',2,'apex','Punch through the orange launch. Fly above the city, dive towards the straight and complete the last kilometre on two wheels.',
    gates=[[3094,1750,4.045,15],[3025,1750,4.045,12],[2940,1750,7.9,12],[2869,1750,22,18,'swallowtail'],
    [2410,1600,163,103],[1750,1220,297,133],[1120,838,324,137],[350,566,298,138],[-200,520,265,132],
    [-620,371,182,114],[-1020,87,147,107],[-1330,-250,96,109],[-1500,-600,45,80,'talon'],
    [-1220,-600,4.055,28],[-1020,-600,4.055,14],[-710,-600,4.055,13],[-320,-600,4.055,14],[-10,-600,4.055,13]])
event('Pit Boss',7,'hammer','Guide a long freight trailer down the winding cut. Brake before each bend and let the load settle.',
    road=102,tag='haul',mode=1,roadGateStep=47,roadGateRadius=16,roadExit=[[-2308,-3150,9.06,13]])
event('Sound Link',3,'apex','Climb out of North Sound. Switch machines all the way around the rim.',
    road=100,roadLinks=[101],roadGateStep=39,roadGateRadius=15,mode=5)
event('Orchard Express',0,'coyote','A standing mile in miniature. Hold your nerve across Windward and pick a clean line into Golden Vale.',
    road=103,roadGateStep=84,roadGateRadius=15,mode=3)
event('Vale Enduro',0,'crosstalk','Run two long laps past the orchards and over the bridges. Carry speed on the rolling straight.',
    road=104,roadGateStep=42,roadGateRadius=15,closed=True,laps=2)
event('Harvest Rush',6,'rosette','Follow the dirt trail across the canal and through orchard rows. Late braking invites a slide.',
    road=105,roadGateStep=32,roadGateRadius=14,closed=True,laps=2)
event('Millrace',5,'mist','A jet ski sprint beneath four farm bridges, with just enough room to pass at the watermill.',
    gates=[[-5260,-44,0,23],[-5000,7,0,23],[-4794,2,0,23],[-4651,34,0,23],[-4593,93,0,23],[-4470,175,0,23],[-4331,164,0,23],[-4231,110,0,23],[-4188,67,0,23],[-4146,8,0,23],[-4029,-39,0,23],[-3831,-84,0,23],[-3648,-113,0,23],[-3490,-141,0,23],[-3240,-110,0,23]])
event('Field Day',7,'harrow','A tight precision run between the rows in a working tractor. Use a short burst of inside brake to turn in.',
    road=106,mode=1,roadGateStep=20,roadGateRadius=11,closed=True,laps=1)
event('Grain Relay',7,'bounty','Lower the header and cut 60 plots. Raise it, park at LOAD, then drive the Pipkin pickup to the yellow grate and tip.',
    mode=1,tag='harvest',gates=[[-3925,854.75,11.46,8],[-3910,876,11.46,8,'pipkin'],[-3880,846,11.46,11],[-3830,804,12,12],
        [-3760,753,11.97,11],[-3710,718,11.97,11],[-3663,700,11.94,7.5]])
event('Skyseed',4,'wisp','Activate the spray. Fly level 4 to 27 metres over the grain and turn back to cover a fresh strip.',
    mode=1,tag='skyseed',gates=[[-4180,871.25,31.46,18],[-3720,871.25,31.46,18]])
event('Hinge and Pin',6,'taproot','Wheel the articulated tractor around the stock pens. Lock the steering joint for the long rows.',
    road=106,roadGateStep=22,roadGateRadius=11.5,closed=True,laps=2)
event('Farm League',6,'pipkin','Fling a lightweight orchard truck around the barns and fences. Leave space as the road falls away at the bridge.',
    road=105,roadGateStep=37,roadGateRadius=13,closed=True,laps=3,mode=7)
event('Split Second',6,'rift','Two opposite starts on Tandem Cay. Hold a 150 m lead for two seconds or race on to the flag. Recoveries cost 25 m per second.',
    road=109,oppositeRoad=110,mode=23,roadGateStep=33,roadGateRadius=14,closed=True,laps=2)
event('Twin Peaks RX',6,'molten','Start in a pack. Launch over the two flyovers then set the car up for the gravel bends on the other side.',
    road=110,roadGateStep=32,roadGateRadius=14,closed=True,laps=3)
event('Double Exposure',7,'temper','Chain both mirrored loops on a tiny drift kart. Set up a slide before the gravel and save the chain on the asphalt.',
    road=109,mode=22,roadGateStep=29,roadGateRadius=13,closed=True,laps=1)
event('Clear Air',3,'wildfire','Get clear of the pack on the expressway. Draft a rival, then break free for 150 m and hold it for two seconds.',
    road=60,mode=23,roadGateStep=55,roadGateRadius=16,closed=False)
event('Pressure Wave',3,'nova','Six rising minimum speeds along the coast. Get above each new target before the five-second fuse runs out.',
    road=41,roadGateStep=64,roadGateRadius=16,mode=6,tag='redline')
event('Power Surge',3,'tempest','Stay alive as the target jumps between 48 and 104 km/h. Bring enough speed out of each gravel corner.',
    road=109,roadGateStep=33,roadGateRadius=14,mode=6,tag='surge',closed=True,laps=2)
event('Aileron',1,'apex','Start on the western apron. Hold throttle through a full roll, including the long upside-down straight over the water.',
    inversionLane=0,tag='inversion')
event('Skyfold',1,'talon','Two half loops linked by a suspended bike run. Follow the marked deck as it carries you back above the starting straight.',
    inversionLane=1,tag='inversion')
event('Airlock',1,'flux','Jump from one wall to the next. Level out for the ocean gap and stay on the power for the second wall.',
    inversionLane=2,tag='inversion')
event('Roll Call',2,'nova','Switch from a muscle car to a bike on the first wall. Race a monster truck underneath the road, then a formula car back to daylight.',
    inversionLane=0,tag='inversion',deckSwaps=[[417,'talon'],[820,'behemoth'],[1270,'arrow']])
event('Outboard',0,'comet','Two high-speed laps around the test platforms. Use the slipstream past the galleries and boost out of the final turn.',
    road=112,roadGateStep=47,roadGateRadius=16,closed=True,laps=2)
event('Needle Thread',4,'panache','Fly low through eleven pairs of spinning blades. Ease off on the climb to line up the next descent.',
    windSlalom=1)
event('Pinwheel',4,'panache','Follow the gold canopy markers west along the turbines. Match the roll on the way in and level out for the last pass.',
    mode=1,tag='airshow',windSlalom=-1,windRadius=34,windSmooth=.75,bankTargets=[0,0,35,0,-45,0,45,0,-55,0,90,0,-45,0,30,0,-40,0,0,0])
event('Tidal Arch',0,'flux','Unleash the hypercars across a six-kilometre causeway. Brake for the hairpin as the bridge falls toward Embankment.',
    road=113,roadGateStep=52,roadGateRadius=18)
event('Gale Force',6,'rift','Take the westbound exit to the summit. Brake for the change from tarmac to gravel and carry momentum up the switchbacks.',
    road=114,roadLinks=[51],roadLimit=1810,roadGateStep=34,roadGateRadius=15)
showdown('Over Under','comet','wisp','Choose a supercar on Crosswind Highway or skim the bridge in a crop plane. The asphalt doubles back before the flag.',113,
    [[-3510,3860,165,35],[-2900,3860,161,35],[-2650,3828,149,35],[-2390,3892,161,35],[-2130,3825,140,35],[-1870,3894,148,35],[-1610,3828,164,35],[-1350,3880,151,35],
    [-840,3860,174,47],[-310,3840,195,46],[90,3850,165,41],[485,3891,148,34],[715,3828,156,34],[945,3894,143,34],[1175,3827,158,34],[1405,3893,152,34],[1810,3790,124,35],[2080,3650,81,36],[2340,3558,62,36]])
def styled(piece,surface='Stunt',neon='Aqua',rails='Auto',**forces):
    return dict(piece,surface=surface,neon=neon,rails=rails,**forces)
stunt('Sleet Line','molten','Run from dry tarmac onto a snow shelf. Let the car settle before the ice bridge, then regain speed through the blue tube.',
    styled(turn(-46,330,20),'Asphalt','Gold'),styled(part('Straight',155),'Snow','Ice','High walls'),
    styled(turn(68,463,29),'Snow','Ice','High walls'),styled(part('Straight',393),'Ice','White','Both sides'),
    styled(part('Straight',158),'Gravel','Gold'),styled(part('Tube',310),'Asphalt','Ice'),styled(turn(57,350,18),'Snow','Ice'),
    styled(part('Straight',146),'Asphalt','Gold'),styled(part('Boost',65),'Stunt','Lime'),styled(part('Jump',195,width=26),'Stunt','Lime','Both sides'),origin=(-1530,-2890,545))
stunt('Earthbound','rift','Look for the change in grip after the dive. Drive the banks on loose gravel, cut across the grass and commit to the last wall.',
    styled(part('Dive',462,26,width=25),'Dirt','Ember','High walls',adhesion=.6),
    styled(part('Straight',153,width=25),'Gravel','Gold'),styled(turn(-77,472,37),'Gravel','Gold','Right only'),
    styled(part('Straight',230),'Grass','Lime','High walls'),styled(turn(52,309,22),'Dirt','Ember','High walls'),
    styled(part('Straight',186),'Sand','Gold'),styled(part('Straight',135),'Asphalt','White'),styled(part('Wall',472),'Stunt','Cherry'),
    origin=(-2300,560,505),group=6,width=25)
stunt('Phase Change','nova','Swap a muscle car for a snowmobile, then shed the skis for a supercar. Race through light gravity and a violet roll.',
    styled(part('Straight',185,car='bracken'),'Snow','White'),styled(turn(53,363,29),'Snow','Ice','High walls'),
    styled(part('Straight',258),'Ice','Ice','High walls'),styled(part('Straight',165,car='apex'),'Asphalt','Cherry'),
    styled(part('Boost',63),'Stunt','Purple'),styled(part('Roll',534),'Asphalt','Purple',gravity=.5),
    styled(part('Float',240),'Stunt','Purple',gravity=.3,adhesion=.5),styled(part('Pipe',253),'Stunt','Lime'),origin=(-2160,-100,489),group=2)
event('Rotor Wash',4,'shrike','Use the air brake before each pair of turbines. Keep the nose low between the towers and accelerate over the arch.',
    windSlalom=1,windRadius=34)
event('Flying Three',7,'comet','Use the run-up to build speed, then hold the best average over three kilometres. The timing boards mark the measured stretch.',
    road=113,roadLimit=4650,roadGateStep=130,roadGateRadius=16,mode=8,tag='sector')
event('Crater Drop',4,'halo','Follow the high gates. Hold the handbrake over the crater to centre, then hold descend until the skids settle on the pad.',
    mode=1,tag='pads',padGates=[4],gates=[[-1800,3440,335,56],[-1160,3440,335,56],[-620,3440,335,56],[-180,3440,335,106],[-180,3440,211,14]])
event('Crane Service',4,'bee','Touch down on Halo Tower. Climb through the overhead gate, cross the city and make a second landing on the Eastport crane.',
    mode=1,tag='pads',padGates=[3,10],gates=[[-1080,59,317,60],[-512,59,309,55],[141,59,296,100],[141,59,168,9],[141,59,296,40],
    [527,59,315,70],[1130,145,298,70],[1943,94,252,72],[2520,32,211,69],[3069,32,172,104],[3069,32,74,12]])
event('Blue Ice',4,'frostbite','Ferry a rescue helicopter over Whitepine. Descend carefully to the frozen lake and avoid sliding across the ice.',
    mode=1,tag='pads',padGates=[6],gates=[[-620,-2690,480,75],[-1140,-2860,516,73],[-1820,-3360,519,76],[-2360,-3650,467,73],
    [-3010,-3671,389,60],[-3640,-3671,310,118],[-3640,-3671,118.18,17]])
event('Short Shift',0,'spark','A tight three-lap kart race at Tern Point. Lift for the hidden hairpin and leave room for a switchback.',
    road=116,roadGateStep=31,roadGateRadius=10,closed=True,laps=3)
event('Voltage Drop',7,'amp','A solo electric kart attack. Carry the inside line through the hairpins on a single timed lap.',
    road=116,mode=1,roadGateStep=28,roadGateRadius=8,closed=True,laps=1)
event('Clay Pigeons',6,'thorn','Race dirt bikes over the tabletops. Lean into the jumps, then let the front wheel down for the return.',
    road=117,tag='motocross',roadGateStep=38,roadGateRadius=16,closed=True,laps=2)
event('Quad Squad',3,'mantis','Knockout on clay. Keep all four tyres down over the rhythm section. The last quad drops out every lap.',
    road=117,tag='motocross',roadGateStep=42,roadGateRadius=17,mode=7,closed=True,laps=5)
event('Starling Grand Prix',0,'arrow','Three laps in an open-wheel car on the North Sound ridge. Slipstream down the pit straight, then brake for the rising esses.',
    road=119,tag='starling',roadGateStep=38,roadGateRadius=15,closed=True,laps=3)
event('The Long Six',0,'wildfire','Endurance at Starling. Keep the tyres alive through the downhill runs. Call a stop to change tyres before the finish.',
    road=119,tag='endurance',roadGateStep=38,roadGateRadius=15,closed=True,laps=6)
event('After Hours',0,'volt','Nine laps for the night crew. A storm rolls over the ridge as the sun sets. Time your swaps to wet tyres and back onto slicks.',
    road=119,tag='nightshift',roadGateStep=38,roadGateRadius=15,closed=True,laps=9)
event('Tern Jam',7,'courier','A hundred seconds in the bowl. Sprint across the bottom and release throttle up the tall wall to turn in the air. Mix in manuals and clean hops.',
    tag='bowl',mode=21,gates=[[-4680,1240,10.64,6],[-4680,1264,10.64,6]])
event('Hopscotch',7,'courier','Link charged hops and manuals on the seafront. Cross the yellow lines in the air or on the rear wheel for bonus points.',
    tag='pedals',mode=21,gates=[[x,-600,4.055,11] for x in (-2120,-2040,-1975,-1900,-1810,-1760,-1680,-1625,-1550,-1490,-1400,-1350,-1270)])
event('The Kick',0,'sprint','Time your sprint strokes on the runway. Tap boost twice a second and draft a rival for a late break.',
    tag='cycle',mode=3,gates=[[x,0,4.055,16] for x in (1050,1190,1320,1450,1565)])
event('Mirador Downhill',6,'moth','A steep run from the observatory, over three timber bridges and back to sea level. Tuck on the straights and ease off before the crests.',
    road=122,tag='cycle',roadGateStep=23,roadGateRadius=9)
stunt('Switchback E','quiver','Shorten the wheelbase for three hairpins. Extend it on the straights before taking the loop above the control tower.',
    turn(160,137,26),part('Straight',221),turn(-154,118,25),part('Straight',182),turn(174,125,33),
    part('Straight',165),'Boost',part('Loop',342),'Straight',turn(-62,222,27),'Boost','Tube',origin=(-1860,-1060,185),yaw=14,width=18)
event('Cross the Breeze',5,'tack','Lift the hull by filling the sail. Move your crew to windward to balance the foil through each change of course.',
    gates=[[-2190,-1630,0,37],[-1970,-1740,0,33],[-1760,-1870,0,36],[-1490,-1880,0,33],[-1350,-1720,0,32],[-1330,-1470,0,36],[-1150,-1380,0,31],[-930,-1480,0,33],[-690,-1660,0,33],[-390,-1770,0,35],[-160,-1660,0,32],[-170,-1450,0,39],[-430,-1320,0,42]])
event('Mountain to Mast',2,'moth','From the observatory to open water. Ride the trail, take an electric single seater through the city and fly a stunt plane to your final sailing leg.',
    road=122,tag='trailhead',roadGateRadius=9,roadGateStep=23,
    roadExit=[[-800,600,4.05,16],[-800,524,4.05,15,'quiver'],[-800,200,4.05,16],[-800,-200,4.05,16],[-800,-600,4.05,16],[-1110,-600,4.05,16],[-1470,-600,4.05,16,'corvus'],[-1830,-690,68,104],[-2210,-990,130,134],[-2430,-1440,99,116],[-2140,-1760,48,105,'tack'],[-1830,-1930,0,53],[-1540,-1940,0,48],[-1250,-1660,0,46],[-1120,-1420,0,45],[-840,-1410,0,46],[-580,-1560,0,56]])
event('Belvedere Grand Prix',0,'arrow','A fast lap along the cliffs of the eastern Downs, over a blind crest and through the banked coastal return.',
    road=124,tag='belvedere',roadGateStep=51,roadGateRadius=17,closed=True,laps=3)
event('Fifty Turns',0,'apex','Five laps at Belvedere Downs. Pick a starting compound, schedule a service and keep the tyres alive on the long banks.',
    road=124,tag='downsenduro',roadGateStep=51,roadGateRadius=17,closed=True,laps=5)
event('Past Masters',0,'laurel','A front-engined single seater, a rotary coupe and a saloon with a big V8 share the same grid on the banks of Belvedere Downs.',
    road=124,tag='historic',roadGateStep=46,roadGateRadius=17,closed=True,laps=3)
event('Over the Brae',0,'coronet','A clean lap on the Estate road. Keep the rotary wound up through the narrow uphill turns and watch the crest.',
    mode=1,road=127,tag='classic',roadGateStep=34,roadGateRadius=13,closed=True)
event('County Trophy',0,'corsage','Touring cars and open wheels on the public road. Brake on the straight before the tunnel and work the camber through the orchard.',
    road=127,tag='classic',roadGateStep=35,roadGateRadius=14,closed=True,laps=2)
event('East Lawn Dash',0,'orbit','From the long promenade past the hilltop show field to the first climb. Get the car settled before the bend at the lodge.',
    road=126,roadOffset=510,roadGateStep=30,roadGateRadius=13)
event('Hill Trophy',0,'coronet','A sprint up the first half of the Estate course. Save a gear for the last climb to the museum.',
    road=127,tag='classic',roadGateStep=32,roadGateRadius=13,roadLimit=2390)
event('Time Machine',2,'juniper','One lap through racing history. The Juniper gives way to a prewar racer, an open single seater, a V8, a rotary, a modern Formula car and an active aero prototype.',
    road=124,roadGateStep=43,roadGateRadius=18,closed=True,laps=1,
    roadChanges=[[775,'ravenna'],[1580,'laurel'],[2500,'corsage'],[3430,'coronet'],[4410,'arrow'],[5430,'quiver'],[6640,'juniper']])
# Opposing grids share the same ribbon. Every leg ends with a new draw
# or the next car in a hand-picked ladder. Targets are normal AI pace.
def head_on(name,first,desc,minutes,legs,swaps,sky=0,block=False,line=None,splits=None):
    if sky:
        start,end={1:([-1900,157,294],[1940,157,294]),2:([-2390,-1210,286],[2410,-1210,286]),
                   3:([-2570,1480,310],[3190,1480,310])}[sky]
        line=[start,end]
    event(name,3,first,desc,gates=line,mode=4,tag='rebound',minutes=minutes,legs=legs,
          swaps=swaps.split(),sky=sky,intercept=block)
    if splits:
        assert len(splits)==len(swaps.split())+1
        events[-1]['splits']=splits
head_on('Head On','apex','Two grids, one bridge. Hit the purple portals at speed to switch rides and reverse.',14,10,
        'spark hammer comet atlas rivet behemoth dart arrow flux',1,splits=[59,116,107,52,146,71,96,93,48,45])
head_on('Crash Course','marshal','Rivals aim for your lane. Change direction late to slip past them in the tunnels.',21,12,
        'vault spark gelato wildfire swift nomad hammer talon boulder behemoth coyote',2,True,splits=[75,129,162,145,76,137,110,116,83,77,110,51])
def sable_line(west,east):
    return [[x,-2401,tidal_elevation(x),16] for x in range(west,east+1,125)]
head_on('Blind Draw','volt','A different random vehicle for every driver at each end of Sable Sound.',22,18,'?',line=sable_line(-1625,2125))
head_on('Moving Target','nova','Dodge shifting barriers, chargers and the oncoming field. Four pinch points per leg.',31,16,
        'sterling spark lyric behemoth hanko volt metro comet rivet dart nomad hammer vault arrow flux',3,True,splits=[94,94,186,132,154,96,88,194,74,117,112,114,145,145,70,67])
head_on('Short Fuse','spark','Close quarters at the airfield. Rapid swaps between karts, heavy trucks and exotics.',15,30,
        'behemoth talon gelato apex engine dart pulse vault sextant arrow ranch swift boulder flux',block=True,
        line=[[x,0,4.055,16] for x in range(-2120,-1119,125)])
head_on('Last Crossing','savant','A marathon over the sound. From muscle cars and buses to the fastest machines on the island.',42,22,
        'sumi circuit ravenna marshal nova atlas behemoth hammer nomad coyote spark arrow vault rivet comet signal volt neon sextant flux igniter',
        block=True,line=sable_line(-2875,3375),splits=[83,96,70,102,101,138,211,137,160,134,65,192,75,175,110,83,174,105,79,82,70,68])
event('Blossom Run',0,'coronet','A first look at Sakura Isle. Pass the pagoda, climb to the ridge and return along the shore.',
      road=128,roadGateStep=38,roadGateRadius=14,closed=True)
event('Petal to the Metal',2,'hanko','Trade street cars for rally and circuit machines through the cedar bends and the cherry avenue.',
      road=128,roadGateStep=42,roadGateRadius=15,closed=True,laps=4,minutes=15,
      roadChanges=[[780,'kumo'],[1960,'nomad'],[3680,'sumi'],[5050,'coronet'],[6530,'hanko']])
event('Temple Trophy',0,'savant','An open grid on Sakura Isle. The long climb rewards power and the downhill rewards patience.',
      road=128,roadGateStep=42,roadGateRadius=15,closed=True,laps=7,minutes=21)
event('Sunrise Sector',7,'ashima','Set a clean time from the cherry avenue to the hillside.',mode=1,
      road=128,roadGateStep=35,roadGateRadius=13,roadLimit=3430)
event('Bank Job',0,'arrow','Endurance at Belvedere. Plan tyre changes around the long banked turns.',
      road=124,tag='downsenduro',roadGateStep=51,roadGateRadius=17,closed=True,laps=12,minutes=20)
event('Roof Chase',1,'apex','High above downtown. Follow the split over the roofs and defend your place against a changing field.',
      road=63,roadGateStep=38,roadGateRadius=16,closed=True,laps=10,minutes=15,
      roadChanges=[[470,'volt'],[1170,'savant'],[1730,'apex']])
# Each stage is a single run, even when its source is normally a circuit.
def tour(title,desc,minutes,stages):
    by_name={e['title']:e for e in events}
    for stage in stages:
        e=by_name[stage]
        assert not e.get('tag') and not e.get('parts') and e['mode']==0,stage
    event(title,2,by_name[stages[0]]['vehicle'],desc,tag='grandtour',minutes=minutes,stages=stages)
tour('Pacific Express','One clock from the cherry gardens to the speedway. Purple gates take you to the next stage.',11,
     ['Blossom Run','Jet Stream','Rooster Tail','Roofline Grand Prix','Time Machine','Whitepine Winter GP','Sable Express'])
tour('Passport Control','One long run by land, air and sea. Each portal opens a different part of the island.',19,
     ['Petal to the Metal','Slot Racer','Buoy Club','Embankment Speedway','Gale Force','Cirrus Switch',
      'Treeline','Jet Stream','Roof Chase','Sable Express','Time Machine','Rooster Tail','Twin Peaks RX'])
tour('Aurora Odyssey','The long way home. Mountain passes, the reef, the air corridor and a finish under the lanterns.',43,
     ['Time Machine','Mach Corridor','Northern Exposure','Buoy Club','Roofline Grand Prix','Frostline Pass',
      'Jet Stream','Sable Express','Whitepine Winter GP','Tilt Shift','Rooster Tail','Gale Force',
      'Cirrus Switch','Twin Peaks RX','Embankment Speedway','Slot Racer','Treeline','Basalt Ring','Colour Dive','Vale Enduro','Double Freeze','Harvest Rush',
      'Short Shift','Outboard','Spiral Cut','Blossom Run'])
# San Francisco. Append only so saved event IDs and the old time sheets stay valid.
bay_start=len(events)
event('Golden Gate Rush',0,'apex','Race north over the suspension bridge. Hold the crest to the Marin landing.',
      road=130,roadGateStep=40,roadGateRadius=15)
event('Crooked Street',0,'spark','A flat-out approach, then eight downhill hairpins on Lombard Street. Beat the clock.',
      mode=1,road=131,roadGateStep=13,roadGateRadius=9)
event('Embarcadero',0,'sumi','From the wharf to the Ferry Building. Brake before the waterfront turns.',
      road=132,closed=True,roadGateStep=30,roadGateRadius=14)
event('Nob Hill Climb',0,'volt','Attack the hills in an electric coupe. Straighten up before the blind crests.',
      road=133,closed=True,roadGateStep=27,roadGateRadius=14)
event('East Bay Express',0,'comet','Leave the city behind in a dash to Yerba Buena.',
      road=134,roadGateStep=48,roadGateRadius=14)
event('Marin Overlook',0,'nomad','Take the outside line on the cliffs above the Golden Gate.',
      road=135,closed=True,laps=2,roadGateStep=29,roadGateRadius=14)
event('Pacific Approach',0,'hanko','From Sakura Isle to San Francisco by the Ocean Beach causeway.',
      road=136,roadGateStep=33,roadGateRadius=13)
event('Twin Peaks Skyline',2,'rivet','Take four cars over the ridge. Watch for purple changes on the way back down.',
      road=137,closed=True,roadGateStep=31,roadGateRadius=14,
      roadChanges=[[1240,'nomad'],[3700,'savant'],[5900,'apex']])
event('San Francisco Grand Prix',0,'arrow','The full city circuit. Cross the grid, climb the ridge and sprint back along the bay.',
      road=138,closed=True,laps=2,roadGateStep=31,roadGateRadius=14,minutes=11)
event('Gate Crashers',3,'apex','Oncoming traffic on the Golden Gate. Swap vehicles at each end and dodge the big rigs.',
      road=130,roadOffset=920,roadLimit=2160,roadGateStep=96,roadGateRadius=14,
      mode=4,tag='rebound',minutes=19,legs=18,intercept=True,
      swaps='spark hammer volt nomad comet vault behemoth talon coyote sumi gelato arrow rivet hanko atlas dart apex'.split())
event('Alcatraz Escape',5,'mist','Round the Rock, skim past the wharf and cut under the Golden Gate.',
      gates=[[10350,-1470,0,42],[11050,-1610,0,42],[11870,-1780,0,42],[12200,-2120,0,42],
             [12040,-2450,0,42],[11550,-2600,0,42],[11050,-2530,0,42],[10550,-2310,0,42],
             [10000,-2120,0,42],[9400,-2110,0,42],[8890,-2120,0,42],[8300,-2200,0,42]])
event('City by Air',4,'panache','Sweep around the waterfront, then fly between the red towers and climb over Marin.',
      gates=[[13600,1330,335,75],[13300,540,330,77],[13000,-420,300,77],[12700,-1180,230,72],
             [12130,-1500,187,65],[11380,-1560,150,62],[10550,-1670,136,62],[9900,-1830,130,62],
             [9400,-2040,122,59],[8840,-2300,140,62],[8440,-2890,218,72],[8420,-3610,280,80]])
event('Fog City Enduro',0,'savant','Six laps of the full Grand Prix route. Find a rhythm over the crests and save the tyres.',
      road=138,closed=True,laps=6,roadGateStep=31,roadGateRadius=14,minutes=34)
tour('Bay to Breakers','One clock over the hills, around Alcatraz and across both bridges. Cross purple gates to move on.',17,
     ['Pacific Approach','Nob Hill Climb','Golden Gate Rush','Marin Overlook','Alcatraz Escape','City by Air',
      'Twin Peaks Skyline','Embarcadero','East Bay Express'])
for entry in events[bay_start:]:entry['bayArea']=True
from StuntCircuit import races as stunt_circuits
stunt_circuits(event, part, obj)
# London
uk_start=len(events)
event('Westminster Wheels',0,'sumi','Run along the Thames, cross Westminster Bridge and turn back for Parliament.',
      road=179,closed=True,laps=2,roadGateStep=22,roadGateRadius=13)
event('Tower Bridge Run',0,'apex','Drive through the towers on a dash across the Thames to the City.',
      road=180,roadGateStep=24,roadGateRadius=13)
event('London Grand Prix',0,'hanko','Start at Charing Cross. Six laps across central London with weapons live.',
      road=181,closed=True,laps=6,roadGateStep=25,roadGateRadius=13,minutes=32)
event('Piccadilly Switch',2,'spark','Three changes per lap. Use the kart to get through the first streets cleanly.',
      road=182,closed=True,laps=3,roadGateStep=22,roadGateRadius=13,
      roadChanges=[[520,'sumi'],[1250,'volt'],[2000,'apex']])
event('Albion Crossing',0,'comet','Leave Golden Vale behind and sprint west to Cable Street.',
      road=183,roadGateStep=26,roadGateRadius=13)
for e in events[uk_start:]:e['tag']='london'
for e in events[uk_start-4:uk_start]:e['tag']='wallseries'
event('Market Street Mile',0,'volt','Follow Market southwest through the diagonal intersections towards Castro.',
      road=336,roadGateStep=23,roadGateRadius=11,bayArea=True)
event('Valencia Street',0,'sumi','Run south through the Mission. Keep off the kerbs as the pavement tilts.',
      road=337,roadGateStep=24,roadGateRadius=11,bayArea=True)
event('Across the Mission',0,'rivet','Race down 18th Street to the western edge of the district.',
      road=339,roadGateStep=24,roadGateRadius=11,bayArea=True)
path=Path(__file__).resolve().parent.parent/'Content'/'Data'/'Events.json'
names=[e['title'].casefold() for e in events]
duplicates={t for t in names if names.count(t)>1}
if duplicates:raise ValueError('Duplicate event keys '+repr(duplicates))
path.write_text('[\n'+',\n'.join('  '+json.dumps(e,separators=(',',':')) for e in events)+'\n]\n',encoding='utf8')
print(f'{len(events)} events')
for i,e in enumerate(events):print(i,e['title'])
