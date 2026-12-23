"""Overdrive's real-time sky, weather and soft particle materials. No imported textures."""
import unreal as ue
E=ue.MaterialEditingLibrary
A=ue.EditorAssetLibrary
P=ue.MaterialProperty

def begin(name, transparent=False, additive=False):
    global m
    path='/Game/Materials/'+name
    m=A.load_asset(path) if A.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Materials',ue.Material,ue.MaterialFactoryNew())
    E.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('shading_model',ue.MaterialShadingModel.MSM_UNLIT)
    if transparent:
        m.set_editor_property('blend_mode',ue.BlendMode.BLEND_ADDITIVE if additive else ue.BlendMode.BLEND_TRANSLUCENT)

def node(kind,x,y):
    return E.create_material_expression(m,getattr(ue,'MaterialExpression'+kind),x,y)
def put(a,b,pin,out=''):
    if not E.connect_material_expressions(a,out,b,pin): raise RuntimeError('pin '+pin)
def val(a,pin):
    if not E.connect_material_property(a,'',getattr(P,'MP_'+pin)):raise RuntimeError('output '+pin)
def scalar(name,y):
    n=node('ScalarParameter',-1050,y)
    n.set_editor_property('parameter_name',name)
    n.set_editor_property('default_value',0)
    return n
def custom(code,fields,dim=3,y=0):
    h=node('Custom',-510,y)
    pins=[]
    for label in fields:
        i=ue.CustomInput()
        i.set_editor_property('input_name',label)
        pins.append(i)
    h.set_editor_property('inputs',pins)
    h.set_editor_property('code',code)
    h.set_editor_property('output_type',next(getattr(ue.CustomMaterialOutputType,k) for k in dir(ue.CustomMaterialOutputType) if k.upper().replace('_','').endswith('FLOAT'+str(dim))))
    for label,x in fields.items():
        if isinstance(x,tuple):put(x[0],h,label,x[1])
        else:put(x,h,label)
    return h
def finish():
    E.recompile_material(m)
    A.save_loaded_asset(m,False)
    ue.log('OD_SKY created '+m.get_name())

