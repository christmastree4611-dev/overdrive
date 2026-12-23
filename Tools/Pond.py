"""Generate both garden pond materials with Tools/Materials.ps1 -Script Pond."""
import unreal as ue

editor = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
folder = "/Game/Materials"
if not assets.does_directory_exist(folder):
    assets.make_directory(folder)


def option(kind, suffix):
    return next(getattr(kind, item) for item in dir(kind)
                if item.upper().replace("_", "").endswith(suffix))


def build(name, water):
    path = folder + "/" + name
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else (
        ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    if not mat:
        raise RuntimeError("Could not open " + path)
    editor.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided", True)
    if water:
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("translucency_pass", option(ue.MaterialTranslucencyPass, "BEFOREDOF"))
        mat.set_editor_property("translucency_lighting_mode", option(ue.TranslucencyLightingMode, "SURFACEPERPIXELLIGHTING"))
        mat.set_editor_property("refraction_method", option(ue.RefractionMode, "PIXELNORMALOFFSET"))

    def node(kind, x, y, **props):
        expr = editor.create_material_expression(mat, getattr(ue, "MaterialExpression" + kind), x, y)
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def output(expr, key):
        if not editor.connect_material_property(expr, "", getattr(ue.MaterialProperty, "MP_" + key)):
            raise RuntimeError("Missing " + key)

    def custom(x, y, size, label, source, **inputs):
        pins = []
        for key in inputs:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        result = node("Custom", x, y, description=label, inputs=pins, code=source,
                      output_type=option(ue.CustomMaterialOutputType, "FLOAT" + str(size)))
        for key, expr in inputs.items():
            if not editor.connect_material_expressions(expr, "", result, key):
                raise RuntimeError("Missing " + key)
        return result

    # UV0 is in metres from the basin centre on both meshes.
    uv = node("TextureCoordinate", -1430, 200, coordinate_index=0)
    time = node("Time", -1430, 416)
    tint = node("VertexColor", -1430, -120)
    if water:
        eye = node("CameraVectorWS", -965, 625)
        output(tint, "BASE_COLOR")
        output(node("Constant", -550, 40, r=.13), "ROUGHNESS")
        output(node("Constant", -550, 840, r=1.145), "REFRACTION")
        ripple = custom(-978, 250, 3, "Windlets and rising rings", """
float2 p = BasinUV.xy;
float2 g = float2(.029,.011) * cos(dot(p,float2(4.8,1.7)) - Seconds*1.92);
g += float2(.006,-.025) * cos(dot(p,float2(2.1,-8.7)) - Seconds*2.31);
g += float2(.016,-.009) * cos(dot(p,float2(18.,-9.3)) + Seconds*3.31 + 1.6*g.y);
g += float2(.009,.014) * cos(dot(p,float2(19.,29.)) - Seconds*4.17 + 8.*g.x);
float2 tile = floor(p/4.);
float phase = frac(sin(dot(tile,float2(13.443,52.17)))*3415.41);
float2 delta = (frac(p/4.)-.5)*4. + .38*float2(cos(16.*phase),sin(16.*phase));
float r = length(delta);
float age = frac(phase + Seconds*.163);
float x = r - 2.4*age;
g += (.057*cos(x*41.)*exp2(-34.*x*x)*(1.-smoothstep(.2,1.42,r))) * delta/max(r,.05);
g *= 1. - smoothstep(.035,.19,length(fwidth(p)));
return normalize(float3(g,1.));
""", BasinUV=uv, Seconds=time)
        output(ripple, "NORMAL")
        output(custom(-488, 422, 1, "Grazing reflection", """
float facing = abs(dot(DirWS.xyz, RippleN.xyz));
return .145 + .54*pow(1.-saturate(facing),3.6);
""", DirWS=eye, RippleN=ripple), "OPACITY")
        output(custom(-488, 625, 3, "Cool sky fill", """
float edge = pow(1.-saturate(abs(dot(DirWS.xyz, RippleN.xyz))),3.);
return lerp(float3(.008,.057,.067),float3(.23,.59,.84),edge);
""", DirWS=eye, RippleN=ripple), "EMISSIVE_COLOR")
    else:
        # The distance between the closest two wave centres vanishes where
        # light gathers. Warp their bisectors with a second, finer current.
        output(custom(-732, 0, 3, "Moving caustics", """
float2 p = BasinUV.xy*1.62;
float a = Seconds*.51;
p += .21*sin(p.yx*2.4 + float2(a,-a)) + .053*sin(p.xy*6.1 - a*1.8);
float2 cell = floor(p);
float2 q = frac(p);
float2 best = float2(10.,10.);
[unroll] for(int j=-1; j<=1; ++j)
[unroll] for(int i=-1; i<=1; ++i)
{
    float2 offset = float2(i,j);
    float2 n = cell + offset;
    float2 phase = float2(dot(n,float2(9.97,56.31)),dot(n,float2(31.1,87.19)));
    float2 d = offset + .5 + .36*sin(phase + float2(a,-a*1.17)) - q;
    float r2 = dot(d,d);
    best.y = min(best.y,max(r2,best.x));
    best.x = min(best.x,r2);
}
float rim = sqrt(best.y)-sqrt(best.x);
float pixel = length(fwidth(p));
float light = .095*exp2(-rim*11.) + .26*exp2(-rim*rim / (.00081+pixel*pixel));
light *= (1.-smoothstep(.02,.23,pixel))*(.7+.3*sin(a+dot(p,float2(.75,.85))));
float grain = frac(52.982*frac(dot(floor(BasinUV.xy*166.),float2(.0671,.00588))));
float3 bed = TintRGB.rgb*(1.+.15*sin(p.y+.54*sin(p.x))+.21*(grain-.5));
return bed + float3(.52,.94,.79)*light;
""", BasinUV=uv, Seconds=time, TintRGB=tint), "BASE_COLOR")
        output(node("Constant", -550, 411, r=.84), "ROUGHNESS")
    editor.recompile_material(mat)
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Could not save " + path)
    ue.log("OD_POND saved " + path)


build("M_PondBed", False)
build("M_PondWater", True)
