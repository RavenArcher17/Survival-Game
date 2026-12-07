"""Item icons for every item that still has none (Data/UI/Icons/*.png, 128 px), in the UI's flat style of
make_farm_icons.py / make_gear_icons.py: a thick dark outline, flat fills, one pale highlight, drawn at 4x and scaled
down. (12-07: 567 of 1161 items had no icon and showed the unknown "?" in every bag, chest and recipe.)

Each item's shape comes from what it is (its category, weapon class, armour slot, ranged and ammo kind, and words in its
id: a log, a hide, a tooth, a shard, dust, a tablet, a key...), its colour from the colour words in its name and note
("amber", "lilac", "speckled grey"...), else from what it is made of (copper, glass, salt, bone...), else from its
land. The hand-drawn sets (make_gear_icons.py, make_farm_icons.py, make_fish_icons.py...) run first and win: this only
fills what they leave.

Run: python Tools/art/make_missing_icons.py   (only writes icons that are missing; --all redraws its own)
     python Tools/art/make_missing_icons.py --list   (what it would draw, nothing written)"""
import hashlib, json, math, os, re, sys
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_farm_icons as FI  # noqa: E402  (its helpers; its main() only runs as a script)
import make_gear_icons as G  # noqa: E402

S, W, INK, HI, LW = FI.S, FI.W, FI.INK, FI.HI, FI.LW
P, rgb, shade, poly, ell, canvas, done = FI.P, FI.rgb, FI.shade, FI.poly, FI.ell, FI.canvas, FI.done
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
OUT = os.path.join(ROOT, 'Data', 'UI', 'Icons')

# ---------------------------------------------------------------- colour from words

WORDS = [
    # (word, colour): the first that the name or note holds wins, so the more telling words come first
    ('healing', (200, 40, 50)), ('mana', (60, 90, 210)), ('stamina', (90, 180, 70)), ('antidote', (120, 200, 90)),
    ('amethyst', (150, 90, 200)), ('lilac', (190, 160, 230)), ('violet', (130, 80, 190)), ('purple', (120, 70, 150)),
    ('prism', (200, 220, 240)), ('crystal', (190, 170, 235)), ('selenite', (235, 230, 215)),
    ('sunstone', (240, 160, 60)), ('sunglass', (240, 200, 90)), ('amber', (225, 150, 50)), ('gold', (230, 190, 70)),
    ('ochre', (190, 110, 50)), ('rust', (160, 80, 50)), ('copper', (190, 104, 60)), ('bronze', (196, 150, 70)),
    ('silver', (200, 204, 214)), ('iron', (110, 112, 118)), ('steel', (168, 176, 188)), ('lead', (100, 104, 112)),
    ('obsidian', (40, 36, 48)), ('basalt', (60, 58, 60)), ('soot', (40, 38, 36)), ('ash', (150, 146, 140)),
    ('ember', (220, 90, 40)), ('lava', (230, 90, 30)), ('fire', (230, 110, 40)), ('magma', (210, 70, 30)),
    ('frost', (180, 220, 245)), ('ice', (170, 210, 240)), ('snow', (235, 240, 248)), ('rime', (200, 225, 240)),
    ('storm', (120, 140, 190)), ('lightning', (230, 230, 140)), ('thunder', (130, 130, 200)),
    ('void', (70, 50, 100)), ('null', (60, 60, 80)), ('rift', (110, 70, 160)),
    ('spore', (80, 200, 170)), ('fungal', (150, 170, 120)), ('mycel', (230, 228, 218)), ('glow', (120, 230, 200)),
    ('cyan', (60, 200, 200)), ('teal', (40, 150, 140)), ('verdigris', (80, 150, 130)),
    ('kelp', (90, 110, 50)), ('coral', (230, 110, 100)), ('pearl', (240, 236, 226)), ('tide', (60, 120, 160)),
    ('sea', (50, 110, 160)), ('salt', (236, 232, 222)), ('brine', (180, 200, 190)), ('nitre', (225, 222, 210)),
    ('sulfur', (220, 200, 60)), ('sulphur', (220, 200, 60)), ('guano', (150, 140, 110)),
    ('blood', (150, 30, 40)), ('crimson', (170, 30, 40)), ('scarlet', (200, 40, 40)), ('red', (190, 50, 40)),
    ('rose', (220, 120, 140)), ('pink', (230, 150, 170)), ('orange', (230, 130, 40)), ('yellow', (230, 210, 70)),
    ('green', (80, 150, 60)), ('moss', (90, 130, 60)), ('blue', (60, 100, 190)), ('azure', (80, 150, 230)),
    ('black', (36, 34, 38)), ('white', (236, 234, 228)), ('bone', (226, 216, 190)), ('ivory', (236, 228, 204)),
    ('grey', (140, 140, 140)), ('gray', (140, 140, 140)), ('brown', (130, 90, 60)), ('tan', (190, 160, 110)),
    ('pale', (220, 216, 204)), ('sand', (220, 196, 140)), ('dune', (220, 190, 130)), ('clay', (176, 110, 72)),
    ('glass', (170, 210, 220)), ('wax', (230, 210, 150)), ('honey', (230, 170, 50)), ('silk', (236, 232, 222)),
    ('linen', (220, 210, 186)), ('hide', (150, 110, 70)), ('leather', (140, 95, 60)), ('wool', (226, 220, 206)),
    ('heartwood', (150, 80, 50)), ('cedar', (170, 100, 60)), ('oak', (140, 100, 60)), ('pine', (130, 100, 60)),
    ('acacia', (150, 100, 60)), ('palm', (180, 150, 100)), ('bark', (110, 80, 50)), ('wood', (150, 105, 65)),
    ('stone', (150, 146, 136)), ('granite', (170, 164, 156)), ('marble', (230, 228, 222)), ('limestone', (214, 208, 190)),
    ('soul', (170, 220, 240)), ('spirit', (190, 230, 250)), ('shadow', (60, 56, 70)), ('dark', (60, 56, 70)),
]
BIOME = {
    'desert': (220, 180, 110), 'crystal': (180, 150, 230), 'fungal': (90, 190, 160), 'sky_islands': (200, 220, 240),
    'swamp': (110, 120, 70), 'forest': (90, 130, 60), 'graveyard': (140, 130, 150), 'storm_peaks': (120, 140, 180),
    'ocean': (60, 130, 170), 'wasteland': (130, 110, 150), 'volcanic': (200, 90, 50), 'tundra': (190, 215, 235),
    'meadow': (150, 180, 90),
}
METALS = ['copper', 'bronze', 'iron', 'steel', 'starsteel', 'silver', 'gold']


