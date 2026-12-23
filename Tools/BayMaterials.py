"""Enable the existing vertex-paint shaders for shared San Francisco facades after a material rebuild."""
import unreal as u
for name in ['M_Matte', 'M_Lamp', 'M_AuroraGlass']:
    mat=u.EditorAssetLibrary.load_asset('/Game/Materials/'+name)
    usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
    if not u.MaterialEditingLibrary.has_material_usage(mat,usage):
        u.MaterialEditingLibrary.set_material_usage(mat,usage)
        u.MaterialEditingLibrary.recompile_material(mat)
        assert u.EditorAssetLibrary.save_loaded_asset(mat,False),name
    assert u.MaterialEditingLibrary.has_material_usage(mat,usage),name
    u.log('OVERDRIVE instancing enabled for '+name)
