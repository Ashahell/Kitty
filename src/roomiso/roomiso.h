#pragma once
// roomiso.h: M4j (D268 to D270): the room in isometric 3D, as the GDD's camera asks.
// Pure like roomview: it reads the World and fills vertex and index arrays the caller owns.
#include "glide.h"
#include "assets.h"
#include "hub.h"
#include "menu.h"
#include "sim_types.h"

// One vertex and one draw, in the shape the renderer's RVert and RDraw have.
struct IsoVert { float p[3]; float q[3]; u8 c[4]; float uv[2]; };
struct IsoDraw { u32 first, count; float w; };   // indices, and the key blend of the mesh

constexpr u32 ISO_DRAWS_MAX = 1 + 1 + MAX_CLONES;    // the room, Kitty, the clones

struct IsoScene {
    IsoVert* v; u16* ix;
    u32 capv, capi;                  // set by the caller, with v and ix
    bool fine;                       // D320: set by the caller: the village's last style in detail
    u32 nv, ni, ndraw;
    IsoDraw draw[ISO_DRAWS_MAX];
    // D318: the SMP Heart's light, in the shape of the renderer's RMood and RLight; at[3] is 0 elsewhere.
    float at[4], portal[4], who[8][4];
    float light[4][8]; u32 nlight;
    float scale, ox, oy;             // room cell (x, y) is at world (ox + x*scale, oy + y*scale)
};

// Scale and origin for a room of w x h cells; false (s untouched) when it cannot be shown.
bool iso_place(u32 w, u32 h, IsoScene* s);
// The whole room. era 1 to 5 (D291): with artwork, in the era's colours (palette 16 to 23, r_set_era);
// 4 is the garden, 5 the SMP Heart, a hall of stone with a portal (D318), the others are the foundry. era 0: plain blocks. False when the room cannot be shown or something did not fit in the arrays;
// never writes past capv or capi. `cat` is a skin's mesh, or 0: then a block in era 0, and the
// game's own cat in the others (D292).
bool iso_room(const World& w, u32 w_, u32 h_, const AsMesh* cat, u32 tick, IsoScene* s,
              const RoomGlide* gl = 0, u32 era = 0);
// D282: the hub of the game, the same way: buildings, residents and Kitty (always the last draw).
bool iso_hub(const World& w, const HubState&, const HubFields&, const HubDef&, const HubGame&,
             const AsMesh* cat, u32 tick, IsoScene* s, u32 era = 0);
// The state border around the screen; an empty frame when there is none.
void iso_border(const World& w, bool recording, UiFrame* out);
