// The maps made from a texture's own picture (scene/surface_maps.h): relief, gloss and glow. Disc-free.

#include "test_framework.h"

#include "scene/surface_maps.h"

#include <cstdlib>

using namespace gt3r;

namespace {

scene::Texture grey(u32 side, int alpha, auto level) {
    scene::Texture t;
    t.width = t.height = side;
    std::vector<u32> px(size_t(side) * side);
    for (u32 y = 0; y < side; ++y)
        for (u32 x = 0; x < side; ++x) px[size_t(y) * side + x] = u32(level(x, y)) * 0x010101u | u32(alpha) << 24;
    t.rgba = scene::Texels(std::move(px));
    return t;
}

int channel(const scene::SurfaceMap& m, u32 x, u32 y, int c) { return int(m.rgba.data()[size_t(y) * m.width + x] >> (8 * c) & 0xFF); }

} // namespace

TEST(surface_maps_relief) {
    // An even picture is flat; a dark joint sinks: its sides slope against each other and it shines less than what it parts.
    const auto flat = scene::relief_map(grey(64, 255, [](u32, u32) { return 120; }));
    CHECK(flat && flat->width == 64);
    CHECK(std::abs(channel(*flat, 20, 20, 0) - 128) <= 1 && std::abs(channel(*flat, 20, 20, 1) - 128) <= 1 && std::abs(channel(*flat, 20, 20, 2) - 128) <= 1);
    const auto joint = [](u32 x, u32) { return x >= 31 && x < 34 ? 40 : 140; };
    const auto sunk = scene::relief_map(grey(64, 255, joint));
    CHECK(sunk != nullptr);
    CHECK((channel(*sunk, 30, 20, 0) - 128) * (channel(*sunk, 34, 20, 0) - 128) < 0);
    CHECK(std::abs(channel(*sunk, 32, 20, 1) - 128) <= 1);
    CHECK(channel(*sunk, 32, 20, 2) < channel(*sunk, 40, 20, 2));
    // A pack's not quite opaque picture answers the same; its larger ones are brought down.
    const auto pack = scene::relief_map(grey(64, 230, joint));
    CHECK(pack && channel(*pack, 30, 20, 0) == channel(*sunk, 30, 20, 0));
    const auto large = scene::relief_map(grey(1024, 255, joint), 256);
    CHECK(large && large->width == 256 && large->height == 256);
    CHECK(scene::relief_map(grey(8, 255, joint)) == nullptr);
}

TEST(surface_maps_glow) {
    scene::Texture t = grey(64, 255, [](u32 x, u32) { return x < 32 ? 30 : 200; });
    scene::GlowRule rule;
    rule.area = {0.25f, 0.25f, 0.75f, 0.75f}, rule.texels = scene::GlowRule::Texels::Dark;
    CHECK(scene::add_glow(t, rule));
    CHECK(t.glow && channel(*t.glow, 20, 32, 0) > 200);  // a dark pane in the area
    CHECK(channel(*t.glow, 44, 32, 0) == 0);             // its bright frame
    CHECK(channel(*t.glow, 4, 32, 0) == 0);              // outside
    // A second rule keeps the first one's.
    rule.area = {0, 0, 0.1f, 0.1f}, rule.texels = scene::GlowRule::Texels::All;
    CHECK(scene::add_glow(t, rule));
    CHECK(channel(*t.glow, 2, 2, 0) > 200 && channel(*t.glow, 20, 32, 0) > 200);
    // Some windows of many, the same ones each time; none, nothing.
    rule.area = {0, 0, 1, 1}, rule.columns = rule.rows = 8, rule.lit = 0.5f;
    scene::Texture a = grey(64, 255, [](u32, u32) { return 90; }), b = a;
    CHECK(scene::add_glow(a, rule) && scene::add_glow(b, rule));
    int lit = 0;
    for (u32 y = 4; y < 64; y += 8)
        for (u32 x = 4; x < 64; x += 8) {
            lit += channel(*a.glow, x, y, 0) > 0;
            CHECK(channel(*a.glow, x, y, 0) == channel(*b.glow, x, y, 0));
        }
    CHECK(lit > 16 && lit < 48);
    rule.lit = 0;
    scene::Texture none = grey(64, 255, [](u32, u32) { return 90; });
    CHECK(!scene::add_glow(none, rule) && !none.glow);
}

TEST(surface_maps_reduced) {
    const scene::Texture t = grey(1024, 255, [](u32 x, u32) { return x < 512 ? 40 : 160; });
    const scene::Texture r = scene::reduced(t, 256);
    CHECK(r.width == 256 && r.height == 256);
    CHECK((r.rgba.data()[10] & 0xFF) == 40 && (r.rgba.data()[200] & 0xFF) == 160);
}

TEST(surface_maps_baked_lights) {
    // Squares with one picture each; marked are those as bright as a light with their baked light in.
    scene::Model m;
    const auto square = [&](float side, bool level, int picture, u32 color, u32 flags, const char* name) {
        scene::Texture t = grey(16, 255, [&](u32, u32) { return picture; });
        t.name = name;
        m.textures.push_back(std::move(t));
        scene::Mesh mesh;
        for (int i = 0; i < 4; ++i) {
            scene::Vertex v{};
            v.pos[0] = side * float(i & 1), v.pos[level ? 2 : 1] = side * float(i >> 1);
            v.color = color * 0x010101u | 0xFF000000u;
            mesh.vertices.push_back(v);
        }
        mesh.indices = {0, 1, 2, 2, 1, 3};
        scene::Primitive p;
        p.index_count = 6, p.texture = int(m.textures.size()) - 1, p.flags = flags;
        mesh.primitives.push_back(p);
        m.meshes.push_back(std::move(mesh));
    };
    square(3, false, 220, 255, scene::kUnlit, "sign");                       // 0 a lit sign
    square(3, false, 220, 60, scene::kUnlit, "wall");                        // 1 the same picture in the dark
    square(3, false, 40, 255, scene::kUnlit, "dark");                        // 2 a dark picture in the light
    square(100, false, 220, 255, scene::kUnlit, "sky");                      // 3
    square(5, true, 220, 255, scene::kUnlit, "road");                        // 4
    square(0.5f, true, 220, 255, scene::kUnlit, "ceiling");                  // 5 a small lamp overhead
    square(0.5f, true, 220, 255, scene::kUnlit | scene::kAlphaTest, "line"); // 6 paint on the road
    square(3, false, 220, 255, scene::kUnlit | scene::kAlphaBlend, "beam");  // 7
    square(3, false, 220, 255, scene::kUnlit, "people");                     // 8 left out by name
    square(3, false, 220, 255, 0, "lit");                                    // 9 lit by the scene, not painted
    CHECK(scene::mark_baked_lights(m, 1.0f, {"people"}) == 2);
    for (size_t i = 0; i < m.meshes.size(); ++i) CHECK(((m.meshes[i].primitives[0].flags & scene::kBakedLight) != 0) == (i == 0 || i == 5));
    // Pictures kept at half brightness count at the scale they are shown at.
    scene::Model half;
    std::swap(half, m);
    square(3, false, 110, 255, scene::kUnlit, "sign");
    CHECK(scene::mark_baked_lights(m) == 0 && scene::mark_baked_lights(m, 2.0f) == 1);
}