def words_of(item):
    return (item.get('id', '') + ' ' + item.get('name', '') + ' ' + item.get('note', '')).lower()


def colour_of(item, default=None):
    """The first colour word in the id and name, then in the note; then the land's; then a colour from the id."""
    head = (item.get('id', '') + ' ' + item.get('name', '')).lower().replace('_', ' ')
    note = item.get('note', '').lower()
    for text in (head, note):
        best = None
        for w, c in WORDS:
            m = re.search(r'\b' + w, text)
            if m and (best is None or m.start() < best[0]):
                best = (m.start(), c)
        if best:
            return best[1]
    if default:
        return default
    if item.get('biome') in BIOME:
        return BIOME[item['biome']]
    h = hashlib.md5(item.get('id', '').encode()).digest()
    return (90 + h[0] % 140, 90 + h[1] % 140, 90 + h[2] % 140)


def metal_of(item):
    m = (item.get('equip') or {}).get('metal')
    if m in G.METAL:
        return m
    for w in METALS:
        if w in item.get('id', '') and w in G.METAL:
            return w
    return None


# ---------------------------------------------------------------- shapes the sets don't have

def egg(name, col, speck):
    im, d = canvas()
    ell(d, 64 * S, 70 * S, 32 * S, 42 * S, rgb(col))
    h = hashlib.sha256(name.encode()).digest()
    for k in range(9):
        x, y = 44 + h[k] % 40, 46 + h[k + 9] % 50
        if (x - 64) ** 2 / 26 ** 2 + (y - 72) ** 2 / 36 ** 2 < 1:
            ell(d, x * S, y * S, 3 * S, 2.4 * S, rgb(speck), outline=None, width=0)
    d.arc((40 * S, 34 * S, 74 * S, 80 * S), 200, 250, fill=HI, width=4 * S)
    done(im, name)


