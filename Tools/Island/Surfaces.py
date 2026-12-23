"""Author Port Aurora surfaces using UE 5.7. Existing packed maps are reused.

Rebuild the driving and garden surfaces, including all map sources, using
Tools/Island/BuildSurfaces.ps1 -BakeMaps -Only "Road,Paving,Deck,Timber,Slate,CutStone,Paper,Blossom,Crown"
"""
import os
import unreal as u

E = u.MaterialEditingLibrary
A = u.EditorAssetLibrary
P = u.MaterialProperty
folder = "/Game/Materials"


def import_tiles():
    """Packed, linear BC7 keeps two independent normal channels including alpha."""
    # The default Interchange browser sync tries to open Slate in a commandlet.
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    u.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.SyncToBrowser 0")
    tasks = []
    for name in ("Aggregate", "Timber", "Slate", "Masonry", "Crown"):
        tile = "T_" + name
        source = os.path.join(u.Paths.project_dir(), "BuildLogs", "SurfaceMaps", tile + ".tga")
        task = u.AssetImportTask()
        task.set_editor_property("filename", u.Paths.convert_relative_path_to_full(source))
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        tasks.append((task, folder + "/" + tile))
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task for task, path in tasks])
    for task, path in tasks:
        if not task.get_editor_property("imported_object_paths"):
            raise RuntimeError("Failed to import " + path)
        texture = A.load_asset(path)
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_BC7)
        texture.set_editor_property("compression_no_alpha", False)
        if not A.save_loaded_asset(texture, False):
            raise RuntimeError("Failed to save " + path)


def noise(key, scale, seed):
    # Four lattice samples, smoothed in world space to keep seams independent of chunks.
    return """
    float2 PtKEY = GroundPos * SCALE + SEED;
    float2 GridKEY = floor(PtKEY);
    float2 FrKEY = frac(PtKEY);
    FrKEY = FrKEY * FrKEY * (3.0 - 2.0 * FrKEY);
    float4 XKEY = frac((GridKEY.x + float4(0,1,0,1))*.1031);
    float4 YKEY = frac((GridKEY.y + float4(0,0,1,1))*.0973);
    float4 MixKEY = (XKEY + 22.57) * (YKEY + XKEY + .31);
    float4 HashKEY = frac((MixKEY + XKEY) * (MixKEY + YKEY));
    float KEY = lerp(lerp(HashKEY.x,HashKEY.y,FrKEY.x), lerp(HashKEY.z,HashKEY.w,FrKEY.x), FrKEY.y);
    """.replace("KEY", key).replace("SCALE", str(scale)).replace("SEED", str(seed))


base = """
float2 GroundPos = LocationWS.xy*.01;
float2 Pitch = fwidth(GroundPos);
float Blur = max(Pitch.x,Pitch.y);
float2 Speck = frac(floor(GroundPos * 93.0)*float2(.13787,.19393));
Speck += dot(Speck.yx,Speck.xy+29.73);
float Grain = (frac(Speck.x*Speck.y)-.5)*(1.-smoothstep(.008,.055,Blur));
""" + noise("Cloud", .39, 111.8) + noise("Stone", 14.7, 6.5) + noise("Moisture", .127, 15.9)

road = base + """
// Positive UV1.y denotes tarmac lanes. The two negative bands select
// unsealed trails or painted road markings, sharing the same microtexture.
float LaneMask = RoadUV.y<.5 ? 0. : (RoadUV.y<1.5 ? 1. : smoothstep(11.,19.,min(RoadUV.y-2.,202.-RoadUV.y)));
float PaintMask = step(RoadUV.y,-1.5);
float TrailMask = saturate(1.-abs(RoadUV.y+1.));
float FineMask = 1.-smoothstep(.05,.29,Blur);
float Edge = abs(RoadUV.x);
float Drift = (Cloud-.5)*.029+(Stone-.5)*.006;
float Groove = abs(abs(frac(RoadUV.x+Drift)-.5)-.173);
float Polish = (1.-smoothstep(.016,.117,Groove))*LaneMask;
float Joint = abs(frac(RoadUV.x+.492+Drift*.48)-.5);
float Seal = (1.-smoothstep(.002,.005+.047*Blur,Joint))*LaneMask*FineMask;
float Proximity = smoothstep(1.88,2.22,Edge)*step(1.5,RoadUV.y)*LaneMask;
float OffRoad = Edge+(Cloud-.5)*.18;
float Rut = 1.-smoothstep(.06,.54,min(abs(OffRoad-2.26),abs(OffRoad-4.10)));
float SoilTone = .84+Cloud*.21+Stone*.071;
float Fissure = abs(Cloud-.49+(Stone-.5)*.17);
float Cracks = (1.-smoothstep(.001,.008+Blur*.14,Fissure))*smoothstep(.54,.86,Moisture)*FineMask;
float Surface = 1.04 + Grain*.085 + (Cloud-.5)*.18 + (Stone-.5)*.21*FineMask;
Surface *= 1.+(2.*FinishMap.r-1.)*(1.-.64*PaintMask);
Surface -= Polish*(.069+.113*Cloud)+Seal*(.092+.139*Moisture)+Cracks*.24;
// Each city block has its own lane wear, short rectangular repairs and
// wheel marks from queues at the lights. The paired centre lines stay bright.
float City = step(1.5,RoadUV.y)*LaneMask;
float Approach = min(202.-RoadUV.y,RoadUV.y-2.);
float Braking = (1.-smoothstep(16.,58.,Approach))*Polish*City;
float2 Cell = RoadUV*float2(1.,.0481);
float2 Local = frac(Cell)-.5;
float2 Address = frac(floor(Cell)*float2(.39,.147));
float Maintenance = frac((Address.x+11.73)*(Address.y+5.27));
float2 Pad = abs(Local*float2(5.5,20.79)+float2(.76,3.81)*(frac(Maintenance*18.6)-.5));
float Border = max(Pad.x-(.68+Maintenance*.92),Pad.y-(1.13+Maintenance*2.56));
Border += Drift*3.76;
float Repair = City*step(.887,Maintenance)*(1.-smoothstep(-.035,.065+.2*Blur,Border));
float Tar = (1.-smoothstep(.011,.083,abs(Border)))*FineMask;
Surface -= Repair*(.19+Tar*.27)+Braking*(.123+Moisture*.15);
Surface *= 1.-Proximity*(.14+.28*Moisture);
Surface *= lerp(1., SoilTone-.19*Rut+.068*Grain, TrailMask);
float Chip = smoothstep(.61,.91,Stone*.71+Cloud*.29+Grain*.18+Edge*.092);
float Wear = saturate(.12*Cloud+.08*Moisture+Chip*.88)*PaintMask;
float WaterFilm = Wetness*smoothstep(.41,.82,Moisture*.65+Cloud*.28+Proximity*.22+Polish*.088);
float3 Albedo = Painted.rgb * Surface * (1.-Wetness*.17-WaterFilm*.20);
Albedo = lerp(Albedo,float3(.054,.061,.075),Wear);
float Rough = lerp(FinishMap.g+(Stone-.5)*.065-Polish*.094-Seal*.15-.071*Braking-.088*Repair,.305,Wetness);
return float4(Albedo,saturate(lerp(Rough,.098,WaterFilm)+TrailMask*.116));
"""

