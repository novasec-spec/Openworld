# First run: getting the player moving

The C++ player character ships without a mesh on purpose: visuals belong to Blueprints and licensed animation
content, which is not committed to this repository.

1. Build and open the project (see the README).
2. The editor opens the engine's *OpenWorld* template map. Add a **Player Start** (Quickly Add → Basic →
   Player Start) above the ground.
3. Press **Play**. You control an invisible `ANovaCharacter`. WASD or the left stick moves, the mouse or right
   stick looks, Space jumps, Shift sprints, C crouches, Alt toggles walk, and E interacts. This confirms that
   input, camera and movement work.
4. To get a visible character with animation:
   - **Content Drawer → Add → Add Feature or Content Pack → Third Person** (Epic content, licensed for UE projects).
   - Create a Blueprint child of `NovaCharacter` called `BP_NovaPlayer` in `Content/NovaCity/Characters`.
   - Set **Mesh** to `SKM_Manny` (or `SKM_Quinn`) and **Anim Class** to the template's Animation Blueprint
     (`ABP_Unarmed` or `ABP_Manny`, depending on the engine version).
   - Create `BP_NovaGameMode` (child of `NovaGameMode`), set **Default Pawn Class** to `BP_NovaPlayer`, and select it
     in **Project Settings → Maps & Modes**.

These template assets are placeholders for development. The final characters (MetaHuman plus a Motion Matching
locomotion set) arrive in M2 and M4.

## Known items to verify on first run
- **Look pitch direction.** Mouse and gamepad pitch follow Epic's template convention (Y negated). If up and down
  feel inverted, report it, and the default input configuration will be corrected.
- **Map path.** If `/Engine/Maps/Templates/OpenWorld` is missing in your engine version, create a new Open World
  level and set it in *Maps & Modes*.