def flask(name, liquid, round_body=True):
    im, d = canvas()
    glass = (200, 220, 225)
    if round_body:
        ell(d, 64 * S, 80 * S, 34 * S, 32 * S, rgb(glass))
        d.chord((32 * S, 52 * S, 96 * S, 110 * S), 0, 180, fill=rgb(liquid), outline=INK, width=LW)
    else:
        d.rounded_rectangle((38 * S, 50 * S, 90 * S, 110 * S), radius=10 * S, fill=rgb(glass), outline=INK, width=LW)
        d.rounded_rectangle((38 * S, 74 * S, 90 * S, 110 * S), radius=10 * S, fill=rgb(liquid), outline=INK, width=LW)
    d.rectangle((54 * S, 28 * S, 74 * S, 52 * S), fill=rgb(glass), outline=INK, width=4 * S)
    d.rectangle((52 * S, 18 * S, 76 * S, 30 * S), fill=rgb((150, 105, 60)), outline=INK, width=4 * S)
    d.line([P(46, 68), P(46, 88)], fill=HI, width=4 * S)
    done(im, name)


def bow(name, wood, string=(230, 220, 190)):
    im, d = canvas()
    d.arc((14 * S, 14 * S, 114 * S, 114 * S), 225, 45, fill=INK, width=12 * S)
    d.arc((14 * S, 14 * S, 114 * S, 114 * S), 225, 45, fill=rgb(wood), width=6 * S)
    a0, a1 = math.radians(225), math.radians(45)
    p0 = (64 + 50 * math.cos(a0), 64 + 50 * math.sin(a0))
    p1 = (64 + 50 * math.cos(a1), 64 + 50 * math.sin(a1))
    d.line([P(*p0), P(*p1)], fill=rgb(string), width=3 * S)
    ell(d, 64 * S - 22 * S, 64 * S + 22 * S, 6 * S, 6 * S, rgb(shade(wood, 0.6)), width=3 * S)
    done(im, name)


def crossbow(name, wood, metal):
    im, d = canvas()
    d.line([P(30, 98), P(98, 30)], fill=INK, width=14 * S)
    d.line([P(30, 98), P(98, 30)], fill=rgb(wood), width=8 * S)
    d.arc((40 * S, 10 * S, 120 * S, 90 * S), 120, 240, fill=INK, width=9 * S)
    d.arc((40 * S, 10 * S, 120 * S, 90 * S), 120, 240, fill=rgb(metal), width=4 * S)
    d.line([P(52, 24), P(104, 76)], fill=rgb((230, 220, 190)), width=2 * S)
    done(im, name)


def arrow(name, head, fletch=(230, 230, 220)):
    im, d = canvas()
    d.line([P(28, 100), P(96, 32)], fill=INK, width=9 * S)
    d.line([P(28, 100), P(96, 32)], fill=rgb((170, 130, 80)), width=4 * S)
    poly(d, [(110, 18), (88, 30), (98, 40)], rgb(head), 3 * S)
    for k in (0, 10):
        poly(d, [(26 + k, 102 - k), (16 + k, 98 - k), (30 + k, 84 - k), (36 + k, 92 - k)], rgb(fletch), 3 * S)
    done(im, name)


def lantern(name, glass_col, frame=(150, 110, 60)):
    im, d = canvas()
    d = G.glow(im, (24, 30, 104, 110), glass_col, 10)
    d.arc((46 * S, 8 * S, 82 * S, 40 * S), 180, 360, fill=INK, width=6 * S)
    d.rectangle((40 * S, 30 * S, 88 * S, 40 * S), fill=rgb(frame), outline=INK, width=4 * S)
    d.rounded_rectangle((42 * S, 40 * S, 86 * S, 100 * S), radius=8 * S, fill=rgb(glass_col), outline=INK, width=LW)
    for x in (56, 72):
        d.line([P(x, 42), P(x, 98)], fill=rgb(frame), width=4 * S)
    d.rectangle((38 * S, 100 * S, 90 * S, 110 * S), fill=rgb(frame), outline=INK, width=4 * S)
    d.line([P(48, 48), P(48, 88)], fill=HI, width=3 * S)
    done(im, name)


def key(name, col):
    im, d = canvas()
    ell(d, 40 * S, 42 * S, 22 * S, 22 * S, rgb(col))
    ell(d, 40 * S, 42 * S, 8 * S, 8 * S, (0, 0, 0, 0))
    d.line([P(54, 56), P(104, 106)], fill=INK, width=14 * S)
    d.line([P(54, 56), P(104, 106)], fill=rgb(col), width=8 * S)
    poly(d, [(84, 86), (96, 74), (102, 80), (90, 92)], rgb(col), 4 * S)
    poly(d, [(94, 96), (104, 86), (110, 92), (100, 102)], rgb(col), 4 * S)
    d.arc((22 * S, 24 * S, 58 * S, 60 * S), 200, 250, fill=HI, width=3 * S)
    done(im, name)