paving = base + """
float2 Slab = GroundPos/2.85;
float2 EdgeDist = .5-abs(frac(Slab)-.5);
float DistToCut = min(EdgeDist.x,EdgeDist.y);
float Joint = 1.-smoothstep(.001,.004+Blur*.25,DistToCut);
float2 Cell = frac(floor(Slab)*float2(.131,.147));
float Shade = frac((Cell.x+17.12)*(Cell.y+12.72));
float Surface = .99 + (Shade-.5)*.107 + (Cloud-.5)*.09 + (Stone-.5)*.156 + (FinishMap.r-.5)*1.21;
float Chamfer = 1.-smoothstep(.006,.028+Blur*.17,DistToCut);
float Stain = smoothstep(.68,.97,Moisture*.54+Cloud*.46);
Surface *= 1.-(Joint*.48+Chamfer*.11)*(1.-smoothstep(.035,.15,Blur))-Stain*.23;
// Twin stone borders and a narrow ribbed band in the downtown sidewalk.
float2 PerBlock = abs(frac(GroundPos*.005+.5)-.5)*200.;
float Setback = min(PerBlock.x,PerBlock.y);
float Urban = step(abs(GroundPos.x),794.)*step(abs(GroundPos.y),596.);
float Ribs = 1.-smoothstep(.17,.24,abs(Setback-13.04));
float Strip = min(abs(Setback-13.58),abs(Setback-18.84));
float Granite = 1.-smoothstep(.123,.174,Strip);
float Grit = (.64+Stone*.36)*(1.-smoothstep(.025,.17,Blur));
Surface *= 1.-Urban*(Ribs*(.19+.22*Grit)+Granite*.58);
float3 EdgeTone = lerp(1.,float3(1.24,.98,.61),Ribs*Urban);
float WaterFilm = Wetness*smoothstep(.40,.72,Moisture*.61+Cloud*.39);
return float4(Painted.rgb*EdgeTone*Surface*(1.-Wetness*.25),lerp(.44+.44*FinishMap.g,.14,WaterFilm));
"""

glass = """
float3 N = normalize(WindowNormal);
float3 V = normalize(ViewDir);
float3 Reflected = reflect(-V,N);
float Facing = saturate(abs(dot(V,N)));
float Fresnel = pow(1.-Facing,3.);
float2 Window = float2(dot(float2(-N.y,N.x),LocationWS.xy),LocationWS.z)*.01;
float2 Edge = fwidth(Window);
float PaneX = frac(Window.x*.44);
float Recess = 1.-smoothstep(.009,.013+Edge.x*.30,abs(PaneX-.5));
float Louver = smoothstep(.89,.96,frac(Window.y*3.01+.11*V.z));
float2 Panels = frac(floor(Window*float2(.44,.25))*float2(.17,.19));
float Interior = frac((Panels.x+11.4)*(Panels.y+8.3));
float Band = smoothstep(.16,.73,Interior)*Louver*(1.-smoothstep(.005,.12,Edge.y));
float3 Horizon = lerp(float3(.025,.043,.065),float3(.58,.77,.94),
                      smoothstep(-.06,.49,Reflected.z+min(.20,Window.y*.0021)));
// Adjacent towers and a broken cirrus band in each upper pane. Reflection
// directions follow the camera without planar captures on every facade.
float Horizontal = dot(Reflected.xy,float2(-N.y,N.x));
float Azimuth = Horizontal*10.09+dot(LocationWS.xy,float2(.00071,.00093));
float Partition = floor(Azimuth);
float FacingLot = frac((Partition+8.43)*(Partition*.227+.469));
float Silhouette = .017+.55*FacingLot-clamp(Window.y*.0036,0.,.56);
float Skyline = 1.-smoothstep(Silhouette-.018,Silhouette+.018,Reflected.z);
Skyline *= 1.-smoothstep(.36,1.,fwidth(Azimuth));
float Wisps = sin(Reflected.z*17.3+Horizontal*3.8+sin(Horizontal*5.7)*1.22);
Horizon += smoothstep(.31,.94,Wisps)*smoothstep(.13,.36,Reflected.z)*.105;
Horizon = lerp(Horizon,float3(.045,.083,.134)*(.7+FacingLot*.51),Skyline*.78);
float3 Color = Painted.rgb * (.72+.39*Interior+.22*Band);
Color = lerp(Color,Horizon,(.265+.51*Fresnel)*(1.-Darkness*.61));
Color *= 1.-Recess*.49*(1.-smoothstep(.08,.28,Edge.x));
// Storefronts carry local panel coordinates in UV1. Project the view ray
// against a recessed room so display cases, shelves and lights stay in depth.
if (WindowUV.y > 1.5)
{
    float Kind = floor(WindowUV.x*.5);
    float2 UV = saturate(float2(WindowUV.x-2.*Kind,WindowUV.y-2.));
    float2 Axis = float2(-N.y,N.x);
    float2 Ray = -float2(dot(Axis,V.xy)*.41,V.z*.82)/max(.105,Facing);
    float2 Opposite = step(0.,Ray);
    float2 Hit = abs((Opposite-UV)/(abs(Ray)+.00001));
    float Depth = min(1.,min(Hit.x,Hit.y));
    float2 Plane = saturate(UV+Ray*Depth);
    float Back = smoothstep(.997,1.,Depth);
    float Ceiling = step(.999,Plane.y);
    float FloorMask = 1.-step(.001,Plane.y);
    float SideWall = (1.-Back)*(1.-Ceiling-FloorMask);
    float3 Warm = lerp(float3(.69,.48,.27),float3(.38,.58,.72),step(1.5,Kind));
    float3 Room = Warm*(.16+.20*Plane.y)*(.60+.40*Depth);
    Room *= 1.-.34*SideWall;
    float CeilingStrip = step(.59,frac(Plane.x*4.0))*step(.13,Depth)*step(Depth,.91);
    Room = lerp(Room,Warm*(.30+CeilingStrip*.91),Ceiling);
    Room = lerp(Room,Warm*(.12+.029*frac(Plane.x*5.)+.06*Depth),FloorMask);
    float Shelves = step(.24,Plane.y)*step(Plane.y,.68)*step(.07,Plane.x)*step(Plane.x,.93);
    float ShelfEdge = step(.88,frac(Plane.y*7.1));
    float Items = step(.16,frac(Plane.x*18.))*step(.53,frac(Plane.y*7.1+frac(floor(Plane.x*18.)*.67)));
    float3 Products = Warm*(.18*(1.-Items)+ShelfEdge*.65)+Painted.rgb*Items*1.8;
    float2 Art = abs(Plane-float2(.5,.56));
    float Poster = step(Art.x,.29)*step(Art.y,.30);
    float Disc = 1.-smoothstep(.133,.149,length(Art*float2(1.2,.8)));
    float Slash = step(.53,frac(Plane.y*7.+Plane.x*4.1));
    float3 Graphic = lerp(Painted.rgb*1.5,Warm*1.1,Disc+Slash*.19);
    float Display = frac(Kind*.5)*2.;
    Room = lerp(Room,Products,Shelves*(1.-Display)*Back);
    Room = lerp(Room,Graphic,Poster*Display*Back);
    float Frame = step(.016,min(min(UV.x,1.-UV.x),min(UV.y,1.-UV.y)));
    float Rail = 1.-smoothstep(.006,.010,abs(UV.x-.50));
    Room *= (.38+.62*Frame)*(1.-.67*Rail);
    Color = lerp(Color,Room,(.38+.53*Darkness)*(.52+.48*Facing));
}
return float4(Color,lerp(.17,.095,Wetness));
"""

