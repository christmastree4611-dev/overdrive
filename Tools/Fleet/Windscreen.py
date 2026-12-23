"""Build one original laminated vehicle glass. Run Tools/Materials.ps1 -Script Fleet/Windscreen."""
import unreal as ue

edit = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
root = "/Game/Materials"
tag = "M_Laminate"
path = root + "/" + tag
if not assets.does_directory_exist(root):
    assets.make_directory(root)
material = assets.load_asset(path) if assets.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(
    tag, root, ue.Material, ue.MaterialFactoryNew())
if not material:
    raise RuntimeError("Failed to create " + path)
edit.delete_all_material_expressions(material)
material.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property("two_sided", False)
material.set_editor_property("translucency_lighting_mode", next(getattr(ue.TranslucencyLightingMode, k)
    for k in dir(ue.TranslucencyLightingMode) if k.upper().replace("_", "").endswith("SURFACEPERPIXELLIGHTING")))

def expression(kind, x, y):
    return edit.create_material_expression(material, getattr(ue, "MaterialExpression" + kind), x, y)

def output(node, name):
    if not edit.connect_material_property(node, "", getattr(ue.MaterialProperty, "MP_" + name)):
        raise RuntimeError("Missing output " + name)

def constant(number, y):
    node = expression("Constant", -233, y)
    node.set_editor_property("r", number)
    return node

def custom(code, dimension, y, fields):
    node = expression("Custom", -529, y)
    pins = []
    for name in fields:
        item = ue.CustomInput()
        item.set_editor_property("input_name", name)
        pins.append(item)
    node.set_editor_property("inputs", pins)
    node.set_editor_property("code", code)
    node.set_editor_property("output_type", next(getattr(ue.CustomMaterialOutputType, k)
        for k in dir(ue.CustomMaterialOutputType) if k.upper().replace("_", "").endswith("FLOAT" + str(dimension))))
    for name, (source, label) in fields.items():
        if not edit.connect_material_expressions(source, label, node, name):
            raise RuntimeError("Missing input " + name)
    return node

# Driver visibility is set by optical density in the vertex alpha channel.
# The broad horizon reflection complements local lights and reflection probes.
paint = expression("VertexColor", -1130, -16)
common = {"Observer": (expression("CameraVectorWS", -1130, -246), ""),
          "PaneNormal": (expression("PixelNormalWS", -1130, -454), "")}
grazing = """
float3 V = normalize(Observer.xyz);
float3 N = normalize(PaneNormal.xyz);
float rim = 1.0 - saturate(abs(dot(N,V)));
float fr = rim * rim * (0.4 + 0.6*rim);
"""
surface = custom(grazing + """
float3 R = reflect(-V,N);
float horizon = smoothstep(-0.12,0.23,R.z);
float3 ground = float3(.052,.067,.089);
float3 sky = float3(.36,.531,.749);
float3 reflection = lerp(ground,sky,horizon);
float strand = exp2(-36.0*abs(R.z-.14));
return saturate(Tint.rgb*.639 + reflection*(.106+.556*fr+.174*strand));
""", 3, -409, dict(common, Tint=(paint, "")))
alpha = custom(grazing + """
return saturate(Density + (1.0-Density)*fr*.916);
""", 1, -61, dict(common, Density=(paint, "A")))
output(surface, "BASE_COLOR")
output(alpha, "OPACITY")
output(constant(.084, 133), "ROUGHNESS")
output(constant(.281, 224), "METALLIC")
output(constant(.716, 317), "SPECULAR")
edit.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError("Failed to save " + path)
ue.log("OD_GLASS created " + path)
