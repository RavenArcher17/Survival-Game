"""The two underground layers' rock (the Crystal caves, the Fungal caverns) and the steep walls lined over the island's
ground where it was cut into them (the Great Doline). Safe to re-run.
Run: UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script="Tools/terrain/build_cave_rock_materials.py"
     WR_MATERIALS=crystal (comma list of crystal, fungal, wall) rebuilds only those.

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
if (Agate > 0.002)
{
    // Agate: bands by the height over the floor, bent by noise; each band its own of five colours, fine growth lines in it.
""" + vnoise("Wn", "P / 340.0", 101) + vnoise("Wf", "P / 85.0", 102) + r"""
    float T = Up / 0.55 + (Wn - 0.5) * 1.8 + (Wf - 0.5) * 0.3;
    float Bi = floor(T), Bf = T - Bi;
""" + hash_stmt("Ha", "int(Bi) + 100000", "7", "3", 11) + hash_stmt("Hb", "int(Bi) + 100001", "7", "3", 11) + r"""
    float3 Pal[5] = { float3(0.79, 0.69, 0.53), float3(0.39, 0.10, 0.042), float3(0.27, 0.25, 0.32), float3(0.58, 0.57, 0.65), float3(0.07, 0.065, 0.09) };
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
    C *= lerp(1.0, Shade * lerp(0.35, 1.0, Joint), Courses);
}
if (Bands > 0.002)
{
    // Gypsum: white growth bands every 1.4 m up the wall.
""" + vnoise("Wg", "P / 300.0", 103) + r"""
    float B = frac(Up / 1.4 + (Wg - 0.5) * 0.6);
    float White = smoothstep(0.0, 0.06, B) * smoothstep(0.34, 0.26, B);
    C = lerp(C, lerp(C, float3(0.89, 0.87, 0.81) * 0.6 * Lum, White), Bands);
}
// Crystal faces: dark down in the clefts between the points, the tips paler.
C *= lerp(1.0, lerp(0.45, 1.12, DH), Druse);
return C;
"""
    rgb = mask(vc, "r", "g", "b")
    base = custom("CrystalLook", F3, look_code, [("VC", rgb), ("P", wp), ("Up", up_m), ("Agate", agate), ("Courses", courses),
                                                  ("Bands", bands), ("Druse", druse), ("DH", dh), ("Lum", lum)])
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
    smooth = sat(add(druse, mul(agate, k=0.7)))
    normal = normalized(add(add(n, mul(rock_bump, unary(unreal.MaterialExpressionOneMinus, smooth))), mask(dz, "r", "g", "b")))
    rough = lerp(lerp(vc_alpha(vc), const(0.24), druse), const(0.3), agate)
    # (the points' glints took the lights' white and the whole dome read as snow: a share of metal tints them with the
    # crystal's own colour, violet up the dome)
    mel.connect_material_property(mul(druse, k=0.35), "", unreal.MaterialProperty.MP_METALLIC)
    tip = expr(unreal.MaterialExpressionScalarParameter, parameter_name="TipGlow", default_value=0.35)
    # (CaveAmbient: the rock's own faint light, so a hall's floor and far walls read at rest; lit only by its points' glow
    # and the halls' lights, the Guano Mines were black and a geode's floor dark navy)
    amb = expr(unreal.MaterialExpressionScalarParameter, parameter_name="CaveAmbient", default_value=0.06)
    emissive = add(add(mul(mul(mul(rgb, power(dh, 4.0)), druse), tip), mul(const3((0.85, 0.8, 1.0)), glit)), mul(rgb, amb))
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish_n(base, rough, normal, specular=lerp(const(0.5), const(0.55), druse))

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
    E += float3(0.07, 0.62, 0.5) * Cover * (0.04 + 0.96 * Speck * Speck) * saturate(0.3 + Moss) * 0.3 * (1.0 + Shimmer * sin(6.2832 * (Time * 0.07 + Mb * 3.0)));
}
if (Star > 0.002)
{
    // Starthread: a speck of white light in some of the 25 cm cells (on the surface, round its cell's point), its size
    // held to a pixel or so far off and its light spread to keep the same total (no shimmer, no dark far ceilings).
    float Cs = 25.0;
    float3 Q = P / Cs, I = floor(Q);
""" + hash_stmt("Hs", "int(I.x)", "int(I.y)", "int(I.z)", 23) + r"""
    float On = (Hs & 7u) < 3u ? 1.0 : 0.0;
    float3 Pt = (I + 0.3 + float3((Hs >> 4) & 255u, (Hs >> 12) & 255u, (Hs >> 20) & 255u) / 255.0 * 0.4) * Cs;
    float3 Nn = normalize(N);
    float3 R = P - Pt;
    float Dd = length(R - Nn * dot(R, Nn));
    float Rr = 1.6 + float((Hs >> 28) & 7u) * 0.3;
    float Re = min(max(Rr, Dist * 0.0013), Cs * 0.2);
    float Dot = On * (Rr * Rr) / (Re * Re) * smoothstep(Re, Re * 0.25, Dd);
    float Avg = 0.375 * 3.14159 * Rr * Rr / (Cs * Cs) * 0.6;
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
E += VC * 0.05 * saturate(Moss * 1.5 + Star + Vein + abs(Smooth) * 2.0);
E += VC * Ambient;
return E;
"""
    # (the shimmer per cushion, in the glow node: a sine over the world drew bright and dark stripes across every floor)
    shimmer_amt = expr(unreal.MaterialExpressionScalarParameter, parameter_name="Shimmer", default_value=0.2)
    t = expr(unreal.MaterialExpressionTime)
    amb = expr(unreal.MaterialExpressionScalarParameter, parameter_name="CaveAmbient", default_value=0.018)
    glow = custom("FungalGlow", F3, glow_code, [("P", wp), ("N", n), ("Cam", cam), ("VC", rgb), ("MossIn", moss), ("Star", star), ("Vein", vein),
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