legacy_stunt = """
float3 P = LocationWS*.01;
float3 NM = abs(normalize(TrackNormal));
float3 W = NM * NM * NM * NM;
W /= max(.0001,W.x+W.y+W.z);
float3 Pitch = fwidth(P);
float3 D = abs(frac(P/4.6+.5)-.5);
float3 Seam = (1.-smoothstep(.0008,.003+Pitch*.08,D))*(1.-smoothstep(.04,.27,Pitch));
float3 PanelEdges = max(Seam.yzx,Seam.zxy);
float3 Crystal = frac(floor(P*44.0)*float3(.167,.247,.192));
float3 GrainA = frac((Crystal.yzx*16.71+2.8)*(Crystal.zxy*5.13+1.31))-.5;
float3 Cells = frac(floor(P/4.6)*float3(.267,.129,.392));
float3 PanelTone = frac((Cells.yzx*23.7+7.8)*(Cells.zxy*4.71+3.31))-.5;
float3 Finish = 1.-smoothstep(.012,.083,max(Pitch.yzx,Pitch.zxy));
float3 Tread = abs(frac(P*6.25)-.5);
float3 SmoothXY = smoothstep(.010,.17,Tread.yzx+Tread.zxy);
float3 Wear = 1.10+PanelTone*.058-.28*PanelEdges+(GrainA*.54-(1.-SmoothXY)*.23)*Finish;
float Edge = dot(W,PanelEdges);
float Tone = dot(W,Wear);
return float4(Painted.rgb*Tone*(1.-.26*Wetness),lerp(.565+.125*Edge,.18,Wetness));
"""

stunt = """
// U follows the centreline in metres, V is signed distance across the deck
// or along the wall of a pipe. The panels stay registered through inversions.
float2 Q = DeckUV.xy;
float2 Pixel = fwidth(Q);
float Blur = max(Pixel.x,Pixel.y);
float Fine = 1.-smoothstep(.014,.091,Blur);
float Close = 1.-smoothstep(.06,.35,Blur);
float Mid = 1.-smoothstep(.29,.88,Blur);
// The bonded grip coat filters down through real mip levels at speed.
float Grain = 2.*FinishMap.r-1.;
float Polish = sin(Q.x*16.31+Q.y*96.72)*Fine;
float2 GroundPos = Q;
""" + noise("Scuff", .51, 82.13) + noise("Wash", .147, 53.16) + """
float2 Span = float2(4.8,3.6);
float2 Index = floor(Q/Span);
float2 UV = frac(Q/Span);
float2 Dist = (.5-abs(UV-.5))*Span;
float Gap = min(Dist.x,Dist.y);
float2 Cell = frac(Index*float2(.14379,.20793));
float Tint = frac((Cell.x+21.21)*(Cell.y+7.83));
float Slot = (1.-smoothstep(.012,.024+.19*Blur,Gap))*Close;
float Edge = (1.-smoothstep(.017,.094+.16*Blur,Gap))*Mid;
float Rim = (1.-smoothstep(.005,.025+.22*Blur,abs(Gap-.087)))*Close;
float Corner = abs(Dist.x+Dist.y-.412);
float Mitre = (1.-smoothstep(.008,.038+.18*Blur,Corner))*Close;
float2 Screw = Dist-float2(.19,.19);
float Bolt = (1.-smoothstep(.047,.067,length(Screw)))*Close;
float Cap = (1.-smoothstep(.021,.036,length(Screw)))*Close;
// Recessed staggered perforations live inside solid rolled borders.
// Their coverage fades before a hole can shrink below a screen pixel.
float2 Lattice = Q/float2(.166,.141);
Lattice.x += frac(floor(Lattice.y)*.5);
float2 Hole = frac(Lattice)-.5;
float Radial = length(Hole*float2(1.,1.17));
float Punched = smoothstep(.18,.26,Gap)*Fine;
float Cavity = (1.-smoothstep(.145,.245,Radial))*Punched;
float Lip = (1.-smoothstep(.021,.082,abs(Radial-.27)))*Punched;
float Stripe = 1.-smoothstep(.049,.076+.16*Blur,abs(Dist.y-.312));
float Kick = 1.-smoothstep(.013,.034+.18*Blur,abs(Dist.y-.443));
float Wear = abs(abs(frac(Q.y/4.31+.5)-.5)*4.31-.81+(Scuff-.5)*.19);
float Rubber = (1.-smoothstep(.084,.36,Wear))*smoothstep(.17,.79,Wash);
float Abrade = (Scuff-.5)*.155+(Wash-.5)*.087;
float Tone = 1.14+(Tint-.5)*.134+Grain*.86+Polish*.047+Abrade;
Tone *= 1.-.22*Edge-.42*Slot-.24*Mitre+.24*Rim;
Tone *= 1.-Cavity*.69+Lip*(.19-Hole.y*.42)-Bolt*.42+Cap*.91;
Tone *= 1.-.19*Rubber-.19*Stripe*Mid+.21*Kick*Close;
float3 Surface = Painted.rgb*Tone;
// Twin slashes are stamped in the service bands every ten panels. Their
// low contrast leaves the brighter navigation, boost and brake paint clear.
float2 Tag = float2(frac(Q.x/48.-.23)*48.-24.,abs(Q.y)-5.4);
float Slope = Tag.x-.61*Tag.y;
float Slash = 1.-smoothstep(.18,.236+.17*Blur,abs(abs(Slope)-.357));
float Stamp = Slash*(1.-smoothstep(.64,.71+.25*Blur,abs(Tag.y)))*Mid;
float Damage = saturate(.87+Grain*.81+.23*Scuff-.39*Rubber);
float3 Mark = lerp(float3(.25,.35,.41),float3(.36,.48,.45),step(0.,Slope));
Surface = lerp(Surface,Mark,Stamp*Damage*.58);
float Rain = Wetness*saturate(.36+Wash*.68+Scuff*.21-Edge*.25);
float Rough = .575+.11*Edge+.09*Cavity-.065*Rubber-.052*Stamp-.039*Polish+.51*(FinishMap.g-.71);
Rough = lerp(Rough,.213,Rain);
Rough = lerp(Rough,max(.43,Rough+.056),Darkness);
return float4(Surface*(1.-.23*Rain),saturate(Rough));
"""

