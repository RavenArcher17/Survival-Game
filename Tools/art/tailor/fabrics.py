"""What clothes are made of. tex: the texture pair (Outfits/Common or Armor, or this tool's own in Outfits/Tailor); cm: how
wide one repeat is; tint, desat, rough, metal, norm: the material's numbers; trim: how strongly the trim amount takes the
element's colour; sheet: 'garment' (cloth and leather) or 'armor' (hard, with seams that glow)."""
F = {}


def fab(name, tex, cm, tint=(1, 1, 1), rough=0.85, metal=0.0, norm=1.0, desat=0.0, trim=0.4, sheet="garment", **kw):
    F[name] = dict(tex=tex, cm=cm, tint=tuple(tint), rough=rough, metal=metal, norm=norm, desat=desat, trim=trim, sheet=sheet, **kw)


# tier 0
fab("wrap_linen", "T_Linen", 9, (1.25, 1.2, 1.12), 0.92, norm=1.2)
fab("wrap_linen_worn", "T_Linen", 9, (0.80, 0.70, 0.60), 0.95, norm=1.2)
fab("wrap_breeches", "T_Linen", 7, (0.40, 0.31, 0.25), 0.95, norm=1.3)
fab("rope", "T_Rope", 5, (0.95, 0.85, 0.68), 0.9, norm=1.3)
fab("rawhide", "T_Leather", 24, (1.35, 1.12, 0.86), 0.72, norm=0.9)
fab("leather", "T_Leather", 26, (0.95, 0.85, 0.75), 0.6, norm=0.9)
fab("leather_dark", "T_Leather", 26, (0.62, 0.58, 0.56), 0.55, norm=0.9, desat=0.35)

# metals: one planished plate, tinted
M = dict(WearRough=-0.10, Wear=0.55, Shade=0.30, Stain=0.45, CreviceRough=0.22, RoughVary=0.22)
MW = dict(WearTint=(1.30, 1.30, 1.30))


def metal(name, tint, rough=0.50, cm=16, **kw):
    fab(name, "T_Ta_Metal", cm, tint, rough, 1.0, norm=1.0, sc={**M, **kw.pop("sc", {})}, vec=MW, **kw)


metal("brass", (0.95, 0.74, 0.42), 0.46, 10)

# tier 1
fab("hide_soft", "T_Leather", 22, (1.25, 1.18, 1.08), 0.88, norm=0.8, desat=0.45, sc=dict(Stain=0.5, Fuzz=0.3))
fab("hide_vest", "T_Leather", 30, (1.62, 1.50, 1.32), 0.85, norm=1.1, desat=0.45, sc=dict(Stain=0.6, Fuzz=0.3))
fab("hide_boot", "T_Leather", 24, (0.88, 0.80, 0.72), 0.7, norm=1.0, desat=0.35)
fab("hide_pelt", "T_Ta_Hair", 12, (0.34, 0.27, 0.21), 0.95, norm=0.5)
fab("hide_fur", "T_Ta_Hair", 7, (0.62, 0.50, 0.38), 0.92, norm=0.45, trim=0.5, sc=dict(Fuzz=0.6, Wear=0.9), vec=dict(WearTint=(1.55, 1.5, 1.42)))
fab("hide_lace", "T_Leather", 12, (1.7, 1.5, 1.2), 0.8, desat=0.4)
fab("bone", "T_Bone", 14, (0.95, 0.9, 0.8), 0.55)
# tier 2
W = dict(Fuzz=0.5, Stain=0.4)
fab("wool_umber", "T_Ta_Twill", 5, (0.52, 0.40, 0.30), 0.95, norm=0.9, sc=W)
fab("quilt_flax", "T_Ta_Quilt", 17, (0.92, 0.80, 0.62), 0.93, norm=0.9, sc=W)
metal("copper", (1.0, 0.56, 0.38), 0.46)
metal("copper_scale", (0.96, 0.52, 0.34), 0.48, 20, sc=dict(Stain=0.6))
# tier 3
fab("wool_dark", "T_Ta_Twill", 5, (0.29, 0.27, 0.27), 0.95, norm=0.9, sc=W)
fab("wool_ochre", "T_Ta_Twill", 5, (0.66, 0.47, 0.25), 0.95, norm=0.9, sc=W)
metal("bronze", (0.90, 0.65, 0.36), 0.46)
metal("bronze_lam", (0.86, 0.60, 0.33), 0.48, 20, sc=dict(Stain=0.6))
fab("cord_trim", "T_Rope", 3, (0.8, 0.5, 0.4), 0.85, trim=0.9)
# tier 4
metal("iron", (0.62, 0.64, 0.67), 0.50)
fab("mail", "T_Ta_Mail", 8.4, (0.66, 0.68, 0.71), 0.50, 0.9, norm=0.8, sc=dict(Shade=0.35, Stain=0.5))
fab("tabard", "T_Ta_Twill", 5, (0.6, 0.3, 0.26), 0.92, norm=0.8, trim=0.9, sc=W)
fab("slot_dark", "T_Leather", 20, (0.06, 0.06, 0.06), 0.95)
fab("crest_hair", "T_Ta_Hair", 7, (0.8, 0.5, 0.42), 0.85, norm=0.45, trim=0.9, sc=dict(Fuzz=0.5))

