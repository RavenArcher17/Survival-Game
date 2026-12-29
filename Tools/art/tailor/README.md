# The tailor: every outfit in the game, cut from patterns

Clothes and armour are written, not sculpted: a set is a function in `sets.py`, `sets_lands.py` or `sets_town.py` that lays
cloth, plate, straps and fur over the survivor's own body. `cloth.py` drapes it, `fit.py` fits it to each body, and the
pieces are skinned to the skeleton. So a set always fits both bodies, and a change to a pattern shows up everywhere.

| File | What it holds |
| --- | --- |
| `body.py`, `field.py`, `fit.py` | the bodies, distance fields round them, and measuring places on them (waist, knee, wrist) |
| `cloth.py`, `parts.py` | cloth, and what is made of it: tunics, skirts, hoods, cloaks, boots, plates, belts, fur |
| `book.py`, `fabrics.py` | the list of sets; the materials and what each looks like |
| `tailor.py` | cuts one set for one body, checks it, takes pictures of it standing and in poses |
| `make_textures.py`, `make_materials.py`, `import_outfits.py`, `wire.mjs` | bring them into the game |

## Changing or adding a set
Working files are in `C:\Dev\WildreachArt\Tailor` (not in git). From this folder:

1. Edit the pattern, then cut it: `blender -b -P tailor.py -- <set> <M|F> shots pose=stance:20,200,-60`. Look at the pictures
   in `out\` (standing, and in a wide stance: that is where legs come through coats).
2. In the editor (`UnrealEditor-Cmd Wildreach.uproject -run=pythonscript -script=...`): `make_materials.py` if a material
   changed, then `import_outfits.py` (`WR_TAILOR_ARGS="sets=<set>"` for one).
3. `node wire.mjs` writes the sets into `Data/player_art.json`.
4. Look at it in the game: `node Tools/look/outfits.mjs`, then `Tools\look\look.ps1`.

## Worth knowing
- **What is under a long garment is drawn in.** `tailor.py`'s `covered()` does it for a kilt of the same piece; for trousers
  under another piece's coat the game does it (`CoverCm` in `M_WR_Tailor`, set by `WRHeroLook.cpp` from the look's `hem`).
- Skirts and cloaks follow the thighs (`skirt_bones`, `cape`), never the hands.
- The bag holds about five sets, so photograph five a run.
