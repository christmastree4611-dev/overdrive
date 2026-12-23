"""Build the four original selectable body coatings. Run with Materials.ps1 -Script Fleet/Paint."""
import unreal as ue

library = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
destination = "/Game/Materials"
if not assets.does_directory_exist(destination):
    assets.make_directory(destination)

# The reflection is a quiet sky and horizon tint under the real lighting.
# Flake frequency is in vehicle space so it follows the surface as it moves.
shared = """
float3 pigment = saturate(FinishColor.rgb);
float3 viewDir = normalize(Observer.xyz);
float3 surfaceNormal = normalize(PanelNormal.xyz);
float grazing = 1.0 - saturate(abs(dot(viewDir, surfaceNormal)));
float3 reflected = reflect(-viewDir, surfaceNormal);
float horizon = smoothstep(-.10, .12, reflected.z);
float3 sky = lerp(float3(.12,.125,.153), float3(.63,.785,.98), horizon);
float rim = grazing*grazing;
"""
coats = (
    ("CoatMetal", .219, .71, """
float2 flakeCoord = PanelUV.xy * 196.0;
float2 hash = frac(floor(flakeCoord)*float2(.31778,.14213));
float fleck = frac((hash.x*15.71+hash.y)*(hash.y*13.942+.61));
float resolve = saturate(1.0-length(fwidth(flakeCoord))*.853);
float metallic = (.047 + .184*step(.84,fleck)) * resolve;
float3 tint = pigment * (.8+.28*horizon+metallic);
return saturate(tint + sky*(.021+rim*.178+metallic*.073));
"""),
    ("CoatSatin", .528, .251, """
return saturate(pigment*(.813+.091*horizon)+.024+rim*.078*sky);
"""),
    ("CoatPearl", .155, .378, """
float3 film = .5 + .5*cos(float3(.15,2.244,4.338)+6.64*grazing);
float3 interference = lerp(pigment.gbr,film,.62);
float3 falloff = lerp(.047*sky,interference,.155+.375*rim);
return saturate(pigment*(.89-.197*rim)+falloff*(.33+.789*rim)+.041*sky);
"""),
    ("CoatChrome", .084, .889, """
float strip = exp2(-43.0 * abs(reflected.z-.127));
float3 tint = lerp(float3(.747,.823,.87),pigment,.418);
return saturate(tint*(.227+.748*sky)+.238*strip+.133*rim);
""")
)
for name, roughness, metal, source in coats:
    key = "M_" + name
    path = destination + "/" + key
    material = assets.load_asset(path) if assets.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(
        key, destination, ue.Material, ue.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create " + path)
    library.delete_all_material_expressions(material)
    material.set_editor_property("two_sided", True)
    def expression(kind, x, y):
        return library.create_material_expression(material, getattr(ue, "MaterialExpression" + kind), x, y)
    def output(node, prop):
        if not library.connect_material_property(node, "", getattr(ue.MaterialProperty, "MP_" + prop)):
            raise RuntimeError("Missing output " + prop)
    def scalar(number, y):
        node = expression("Constant", -366, y)
        node.set_editor_property("r", number)
        return node
    coating = expression("Custom", -532, -132)
    inputs = {"FinishColor":"VertexColor", "Observer":"CameraVectorWS", "PanelNormal":"PixelNormalWS", "PanelUV":"TextureCoordinate"}
    pins = []
    for label in inputs:
        item = ue.CustomInput()
        item.set_editor_property("input_name", label)
        pins.append(item)
    coating.set_editor_property("inputs", pins)
    coating.set_editor_property("code", shared + source)
    coating.set_editor_property("output_type", next(getattr(ue.CustomMaterialOutputType, k)
        for k in dir(ue.CustomMaterialOutputType) if k.upper().replace("_", "").endswith("FLOAT3")))
    for index, (label, kind) in enumerate(inputs.items()):
        node = expression(kind, -1112, index * 212 - 468)
        if not library.connect_material_expressions(node, "", coating, label):
            raise RuntimeError("Missing input " + label)
    output(coating, "BASE_COLOR")
    output(scalar(roughness, 228), "ROUGHNESS")
    output(scalar(metal, 337), "METALLIC")
    library.recompile_material(material)
    if not assets.save_loaded_asset(material, False):
        raise RuntimeError("Failed to save " + path)
    ue.log("OD_PAINT created " + path)