masonry = """
// Axis-aligned rendered brickwork. Use absolute height for the running bond
// so adjoining construction sections share their courses and weathering.
float3 SamplePos = LocationWS*.01;
float3 Axis = abs(TrackNormal);
float2 Wall = Axis.x>Axis.y ? SamplePos.yz : SamplePos.xz;
float2 GroundPos = Axis.z>.71 ? SamplePos.xy : Wall;
float2 Pixel = fwidth(GroundPos);
float Blur = max(Pixel.x,Pixel.y);
""" + noise("Patina", .23, 7.17) + noise("Pitting", 31.6, 9.04) + """
float2 Cell = GroundPos / float2(.42,.168);
Cell.x += .5*step(.49,frac(floor(Cell.y)*.5));
float2 Rand = frac(floor(Cell)*float2(.13197,.17319));
Rand += dot(Rand.yx,Rand.xy+33.63);
float BrickTone = frac(Rand.x*Rand.y);
float2 Edge = (.5-abs(frac(Cell)-.5))*float2(.42,.168);
float Joint = min(Edge.x,Edge.y)+.0035*(Pitting-.5);
float BlurEdge = clamp(Blur*.54,.002,.035);
float Mortar = (1.-smoothstep(.006-BlurEdge,.009+BlurEdge,Joint));
float Shadow = 1.-smoothstep(.006,.018+BlurEdge,Joint);
float Fade = 1.-smoothstep(.044,.155,Blur);
float Wear = 1.+.25*(Patina-.5)+.22*(Pitting-.5)*(1.-smoothstep(.018,.067,Blur));
float3 Fired = Painted.rgb*Wear*(1.+.36*(BrickTone-.5)*Fade-.27*Shadow*Fade);
float3 Grout = lerp(float3(.205,.192,.167),Painted.rgb,.29)*Wear;
float3 Tone = lerp(Fired,Grout,lerp(.084,Mortar*.82,Fade));
float Water = Wetness*(.44+.23*Patina+.22*Axis.z);
return float4(Tone*(1.-Water*.36),lerp(.84-Mortar*.08,.28,Water));
"""

normal = """
float2 Pos = LocationWS.xy*.01;
float2 SizeXY = fwidth(Pos);
float Weight = 1.-smoothstep(.02,.12,max(SizeXY.x,SizeXY.y));
float2 G = frac(floor(Pos*50.)*float2(.51431,.10713));
G += dot(G.yx,G.xy+26.6);
float2 XY = (frac(float2(G.x*G.y,G.x*(G.y+1.52)))-.5)*Weight*(.13-.09*Wetness);
return normalize(float3(XY,1.));
"""

