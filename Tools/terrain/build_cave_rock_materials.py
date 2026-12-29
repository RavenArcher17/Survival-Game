"""The two underground layers' rock (the Crystal caves, the Fungal caverns) and the steep walls lined over the island's
ground where it was cut into them (the Great Doline). Safe to re-run.
Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/terrain/build_cave_rock_materials.py"
     WR_MATERIALS=crystal (comma list of crystal, fungal, caveglow, wall, skyroot, skydeck, skyfall) rebuilds only those.

Shares the graph helpers of Tools/make_build_materials.py (read from it, up to its first material). All three have no
tangents: they light world-space normals made here (tangent_space_normal off), the MW rock's grain projected along the
three world axes (blended by the surface's own normal), so nothing smears down a wall. The mesh carries only smooth
values per vertex; every pattern finer than its 1.25-1.5 m cells is drawn per pixel (worked out per vertex, a band or a
speck broke into sharp triangles).

  M_CrystalRock  the Crystal caves' rock (WRCrystalCaves): vertex rgb its colour, alpha its roughness. UV1 = (height
                 over the floor m, druse 0..1), UV2 = (agate 0..1, hewn courses 0..1), UV3 = (gypsum bands 0..1,
                 glitter 0..1). Druse: the walls of a geode lined with crystal points (each a six-faced point, its own
                 lean, dark in the clefts between, its tip pale and faintly lit; two sizes, the small fading first with
                 distance). Agate: bands of cream, rust, blue-grey, milky and dark by the height over the floor, bent
                 and glossy. Courses: the hewn basalt's joint every 60 cm, each course its own shade. Gypsum: white
                 growth bands every 1.4 m. Glitter: quartz sand's specks catching the eye. Parameter: TipGlow.
  M_FungalRock   the Fungal caverns' rock (WRFungalCaves): vertex rgb its colour, alpha its roughness. UV1 = (height
                 over the floor m, flowstone bands 0..1), UV2 = (glow-moss -1..1: under 0 moss that doesn't glow, a
                 doline's in the daylight; starthread 0..1), UV3 = (amber
                 fissures 0..1, a smooth glow: teal over 0, amber under it). The moss grows in clumps (dark green on
                 the rock, cyan light), the starthread as specks of white light, the fissures as thin cracks leaking
                 amber; the Grottos' waterline glows teal, the Heart Grotto's membrane honey. emissive x GlowScale (the
                 circadian curve, UWRFungalWorld) x a slow shimmer.
                 Parameters: GlowScale, Shimmer.
  M_LayerWall    a steep wall laid over the island's ground (the Great Doline's): bedded limestone, the beds 0.5-1.6 m
                 thick and each its own shade, cross joints, dark streaks down from the rim; the mesh's UVs run round
                 the wall and up it in metres (no stretch). Vertex rgb its colour, alpha how much of it shows (dithered
                 at its edges, where the ground isn't steep).
  M_SkyRoot      the sky islands' rim and root (WRSkyIsland): vertex rgb its strata colour; the MW rock projected along
                 the three axes, fine bedding lines every 75 cm, and Bounce (the light thrown up from the land below, x
                 the day: UWRSkyWorld sets it) as a glow, strongest on the faces turned down.
  M_CaveGlow     the round island's caverns' crystals and glowing mushrooms (WRLandCaves GrowInside): no lamp lights them (their
                 mesh is in no lighting channel: a lamp stands in every cluster and burnt it white), so the look is all
                 here, held steady on screen whatever the eye's exposure. Vertex rgb its own colour, alpha its light.
                 Parameters: GlowColor, GlowScale, Self (the vertex colour's own light), Veil (1 crystal: flaws and
                 veils seen inside it, moving behind its faces; 0 a mushroom).
  M_SkyDeck      the Bridge Sentinel's deck slabs (WRSkyScenery2, one cube each): dressed stone in "Tint", the MW rock's
                 grain gentle, Bounce as M_SkyRoot's (set with it).
  M_SkyFall      the sky islands' waterfalls (WRSkyScenery2 Falls): translucent, two-sided, white streaks streaming down
                 a grey-blue body (U across the sheet, V down it). Parameters: Opacity, Glow, Speed.
"""
import os
import unreal

_here = os.path.dirname(os.path.abspath(__file__))
_src = open(os.path.join(_here, "..", "make_build_materials.py"), encoding="utf-8").read()
exec(_src[: _src.index("# ================================================================ M_BuildWood")])

MW = "/Game/MWLandscapeAutoMaterial/Textures/"
ONLY = [n.strip() for n in os.environ.get("WR_MATERIALS", "").split(",") if n.strip()]


def want(name):
    return not ONLY or name in ONLY


def mw(path, uv):
    return tex(MW + path, uv)


def tri_weights():
    n = expr(unreal.MaterialExpressionVertexNormalWS)
    a = unary(unreal.MaterialExpressionAbs, n)
    p = mul(mul(a, a), mul(a, a))
    s = add(add(mask(p, "r"), mask(p, "g")), mask(p, "b"))
    return n, op(unreal.MaterialExpressionDivide, p, s)


def tri_uvs(wp, scale_cm):
    x, y, z = mask(wp, "r"), mask(wp, "g"), mask(wp, "b")
    return mul(append(y, z), k=1.0 / scale_cm), mul(append(x, z), k=1.0 / scale_cm), mul(append(x, y), k=1.0 / scale_cm)


def tri_colour(path, uvs, w):
    cx, cy, cz = [mw(path, uv) for uv in uvs]
    return add(add(mul(mask(cx, "r", "g", "b"), mask(w, "r")), mul(mask(cy, "r", "g", "b"), mask(w, "g"))), mul(mask(cz, "r", "g", "b"), mask(w, "b")))


def tri_bump(path, uvs, w, strength):
    """The texture's normal from the three projections as a world-space offset to add to the surface's normal."""
    tx, ty, tz = [mask(mw(path, uv), "r", "g") for uv in uvs]
    zero = const(0.0)
    vx = append(zero, tx)                                   # (0, u, v): the X projection runs (Y, Z)
    vy = append(append(mask(ty, "r"), zero), mask(ty, "g"))  # (u, 0, v)
    vz = append(tz, zero)                                   # (u, v, 0)
    return mul(add(add(mul(vx, mask(w, "r")), mul(vy, mask(w, "g"))), mul(vz, mask(w, "b"))), k=strength)