def scroll(name, paper=(226, 206, 160), ink=(120, 90, 60), seal=None):
    im, d = canvas()
    poly(d, [(28, 30), (100, 26), (100, 100), (28, 104)], rgb(paper))
    ell(d, 28 * S, 67 * S, 9 * S, 38 * S, rgb(shade(paper, 0.85)))
    ell(d, 100 * S, 63 * S, 9 * S, 38 * S, rgb(shade(paper, 0.85)))
    for y in (44, 56, 68, 80):
        d.line([P(42, y), P(84, y - 2)], fill=rgb(ink), width=3 * S)
    if seal:
        ell(d, 80 * S, 90 * S, 9 * S, 9 * S, rgb(seal), width=3 * S)
    done(im, name)


def book(name, cover):
    im, d = canvas()
    poly(d, [(30, 30), (90, 22), (98, 98), (38, 108)], rgb(cover))
    poly(d, [(38, 108), (98, 98), (100, 104), (40, 114)], rgb((230, 220, 196)), 3 * S)
    d.line([P(40, 34), P(46, 104)], fill=rgb(shade(cover, 0.6)), width=5 * S)
    ell(d, 70 * S, 62 * S, 10 * S, 10 * S, rgb(shade(cover, 1.5)), width=3 * S)
    d.line([P(50, 36), P(84, 30)], fill=HI, width=3 * S)
    done(im, name)


def tablet(name, col, glyph):
    im, d = canvas()
    d.rounded_rectangle((30 * S, 24 * S, 98 * S, 108 * S), radius=8 * S, fill=rgb(col), outline=INK, width=LW)
    h = hashlib.md5(name.encode()).digest()
    for k in range(5):
        y = 38 + k * 14
        d.line([P(40, y), P(40 + 16 + h[k] % 36, y)], fill=rgb(glyph), width=4 * S)
    d.line([P(38, 30), P(38, 54)], fill=HI, width=3 * S)
    done(im, name)


def orb(name, col):
    im, d = canvas()
    d = G.glow(im, (14, 14, 114, 114), col, 14)
    ell(d, 64 * S, 64 * S, 34 * S, 34 * S, rgb(col))
    ell(d, 64 * S, 64 * S, 18 * S, 18 * S, rgb(shade(col, 1.4)), outline=None, width=0)
    d.arc((40 * S, 40 * S, 88 * S, 88 * S), 200, 250, fill=HI, width=4 * S)
    done(im, name)


def tool(name, col, kind):
    """A held tool: a pick, a hammer, a shovel, a sickle, a hatchet."""
    im, d = canvas()
    d.line([P(34, 96), P(98, 32)], fill=INK, width=12 * S)
    d.line([P(34, 96), P(98, 32)], fill=rgb((150, 105, 60)), width=6 * S)
    if kind == 'pick':
        d.arc((60 * S, 6 * S, 124 * S, 70 * S), 160, 300, fill=INK, width=12 * S)
        d.arc((60 * S, 6 * S, 124 * S, 70 * S), 160, 300, fill=rgb(col), width=6 * S)
    elif kind == 'shovel':
        poly(d, [(92, 20), (112, 26), (114, 50), (100, 54), (86, 40)], rgb(col))
    elif kind == 'sickle':
        d.arc((60 * S, 4 * S, 120 * S, 64 * S), 180, 360, fill=INK, width=11 * S)
        d.arc((60 * S, 4 * S, 120 * S, 64 * S), 180, 360, fill=rgb(col), width=5 * S)
    else:
        poly(d, [(84, 18), (108, 26), (106, 52), (94, 44)], rgb(col))
    done(im, name)


# ---------------------------------------------------------------- what each item is