soil = """
float2 GroundPos = LocationWS.xy*.01;
float2 Pitch = fwidth(GroundPos);
float Blur = max(Pitch.x,Pitch.y);
""" + noise("Patch", .071, 32.14) + noise("Turf", .79, 37.2) + noise("Fine", 8.4, 12.15) + noise("Mesa", .0067, 19.74) + noise("Erosion", .0213, 7.49) + """
float Sand = smoothstep(.28,.59,Painted.r);
float Dry = smoothstep(-.08,1.17,LocationWS.z*.01+Turf*.32);
float Ripple = sin(dot(GroundPos,float2(2.1,6.5))+Patch*7.+Turf*.52);
float SandComb = Sand*Ripple*(1.-smoothstep(.095,.76,Blur))*.027;
float Cover = 1.+(Patch-.5)*.27+(Turf-.5)*.14*(1.-smoothstep(.67,2.,Blur));
Cover += (Fine-.5)*.31*(1.-smoothstep(.08,.28,Blur))+SandComb;
float3 Albedo = Painted.rgb * Cover * lerp(.51,1.,Dry) * (1.-Wetness*.18);
// Bedding is projected by elevation. Changes in dip over hundreds of metres
// keep each exposed cliff continuous, including the far side of the bay.
float Altitude = LocationWS.z*.01;
float Level = abs(TrackNormal.z);
float Steep = 1.-smoothstep(.57,.91,Level);
float Upland = smoothstep(18.,80.,Altitude);
float Stone = saturate(Steep*(.46+Upland*.64)+Upland*.18);
float Ochre = smoothstep(.035,.31,Painted.r-Painted.b);
float Snow = smoothstep(.44,.72,Painted.b)*Upland;
float Fold = Altitude + dot(GroundPos,float2(.051,.033))+Mesa*27.+Erosion*5.1+Patch*1.22;
float Coarse = sin(Fold*.266+Erosion*1.64);
float Pale = smoothstep(.29,.89,Coarse);
float Narrow = smoothstep(.04,.79,sin(Fold*1.21+Coarse*3.07));
float Fractures = smoothstep(.27,.81,Erosion*.84+Patch*.26);
float Detail = 1.-smoothstep(1.,4.,fwidth(Fold));
// Two oblique coordinate systems carry broken stone and moss down the
// steep walls. They also vary continuously at the edge of each terrain tile.
float2 Tilt = GroundPos + float2(.82,-.53)*Altitude;
float2 Dip = GroundPos.yx + float2(.32,.73)*Altitude;
""" + noise("Fault", .039, 11.47).replace("GroundPos", "Tilt") + noise("Talus", .167, 21.23).replace("GroundPos", "Dip") + """
float Joint = abs(Fault-.51+.14*(Talus-.5)+.06*(Patch-.5));
float Split = (1.-smoothstep(.014,.075+fwidth(Joint),Joint))*(1.-smoothstep(.65,4.,Blur));
float Dapple = saturate(.49*Fractures+.21*Patch+.43*Fault+.21*Talus-.18);
float3 Basalt = lerp(float3(.45,.49,.58),float3(1.13,1.11,1.03),Dapple);
Basalt *= 1.-Split*.31;
float3 Bedding = lerp(float3(.72,.66,.61),float3(1.15,1.12,1.04),Pale);
Bedding *= .91+.11*Mesa+(Narrow-.5)*Detail*.12;
float3 Strata = lerp(Basalt,Bedding,.06+.39*Ochre);
float Moss = smoothstep(.63,.87,Fault*.72+Erosion*.42+Talus*.17)*(1.-Ochre);
Strata = lerp(Strata,Strata*float3(.48,.78,.49),Moss*.8);
Albedo *= lerp(1.,Strata,Stone*(1.-.73*Snow));
float Drift = saturate(.38+Mesa*.92+.42*Erosion+.17*Patch);
float3 Forest = lerp(float3(.54,.67,.63),float3(1.08,1.07,.92),smoothstep(.14,.83,Mesa*.66+Erosion*.34));
float Grass = smoothstep(.011,.12,Painted.g-Painted.r)*(1.-Snow);
Albedo *= lerp(1.,Forest,Grass*Dry);
Albedo *= lerp(1.,lerp(float3(.58,.75,.93),float3(1.03,1.03,1.),Drift),Snow);
// Project two refracted wave patterns on submerged sand. Fade to the
// original ground shader at grazing angles and near the water line.
[branch]
if (LocationWS.z < -7. && Blur < 1.8)
{
    float DepthFade = smoothstep(.07,2.8,-LocationWS.z*.01) * (1.-smoothstep(.36,1.8,Blur));
    float2 P = GroundPos*.47;
    float4 Wave = sin(P.x*float4(.63,-.49,.89,1.03) + P.y*float4(.95,.76,-.36,.36)
                      + AuroraTime*float4(-.52,.73,.49,-.82));
    float2 Warp = P + Wave.xy*.92 + Wave.zw*.57;
    float4 Lens = sin(Warp.x*float4(.63,1.78,1.28,-1.87)+Warp.y*float4(1.74,.72,-1.09,.49)
                      + AuroraTime*float4(.58,-.63,.41,.72));
    float2 Creases = abs(Lens.xy + Lens.zw*.44 + Wave.yx*.42);
    float Band = 1.-smoothstep(.018,.16+Blur*.31,min(Creases.x,Creases.y));
    float Focus = (.3+Patch*.44+Wave.w*.17) * Band;
    Albedo *= 1.+DepthFade*(Focus*float3(.77,1.05,1.17)+Wave.y*.091-.052);
}
return float4(Albedo,lerp(.29,.84,Dry)-Wetness*.11);
"""

frost = """
float2 P = LocationWS.xy*.01;
float Blur = max(fwidth(P.x),fwidth(P.y));
float2 GroundPos = P;
""" + noise("Drift", .102, 74.37) + noise("Grain", 6.64, 31.22) + noise("Wind", .68, 13.19) + """
float Detail = 1.-smoothstep(.12,.42,Blur);
float3 Base = Painted.rgb;
float Powder = .90+(Drift-.45)*.162+(Grain-.52)*Detail*.264;
float Ridge = sin(P.x*2.42+P.y*4.14+Drift*13.+Wind*1.1);
float Windward = sin(dot(P,float2(.73,.32))+Drift*5.42+Wind*.61);
Powder += Ridge*.052*(1.-smoothstep(.16,.85,Blur))+Windward*.044;
float Trail = saturate(RoadUV.y);
float Lane = RoadUV.x + (Drift-.5)*.48;
float Pair = min(abs(Lane),abs(abs(Lane)-3.14));
float Channel = abs(Pair-.61);
float Rut = 1.-smoothstep(.057,.216,Channel);
float Lip = 1.-smoothstep(.014,.082,abs(Channel-.218));
float TrailWidth = 1.-smoothstep(6.1,9.86,abs(Lane));
float Packed = Trail*TrailWidth*(1.-smoothstep(.17,.36,Pair));
float Groove = smoothstep(.23,.91,sin(Lane*28.+Drift*1.9))*(1.-smoothstep(.026,.13,Blur));
float Cut = Trail*(.54+Wind*.54)*Rut*(1.-smoothstep(.12,.99,Blur));
Powder += Trail*Lip*.086*Detail-Packed*(.059+.104*Groove)-Cut*.15;
float3 Drifts = lerp(float3(.76,.88,1.),1.,smoothstep(-.87,.24,Windward));
float3 Albedo = Base*Powder*Drifts*lerp(1.,float3(.69,.82,.98),Cut);
float Gloss = .85-.14*Wetness-.108*Cut-.06*Packed;
[branch]
if (RoadUV.y<-.25)
{
    float2 G = P*.173 + (Wind-.5)*.069;
    float2 F = frac(G);
    float H = 20.,K = 20.;
    [unroll] for(int a=-1;a<=1;++a)
    [unroll] for(int b=-1;b<=1;++b)
    {
        float2 Cell = floor(G)+float2(a,b);
        float3 Hash = frac(Cell.xyx*float3(.1031,.11369,.13787));
        Hash += dot(Hash,Hash.yzx+19.19);
        float2 Spot = frac((Hash.xx+Hash.yz)*Hash.zy);
        float2 Delta = float2(a,b)+Spot*.77+.12-F;
        float Metric = dot(Delta,Delta);
        K=min(K,max(H,Metric));
        H=min(H,Metric);
    }
    float Crack = 1.-smoothstep(.003,.019+.07*Blur,K-H);
    float Shine = smoothstep(.76,.92,Grain)*Detail;
    float Vein = Crack*(.28+.72*Wind)*(1.-smoothstep(.12,1.14,Blur));
    Albedo=lerp(Base*(.87+Drift*.27+Wind*.048),float3(.82,.95,1.),Vein*.56+Shine*.13);
    Gloss=.17+.21*Vein+.072*Drift;
}
return float4(Albedo,Gloss);
"""