def grain(wp, w):
    """The MW rock's brightness at 2.6 m and 85 cm, about 1 on average (the grain the mesh's colour is lit by)."""
    big, small = tri_uvs(wp, 260.0), tri_uvs(wp, 85.0)
    g = lerp(tri_colour("Ground/TEX_MWAM_Rock_col", big, w), tri_colour("Ground/TEX_MWAM_Rock_col", small, w), const(0.45))
    return mul(dot(g, const3((0.3, 0.59, 0.11))), k=1.6), big, small


def vc_alpha(vc):
    e = expr(unreal.MaterialExpressionComponentMask, r=True, g=False, b=False, a=False)
    link(vc, e, "", "A")
    return e


def uv(i):
    return expr(unreal.MaterialExpressionTextureCoordinate, coordinate_index=i)


def custom(desc, out_type, code, inputs):
    """A custom HLSL node; inputs is a list of (name, node)."""
    e = expr(unreal.MaterialExpressionCustom, output_type=out_type, description=desc, code=code)
    cis = []
    for name, _ in inputs:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", name)
        cis.append(ci)
    e.set_editor_property("inputs", cis)
    for name, node in inputs:
        link(node, e, name)
    return e


F1, F3, F4 = (unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3,
              unreal.CustomMaterialOutputType.CMOT_FLOAT4)

# ---- HLSL pieces (custom nodes hold one function body each: no helper functions, so the hash is written out) ----


def hash_stmt(h, x, y, z, salt):
    """uint h from three ints (and a salt), mixed."""
    return (f"uint {h} = uint({x}) * 73856093u ^ uint({y}) * 19349663u ^ uint({z}) * 83492791u ^ {salt}u;\n"
            f"{h} ^= {h} >> 15; {h} *= 0x2c1b3c6du; {h} ^= {h} >> 12; {h} *= 0x297a2d39u; {h} ^= {h} >> 15;\n")


def vnoise(out, p, salt):
    """float out (0..1): smooth value noise at the float3 p (lattice 1)."""
    return (f"float {out} = 0.0;\n"
            f"{{ float3 Qn = {p}; int3 In = int3(floor(Qn)); float3 Fn = Qn - floor(Qn); float3 Sn = Fn * Fn * (3.0 - 2.0 * Fn);\n"
            f"  for (int c = 0; c < 8; c++) {{ int3 o = int3(c & 1, (c >> 1) & 1, c >> 2); int3 k = In + o;\n"
            f"    " + hash_stmt("hn", "k.x", "k.y", "k.z", salt).replace("\n", "\n    ") +
            f"float3 w3 = lerp(1.0 - Sn, Sn, float3(o)); {out} += float(hn & 65535u) / 65535.0 * w3.x * w3.y * w3.z; }} }}\n")