def draw(item):
    i = item['id']
    cat = item.get('category') or ''
    w = words_of(item)
    has = lambda *ks: any(k in i for k in ks)
    col = colour_of(item)
    if has('lens', 'spyglass'):
        orb(i, colour_of(item, (200, 225, 235)))
        return
    if cat == 'weapon':
        cls = item.get('class') or ''
        cls = {'sword': 'sword', 'greatsword': 'greatsword', 'dagger': 'dagger', 'spear': 'spear', 'great_hammer': 'great_hammer',
               'hammer': 'great_hammer', 'mace': 'great_hammer', 'scythe': 'scythe'}.get(cls) or \
            next((c for c in ('greatsword', 'great_hammer', 'scythe', 'dagger', 'spear', 'sword') if c in i), 'sword')
        m = metal_of(item)
        G.weapon(i, cls, G.METAL[m] if m else col, None, col if not m and has('glow', 'ember', 'frost', 'spore', 'storm', 'void', 'sun', 'prism') else None)
    elif cat == 'ranged':
        kind = (item.get('ranged') or {}).get('kind', '')
        if kind == 'bow' or has('bow') and not has('crossbow'):
            bow(i, colour_of(item, None) if not has('bow') else colour_of(item))
        elif kind == 'crossbow' or has('crossbow'):
            crossbow(i, (150, 105, 60), col)
        elif has('jar', 'pot', 'flask', 'bottle', 'vial'):
            FI.jar(i, col)
        elif has('pouch', 'bag', 'sack'):
            G.pouch(i, col)
        elif has('harpoon', 'spear', 'javelin'):
            G.weapon(i, 'spear', col)
        else:
            orb(i, col) if has('bomb', 'orb', 'egg') else G.pouch(i, col)
    elif cat == 'ammo':
        kind = (item.get('ammo') or {}).get('kind', 'arrow')
        if kind in ('stone', 'shot', 'pellet') or has('stone', 'shot', 'pellet'):
            G.lumps(i, col, n=5)
        else:
            arrow(i, col)
    elif cat == 'armor':
        slot = (item.get('equip') or {}).get('slot', '')
        part = {'head': 'head', 'chest': 'chest', 'body': 'chest', 'hands': 'hands', 'legs': 'legs', 'feet': 'legs'}.get(slot)
        if not part:
            part = 'head' if has('crown', 'circlet', 'veil', 'hood', 'helm', 'mask', 'cap') else 'legs' if has('boots', 'waders', 'greaves', 'legs') \
                else 'hands' if has('gloves', 'gauntlet', 'hands') else 'chest'
        G.armour(i, part, col, shade(col, 0.7)[:3], hood=has('hood', 'veil'))
    elif cat == 'ring':
        m = metal_of(item) or ('gold' if 'gold' in w else 'silver' if 'silver' in w else 'bronze')
        m = m if m in G.METAL else 'bronze'
        gem = 'gem_ruby' if any(k in w for k in ('red', 'blood', 'ember', 'fire', 'ruby')) else 'gem_onyx' if any(k in w for k in ('black', 'void', 'shadow', 'onyx', 'night')) else 'gem_topaz'
        G.ring(i, m, gem)
    elif cat == 'blueprint':
        G.blueprint(i, col)
    elif cat in ('potion', 'drink'):
        flask(i, col, round_body=not has('oil', 'drops', 'beer', 'salve', 'balm'))
    elif cat == 'food':
        if has('milk', 'juice', 'beer', 'wine', 'mead', 'tea', 'brew', 'cider', 'water'):
            flask(i, colour_of(item, (236, 232, 222)), round_body=False)
        elif has('cheese', 'butter', 'curd'):
            FI.block(i, colour_of(item, (236, 210, 120)))
        elif has('bread', 'loaf', 'cake', 'bun'):
            FI.loaf(i, colour_of(item, (200, 150, 90)))
        elif has('egg'):
            egg(i, col, shade(col, 0.6)[:3])
        elif has('meat', 'fillet', 'steak', 'flesh'):
            FI.slab(i, col)
        elif has('soup', 'stew', 'broth', 'porridge', 'bowl'):
            FI.bowl(i, col)
        else:
            FI.fruit(i, col)
    elif cat == 'egg':
        speck = (110, 104, 96) if 'speck' in w else shade(col, 0.7)[:3]
        egg(i, colour_of(item, (226, 216, 196)) if not any(k in w for k in ('egg:',)) else col, speck)
    elif cat == 'lore':
        if has('tablet', 'stela', 'stele'):
            tablet(i, colour_of(item, (176, 140, 100)), (90, 60, 40))
        elif has('journal', 'book', 'ledger', 'diary', 'log_'):
            book(i, colour_of(item, (110, 70, 50)))
        elif has('key'):
            key(i, col)
        elif has('scarab', 'disc', 'coin', 'medal', 'nail', 'chisel', 'mould', 'lens', 'eye', 'ring'):
            G.stone(i, col, shade(col, 0.6)[:3])
        else:
            scroll(i, seal=(150, 60, 40))
    elif cat in ('core', 'gem', 'soul'):
        if has('mark', 'heart', 'core', 'soul', 'essence'):
            orb(i, col)
        else:
            G.shard(i, col, glow_col=col if has('glow', 'core', 'heart', 'prism', 'storm', 'ember') else None)
    elif cat == 'light':
        lantern(i, col if col != (150, 105, 65) else (250, 200, 110))
    elif cat in ('rune',):
        G.rune(i, col)
    elif cat == 'portal_key' or has('key'):
        key(i, col)
    elif cat == 'seed':
        FI.seeds(i, col, shade(col, 0.7)[:3])
    elif cat == 'tool':
        tool(i, col, 'pick' if has('pick') else 'shovel' if has('shovel', 'spade') else 'sickle' if has('sickle') else 'hatchet')
    elif cat in ('effigy',):
        G.talisman(i, 'shard', col)
    elif cat == 'siege':
        FI.block(i, col)
    else:
        material(item, col)