ocean = """
float2 GroundPos = LocationWS.xy*.01;
float2 Pitch = fwidth(GroundPos);
float Blur = max(Pitch.x,Pitch.y);
float Depth = max(-.3,DepthUV.x+LocationWS.z*.01);
float T = AuroraTime;
GroundPos += float2(.51,.22)*T;
""" + noise("Swell", .062, 9.1) + noise("Froth", .41, 51.53) + """
float Chop = (sin(dot(GroundPos,float2(.47,.12))+Swell*4.1+.63*T)+
              sin(dot(GroundPos,float2(.1,-.27))+Froth-.86*T))*.25+.5;
float Shore = 1.-smoothstep(.04,1.81,abs(Depth));
float Wash = smoothstep(.21,.74,Froth*.51+Chop*.56+sin(Depth*8.-1.7*T+Swell*3.0)*.31);
float Swash = Shore * (.26+.64*Wash);
float Crests = smoothstep(.82,.97,Chop*.66+Froth*.34)*(.23+.61*Wetness);
float Foam = max(Swash,Crests)*(1.-smoothstep(.92,4.3,Blur));
float3 Water = lerp(Painted.rgb,float3(.01,.178,.247),.16);
Water *= .91+(Swell-.42)*.33+(Froth-.5)*.09;
float Facing = saturate(abs(ViewDir.z));
Water = lerp(Water,float3(.17,.37,.46),(1.-Facing)*(1.-Facing)*.24);
float3 Tint = lerp(Water,float3(.81,.94,.93),Foam);
return float4(Tint,.22+.17*Foam+Wetness*.065);
"""

sea_normal = """
float2 P = LocationWS.xy*.01;
float F = max(fwidth(P.x),fwidth(P.y));
float T = AuroraTime;
float4 Broad = cos(P.x*float4(1.04,.43,1.72,-1.98)+P.y*float4(.43,-.81,-.38,-1.42)+T*float4(-1.7,1.1,-2.5,2.3));
float2 Slope = float2(dot(Broad,float4(.047,.019,.037,-.026)),dot(Broad,float4(.024,-.056,-.009,-.032)));
float4 Tight = cos(P.x*float4(5.8,1.61,-4.93,8.14)+P.y*float4(1.81,6.23,4.18,3.1)+T*float4(-3.1,2.9,-4.3,3.1));
float2 Fine = float2(Tight.x-Tight.z*.46+Tight.w*.66,Tight.y+Tight.z*.84+Tight.w*.21)*.032;
Slope = Slope*(1.-smoothstep(.59,4.2,F))+Fine*(1.-smoothstep(.055,.46,F));
return normalize(float3(Slope*(1.+.72*Wetness),1.));
"""


tiles = {
    # Map name, physical span in metres, slope strength
    "Road": ("Aggregate", (5.12, 5.12), .82),
    "Paving": ("Aggregate", (3.44, 3.44), .42),
    "Deck": ("Aggregate", (4.51, 4.51), .56),
    "Timber": ("Timber", (1.28, 2.56), .86),
    "Slate": ("Slate", (1.92, 1.92), 1.),
    "CutStone": ("Masonry", (3.84, 3.20), .94)
}

tile_projection = """
float3 Axis = abs(FaceNormal);
float2 Wall = Axis.x>Axis.y ? LocationWS.yz : LocationWS.xz;
float2 Metres = (Axis.z>max(Axis.x,Axis.y) ? LocationWS.xy : Wall)*.01;
"""

slate_projection = """
// Orient the tile chutes down each pitch of the hipped roofs. The dominant
// horizontal normal also selects the matching running direction on fascias.
bool AcrossX = abs(FaceNormal.x)>abs(FaceNormal.y);
float Direction = (AcrossX ? FaceNormal.x : FaceNormal.y)<0. ? -1. : 1.;
float2 Plan = AcrossX ? LocationWS.yx : LocationWS.xy;
float Rise = abs(FaceNormal.z)>.66 ? Plan.y*Direction : -LocationWS.z;
float2 Metres = float2(Plan.x,Rise)*.01;
"""

tile_finish = """
float3 Albedo = Painted.rgb*2.*FinishMap.r;
return float4(Albedo,FinishMap.g);
"""

tile_normal = """
// UV-aligned tangents also work on inverted race decks whose procedural mesh
// has no authored tangent stream. The UV scale cancels under normalization.
float3 PX = ddx(LocationWS), PY = ddy(LocationWS);
float2 UX = ddx(TileUV), UY = ddy(TileUV);
float3 U = UY.y*PX-UX.y*PY;
float3 V = UX.x*PY-UY.x*PX;
float Side = sign(UX.x*UY.y-UX.y*UY.x);
U *= Side*rsqrt(max(1.e-16,dot(U,U)));
V *= Side*rsqrt(max(1.e-16,dot(V,V)));
float2 Slope = (FinishMap.ba-.5)*STRENGTH;
BEVEL
return normalize(FaceNormal*FacingSign + (Slope.x*U+Slope.y*V)*(1.-.72*Wetness));
"""

