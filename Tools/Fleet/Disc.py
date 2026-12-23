"""Incandescent brake rotor faces. Regenerate with Tools/Materials.ps1 -Script Fleet/Disc."""
import unreal as ue

editor = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
folder = "/Game/Materials"
key = "M_Disc"
path = folder + "/" + key
if not assets.does_directory_exist(folder):
    assets.make_directory(folder)
material = assets.load_asset(path) if assets.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(
    key, folder, ue.Material, ue.MaterialFactoryNew())
if not material:
    raise RuntimeError("Failed to create " + path)
editor.delete_all_material_expressions(material)
material.set_editor_property("two_sided", True)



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


# Index 8 follows the pressure, flex and compound slots used by M_Tyre
# on each wheel. Feed degrees Celsius directly from the solver.
# UV0 stores axle-local X and Z in units of disc radius on the rotor face.
temperature = make("ScalarParameter", -1064, -228, parameter_name="RotorCelsius",
                   use_custom_primitive_data=True, primitive_data_index=8, default_value=20.)
position = make("TextureCoordinate", -1064, 0, coordinate_index=0)
source = """
float d = length(RotorUV.xy);
float sweep = smoothstep(.43,.71,d) * (1.0 - smoothstep(.91,1.02,d)*.65);
float temp = max(0.,Celsius-300.) * lerp(.79,1.,sweep);
float3 v = saturate((temp-float3(0.,131.,309.))/float3(347.,415.,347.));
float3 heat = v*v*v*float3(5.9,1.97,.26);
float detail = saturate(1.-fwidth(d)*46.);
float grooves = sin(202.*d);
return heat * (1. + .091*detail*grooves);
"""
pins = []
for label in ("Celsius", "RotorUV"):
    item = ue.CustomInput()
    item.set_editor_property("input_name", label)
    pins.append(item)
glow = make("Custom", -617, -83, inputs=pins, code=source,
            output_type=enum_suffix(ue.CustomMaterialOutputType, "FLOAT3"))
link(temperature, glow, "Celsius")
link(position, glow, "RotorUV")
output(glow, "EMISSIVE_COLOR")
output(make("VertexColor", -485, -451), "BASE_COLOR")
output(make("Constant", -430, -265, r=.34), "ROUGHNESS")
output(make("Constant", -419, -372, r=.74), "METALLIC")
editor.recompile_material(material)
if not assets.save_loaded_asset(material, False):
    raise RuntimeError("Failed to save " + path)
ue.log("OD_DISC created " + path)
