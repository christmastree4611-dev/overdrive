"""Build Overdrive's unlit material for the cockpit's rear-view camera."""
import unreal as u
key = "M_Rearview"
folder = "/Game/Materials"
path = folder + "/" + key
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
m = assets.load_asset(path) if assets.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(key, folder, u.Material, u.MaterialFactoryNew())
edit.delete_all_material_expressions(m)
m.set_editor_property("two_sided", True)
m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
feed = edit.create_material_expression(m, u.MaterialExpressionTextureSampleParameter2D, -570, 30)
feed.set_editor_property("texture", assets.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
feed.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_COLOR)
feed.set_editor_property("parameter_name", "RearCamera")
gain = edit.create_material_expression(m, u.MaterialExpressionMultiply, -248, 5)
gain.set_editor_property("const_b", .77)
assert edit.connect_material_expressions(feed, "RGB", gain, "A")
assert edit.connect_material_property(gain, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
edit.recompile_material(m)
assert assets.save_loaded_asset(m, False)
u.log("OVERDRIVE rear view material ready")