deck_bevel = """
float2 Span = float2(4.8,3.6);
float2 Rel = frac(DeckUV/Span)-.5;
float2 Dist = (.5-abs(Rel))*Span;
float2 SizeUV = fwidth(DeckUV);
float Weight = 1.-smoothstep(.022,.126,max(SizeUV.x,SizeUV.y));
float2 Edge = 1.-smoothstep(.012,.065,Dist);
float2 Screw = Dist-float2(.19,.19);
float Collar = 1.-smoothstep(.005,.025,abs(length(Screw)-.051));
Slope += sign(Rel)*Weight*(.23*Edge - Screw*Collar*4.7);
"""

lantern = """
// Paper fibers, bamboo ribs and the soft centre of the inner lamp. The
// shell transmits the emissive core built into the lantern geometry.
float2 Wall = float2(LocationWS.x+LocationWS.y,LocationWS.z);
float2 GrainPos = frac(floor(Wall*float2(.46,2.8))*float2(.3143,.0211));
float Fiber = frac((GrainPos.x+17.41)*(GrainPos.y+9.81))-.5;
float Width = fwidth(Wall.y);
float RibDist = abs(frac(Wall.y/3.8)-.5);
float Rib = (1.-smoothstep(.022,.072+Width*.08,RibDist))*(1.-smoothstep(.6,2.7,Width));
float Light = .61+.39*saturate(abs(dot(ViewDir,FaceNormal)));
float3 Glow = Painted.rgb*float3(2.82,2.43,2.07)*Light;
Glow *= 1.-.45*Rib+Fiber*.14*(1.-smoothstep(.16,.48,Width));
return float4(Glow,.76+.15*Rib);
"""

blossom = """
// Slight pigment differences avoid repeating identical petals across trees.
float3 Blush = lerp(float3(.99,.76,.83),float3(1.02,1.22,1.17),Seed);
return float4(Tint.rgb*Blush,.67);
"""

crown = """
// Three projections preserve the petal scale across the irregular canopy.
// Keep a denser core and break up the silhouette as the view becomes oblique.
float3 N = normalize(FaceNormal);
float3 W = N*N;
W = W*W*W;
W /= max(.0001,W.x+W.y+W.z);
float4 Petals = CrownX*W.x + CrownY*W.y + CrownZ*W.z;
float Rim = 1.-saturate(abs(dot(N,ViewDir)));
float3 Footprint = fwidth(LocationWS);
float Fade = smoothstep(7.,23.,max(Footprint.x,max(Footprint.y,Footprint.z)));
float Mask = Petals.a - .27*Rim*Rim*(1.-Fade);
float3 Petal = lerp(Painted.rgb,float3(1.,.73,.84),Petals.g*.68);
Petal *= .43 + 1.09*Petals.r;
return float4(lerp(Petal,float3(1.,.42,.077),Petals.b),Mask);
"""


def dimension(n):
    for name in dir(u.CustomMaterialOutputType):
        if name.upper().replace("_", "").endswith("FLOAT" + str(n)):
            return getattr(u.CustomMaterialOutputType, name)
    raise RuntimeError("Could not find float" + str(n) + " material pin type")


