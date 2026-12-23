"""Dynamic wheel rubber. Regenerate with Tools/Materials.ps1 -Script Fleet/Tyre."""
import unreal as ue

editor = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
folder = "/Game/Materials"
key = "M_Tyre"
path = folder + "/" + key
if not assets.does_directory_exist(folder):
    assets.make_directory(folder)
material = assets.load_asset(path) if assets.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(
    key, folder, ue.Material, ue.MaterialFactoryNew())
if not material:
    raise RuntimeError("Failed to create " + path)
editor.delete_all_material_expressions(material)
material.set_editor_property("two_sided", True)
material.set_editor_property("max_world_position_offset_displacement", 16.)


def make(kind, x, y, **props):
    node = editor.create_material_expression(material, getattr(ue, "MaterialExpression" + kind), x, y)
    for name, value in props.items():
        node.set_editor_property(name, value)
    return node


def enum_suffix(kind, suffix):
    choices = [item for item in dir(kind) if item.upper().replace("_", "").endswith(suffix)]
    return getattr(kind, min(choices, key=len))


def link(node, target, label):
    if not editor.connect_material_expressions(node, "", target, label):
        raise RuntimeError("Missing graph input " + label)


def output(node, label):
    if not editor.connect_material_property(node, "", getattr(ue.MaterialProperty, "MP_" + label)):
        raise RuntimeError("Missing material output " + label)


# The first UV channel stores direction from the axle. The second carries
# the radial and lateral compliance of each vertex in cm. Custom primitive
# data changes per wheel, so the car never recreates its mesh or material.
source = """
float2 groundAxis = float2(ContactX,ContactZ);
float gap = saturate(1.0 - dot(TreadDirection.xy,groundAxis));
float distortion = 0.036 * Pressure;
float footprint = 1.0 - smoothstep(distortion,distortion+0.118,gap);
float2 radialOffset = groundAxis * (min(gap,distortion)*footprint*Compliance.x);
float lateralOffset = (CarcassFlex*Compliance.x+Pressure*Compliance.y)*footprint;
return float3(radialOffset.x,lateralOffset,radialOffset.y);
"""
nodes = {
    "TreadDirection": make("TextureCoordinate", -1340, -304, coordinate_index=0),
    "Compliance": make("TextureCoordinate", -1340, -131, coordinate_index=1),
}
for index, label in enumerate(("ContactX", "ContactZ", "Pressure", "CarcassFlex")):
    nodes[label] = make("ScalarParameter", -1340, index*189+34, parameter_name=label,
                        use_custom_primitive_data=True, primitive_data_index=index, default_value=0.)

pins = []
for label in nodes:
    item = ue.CustomInput()
    item.set_editor_property("input_name", label)
    pins.append(item)
deform = make("Custom", -864, -45, inputs=pins, code=source,
              output_type=enum_suffix(ue.CustomMaterialOutputType, "FLOAT3"))
for label, node in nodes.items():
    link(node, deform, label)
world_offset = make("Transform", -439, -45,
                    transform_source_type=enum_suffix(ue.MaterialVectorCoordTransformSource, "LOCAL"),
                    transform_type=enum_suffix(ue.MaterialVectorCoordTransform, "WORLD"))
link(deform, world_offset, "")
output(world_offset, "WORLD_POSITION_OFFSET")

# A second primitive-data vector selects the tyre fitted at the last stop.
# Zero leaves garage sidewalls unchanged. Scuffing follows the tread rather
# than screen coordinates and fades under minification.
finish = """
float tread = SurfaceBand.x;
float span = clamp(fwidth(tread)*0.54,0.006,0.22);
float3 ink = float3(CompoundRed,CompoundGreen,CompoundBlue);
float3 carcass = RubberColor.rgb;
float lifeLost = saturate(StintStatus-1.0);
float sideBand = 1.0-smoothstep(.073-span,.073+span,abs(tread-.407));
float3 letters = saturate((carcass-.115)*12.0);
float marking = max(letters.x,max(letters.y,letters.z));
float badge = max(marking,sideBand*(1.0-smoothstep(.085,.21,span)));
float3 side = lerp(carcass,ink*(.99-lifeLost*.16),badge);
float2 grain = float2(SpinVector.x*57.0+SpinVector.y*22.0,SurfaceBand.y*32.0);
float resolve = saturate(1.0-length(fwidth(grain))*.5);
float2 cell = frac(floor(grain)*float2(.374531,.263313));
float rubberBits = frac((cell.x*18.27+cell.y)*(cell.y*31.47+.219));
float polish = .017+resolve*(.028*step(.69,rubberBits)-.006);
float abrasion = smoothstep(.844,.986,tread)*lifeLost*polish;
return lerp(carcass,side+abrasion,step(.5,StintStatus));
"""
inputs = {
    "RubberColor": make("VertexColor", -1360, -1690),
    "SpinVector": make("TextureCoordinate", -1360, -1514, coordinate_index=0),
    "SurfaceBand": make("TextureCoordinate", -1360, -1348, coordinate_index=2),
}
for channel, label in enumerate(("CompoundRed", "CompoundGreen", "CompoundBlue", "StintStatus")):
    inputs[label] = make("ScalarParameter", -1360, channel*179-1150, parameter_name=label,
                         use_custom_primitive_data=True, primitive_data_index=channel+4, default_value=0.)
labels = []
for label in inputs:
    item = ue.CustomInput()
    item.set_editor_property("input_name", label)
    labels.append(item)
print_layer = make("Custom", -689, -1061, inputs=labels, code=finish,
                   output_type=enum_suffix(ue.CustomMaterialOutputType, "FLOAT3"))
for label, node in inputs.items():
    link(node, print_layer, label)
output(print_layer, "BASE_COLOR")
output(make("Constant", -412, -284, r=.85), "ROUGHNESS")
output(make("Constant", -412, -177, r=.05), "METALLIC")
editor.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError("Failed to save " + path)
ue.log("OD_TYRE created " + path)