# ================================================================ M_CrystalRock
if want("crystal"):
    begin("/Game/Terrain/M_CrystalRock")
    mat.set_editor_property("tangent_space_normal", False)
    wp = expr(unreal.MaterialExpressionWorldPosition)
    cam = expr(unreal.MaterialExpressionCameraPositionWS)
    n, w = tri_weights()
    lum, big, small = grain(wp, w)
    vc = expr(unreal.MaterialExpressionVertexColor)
    u1, u2, u3 = uv(1), uv(2), uv(3)
    up_m, druse = mask(u1, "r"), mask(u1, "g")
    agate, courses = mask(u2, "r"), mask(u2, "g")
    bands, glitter = mask(u3, "r"), mask(u3, "g")
    # The druse: two sizes of crystal point over the wall (3D cells, so no wall stretches them); per pixel the point it
    # belongs to, which of its six faces (turned round the surface's normal, each point its own turn), how far from the
    # cleft round it, and its lean. Returns the normal's offset (xyz) and the height on the point (w: 0 in the cleft).
    druse_code = r"""
float3 Nn = normalize(N);
float Dist = length(P - Cam);
float3 T1 = normalize(cross(Nn, abs(Nn.z) < 0.95 ? float3(0, 0, 1) : float3(1, 0, 0)));
float3 T2 = cross(Nn, T1);
float3 Off = 0;
float Hh = 0.6;
if (Amt > 0.002)
{
    for (int o = 0; o < 2; o++)
    {
        float S = o == 0 ? Size : Size * 0.36;
        // (fades out while a point is still several pixels across: smaller, it would shimmer)
        float Fade = saturate(2.5 - Dist / (S * 80.0));
        if (Fade <= 0.0) continue;
        float3 Q = P / S;
        float3 I = floor(Q), F = Q - I;
        float D1 = 8.0, D2 = 8.0;
        float3 R1 = 0;
        uint H1 = 0u;
        for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
        {
            float3 G = float3(x, y, z);
            int3 C = int3(I + G);
            uint h = uint(C.x) * 73856093u ^ uint(C.y) * 19349663u ^ uint(C.z) * 83492791u ^ uint(o) * 2654435761u;
            h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
            float3 R = G + float3(h & 1023u, (h >> 10) & 1023u, (h >> 20) & 1023u) / 1023.0 * 0.8 + 0.1 - F;
            float d = dot(R, R);
            if (d < D1) { D2 = D1; D1 = d; R1 = R; H1 = h; } else if (d < D2) { D2 = d; }
        }
        float3 V = -R1;
        float A = atan2(dot(V, T2), dot(V, T1));
        float Turn = float(H1 >> 26) / 63.0 * 1.0472;
        float Sct = floor((A - Turn) / 1.0472 + 0.5) * 1.0472 + Turn;
        float3 Face = T1 * cos(Sct) + T2 * sin(Sct);
        float Edge = sqrt(D2) - sqrt(D1);
        float H = saturate(Edge * 1.7);
        float3 Lean = (float3((H1 >> 4) & 63u, (H1 >> 11) & 63u, (H1 >> 18) & 63u) / 63.0 - 0.5) * 0.7;
        Lean -= Nn * dot(Lean, Nn);
        float Wt = Fade * (o == 0 ? 1.0 : 0.5);
        Off += (Face * 0.95 + Lean) * Wt;
        if (o == 0) Hh = lerp(0.6, H, Fade);
        else Hh = lerp(Hh, Hh * lerp(0.75, 1.1, H), Fade);
    }
}
return float4(Off * Amt, Hh);
"""
    size = expr(unreal.MaterialExpressionScalarParameter, parameter_name="DruseSize", default_value=34.0)
    dz = custom("CrystalDruse", F4, druse_code, [("P", wp), ("N", n), ("Cam", cam), ("Amt", druse), ("Size", size)])
    dh = mask(dz, "a")
    look_code = r"""
float3 C = VC * lerp(Lum, 1.0, Druse * 0.75);
float3 Nn = normalize(N);
float Flat = smoothstep(0.55, 0.8, Nn.z);
float Dist = length(P - Cam);
if (Agate > 0.002)
{
    // Agate: bands by the height over the floor, bent by noise; each band its own of five colours, fine growth lines in it.
""" + vnoise("Wn", "P / 340.0", 101) + vnoise("Wf", "P / 85.0", 102) + r"""
    // (finer, more bent and quieter, 12-06: once the rock's own light carried them, 55 cm bands of saturated rust, cream
    // and blue ran straight round every geode's foot like bunting)
    float T = Up / 0.3 + (Wn - 0.5) * 2.8 + (Wf - 0.5) * 0.6;
    float Bi = floor(T), Bf = T - Bi;
""" + hash_stmt("Ha", "int(Bi) + 100000", "7", "3", 11) + hash_stmt("Hb", "int(Bi) + 100001", "7", "3", 11) + r"""
    float3 Pal[5] = { float3(0.72, 0.65, 0.53), float3(0.42, 0.24, 0.14), float3(0.34, 0.33, 0.37), float3(0.58, 0.57, 0.62), float3(0.14, 0.13, 0.15) };
    float3 Band = lerp(Pal[Ha % 5u], Pal[Hb % 5u], smoothstep(0.84, 1.0, Bf));
    Band *= 0.86 + 0.14 * cos(Bf * 6.2832 * float(3u + (Ha >> 8) % 4u));
    C = lerp(C, Band * 0.62 * lerp(1.0, Lum, 0.25), Agate);
}
if (Courses > 0.002)
{
    // Hewn courses: a dark joint every 60 cm, each course its own shade.
    float Z = P.z / 60.0, Ci = floor(Z), Cf = Z - Ci;
""" + hash_stmt("Hc", "int(Ci) + 100000", "5", "9", 13) + r"""
    float Shade = 0.82 + 0.34 * float(Hc & 255u) / 255.0;
    float Joint = smoothstep(0.0, 0.035, Cf) * smoothstep(1.0, 0.965, Cf);
    C *= lerp(1.0, Shade * lerp(0.35, 1.0, Joint), Courses * (1.0 - Flat));
    // On the floor, flagstones: rows 90 cm wide, stones 115 cm long staggered row to row, each its own shade, a dark
    // joint (polished black basalt with only the rock's grain for relief read as choppy water, 12-06).
    if (Flat > 0.001)
    {
        float Ry = P.y / 90.0, Ri = floor(Ry), Rf = Ry - Ri;
""" + hash_stmt("Hr", "int(Ri) + 100000", "3", "7", 19) + r"""
        float X = P.x / 115.0 + float(Hr & 1023u) / 1023.0, Xi = floor(X), Xf = X - Xi;
""" + hash_stmt("Hs", "int(Xi) + 100000", "int(Ri) + 100000", "11", 23) + r"""
        float Sh = 0.78 + 0.4 * float(Hs & 255u) / 255.0;
        float Jw = 0.018 + 0.03 * saturate(Dist / 3000.0);
        float J = smoothstep(0.0, Jw, Rf) * smoothstep(1.0, 1.0 - Jw, Rf) * smoothstep(0.0, Jw * 0.8, Xf) * smoothstep(1.0, 1.0 - Jw * 0.8, Xf);
        C *= lerp(1.0, Sh * lerp(0.25, 1.0, J), Courses * Flat);
    }
}
if (Glitter > 0.002 && Courses < 0.002 && Flat > 0.001)
{
    // The geodes' floor: quartz grit and fallen crystal stones in the sand, each its own shade, dark in the gaps (a smooth
    // lilac-white floor read as cloud, 12-06). Two sizes; the grit fades first.
    float Gv = 1.0;
    for (int o = 0; o < 2; o++)
    {
        float S = o == 0 ? 28.0 : 7.0;
        float Fd = saturate(2.5 - Dist / (S * 160.0));
        if (Fd <= 0.0) continue;
        float2 Q = P.xy / S, I = floor(Q), F = Q - I;
        float D1 = 8.0, D2 = 8.0;
        uint Hb = 0u;
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
        {
            int2 Cc = int2(I + float2(x, y));
""" + hash_stmt("hg", "Cc.x", "Cc.y", "o + 5", 29) + r"""
            float2 R = float2(x, y) + float2(hg & 1023u, (hg >> 10) & 1023u) / 1023.0 * 0.8 + 0.1 - F;
            float d = dot(R, R);
            if (d < D1) { D2 = D1; D1 = d; Hb = hg; } else if (d < D2) { D2 = d; }
        }
        float Edge = sqrt(D2) - sqrt(D1);
        float Stone = o == 0 ? step(0.6, float((Hb >> 20) & 255u) / 255.0) : 1.0;
        float Sh = lerp(0.72, 1.18, float(Hb & 255u) / 255.0);
        float Cleft = smoothstep(0.0, o == 0 ? 0.22 : 0.3, Edge);
        Gv *= lerp(1.0, Sh * lerp(0.5, 1.0, Cleft), Stone * Fd * (o == 0 ? 1.0 : 0.6));
    }
    C *= lerp(1.0, Gv, saturate(Glitter) * Flat);
}
if (Bands > 0.002)
{
    // Gypsum: white growth bands every 1.4 m up the wall.
""" + vnoise("Wg", "P / 300.0", 103) + r"""
    float B = frac(Up / 1.4 + (Wg - 0.5) * 0.6);
    // (thin and half-strength, 12-06: a quarter of each 1.4 m white, once the rock's own light carried them, the Sinking
    // Geode's tubes were zebra-striped)
    float White = smoothstep(0.0, 0.04, B) * smoothstep(0.14, 0.1, B) * 0.55;
    C = lerp(C, lerp(C, float3(0.89, 0.87, 0.81) * 0.6 * Lum, White), Bands);
}
// Crystal faces: dark down in the clefts between the points, the tips paler.
C *= lerp(1.0, lerp(0.45, 1.12, DH), Druse);
return C;
"""
    rgb = mask(vc, "r", "g", "b")
    base = custom("CrystalLook", F3, look_code, [("VC", rgb), ("P", wp), ("Up", up_m), ("Agate", agate), ("Courses", courses),
                                                  ("Bands", bands), ("Druse", druse), ("DH", dh), ("Lum", lum), ("N", n),
                                                  ("Cam", cam), ("Glitter", glitter)])
    # Glitter: quartz specks catching the eye (a random facet per 3 cm cell that faces you), close by only.
    glint_code = r"""
float Dist = length(P - Cam);
if (Amt <= 0.002 || Dist > 1500.0) return 0.0;
float3 Q = floor(P / 3.0);
""" + hash_stmt("Hg", "int(Q.x)", "int(Q.y)", "int(Q.z)", 17) + r"""
if ((Hg & 15u) > 2u) return 0.0;
float3 Rn = normalize(normalize(N) + (float3((Hg >> 4) & 255u, (Hg >> 12) & 255u, (Hg >> 20) & 255u) / 255.0 - 0.5) * 0.9);
float3 Vd = normalize(Cam - P);
return pow(saturate(dot(Rn, Vd)), 180.0) * Amt * saturate(2.0 - Dist / 750.0) * 6.0;
"""
    glit = custom("CrystalGlint", F1, glint_code, [("P", wp), ("N", n), ("Cam", cam), ("Amt", add(glitter, mul(druse, k=0.5)))])
    # The normal: the rock's grain where it's rock, the points' faces where it's crystal (agate polished smooth).
    rock_bump = add(tri_bump("Ground/TEX_MWAM_Rock_nrm", big, w, 0.9), tri_bump("Ground/TEX_MWAM_Rock_nrm", small, w, 0.5))
    # (the flagstones polished: little of the rock's grain on a hewn floor)
    flat = custom("Flat", F1, "return smoothstep(0.55, 0.8, normalize(N).z);", [("N", n)])
    smooth = sat(add(add(druse, mul(agate, k=0.7)), mul(mul(courses, flat), k=0.85)))
    normal = normalized(add(add(n, mul(rock_bump, unary(unreal.MaterialExpressionOneMinus, smooth))), mask(dz, "r", "g", "b")))
    rough = lerp(lerp(vc_alpha(vc), const(0.24), druse), const(0.3), agate)
    # (the points' glints took the lights' white and the whole dome read as snow: a share of metal tints them with the
    # crystal's own colour, violet up the dome)
    mel.connect_material_property(mul(druse, k=0.35), "", unreal.MaterialProperty.MP_METALLIC)
    tip = expr(unreal.MaterialExpressionScalarParameter, parameter_name="TipGlow", default_value=0.35)
    # (CaveAmbient: the rock's own faint light, so a hall's floor and far walls read at rest; lit only by its points' glow
    # and the halls' lights, the Guano Mines were black and a geode's floor dark navy)
    # (0.085, 12-06: at 0.06 the Chandelier Gallery, the Guano Mines' alcoves and the Vault's rooms were still black
    # between their lamps)
    amb = expr(unreal.MaterialExpressionScalarParameter, parameter_name="CaveAmbient", default_value=0.085)
    # (the rock's own light carries its look, 12-06: of the vertex colour alone, it lit every geode's floor one flat grey
    # wherever the halls' lamps were weak, its grain, grit and stones gone)
    emissive = add(add(mul(mul(mul(rgb, power(dh, 4.0)), druse), tip), mul(const3((0.85, 0.8, 1.0)), glit)), mul(base, amb))
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish_n(base, rough, normal, specular=lerp(const(0.5), const(0.55), druse))

