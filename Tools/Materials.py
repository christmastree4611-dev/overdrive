"""Regenerate the small vertex-paint material library using Unreal's editor."""
import unreal as u
E = u.MaterialEditingLibrary
A = u.EditorAssetLibrary
P = u.MaterialProperty
folder = "/Game/Materials"
if not A.does_directory_exist(folder):
    A.make_directory(folder)
def build(name, rough, metal, glow=0, unlit=False):
    key = "M_" + name
    path = folder + "/" + key
    m = A.load_asset(path) if A.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(key, folder, u.Material, u.MaterialFactoryNew())
    E.delete_all_material_expressions(m)
    def node(t, x, y):
        return E.create_material_expression(m, getattr(u,"MaterialExpression"+t), x, y)
    def num(v, x, y):
        o=node("Constant",x,y)
        o.set_editor_property("r",float(v))
        return o
    def plug(a,b,pin):
        if not E.connect_material_expressions(a, "", b, pin):
            raise RuntimeError(pin)
    def output(a,pin):
        if not E.connect_material_property(a,"",getattr(P,"MP_"+pin)):
            raise RuntimeError(pin)
    m.set_editor_property("two_sided",True)
    if unlit:
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    color=node("VertexColor",-1000,-100)
    if not unlit:
        output(color,"BASE_COLOR")
        output(num(rough,-350,150),"ROUGHNESS")
        output(num(metal,-350,250),"METALLIC")
    if glow:
        scale=node("Multiply",-350,430)
        plug(color,scale,"A")
        plug(num(glow,-600,530),scale,"B")
        output(scale,"EMISSIVE_COLOR")
    E.recompile_material(m)
    A.save_loaded_asset(m,False)
    u.log("OVERDRIVE created "+path)
for setting in [
    ("Matte",.72,0), ("Gloss",.2,.38), ("Metal",.25,.68), ("Glass",.095,.55),
    ("Lamp",.23,.04,2.5), ("Neon",.21,.07,6), ("Rubber",.85,.05), ("Water",.22,.35),
    ("Road",.68,.05), ("Sky",1,0,1,True), ("Unlit",1,0,1,True)]:
    build(*setting)
u.log("OVERDRIVE material library complete")
