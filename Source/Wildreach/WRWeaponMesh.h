#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
class UMaterialInterface;

/**
 * The melee weapons and the shield, modelled in code (12-28; FWRToolMesh). Every sword was one generated prop whatever its
 * metal (a painted blade, soft at every edge once it is held to the eye), the other classes were plain lofts in a matt
 * colour, the axe and the pick-hammer had no model at all and the named weapons looked like any other of their class.
 *
 * Space: the fist at the origin, X out of it past the index finger (the blade, the haft), Y the striking side (an edge, an
 * axe's bit), Z the flat. Lengths follow the classes' blades in Data/weapons.json. The shield: its face along +Z, its top
 * along +Y, the middle of its wood at the origin.
 */
namespace WRWeaponMesh
{
	/** An item's model: by its id where it has its own look, else its class in its metal. Built once, kept. Null for a tool,
	 *  a bow, bare fists. */
	WILDREACH_API UStaticMesh* Find(FName ItemId);
	/** The round shield on the arm. */
	WILDREACH_API UStaticMesh* Shield();
	/** M_HeldWeapon (Tools/art/make_held_tool_material.py): M_HeldTool that knows metal and glow. */
	WILDREACH_API UMaterialInterface* Material();
}