begin('M_TradeWinds')
# The gradient follows the current sun setting. The cloud field is evaluated
# along the viewing ray, so movement across the island never exposes an edge.
sky="""
struct Field {
    float noise(float2 p) {
        float2 c=floor(p), d=frac(p);
        d=d*d*(3.0-2.0*d);
        float4 x=frac((c.x+float4(0,1,0,1))*.1239);
        float4 y=frac((c.y+float4(0,0,1,1))*.1673);
        float4 h=frac((x+17.1)*(y+x+1.19)*(x-y+13.81));
        return lerp(lerp(h.x,h.y,d.x),lerp(h.z,h.w,d.x),d.y);
    }
    float layers(float2 p) {
        float v=.54*noise(p);
        p=mul(float2x2(1.64,-1.22,1.22,1.64),p);
        v+=.255*noise(p+2.52);
        p=mul(float2x2(1.44,-1.55,1.55,1.44),p);
        v+=.128*noise(p+4.1);
        return v+.067*noise(p*2.071+6.73)+.035*noise(p*4.21);
    }
};
Field f;
float3 dir=-normalize(Eye);
float2 uv=dir.xy*(2.55/(max(0,dir.z)+.125));
uv+=float2(.012,-.004)*ClockSec;
float sun=saturate(dot(dir,normalize(LightDir.xyz)));
float field=f.layers(uv*float2(.82,1.25));
float wisps=f.layers(uv*float2(.95,2.5)+17.3);
float base=smoothstep(.47-.27*Rain,.73-.18*Rain,field);
float clouds=(base+.24*smoothstep(.49,.85,wisps)*(1-base))*smoothstep(-.016,.17,dir.z);
float3 shadow=lerp(float3(.51,.64,.83),float3(.135,.18,.242),Rain);
float3 edge=lerp(float3(1.48,1.5,1.52),float3(.66,.73,.83),Rain);
shadow=lerp(shadow,float3(.46,.26,.37),Sunset);
edge=lerp(edge,float3(1.7,1.03,.52),Sunset);
float3 density=lerp(edge,shadow,saturate(base*.84+.31*wisps));
density+=pow(sun,12.)*(1.-base)*.45;
density*=1.-Night*.94;
// Evaluate the gradient per pixel. A single dome can stay loaded for the
// whole race as both the weather and the sun direction change.
float altitude=sqrt(saturate(dir.z*1.42));
float3 gradient=lerp(Horizon.rgb,Zenith.rgb,altitude);
float3 radiance=lerp(float3(1.,.88,.67),float3(1.,.43,.145),Sunset);
radiance=lerp(radiance,float3(.56,.7,1.),Night);
gradient+=radiance*(.78-.57*Night)*pow(sun,67.)*(1.-Rain*.93);
gradient*=clamp(1.+dir.z*1.45,.1,1.);
float3 col=lerp(gradient,density,saturate(clouds));
float2 grid=dir.xy/(.6+abs(dir.z))*420;
float2 id=floor(grid);
float twinkle=frac(sin(dot(id,float2(74.23,77.149)))*33832.2);
float star=saturate(1.-length(frac(grid)-.5)*3.7)*step(.994,twinkle);
col+=star*Night*.74*(1.-clouds)*saturate(dir.z*4.);
float clearPath=(1.-saturate(clouds*1.13))*(1.-Rain);
float disc=smoothstep(.999873,.999925,sun)*smoothstep(-.006,.024,dir.z);
col+=radiance*pow(sun,160.)*clearPath*(.97-.84*Night);
col+=lerp(float3(5.9,4.43,2.95),float3(.76,.96,1.35),Night)*disc*clearPath;
return col+float3(.62,.78,1.)*Lightning*base;
"""
ld=node('VectorParameter',-1160,680)
ld.set_editor_property('parameter_name','SunVector')
ld.set_editor_property('default_value',ue.LinearColor(-.4,-.4,.81,1))
def tint(name,y,r,g,b):
    n=node('VectorParameter',-1050,y)
    n.set_editor_property('parameter_name',name)
    n.set_editor_property('default_value',ue.LinearColor(r,g,b,1))
    return n
val(custom(sky,dict(Horizon=tint('Horizon',-760,.63,.81,1),Zenith=tint('Zenith',-520,.026,.244,.66),Eye=node('CameraVectorWS',-1050,-260),ClockSec=scalar('CloudClock',-123),Rain=scalar('Wetness',30),Sunset=scalar('Sunset',180),Night=scalar('Night',320),Lightning=scalar('Lightning',490),LightDir=ld)),'EMISSIVE_COLOR')
finish()
import os
particles=[] if os.environ.get('OVERDRIVE_ONLY_SKY') else [('M_Mist',False),('M_Flare',True),('M_Echo',False)]
for name,add in particles:
    begin(name,True,add)
    tint=node('VertexColor',-1200,-160)
    if name=='M_Echo':
        val(custom('return float3(.06,.84,.91)*(.77+Painted.r*.35);',dict(Painted=tint)),'EMISSIVE_COLOR')
        val(custom('return .18+.44*pow(1.-abs(dot(normalize(Dir),normalize(N))),2.);',dict(Dir=node('CameraVectorWS',-1000,180),N=node('PixelNormalWS',-1000,390)),1,240),'OPACITY')
    else:
        val(custom('return Tone.rgb * '+('3.45;' if add else '.87;'),dict(Tone=tint)),'EMISSIVE_COLOR')
        val(custom('float d=length(UV*2.-1.);return Fade*saturate(1.-smoothstep(.02,1.,d));',dict(UV=node('TextureCoordinate',-1100,280),Fade=(tint,'A')),1,280),'OPACITY')
    finish()