def build(name, code, metallic, lanes=False, windows=False, bump=False, triplanar=False, waves=False):
    selected = os.environ.get("OD_SURFACES", "")
    if selected and name not in selected.split(","):
        return
    standalone = {"Deck": "Stunt", "Timber": "Timber", "Slate": "Slate",
                  "CutStone": "Masonry", "Paper": "Paper", "Blossom": "Blossom", "Crown": "Crown"}
    key = "M_" + standalone.get(name, "Aurora" + name)
    path = folder + "/" + key
    if A.does_asset_exist(path):
        material = A.load_asset(path)
    else:
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(key, folder, u.Material, u.MaterialFactoryNew())
    E.delete_all_material_expressions(material)
    material.set_editor_property("two_sided", True)
    if name in tiles:
        material.set_editor_property("tangent_space_normal", False)
    if name == "Paper":
        material.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    if name == "Blossom":
        material.set_editor_property("used_with_instanced_static_meshes", True)
    if name == "Crown":
        material.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        material.set_editor_property("opacity_mask_clip_value", .42)
        foliage = next(getattr(u.MaterialShadingModel, k) for k in dir(u.MaterialShadingModel)
                       if k.upper().replace("_", "") == "MSMTWOSIDEDFOLIAGE")
        material.set_editor_property("shading_model", foliage)

    def node(kind, x, y):
        return E.create_material_expression(material, getattr(u, "MaterialExpression" + kind), x, y)

    def connect(origin, dest, socket):
        source, output_name = origin if isinstance(origin, tuple) else (origin, "")
        if not E.connect_material_expressions(source, output_name, dest, socket):
            raise RuntimeError("Cannot connect " + key + " pin " + socket)

    def output(origin, prop):
        if not E.connect_material_property(origin, "", getattr(P, "MP_" + prop)):
            raise RuntimeError("Cannot connect " + key + " to " + prop)

    def scalar(label, y):
        param = node("ScalarParameter", -1350, y)
        param.set_editor_property("parameter_name", label)
        param.set_editor_property("default_value", 0.)
        return param

    def custom(src, pins, count, offset, x=-875):
        expr = node("Custom", x, offset)
        inputs = []
        for label in pins:
            pin = u.CustomInput()
            pin.set_editor_property("input_name", label)
            inputs.append(pin)
        expr.set_editor_property("inputs", inputs)
        expr.set_editor_property("code", src)
        expr.set_editor_property("description", "Aurora " + name)
        expr.set_editor_property("output_type", dimension(count))
        for label, origin in pins.items():
            connect(origin, expr, label)
        return expr

    def sample(label, uv, y):
        tex = node("TextureSample", -1600, y)
        tex.set_editor_property("texture", A.load_asset(folder + "/T_" + label))
        sampler = next(getattr(u.MaterialSamplerType, k) for k in dir(u.MaterialSamplerType)
                       if k.upper().replace("_", "") == "SAMPLERTYPELINEARCOLOR")
        tex.set_editor_property("sampler_type", sampler)
        connect(uv, tex, "")  # first pin is the UV input
        return tex, "RGBA"

    loc = node("WorldPosition", -1350, -550)
    damp = scalar("Wetness", -245)
    pins = {"LocationWS": loc, "Wetness": damp, "Painted": node("VertexColor", -1350, 0)}
    if windows:
        pins["ViewDir"] = node("CameraVectorWS", -1350, 250)
        pins["WindowNormal"] = node("PixelNormalWS", -1350, 410)
        pins["Darkness"] = scalar("Darkness", 565)
        coord = node("TextureCoordinate", -1350, 740)
        coord.set_editor_property("coordinate_index", 1)
        pins["WindowUV"] = coord
    if lanes:
        coord = node("TextureCoordinate", -1350, 270)
        coord.set_editor_property("coordinate_index", 1)
        pins["RoadUV"] = coord
    if triplanar:
        pins["TrackNormal"] = node("PixelNormalWS", -1350, 275)
    if name == "Deck":
        pins["DeckUV"] = node("TextureCoordinate", -1350, 488)
        pins["Darkness"] = scalar("Darkness", 672)
    if name in tiles:
        label, span, strength = tiles[name]
        face = node("VertexNormalWS", -2270, 180)
        if name == "Deck":
            source = "float2 Metres = DeckUV;"
            coords = {"DeckUV": pins["DeckUV"]}
        elif name in ("Road", "Paving"):
            source = "float2 Metres = LocationWS.xy*.01;"
            coords = {"LocationWS": loc}
        else:
            source = slate_projection if name == "Slate" else tile_projection
            coords = {"LocationWS": loc, "FaceNormal": face}
        uv_code = source + "\nreturn Metres/float2(%s,%s);" % span
        uv = custom(uv_code, coords, 2, -230, -1950)
        pins["FinishMap"] = sample(label, uv, 940)
        inputs = {"LocationWS": loc, "FaceNormal": face, "FacingSign": node("TwoSidedSign", -1290, 1320),
                  "TileUV": uv, "FinishMap": pins["FinishMap"], "Wetness": damp}
        if name == "Deck":
            inputs["DeckUV"] = pins["DeckUV"]
        normals = tile_normal.replace("STRENGTH", str(strength)).replace("BEVEL", deck_bevel if name == "Deck" else "")
        output(custom(normals, inputs, 3, 615), "NORMAL")
    if name == "Paper":
        pins["FaceNormal"] = node("VertexNormalWS", -1350, 280)
        pins["ViewDir"] = node("CameraVectorWS", -1350, 467)
    if name == "Blossom":
        tint = node("VectorParameter", -1350, 310)
        tint.set_editor_property("parameter_name", "Tint")
        tint.set_editor_property("default_value", u.LinearColor(1., .49, .62, 1.))
        pins = {"Tint": tint, "Seed": node("PerInstanceRandom", -1350, 680)}
    if name == "Crown":
        pins["FaceNormal"] = node("VertexNormalWS", -1350, 280)
        pins["ViewDir"] = node("CameraVectorWS", -1350, 467)
        for i, (axis, plane) in enumerate(zip("XYZ", ("yz", "xz", "xy"))):
            y = 700 + i * 390
            uv = custom("return LocationWS." + plane + "/480.;", {"LocationWS": loc}, 2, y, -1950)
            pins["Crown" + axis] = sample("Crown", uv, y)
    if waves:
        pins["ViewDir"] = node("CameraVectorWS", -1350, 210)
        coord = node("TextureCoordinate", -1350, 395)
        coord.set_editor_property("coordinate_index", 1)
        pins["DepthUV"] = coord
    if waves or name == "Soil":
        timer = node("Time", -1350, 590)
        pins["AuroraTime"] = timer

    surface = custom(code, pins, 4, -390)
    props = ("EMISSIVE_COLOR", "OPACITY") if name == "Paper" else ("BASE_COLOR", "ROUGHNESS")
    if name == "Crown":
        props = ("BASE_COLOR", "OPACITY_MASK")
        rough = node("Constant", -460, 216)
        rough.set_editor_property("r", .77)
        output(rough, "ROUGHNESS")
        output(custom("return Petal.rgb*.54;", {"Petal": surface}, 3, 322), "SUBSURFACE_COLOR")
        output(custom("return Petal.rgb*.118;", {"Petal": surface}, 3, 535), "EMISSIVE_COLOR")
    for y, channels, prop in [(-355, "rgb", props[0]), (-125, "a", props[1])]:
        mask = node("ComponentMask", -460, y)
        for ch in "rgba":
            mask.set_editor_property(ch, ch in channels)
        connect(surface, mask, "")
        output(mask, prop)
    if name != "Paper":
        metal = node("Constant", -460, 75)
        metal.set_editor_property("r", float(metallic))
        output(metal, "METALLIC")
    if name == "Blossom":
        output(custom("return Petal.rgb*.068;", {"Petal": surface}, 3, 204), "EMISSIVE_COLOR")
    if name == "Deck":
        shine = "return lerp(.43,.23,saturate(Darkness));"
        output(custom(shine, {"Darkness": pins["Darkness"]}, 1, 148), "SPECULAR")
    if windows:
        glow = "return InteriorLit.rgb * step(1.5,Pane.y) * Darkness * .79;"
        inputs = {"InteriorLit": surface, "Pane": pins["WindowUV"], "Darkness": pins["Darkness"]}
        output(custom(glow, inputs, 3, 195), "EMISSIVE_COLOR")
    if bump:
        output(custom(normal, {"LocationWS": loc, "Wetness": damp}, 3, 160), "NORMAL")
    if waves:
        output(custom(sea_normal, {"LocationWS": loc, "Wetness": damp, "AuroraTime": timer}, 3, 210), "NORMAL")
    E.recompile_material(material)
    if not A.save_loaded_asset(material, False):
        raise RuntimeError("Failed to save " + path)
    u.log("Port Aurora generated " + path)


if not A.does_directory_exist(folder):
    A.make_directory(folder)
if os.environ.get("OD_BAKE_MAPS"):
    import_tiles()
build("Road", road, .01, lanes=True)
build("Paving", paving, .005)
build("Glass", glass, .41, windows=True)
build("Stunt", legacy_stunt, .18, triplanar=True)
build("Deck", stunt, .24)
build("Masonry", masonry, .004, triplanar=True)
build("Soil", soil, .02, bump=True, triplanar=True)
build("Ocean", ocean, .23, waves=True)
build("Frost", frost, .023, lanes=True)
build("Timber", tile_finish, 0.)
build("Slate", tile_finish, 0.)
build("CutStone", tile_finish, 0.)
build("Paper", lantern, 0.)
build("Blossom", blossom, 0.)
build("Crown", crown, 0.)