# ---- the land sets ---------------------------------------------------------------------------------------------------

def hexc(h, k=1.0):
    return tuple(((int(h[i:i + 2], 16) / 255) ** 2.2) * k for i in (1, 3, 5))


def glow(name, tex, cm, tint, col, nits, rough=0.4, **kw):
    """A stuff with light of its own where its glow amount says so."""
    sc = kw.pop("sc", {}); fab(name, tex, cm, tint, rough, sc={"SeamNits": nits, **sc}, vec=dict(SeamColor=hexc(col)), **kw)


# fire: basalt, blackened steel, embers
metal("forge_steel", (0.27, 0.255, 0.25), 0.44, sc=dict(Wear=1.3))
fab("basalt", "T_Ta_Glass", 26, (0.21, 0.19, 0.18), 0.62, 0.15, norm=0.7, sc=dict(Wear=1.1, Stain=0.5))
glow("ember", "T_Ta_Glass", 8, (0.55, 0.16, 0.05), "#FF5A14", 5.0)
fab("leather_scorch", "T_Leather", 26, (0.34, 0.29, 0.27), 0.62, norm=1.0, desat=0.5, sc=dict(Stain=0.7))
fab("quilt_char", "T_Ta_Quilt", 17, (0.17, 0.15, 0.145), 0.95, norm=0.9, sc=W)
fab("horn_black", "T_Ta_Bark", 11, (0.20, 0.165, 0.145), 0.45, norm=0.35, sc=dict(Wear=1.2))
# lightning: slate wool, copper wire, stormglass
fab("quilt_slate", "T_Ta_Quilt", 15, (0.33, 0.36, 0.44), 0.93, norm=0.9, sc=W)
fab("wool_slate", "T_Ta_Twill", 5, (0.25, 0.28, 0.35), 0.95, norm=0.9, sc=W)
fab("fur_grey", "T_Ta_Hair", 7, (0.62, 0.62, 0.64), 0.92, norm=0.45, sc=dict(Fuzz=0.6, Wear=0.9), vec=dict(WearTint=(1.5, 1.5, 1.5)))
glow("stormglass", "T_Ta_Glass", 9, (0.42, 0.40, 0.72), "#B9A7FF", 2.2, 0.22, norm=0.5)
glow("lens", "T_Ta_Metal", 20, (0.30, 0.36, 0.60), "#B9A7FF", 0.6, 0.12)
# sun: sand linen, gold, sunstone
fab("dune_linen", "T_Linen", 9, (1.42, 1.32, 1.12), 0.93, norm=1.1, desat=0.15, sc=dict(Fuzz=0.3))
fab("dune_ochre", "T_Linen", 8, (1.05, 0.72, 0.36), 0.93, norm=1.1, sc=dict(Fuzz=0.3))
fab("dune_umber", "T_Linen", 7, (0.62, 0.42, 0.27), 0.94, norm=1.2, sc=dict(Fuzz=0.3))
metal("gold", (1.0, 0.76, 0.36), 0.42, 12)
glow("sunstone", "T_Ta_Glass", 8, (1.0, 0.62, 0.20), "#FFC23A", 3.0, 0.25, norm=0.4)
# nature: bark, leaf, moss, amber
fab("bark", "T_Ta_Bark", 30, (0.50, 0.375, 0.27), 0.86, norm=0.55, sc=dict(Wear=0.9, Stain=0.5), vec=dict(WearTint=(1.6, 1.45, 1.2)))
fab("leaf", "T_Leather", 12, (0.60, 0.98, 0.42), 0.7, norm=0.6, desat=0.75, sc=dict(Wear=0.8, Stain=0.6), vec=dict(WearTint=(1.5, 1.35, 0.9)))
fab("moss", "T_Ta_Hair", 5, (0.33, 0.44, 0.18), 0.97, norm=0.4, sc=dict(Fuzz=0.7, Wear=0.8), vec=dict(WearTint=(1.6, 1.6, 1.2)))
fab("wool_moss", "T_Ta_Twill", 5, (0.31, 0.36, 0.22), 0.95, norm=0.9, sc=W)
fab("antler", "T_Ta_Bark", 11, (0.72, 0.60, 0.45), 0.6, norm=0.32, sc=dict(Wear=0.7))
glow("amber", "T_Ta_Metal", 16, (1.0, 0.46, 0.10), "#FF9A2A", 1.6, 0.2)
# wind: pale silk, feathers, levistone
fab("silk_pale", "T_Ta_Twill", 1.6, (1.30, 1.34, 1.34), 0.55, norm=0.25, sc=dict(Fuzz=0.7, Stain=0.12))
fab("silk_teal", "T_Ta_Twill", 1.6, (0.50, 0.78, 0.76), 0.52, norm=0.25, sc=dict(Fuzz=0.7, Stain=0.15))
fab("feather", "T_Ta_Hair", 5, (1.62, 1.68, 1.70), 0.75, norm=0.22, sc=dict(Fuzz=0.4, Wear=1.0, Stain=0.15), vec=dict(WearTint=(0.55, 0.72, 0.74)))
metal("silver", (0.86, 0.88, 0.92), 0.38, 12)
glow("levistone", "T_Ta_Glass", 9, (0.50, 0.82, 0.80), "#9FE6DF", 1.6, 0.35, sc=dict(BobCm=1.6, BobHz=0.35))
fab("leather_white", "T_Leather", 26, (2.0, 2.2, 2.4), 0.65, norm=0.9, desat=0.75)
# arcane: violet cloth, runes, ward crystal
fab("ward_violet", "T_Ta_Twill", 4, (0.34, 0.20, 0.56), 0.88, norm=0.7, sc=W)
fab("ward_dark", "T_Ta_Twill", 4, (0.155, 0.12, 0.25), 0.9, norm=0.7, sc=W)
fab("ward_leather", "T_Leather", 26, (0.62, 0.52, 0.80), 0.55, norm=0.9, desat=0.75)
glow("rune", "T_Ta_Metal", 9, (0.62, 0.42, 0.95), "#A35CFF", 4.0)
glow("ward_crystal", "T_Ta_Glass", 9, (0.55, 0.32, 0.90), "#8E4DFF", 2.2, 0.2, norm=0.4)
# frost: pale steel, white fur, ice
metal("rime_steel", (0.78, 0.86, 0.94), 0.44)
metal("rime_scale", (0.74, 0.83, 0.92), 0.46, 20, sc=dict(Stain=0.5))
fab("fur_white", "T_Ta_Hair", 7, (1.75, 1.80, 1.86), 0.92, norm=0.4, sc=dict(Fuzz=0.6, Wear=0.6, Shade=0.55), vec=dict(WearTint=(1.25, 1.25, 1.25)))
glow("ice", "T_Ta_Glass", 12, (0.62, 0.84, 1.0), "#8CC8F0", 0.8, 0.16, norm=0.5)
fab("wool_ice", "T_Ta_Twill", 5, (0.36, 0.45, 0.56), 0.95, norm=0.9, sc=W)
# blood: croc hide, bloodmoss
fab("croc", "T_Ta_Croc", 7.5, (0.235, 0.175, 0.125), 0.36, norm=0.8, sc=dict(Wear=0.7, Stain=0.7))
fab("croc_dark", "T_Ta_Croc", 12, (0.125, 0.095, 0.08), 0.32, norm=0.9, sc=dict(Wear=0.9, Stain=0.5))
fab("bloodmoss", "T_Ta_Hair", 5, (0.52, 0.075, 0.07), 0.95, norm=0.4, sc=dict(Fuzz=0.7, Wear=0.9), vec=dict(WearTint=(1.8, 1.3, 1.2)))
fab("wool_blood", "T_Ta_Twill", 5, (0.33, 0.085, 0.085), 0.95, norm=0.9, sc=W)
fab("spine", "T_Ta_Bark", 13, (0.86, 0.74, 0.56), 0.5, norm=0.22, sc=dict(Wear=0.7))
# tide: shell, coral, kelp, pearl
fab("shell", "T_Ta_Shell", 20, (0.36, 0.62, 0.60), 0.38, norm=0.8, sc=dict(Wear=1.0, Stain=0.5))
fab("tide_scale", "T_Ta_Shell", 20, (0.20, 0.50, 0.50), 0.32, 0.35, norm=0.5, sc=dict(Wear=1.0, Stain=0.6))
fab("coral", "T_Ta_Coral", 7, (1.18, 0.44, 0.34), 0.75, norm=0.6, sc=dict(Wear=0.8), vec=dict(WearTint=(1.4, 1.7, 1.7)))
fab("kelp", "T_Leather", 12, (0.44, 0.60, 0.26), 0.45, norm=0.6, desat=0.65, sc=dict(Wear=0.8), vec=dict(WearTint=(1.5, 1.5, 1.0)))
fab("wool_tide", "T_Ta_Twill", 5, (0.13, 0.27, 0.30), 0.95, norm=0.9, sc=W)
fab("pearl", "T_Ta_Metal", 20, (1.12, 1.08, 1.05), 0.18, 0.0, norm=0.15)
# necromancy: grave cloth, bone, soulstone
fab("grave_black", "T_Ta_Twill", 4, (0.105, 0.105, 0.11), 0.93, norm=0.8, sc=W)
fab("shroud", "T_Linen", 9, (0.46, 0.50, 0.46), 0.96, norm=1.2, desat=0.6, sc=dict(Stain=0.8, Fuzz=0.3))
fab("fur_black", "T_Ta_Hair", 7, (0.17, 0.165, 0.175), 0.9, norm=0.45, sc=dict(Fuzz=0.8, Wear=0.8), vec=dict(WearTint=(1.7, 1.7, 1.7)))
fab("bone_old", "T_Ta_Bark", 19, (0.86, 0.80, 0.66), 0.58, norm=0.16, sc=dict(Wear=0.5, Stain=0.6))
glow("soulstone", "T_Ta_Glass", 8, (0.42, 0.72, 0.50), "#9BE8A8", 2.4, 0.25, norm=0.4)
# spore: mycelium cloth, caps, gills
fab("mycelium", "T_Mycelium", 15, (1.65, 1.60, 1.42), 0.95, norm=0.9, desat=0.3, sc=dict(Fuzz=0.5))
fab("spore_wool", "T_Ta_Twill", 5, (0.30, 0.34, 0.36), 0.95, norm=0.9, sc=W)
fab("cap", "T_Leather", 14, (1.45, 0.62, 0.50), 0.5, norm=0.5, desat=0.25, sc=dict(Wear=0.9, Stain=0.7), vec=dict(WearTint=(1.8, 1.9, 1.8)))
glow("gill", "T_Ta_Gill", 12, (0.42, 0.90, 0.80), "#39E6C2", 2.4, 0.7, norm=0.6)
fab("stem", "T_Bone", 10, (0.95, 0.93, 0.84), 0.8, norm=0.6)
# void: black glass, starlit cracks
fab("voidglass", "T_Ta_Glass", 24, (0.13, 0.115, 0.19), 0.2, 0.0, norm=0.6, sc=dict(Wear=2.2, Stain=0.3, WearRough=-0.05), vec=dict(WearTint=(2.4, 2.1, 3.0)))
fab("void_hide", "T_Leather", 26, (0.30, 0.27, 0.36), 0.7, norm=1.0, desat=0.8)
glow("voidlight", "T_Ta_Metal", 9, (0.35, 0.22, 0.75), "#7A4DFF", 4.0)
glow("rubble", "T_Ta_Glass", 14, (0.20, 0.18, 0.27), "#7A4DFF", 0.25, 0.45, norm=0.8, sc=dict(BobCm=2.2, BobHz=0.22, Wear=1.6))
metal("star_iron", (0.36, 0.35, 0.42), 0.4, sc=dict(Wear=1.2))
# the townspeople: slots are swapped for the other colours in player_art.json
fab("town_coat", "T_Ta_Twill", 5, (0.21, 0.29, 0.42), 0.95, norm=0.9, sc=W)
fab("town_coat_russet", "T_Ta_Twill", 5, (0.50, 0.215, 0.12), 0.95, norm=0.9, sc=W)
fab("town_coat_green", "T_Ta_Twill", 5, (0.23, 0.33, 0.19), 0.95, norm=0.9, sc=W)
fab("town_coat_plum", "T_Ta_Twill", 5, (0.34, 0.17, 0.25), 0.95, norm=0.9, sc=W)
fab("town_coat_brown", "T_Ta_Twill", 5, (0.38, 0.27, 0.185), 0.95, norm=0.9, sc=W)
fab("town_shirt", "T_Linen", 9, (1.30, 1.24, 1.14), 0.93, norm=1.0, sc=dict(Fuzz=0.3))
fab("town_shirt_ochre", "T_Linen", 9, (1.05, 0.80, 0.48), 0.93, norm=1.0, sc=dict(Fuzz=0.3))
fab("town_hose", "T_Ta_Twill", 4, (0.27, 0.24, 0.215), 0.95, norm=0.8, sc=W)
fab("town_hose_grey", "T_Ta_Twill", 4, (0.36, 0.37, 0.38), 0.95, norm=0.8, sc=W)
fab("town_wrap", "T_Linen", 9, (0.78, 0.68, 0.54), 0.95, norm=1.1, sc=dict(Fuzz=0.3))
fab("town_wrap_red", "T_Linen", 9, (0.72, 0.26, 0.17), 0.95, norm=1.1, sc=dict(Fuzz=0.3))
fab("town_trim", "T_Ta_Twill", 3, (0.74, 0.56, 0.28), 0.9, norm=0.8, sc=W)
fab("town_apron", "T_Leather", 26, (0.86, 0.74, 0.60), 0.72, norm=1.0, sc=dict(Stain=0.7))
fab("town_apron_linen", "T_Linen", 9, (1.22, 1.18, 1.10), 0.94, norm=1.0, sc=dict(Fuzz=0.3, Stain=0.5))
fab("town_leather", "T_Leather", 26, (0.62, 0.48, 0.36), 0.6, norm=1.0)
fab("town_shoe", "T_Leather", 26, (0.52, 0.40, 0.31), 0.62, norm=1.0)
# Cinderhide and Snowhide: the hide outfit in other coats
fab("cinder_soft", "T_Leather", 26, (0.36, 0.29, 0.27), 0.72, norm=1.0, desat=0.5)
fab("cinder_vest", "T_Leather", 26, (0.50, 0.235, 0.17), 0.68, norm=1.1)
fab("cinder_fur", "T_Ta_Hair", 7, (0.27, 0.225, 0.215), 0.92, norm=0.45, sc=dict(Fuzz=0.6, Wear=1.0), vec=dict(WearTint=(3.0, 1.35, 0.75)))
fab("snow_soft", "T_Leather", 26, (1.35, 1.42, 1.52), 0.75, norm=1.0, desat=0.7)
fab("snow_vest", "T_Leather", 26, (1.75, 1.82, 1.92), 0.72, norm=1.1, desat=0.75)