# ================================================================ M_CaveGlow
if want("caveglow"):
    begin("/Game/Terrain/M_CaveGlow")
    mat.set_editor_property("tangent_space_normal", False)
    wp = expr(unreal.MaterialExpressionWorldPosition)
    n = expr(unreal.MaterialExpressionVertexNormalWS)
    view = expr(unreal.MaterialExpressionCameraVectorWS)
    vc = expr(unreal.MaterialExpressionVertexColor)
    rgb, a = mask(vc, "r", "g", "b"), vc_alpha(vc)
    glow = expr(unreal.MaterialExpressionVectorParameter, parameter_name="GlowColor", default_value=unreal.LinearColor(0.45, 0.72, 1.0, 1.0))
    scale, self_l, veil = [expr(unreal.MaterialExpressionScalarParameter, parameter_name=p, default_value=d) for p, d in (("GlowScale", 1.0), ("Self", 0.5), ("Veil", 1.0))]
    look = custom("CaveGlow", F3, r"""
float3 Nn = normalize(N), Vv = normalize(V);
float Fr = pow(1.0 - saturate(abs(dot(Nn, Vv))), 3.0);
float Shade = 0.66 + 0.34 * dot(Nn, normalize(float3(0.45, 0.3, 0.84)));
if (Veil < 0.5) return VC * Self * Shade + Glow * A * A * 1.5 + Glow * Fr * 0.12;
// (what is inside is seen through the face: its place shifts behind it as you walk past)
float3 P1 = (P - Vv * 9.0) / float3(7.0, 7.0, 21.0), P2 = (P - Vv * 26.0) / float3(19.0, 19.0, 52.0);
"""+vnoise("Va","P1",301)+vnoise("Vb","P2",302)+vnoise("Vc","(P - Vv * 15.0) / 60.0",303)+r"""
float Flaw = smoothstep(0.52, 0.86, Va) * 0.55 + smoothstep(0.48, 0.8, Vb) * 0.75;
float Dark = smoothstep(0.2, 0.8, Vc);
// (deep in colour at the root and through the body, the light gathering toward the tip and along the edges)
float3 Deep = Glow * Glow;
float3 C = lerp(Deep, Glow, A) * (0.05 + A * 0.6) * Shade * Shade * 1.3 * lerp(0.7, 1.0, Dark);
C += lerp(Deep, lerp(Glow, 1.0, 0.12), A) * Flaw * (0.06 + A * 0.5) * 0.5;
C += lerp(Glow, 1.0, 0.3) * A * A * A * 0.35;
C += lerp(Glow, 1.0, 0.3) * Fr * (0.1 + 0.4 * A);
return C;
""", [("VC", rgb), ("A", a), ("N", n), ("V", view), ("P", wp), ("Glow", mask(glow, "r", "g", "b")), ("Self", self_l), ("Veil", veil)])
    level = mul(look, scale)
    steady = expr(unreal.MaterialExpressionEyeAdaptationInverse)
    ok_l = any(mel.connect_material_expressions(level, "", steady, p) for p in ("LightValue", "Light Value", "LightValueInput"))
    ok_a = any(mel.connect_material_expressions(const(0.85), "", steady, p) for p in ("Alpha", "AlphaInput"))
    if not (ok_l and ok_a):
        unreal.log_error(f"[Wildreach] caveglow: EyeAdaptationInverse inputs not connected ({ok_l} {ok_a})")
    mel.connect_material_property(steady, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish_n(mul(rgb, k=0.12), lerp(const(0.6), const(0.2), veil), n, specular=lerp(const(0.2), const(0.5), veil))

# ================================================================ M_FungalRock
if want("fungal"):
    begin("/Game/Terrain/M_FungalRock")
    mat.set_editor_property("tangent_space_normal", False)
    wp = expr(unreal.MaterialExpressionWorldPosition)
    cam = expr(unreal.MaterialExpressionCameraPositionWS)
    n, w = tri_weights()
    lum, big, small = grain(wp, w)
    vc = expr(unreal.MaterialExpressionVertexColor)
    u1, u2, u3 = uv(1), uv(2), uv(3)
    up_m, fbands = mask(u1, "r"), mask(u1, "g")
    moss, star = mask(u2, "r"), mask(u2, "g")
    vein, smooth_g = mask(u3, "r"), mask(u3, "g")
    # The moss's clumps (0..1): cushions a metre or two across, their outline bent by a slow warp (so they are never
    # blobs on a grid), ragged at the hand's scale, soft at their edges; more of it where Moss is higher. (A flat fill of
    # light with hard edges read as camouflage paint over the rock.)
    moss_pat = vnoise("Ma", "P / 420.0", 207) + vnoise("Mc", "P / 420.0 + float3(5.2, 1.3, 9.1)", 208) + r"""
float3 Pw = P + (float3(Ma, Mc, (Ma + Mc) * 0.5) - 0.5) * 160.0;
""" + vnoise("Mb", "Pw / 130.0", 201) + vnoise("Mf", "Pw / 36.0", 202) + vnoise("Mx", "P / 8.0", 203) + vnoise("Ms", "float3(P.x * 0.8 + P.y * 0.6 + P.z * 0.3, P.y * 0.8 - P.x * 0.6 - P.z * 0.2, P.z * 0.9 + P.x * 0.25) / 24.0", 209) + r"""
float Mn = Mb * 0.6 + Mf * 0.3 + Mx * 0.1;
float Cover = smoothstep(0.74 - Moss * 0.55, 0.92 - Moss * 0.55, Mn);
"""
    # The fissures (0..1): a net of thin cracks (the edges between 3D cells 2.2 m across, bent), in patches, wider with
    # distance so they don't break into dots. (A noise's ridge drew closed loops everywhere: a contour map.)
    vein_pat = vnoise("Va", "P / 600.0 + float3(3.1, 7.7, 1.3)", 204) + vnoise("Vb", "P / 300.0", 205) + r"""
float3 Qv = (P + (float3(Va, Vb, Va) - 0.5) * 140.0) / 220.0;
float3 Iv = floor(Qv), Fv = Qv - Iv;
float V1 = 8.0, V2 = 8.0;
for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
{
    int3 Cv = int3(Iv + float3(x, y, z));
""" + hash_stmt("Hv", "Cv.x", "Cv.y", "Cv.z", 29) + r"""
    float3 Rv = float3(x, y, z) + float3(Hv & 1023u, (Hv >> 10) & 1023u, (Hv >> 20) & 1023u) / 1023.0 - Fv;
    float dv = dot(Rv, Rv);
    if (dv < V1) { V2 = V1; V1 = dv; } else if (dv < V2) { V2 = dv; }
}
float Ev = sqrt(V2) - sqrt(V1);
float Wv = (1.5 + length(P - Cam) * 0.0008) / 220.0;
float Crack = smoothstep(Wv, Wv * 0.3, Ev) * smoothstep(0.55, 0.74, Va * 0.6 + Vb * 0.4);
""" + vnoise("Vk", "P / 90.0 + float3(9.4, 2.2, 5.5)", 210) + r"""
// (only some of the cells' edges crack, 12-06: every edge drawn, the net read as a honeycomb of cracked glass)
Crack *= smoothstep(0.42, 0.58, Vk);
"""
    look_code = r"""
float Moss = abs(MossIn);
float3 C = VC * Lum;
if (Bands > 0.002)
{
    // Flowstone: darker bands every 90 cm up the wall, bent a little.
""" + vnoise("Wb", "P / 280.0", 206) + r"""
    float B = frac(Up / 0.9 + (Wb - 0.5) * 0.7);
    C = lerp(C, C * lerp(1.0, 0.74, smoothstep(0.5, 0.58, B) * smoothstep(0.98, 0.9, B)), Bands);
}
if (Moss > 0.002)
{
""" + moss_pat + r"""
    C = lerp(C, float3(0.035, 0.075, 0.05) * lerp(Lum, 1.0, 0.5), Cover * 0.85);
}
if (Vein > 0.002)
{
""" + vein_pat + r"""
    C = lerp(C, float3(0.02, 0.015, 0.012), Crack * saturate(Vein * 3.0));
}
return C;
"""
    rgb = mask(vc, "r", "g", "b")
    base = custom("FungalLook", F3, look_code, [("VC", rgb), ("P", wp), ("Cam", cam), ("Up", up_m), ("Bands", fbands), ("MossIn", moss),
                                                 ("Vein", vein), ("Lum", lum)])
    glow_code = r"""
float Moss = max(MossIn, 0.0);
float3 E = 0;
float Dist = length(P - Cam);
if (Moss > 0.002)
{
""" + moss_pat + r"""
    // (each cushion glows in specks, not a flat fill; far off the specks are their mean; each breathes on its own time)
    // (the middle distance's specks on a turned lattice and held near their mean: square blobs on the grid read as pixels)
    float Speck = lerp(lerp(smoothstep(0.42, 0.8, Mx), 0.45 + (smoothstep(0.3, 0.8, Ms * 0.7 + Mf * 0.3) - 0.45) * 0.6, saturate(Dist / 1500.0 - 0.5)), 0.45, saturate(Dist / 6000.0 - 0.5));
    // (specks, not a fill: at 0.2 + 0.8 a speck, saturated cyan, the cushions read as camouflage paint over every wall)
    // (x0.22, 12-06: at 0.3 the halls' floors still read as cyan camouflage)
    E += float3(0.07, 0.62, 0.5) * Cover * (0.04 + 0.96 * Speck * Speck) * saturate(0.3 + Moss) * 0.22 * (1.0 + Shimmer * sin(6.2832 * (Time * 0.07 + Mb * 3.0)));
}
if (Star > 0.002)
{
    // Starthread: a speck of white light in some of the 25 cm cells (on the surface, round its cell's point), its size
    // held to a pixel or so far off and its light spread to keep the same total (no shimmer, no dark far ceilings).
    float Cs = 25.0;
    float3 Q = P / Cs, I = floor(Q);
""" + hash_stmt("Hs", "int(I.x)", "int(I.y)", "int(I.z)", 23) + r"""
    // (one cell in five, 12-06: three in eight, past 20 m their pixels ran together into patches of static)
    float On = (Hs & 15u) < 3u ? 1.0 : 0.0;
    float3 Pt = (I + 0.3 + float3((Hs >> 4) & 255u, (Hs >> 12) & 255u, (Hs >> 20) & 255u) / 255.0 * 0.4) * Cs;
    float3 Nn = normalize(N);
    float3 R = P - Pt;
    float Dd = length(R - Nn * dot(R, Nn));
    float Rr = 1.6 + float((Hs >> 28) & 7u) * 0.3;
    float Re = min(max(Rr, Dist * 0.0013), Cs * 0.2);
    float Dot = On * (Rr * Rr) / (Re * Re) * smoothstep(Re, Re * 0.25, Dd);
    float Avg = 0.1875 * 3.14159 * Rr * Rr / (Cs * Cs) * 0.6;
    float Far = saturate((Dist * 0.0013 - Cs * 0.15) / (Cs * 0.05));
    E += float3(0.89, 0.92, 0.87) * lerp(Dot, Avg, Far) * 2.2 * Star;
}
if (Vein > 0.002)
{
""" + vein_pat + r"""
    E += float3(0.8, 0.35, 0.05) * Crack * Vein * 0.8;
}
// The smooth glow: teal over 0 (the Grottos' waterline), amber under it (the Heart Grotto's honey light).
E += Smooth > 0.0 ? float3(0.013, 0.26, 0.24) * Smooth : float3(0.8, 0.42, 0.08) * -Smooth;
// The rock round the light catches a little of it (the cave's shape reads by its own glow, softly), and every rock a
// faint light of its own (Ambient: the halls between the glows were black).
// (of the rock's look, not its vertex colour, 12-06: lit mostly by these, the halls' walls and floors drew flat)
E += Base * 0.05 * saturate(Moss * 1.5 + Star + Vein + abs(Smooth) * 2.0);
E += Base * Ambient;
return E;
"""
    # (the shimmer per cushion, in the glow node: a sine over the world drew bright and dark stripes across every floor)
    shimmer_amt = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Shimmer", default_value=0.2)
    t = expr(unreal.MaterialExpressionTime)
    amb = expr(unreal.MaterialExpressionScalarParameter, parameter_name="CaveAmbient", default_value=0.018)
    glow = custom("FungalGlow", F3, glow_code, [("P", wp), ("N", n), ("Cam", cam), ("VC", rgb), ("Base", base), ("MossIn", moss), ("Star", star), ("Vein", vein),
                                                 ("Smooth", smooth_g), ("Time", t), ("Shimmer", shimmer_amt), ("Ambient", amb)])
    scale = expr(unreal.MaterialExpressionScalarParameter, parameter_name="GlowScale", default_value=3.0)
    mel.connect_material_property(mul(glow, scale), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rock_bump = add(tri_bump("Ground/TEX_MWAM_Rock_nrm", big, w, 0.8), tri_bump("Ground/TEX_MWAM_Rock_nrm", small, w, 0.45))
    normal = normalized(add(n, rock_bump))
    finish_n(base, vc_alpha(vc), normal, specular=const(0.4))

# ================================================================ M_LayerWall
if want("wall"):
    begin("/Game/Terrain/M_LayerWall")
    mat.set_editor_property("tangent_space_normal", False)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", 0.5)
    wp = expr(unreal.MaterialExpressionWorldPosition)
    n, w = tri_weights()
    lum, big, small = grain(wp, w)
    vc = expr(unreal.MaterialExpressionVertexColor)
    u0 = uv(0)
    # The beds (metres along the wall U, up it V): great beds 2.5-7 m thick, each its own shade (what reads from the
    # doline's floor, 150 m off), and in them the fine beds 0.5-1.5 m with their dark joints and cross joints every 1.5-4 m
    # (faded out with distance before they shimmer); all bent a little along the wall; long dark stains run down it from
    # the ledges. Returns the brightness (x) and the joint's slope (y: +1 on a bed's top edge, which faces up, -1 on its
    # bottom edge).
    beds_code = r"""
float U = UV.x, V = UV.y;
float PxM = length(P - Cam) * 0.0012 / 100.0;
float Fine = saturate(1.6 - PxM / 0.035);
float2 Q = float2(U / 23.0, V / 23.0);
int2 I = int2(floor(Q)); float2 F = Q - floor(Q); float2 S = F * F * (3.0 - 2.0 * F);
float Wv = 0.0;
for (int c = 0; c < 4; c++)
{
    int2 o = int2(c & 1, c >> 1); int2 k = I + o;
""" + hash_stmt("Hw", "k.x", "k.y", "1", 31) + r"""
    float2 w2 = lerp(1.0 - S, S, float2(o));
    Wv += float(Hw & 65535u) / 65535.0 * w2.x * w2.y;
}
float Tm = V / 4.6 + (Wv - 0.5) * 0.7;
float Mi = floor(Tm), Mf = Tm - Mi;
""" + hash_stmt("Hm", "int(Mi) + 100000", "13", "4", 43) + hash_stmt("Hn", "int(Mi) + 100001", "13", "4", 43) + r"""
float Major = lerp(0.72 + 0.42 * float(Hm & 255u) / 255.0, 0.72 + 0.42 * float(Hn & 255u) / 255.0, smoothstep(0.9, 1.0, Mf));
float MajorJoint = lerp(1.0, smoothstep(0.0, 0.02, Mf) * smoothstep(1.0, 0.98, Mf), saturate(1.6 - PxM / 0.12));
float T = V / 0.95 + (Wv - 0.5) * 1.2;
float Bi = floor(T), Bf = T - Bi;
""" + hash_stmt("Hb", "int(Bi) + 100000", "11", "2", 37) + r"""
float Shade = 0.9 + 0.2 * float(Hb & 255u) / 255.0;
float Joint = smoothstep(0.0, 0.06, Bf) * smoothstep(1.0, 0.94, Bf);
float Cw = 1.5 + 2.5 * float((Hb >> 8) & 255u) / 255.0;
float Cf = frac((U + float((Hb >> 16) & 255u)) / Cw);
float Cross = smoothstep(0.0, 0.02, Cf) * smoothstep(1.0, 0.98, Cf);
float Lines = lerp(1.0, lerp(0.45, 1.0, Joint * Cross), Fine);
float2 Qs = float2(U / 1.6 + (Wv - 0.5) * 3.0, V / 26.0);
int2 Is = int2(floor(Qs)); float2 Fs = Qs - floor(Qs); float2 Ss = Fs * Fs * (3.0 - 2.0 * Fs);
float St = 0.0;
for (int c2 = 0; c2 < 4; c2++)
{
    int2 o = int2(c2 & 1, c2 >> 1); int2 k = Is + o;
""" + hash_stmt("Hs", "k.x", "k.y", "2", 41) + r"""
    float2 w2 = lerp(1.0 - Ss, Ss, float2(o));
    St += float(Hs & 65535u) / 65535.0 * w2.x * w2.y;
}
float Stain = smoothstep(0.6, 0.9, St) * 0.3;
return float2(Major * lerp(1.0, Shade, Fine) * Lines * lerp(0.55, 1.0, MajorJoint) * (1.0 - Stain), (1.0 - Joint) * (Bf > 0.5 ? 1.0 : -1.0) * Fine);
"""
    cam = expr(unreal.MaterialExpressionCameraPositionWS)
    beds = custom("Beds", unreal.CustomMaterialOutputType.CMOT_FLOAT2, beds_code, [("UV", u0), ("P", wp), ("Cam", cam)])
    base = mul(mul(mask(vc, "r", "g", "b"), lum), mask(beds, "r"))
    # (the joints' relief: a bed's top edge turned up, its bottom edge down, the grain over all)
    groove = mul(const3((0.0, 0.0, 1.0)), mul(mask(beds, "g"), k=0.45))
    normal = normalized(add(add(n, tri_bump("Ground/TEX_MWAM_Rock_nrm", big, w, 0.9)), add(tri_bump("Ground/TEX_MWAM_Rock_nrm", small, w, 0.5), groove)))
    dither = expr(unreal.MaterialExpressionMaterialFunctionCall)
    dither.set_material_function(unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA"))
    if not any(mel.connect_material_expressions(vc_alpha(vc), "", dither, p) for p in ("Alpha Threshold", "AlphaThreshold", "Alpha")):
        unreal.log_error("[Wildreach] layerwall: DitherTemporalAA input not connected")
    mel.connect_material_property(dither, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    finish_n(base, const(0.86), normal, specular=const(0.35))

# ================================================================ M_SkyRoot
# The sky islands' rock under their tops (WRSkyIsland's rim and root; 12-06): the MW rock projected along the three
# axes (blended by the surface's own normal) under the mesh's strata colours, fine bedding lines every 75 cm, and the
# light thrown up from the land and the sea below (Bounce, x the day: UWRSkyWorld sets it). In the land's ground
# material the roots' texture smeared down every face in tan and white blotches; a plain rough rock drew them near black
# (no light reaches a face turned down 500-1,400 m over the land).
if want("skyroot"):
    begin("/Game/Terrain/M_SkyRoot")
    mat.set_editor_property("tangent_space_normal", False)
    wp = expr(unreal.MaterialExpressionWorldPosition)
    cam = expr(unreal.MaterialExpressionCameraPositionWS)
    n, w = tri_weights()
    lum, big, small = grain(wp, w)
    vc = expr(unreal.MaterialExpressionVertexColor)
    rgb = mask(vc, "r", "g", "b")
    beds_code = r"""
""" + vnoise("Wb", "P / 900.0", 301) + vnoise("Wc", "P / 160.0", 302) + r"""
float T = P.z / 75.0 + (Wb - 0.5) * 2.0 + (Wc - 0.5) * 0.25;
float Bf = frac(T);
float Line = lerp(0.68, 1.0, smoothstep(0.0, 0.07, Bf) * smoothstep(1.0, 0.9, Bf));
// (far off, the lines' mean: thinner than a pixel they would shimmer)
return lerp(Line, 0.9, saturate(length(P - Cam) / 30000.0)) * lerp(0.88, 1.1, Wc);
"""
    beds = custom("RootBeds", F1, beds_code, [("P", wp), ("Cam", cam)])
    # (grain() comes to 0.2 on average, not 1: the MW rock is a dark one. Every island was a near-black cone by day, 12-28.
    # Here it is brought to 1 with half its contrast, over strata at a pale rock's albedo.)
    detail = expr(unreal.MaterialExpressionClamp, min_default=0.45, max_default=1.6)
    link(lerp(const(1.0), mul(lum, k=5.0), const(0.55)), detail, "", "")
    rock = mul(mul(mul(rgb, detail), beds), k=0.62)
    # Rain draws dark streaks down the faces and leaves pale lime beside them; moss and grass spill from the lip (vertex
    # alpha: 1 at the lip, 0 past the rim) and lie on whatever ledge faces up.
    life_code = r"""
""" + vnoise("Sa", "float3(P.xy / 420.0, P.z / 5200.0)", 311) + vnoise("Sb", "float3(P.xy / 130.0, P.z / 2600.0 + 7.0)", 312) + vnoise("Sc", "P / 2600.0", 313) + vnoise("Ma", "float3(P.xy / 260.0, P.z / 900.0)", 314) + vnoise("Mb", "P / 70.0", 315) + r"""
float Streak = smoothstep(0.52, 0.80, Sa * 0.65 + Sb * 0.35);
float Lime = smoothstep(0.60, 0.85, 1.0 - Sa * 0.6 - Sb * 0.4) * 0.5;
float M = saturate((A * 1.25 - 0.35 + (Ma - 0.5) * 0.9 + (Mb - 0.5) * 0.35) * 2.2);
M = max(M, saturate((N.z - 0.12) * 4.0 + (Mb - 0.5) * 1.2) * saturate(0.35 + Ma));
return float4(lerp(1.0, 0.52, Streak) + Lime * 0.45, M, Sc, Mb);
"""
    life = custom("RootLife", unreal.CustomMaterialOutputType.CMOT_FLOAT4, life_code, [("P", wp), ("N", n), ("A", vc_alpha(vc))])
    warm = lerp(const3((0.90, 0.97, 1.06)), const3((1.10, 1.0, 0.86)), mask(life, "b"))
    rock = mul(mul(rock, warm), mask(life, "r"))
    moss = mul(lerp(const3((0.050, 0.072, 0.018)), const3((0.135, 0.165, 0.045)), mask(life, "a")), add(const(0.55), mul(detail, k=0.45)))
    base = lerp(rock, moss, mask(life, "g"))
    normal = normalized(add(add(n, tri_bump("Ground/TEX_MWAM_Rock_nrm", big, w, 0.8)), tri_bump("Ground/TEX_MWAM_Rock_nrm", small, w, 0.45)))
    bounce = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Bounce", default_value=0.2)
    down = sat(mul(mask(n, "b"), k=-1.0))
    emissive = mul(mul(base, bounce), add(const(0.35), mul(down, k=0.65)))
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish_n(base, const(0.86), normal, specular=const(0.35))

# ================================================================ M_SkyDeck (the Bridge Sentinel's deck slabs)
if want("skydeck"):
    # Each slab its own cube (a broken one goes: WRSkyBosses). In M_Rock's boulder bump at a grazing view the 8 m deck read
    # as choppy dark water, and navy in an island's shadow (12-06): dressed stone, the grain gentle, a little of the day's
    # light thrown up off the clouds (Bounce, x the day: UWRSkyWorld sets it with the roots').
    begin("/Game/Terrain/M_SkyDeck")
    mat.set_editor_property("tangent_space_normal", False)
    wp = expr(unreal.MaterialExpressionWorldPosition)
    n, w = tri_weights()
    lum, big, small = grain(wp, w)
    tint = expr(unreal.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=unreal.LinearColor(0.42, 0.41, 0.39, 1))
    base = mul(tint, add(const(0.6), mul(lum, k=0.4)))
    normal = normalized(add(add(n, tri_bump("Ground/TEX_MWAM_Rock_nrm", big, w, 0.22)), tri_bump("Ground/TEX_MWAM_Rock_nrm", small, w, 0.12)))
    bounce = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Bounce", default_value=0.3)
    emissive = mul(mul(base, bounce), k=0.5)
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish_n(base, const(0.84), normal, specular=const(0.4))

# ================================================================ M_SkyFall (the sky islands' waterfalls)
if want("skyfall"):
    # The sheets off the islands' lips (WRSkyScenery2 Falls: U across the sheet 0..1, V down it in ~26 m lengths). The
    # water pack's waterfall drew nothing up there, the river material a strip of
    # glass: white aerated water in streaks streaming down at two speeds over a grey-blue body, thinning at its sides,
    # two-sided, a little light of its own so it reads against a sunlit cliff and in the root's shade.
    begin("/Game/Terrain/M_SkyFall")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    t0 = uv(0)
    uu, vv = mask(t0, "r"), mask(t0, "g")
    tm = expr(unreal.MaterialExpressionTime)
    speed = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Speed", default_value=1.0)
    ts = mul(tm, speed)
    # Streaks: value noise stretched down the sheet at three sizes (a column ~1 m across and ~16 m long, a fine one, a broad
    # band), streaming down at about 9 m/s. (The pack's variation mask, stretched, was too soft: the sheets read as boards.)
    streak_code = r"""
""" + vnoise("Na", "float3(U * 14.0, V * 1.6 - T * 0.55, 0.0)", 501) + vnoise("Nb", "float3(U * 31.0 + 7.0, V * 3.2 - T * 0.9, 3.0)", 502) + vnoise("Nc", "float3(U * 6.0 + 3.0, V * 0.8 - T * 0.3, 5.0)", 503) + r"""
float S = Na * 0.5 + Nb * 0.3 + Nc * 0.2;
return saturate((S - 0.42) * 4.0 + 0.5);
"""
    streak = custom("FallStreaks", F1, streak_code, [("U", uu), ("V", vv), ("T", ts)])
    edge = mul(sat(mul(uu, k=4.0)), sat(mul(sub(const(1.0), uu), k=4.0)))
    # Vertex alpha: the sheet thinning away at its foot and where a lower tier starts off a ledge.
    va = vc_alpha(expr(unreal.MaterialExpressionVertexColor))
    opacity_p = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Opacity", default_value=0.85)
    opacity = sat(mul(mul(mul(add(const(0.08), mul(streak, k=0.9)), edge), va), opacity_p))
    base = lerp(const3((0.30, 0.40, 0.46)), const3((0.90, 0.92, 0.94)), streak)
    glow = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Glow", default_value=0.12)
    mel.connect_material_property(mul(base, glow), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    finish(base, const(0.35))