def material(item, col):
    i = item['id']
    has = lambda *ks: any(k in i for k in ks)
    if has('egg'):
        egg(i, col, shade(col, 0.6)[:3])
    elif has('_log', 'log_', 'wood', 'timber', 'plank', 'branch', 'stick'):
        G.log(i, shade(col, 0.8)[:3], shade(col, 1.3)[:3])
    elif has('fibre', 'fiber', 'thread', 'silk', 'string', 'rope', 'yarn', 'line', 'hair', 'mane', 'sinew'):
        G.spool(i, col)
    elif has('hide', 'skin', 'leather', 'pelt', 'fur', 'cloth', 'linen', 'wool', 'sail'):
        G.hide(i, col)
    elif has('scale', 'shell', 'chitin', 'carapace', 'plate_'):
        G.hide(i, col, scale_col=shade(col, 0.75)[:3])
    elif has('tooth', 'fang', 'horn', 'claw', 'tusk', 'spine', 'bone', 'stinger', 'talon', 'beak', 'antler', 'marrow', 'rib', 'skull'):
        G.spine(i, col)
    elif has('feather', 'plume', 'quill', 'down'):
        FI.feather(i, col)
    elif has('dust', 'powder', 'flakes', 'salt', 'ochre', 'nitre', 'guano', 'sand', 'ash', 'sulfur', 'grit', 'ground', 'meal', 'spores', 'pollen', 'chalk'):
        FI.pile(i, col)
    elif has('meat', 'fillet', 'flesh', 'grub', 'gland', 'heart', 'liver', 'tongue', 'gut', 'sac', 'organ'):
        FI.slab(i, col)
    elif has('moss', 'lichen', 'weed', 'kelp', 'leaf', 'leaves', 'frond', 'herb', 'flower', 'petal', 'reed', 'grass', 'root', 'fern', 'cap', 'mushroom'):
        G.moss(i, col)
    elif has('coral'):
        G.coral(i, col)
    elif has('ingot', 'bar_'):
        G.ingot(i, col)
    elif has('essence', 'core', 'soul', 'spark', 'orb', 'pearl', 'eye'):
        orb(i, col)
    elif has('glass', 'crystal', 'shard', 'gem', 'amber', 'quartz', 'prism', 'lens', 'stone', 'obsidian', 'ore', 'sunstone', 'nugget'):
        G.shard(i, col, glow_col=col if has('glow', 'sun', 'storm', 'prism', 'ember') else None, dark=has('obsidian', 'basalt', 'soot'))
    elif has('oil', 'tar', 'resin', 'sap', 'wax', 'honey', 'ink', 'brine', 'venom', 'blood', 'water', 'milk'):
        FI.jar(i, col, small=True)
    elif has('rubbing', 'map', 'page', 'letter', 'note', 'chart'):
        scroll(i)
    elif has('chalk', 'brick', 'block', 'tile'):
        FI.block(i, col)
    else:
        G.lumps(i, col, n=6)


def main():
    items = json.load(open(os.path.join(ROOT, 'Data', 'items.json'), encoding='utf-8'))['items']
    have = {f[:-4] for f in os.listdir(OUT) if f.endswith('.png')}
    todo = [it for it in items if it.get('id') and it['id'] not in have]
    if '--list' in sys.argv:
        for it in todo:
            print(it['id'], it.get('category'), colour_of(it))
        print(len(todo), 'to draw')
        return
    for it in todo:
        try:
            draw(it)
        except Exception as e:  # one bad item never stops the rest
            print('FAILED', it['id'], e)
    left = [it['id'] for it in items if it.get('id') and not os.path.exists(os.path.join(OUT, it['id'] + '.png'))]
    print(len(todo), 'drawn;', len(left), 'still without an icon', left[:20])


if __name__ == '__main__':
    main()
