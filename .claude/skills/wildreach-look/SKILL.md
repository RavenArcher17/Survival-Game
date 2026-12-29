---
name: wildreach-look
description: Build Wildreach, run the real game off screen and take pictures of it, without cooking or packaging. Use after changing anything a player can see or do (C++, Data/*.json, art, terrain), to check it in the game before saying it works.
---

# See a change in the running game

1. **Build** if C++ changed: `powershell -ExecutionPolicy Bypass -File Tools\build.ps1` (Data changes need no build).
2. **Write what the player does** as a list of commands and run it:
   `powershell -ExecutionPolicy Bypass -File Tools\look\look.ps1 -Tag camp -Commands "WRBotPause 1|waitready 90|/god|/time 10|/tp desert|wait 12|WRShotSeq camp 1 0.1"`
   It opens the uncooked game on the round island (world `look`), plays the list, closes it, and leaves the pictures and
   `game.log` in `Saved\Look\<tag>\`, with all of them side by side in `Saved\Look\<tag>.png`. About a minute to load.
3. **Look at the pictures**, from two or more angles: one angle has hidden real faults. Then read the log for `Error:`.

Lists can be made for you: `node Tools/look/view.mjs` (cameras at map places, in metres) and `node Tools/look/outfits.mjs`
(armour on the survivor). `Tools\look\crop.ps1` cuts and enlarges pieces of pictures.

## Commands worth knowing
- Waiting: `waitready N` (first, always), `wait N` seconds, `waitwalk N`. Bot: `WRBotPause 1` holds it still; it must be
  `0` for `WRWalkTo x y radius` (cm) and `WRGather tree|rock|shrub|node|any`.
- Going places: `/tp <land or place>`, `/places`, `WRTeleport x y` (cm, onto the ground), `WRCmd tp x y z` (cm, exact).
- Pictures: `WRShotSeq name count seconds_between`; with the menus and HUD in them: `shot showui`.
- Camera: `wr.Cam X Y Z Yaw Pitch` (cm) and `wr.Cam off`; `WRArtCam me <yaw>` looks at the survivor (`folk` / `walker`: the nearest townsperson, standing / walking); `WRBody m|f <face 0-5> <build 0-2>` changes the body; `WRView fp|tp`; `WRLook yaw pitch`.
- Hands and keys: `WRGive item n`, `WREquip item`, `WRPress light|heavy|block|dodge s`, `WRKey Key [hold s]`, `WRType text`, `WRClick text`, `WRMenu inventory 0`.
- World: `/time H`, `/weather W`, `/god`, `/unseen`, `/spawn creature`, `/killall`, `/help` for the rest.
- Things in a row before you: `wr.WeaponRack <metres> <cm apart> <turn> <item ids | shield | shieldback>`, `wr.NodeRack <metres> <metres apart> <items>`.
- One effect alone: `wr.FxOnly <part of its name>`. The hour: `/time 23` (not `WRCmd time`).
- Numbers: `WRTuneSet path value` (Data/tuning.json, live). What is under a pixel: `wr.Pick fracX fracY`.
- Who the survivor is: `-Path wind`, `-Look "?Body=f?Look=0.2"` (body m|f, face.build).

## Traps
- One rendered game at a time: two run the graphics card out of memory. The scripts take turns by themselves.
- Never build while `Tools\alltests.ps1` runs.
- The survivor's bag holds about five sets of armour; after that `WREquip` does nothing.
- Pictures taken right after a teleport show the place half loaded: wait about 12 seconds.
- A change to `Content\` or `Config\` reaches players only through a new package (`Tools\package.ps1`).
