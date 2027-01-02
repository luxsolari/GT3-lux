#pragma once

// Maps for the lamps' light, made from a texture's own picture as a model loads (a texture pack's picture where one replaces
// it): the games have none. A relief map holds the surface's slope and how much it shines; a glow map what shines by itself.
// Nothing is stored: any texture of any course gets its maps the same way. docs/dev/RENDERING.md "Surface maps".

#include "scene/model.h"

#include <array>
#include <memory>
#include <optional>

namespace gt3r::scene {

// The texture's picture with no side longer than `max_side`, each texel the mean of a block: what a search for lamps looks
// at, so a texture pack's large picture answers as the original does. Name, clamping and maps are left out.
Texture reduced(const Texture& t, u32 max_side);

// The relief of `t`: r and g the slope along u and v (0.5 none), b the gloss (0.5 as its neighbours), a 1. The picture's
// brightness is read as height, dark joints and pits sunk; broad stains and shadows and strong colours (painted signs) are
// left flat. Tiles as the texture does. At most `max_side` texels a side. Null for a texture too small to hold any.
// Its alpha is not looked at (a pack's solid pictures are not quite opaque).
std::shared_ptr<const SurfaceMap> relief_map(const Texture& t, u32 max_side = 512);

// relief_map() for the textures of the model's solid primitives, on a few threads.
void make_relief_maps(Model& m);

// What of a texture glows.
struct GlowRule {
    enum class Texels { All, Dark, Bright }; // of the area: all, or its darker or brighter ones (panes, tubes)
    std::array<float, 4> area{0, 0, 1, 1};   // left, top, right, bottom, in shares of the picture
    int columns = 1, rows = 1;               // of windows in the area ...
    float lit = 1;                           // ... and the share of them lit
    Texels texels = Texels::All;
    std::array<float, 3> color{1.0f, 0.74f, 0.42f}; // of the light (sRGB)
    float own = 0;                           // 0: the plain colour; 1: times the texture's own
    float power = 1;
};
// Adds the rule's glow to the texture's glow map (made when it has none). False when nothing glows.
bool add_glow(Texture& t, const GlowRule& rule);

// A course drawn at night has its light in its vertex colours: what stays near full brightness there shines by itself.
// Marks those primitives with kBakedLight, but for the sky and what lies flat (a road under its lamps); how many.
// `picture_scale`: what the finished picture is multiplied by (render::DrawOptions::picture_scale). `except`: textures that stay out,
// by name (pale clothes and paint pass for lights).
inline constexpr float kBakedLightFrom = 0.5f; // picture times vertex colour as seen, its strongest channel (cinema_emissive.frag holds the same)
int mark_baked_lights(Model& m, float picture_scale = 1.0f, const std::vector<std::string>& except = {});

} // namespace gt3r::scene
