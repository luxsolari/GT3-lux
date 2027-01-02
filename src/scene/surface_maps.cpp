#include "scene/surface_maps.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <thread>
#include <vector>

namespace gt3r::scene {
namespace {

struct Rgb {
    float r, g, b;
};
Rgb of(u32 c) { return {float(c & 0xFF) / 255.0f, float(c >> 8 & 0xFF) / 255.0f, float(c >> 16 & 0xFF) / 255.0f}; }
float level(const Rgb& c) { return 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b; }
float top(const Rgb& c) { return std::max({c.r, c.g, c.b}); }
float chroma(const Rgb& c) { return top(c) - std::min({c.r, c.g, c.b}); }
u32 byte(float v) { return u32(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); }
u32 pack(float r, float g, float b) { return byte(r) | byte(g) << 8 | byte(b) << 16 | 0xFF000000u; }
float smooth(float a, float b, float v) {
    const float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

// The mean of the (2 r + 1)-wide square around each texel; the picture tiles.
std::vector<float> spread(const std::vector<float>& in, u32 w, u32 h, u32 r) {
    std::vector<float> mid(in.size()), out(in.size());
    const auto run = [r](const float* src, float* dst, u32 n, u32 step) {
        const u32 reach = std::min(r, (n - 1) / 2);
        double sum = 0;
        for (u32 k = 0; k <= 2 * reach; ++k) sum += src[size_t((k + n - reach) % n) * step];
        const double share = 1.0 / double(2 * reach + 1);
        for (u32 i = 0; i < n; ++i) {
            dst[size_t(i) * step] = float(sum * share);
            sum += src[size_t((i + reach + 1) % n) * step] - src[size_t((i + n - reach) % n) * step];
        }
    };
    for (u32 y = 0; y < h; ++y) run(&in[size_t(y) * w], &mid[size_t(y) * w], w, 1);
    for (u32 x = 0; x < w; ++x) run(&mid[x], &out[x], h, w);
    return out;
}

bool whole(const Texture& t) { return t.width && t.height && t.rgba.size() >= size_t(t.width) * t.height; }

} // namespace

Texture reduced(const Texture& t, u32 max_side) {
    Texture out;
    if (!whole(t)) return out;
    u32 step = 1;
    while (std::max(t.width, t.height) / step > max_side) step *= 2;
    out.width = std::max(t.width / step, 1u), out.height = std::max(t.height / step, 1u);
    if (step == 1) {
        out.rgba = t.rgba;
        return out;
    }
    const u32* px = t.rgba.data();
    std::vector<u32> texels(size_t(out.width) * out.height);
    for (u32 y = 0; y < out.height; ++y)
        for (u32 x = 0; x < out.width; ++x) {
            u32 sum[4] = {}, n = 0;
            for (u32 j = y * step; j < std::min((y + 1) * step, t.height); ++j)
                for (u32 i = x * step; i < std::min((x + 1) * step, t.width); ++i, ++n)
                    for (u32 k = 0; k < 4; ++k) sum[k] += px[size_t(j) * t.width + i] >> (8 * k) & 0xFF;
            u32 c = 0;
            for (u32 k = 0; k < 4; ++k) c |= (sum[k] + n / 2) / n << (8 * k);
            texels[size_t(y) * out.width + x] = c;
        }
    out.rgba = Texels(std::move(texels));
    return out;
}

std::shared_ptr<const SurfaceMap> relief_map(const Texture& t, u32 max_side) {
    if (!whole(t) || t.width < 16 || t.height < 16) return nullptr;
    const u32* px = t.rgba.data();
    // Down to the size kept, a block's mean each.
    u32 step = 1;
    while (std::max(t.width, t.height) / step > max_side) step *= 2;
    const u32 w = std::max(t.width / step, 1u), h = std::max(t.height / step, 1u);
    if (w < 8 || h < 8) return nullptr;
    const size_t n = size_t(w) * h;
    std::vector<float> light(n), paint(n);
    for (u32 y = 0; y < h; ++y)
        for (u32 x = 0; x < w; ++x) {
            Rgb sum{0, 0, 0};
            for (u32 j = 0; j < step; ++j)
                for (u32 i = 0; i < step; ++i) {
                    const u32 c = px[size_t(y * step + j) * t.width + x * step + i];
                    const Rgb p = of(c);
                    sum.r += p.r, sum.g += p.g, sum.b += p.b;
                }
            const float k = 1.0f / float(step * step);
            sum.r *= k, sum.g *= k, sum.b *= k;
            light[size_t(y) * w + x] = level(sum), paint[size_t(y) * w + x] = chroma(sum);
        }
    // The height: the brightness against that around it, in shares of it, so soot-black masonry has as much as pale concrete.
    const u32 side = std::min(w, h);
    const std::vector<float> around = spread(spread(light, w, h, std::max(side / 24, 2u)), w, h, std::max(side / 24, 2u));
    const std::vector<float> painted = spread(paint, w, h, std::max(side / 32, 1u));
    // (against the picture's own brightest: some courses' textures are stored at half their brightness)
    const float peak = std::max(*std::max_element(light.begin(), light.end()), 0.05f);
    std::vector<float> height(n);
    for (size_t i = 0; i < n; ++i) {
        const float d = (light[i] - around[i]) / (around[i] + 0.06f);
        height[i] = d / (1.0f + std::fabs(d)); // (a crack is no chasm)
    }
    // Two scales: the grain, and the stones and joints it lies on.
    const std::vector<float> stones = spread(height, w, h, std::max(side / 128, 1u));
    std::vector<u32> out(n);
    for (u32 y = 0; y < h; ++y)
        for (u32 x = 0; x < w; ++x) {
            const u32 l = (x + w - 1) % w, r = (x + 1) % w, u = (y + h - 1) % h, d = (y + 1) % h;
            const auto slope = [&](const std::vector<float>& v, float& du, float& dv) {
                du = v[size_t(y) * w + r] - v[size_t(y) * w + l];
                dv = v[size_t(d) * w + x] - v[size_t(u) * w + x];
            };
            float fu, fv, su, sv;
            slope(height, fu, fv), slope(stones, su, sv);
            const size_t i = size_t(y) * w + x;
            const float keep = 1.0f - smooth(0.30f, 0.60f, painted[i] / peak);
            float gu = -(0.45f * fu + 1.6f * su) * keep, gv = -(0.45f * fv + 1.6f * sv) * keep;
            // (a steep step is an edge of paint, not of the surface)
            const float damp = 1.0f / (1.0f + 1.2f * (gu * gu + gv * gv));
            gu *= damp, gv *= damp;
            const float gloss = 0.5f + 0.5f * std::clamp(1.1f * height[i], -0.8f, 0.8f) * keep;
            out[i] = pack(0.5f + 0.5f * gu, 0.5f + 0.5f * gv, gloss);
        }
    return std::make_shared<const SurfaceMap>(SurfaceMap{w, h, Texels(std::move(out))});
}

void make_relief_maps(Model& m) {
    std::vector<u8> solid(m.textures.size(), 0);
    constexpr u32 kNot = kAlphaBlend | kAlphaTest | kAdditive | kAlphaOnly | kMultiplyDest | kDepthOnly | kUnlit;
    for (const Mesh& mesh : m.meshes)
        for (const Primitive& p : mesh.primitives)
            if (p.texture >= 0 && size_t(p.texture) < solid.size() && !(p.flags & (kNot & ~kUnlit))) solid[size_t(p.texture)] = 1;
    std::vector<size_t> todo;
    for (size_t k = 0; k < solid.size(); ++k)
        if (solid[k] && !m.textures[k].relief) todo.push_back(k);
    std::atomic<size_t> next{0};
    const auto work = [&] {
        for (size_t i; (i = next.fetch_add(1)) < todo.size();) m.textures[todo[i]].relief = relief_map(m.textures[todo[i]]);
    };
    std::vector<std::thread> helpers;
    const size_t want = std::min<size_t>({todo.size() / 8, 5, std::max(std::thread::hardware_concurrency(), 4u) - 3});
    try {
        for (size_t k = 0; k < want; ++k) helpers.emplace_back(work);
    } catch (const std::system_error&) { // (no thread to give: this one does the rest)
    }
    work();
    for (std::thread& t : helpers) t.join();
}

bool add_glow(Texture& t, const GlowRule& rule) {
    if (!whole(t)) return false;
    // (no larger than its light needs: a pane is a plain patch)
    u32 step = 1;
    while (std::max(t.width, t.height) / step > 512) step *= 2;
    const u32 w = std::max(t.width / step, 1u), h = std::max(t.height / step, 1u);
    if (t.glow && (t.glow->width != w || t.glow->height != h)) return false;
    const u32* px = t.rgba.data();
    const auto at = [&](u32 x, u32 y) { return of(px[size_t(std::min(y * step, t.height - 1)) * t.width + std::min(x * step, t.width - 1)]); };
    const u32 x0 = u32(std::clamp(rule.area[0], 0.0f, 1.0f) * float(w)), x1 = u32(std::ceil(std::clamp(rule.area[2], 0.0f, 1.0f) * float(w)));
    const u32 y0 = u32(std::clamp(rule.area[1], 0.0f, 1.0f) * float(h)), y1 = u32(std::ceil(std::clamp(rule.area[3], 0.0f, 1.0f) * float(h)));
    if (x1 <= x0 || y1 <= y0) return false;
    float low = 1, high = 0;
    for (u32 y = y0; y < y1; ++y)
        for (u32 x = x0; x < x1; ++x) low = std::min(low, top(at(x, y))), high = std::max(high, top(at(x, y)));
    const float middle = 0.5f * (low + high), soft = std::max(0.15f * (high - low), 0.01f);
    std::vector<u32> out = t.glow ? t.glow->rgba.vec() : std::vector<u32>(size_t(w) * h, 0xFF000000u);
    bool any = false;
    for (u32 y = y0; y < y1; ++y)
        for (u32 x = x0; x < x1; ++x) {
            // (which windows are lit: the same at every load)
            const u32 column = (x - x0) * u32(std::max(rule.columns, 1)) / (x1 - x0), row = (y - y0) * u32(std::max(rule.rows, 1)) / (y1 - y0);
            u32 k = column * 73856093u ^ row * 19349663u ^ 0x9E3779B9u;
            k ^= k >> 15, k *= 0x2C1B3C6Du, k ^= k >> 12, k *= 0x297A2D39u, k ^= k >> 15;
            if (float(k & 0xFFFF) >= rule.lit * 65536.0f) continue;
            const Rgb c = at(x, y);
            float share = rule.texels == GlowRule::Texels::All ? 1.0f : smooth(middle - soft, middle + soft, top(c));
            if (rule.texels == GlowRule::Texels::Dark) share = 1.0f - share;
            if (share <= 0) continue;
            // (no two rooms alike)
            const float bright = rule.power * share * (rule.columns * rule.rows > 1 ? 0.6f + 0.4f * float(k >> 16 & 0xFF) / 255.0f : 1.0f);
            const auto mix = [&](float own) { return bright * (1.0f - rule.own + rule.own * own); };
            out[size_t(y) * w + x] = pack(rule.color[0] * mix(c.r), rule.color[1] * mix(c.g), rule.color[2] * mix(c.b));
            any = true;
        }
    if (any) t.glow = std::make_shared<const SurfaceMap>(SurfaceMap{w, h, Texels(std::move(out))});
    return any;
}

int mark_baked_lights(Model& m, float picture_scale, const std::vector<std::string>& except) {
    // How bright each picture gets: what its brightest twentieth reaches, of the texels an alpha test would keep.
    std::vector<float> bright(m.textures.size(), 0.0f);
    for (size_t k = 0; k < m.textures.size(); ++k) {
        const Texture& t = m.textures[k];
        if (!whole(t) || std::find(except.begin(), except.end(), t.name) != except.end()) continue;
        std::array<u32, 256> count{};
        u32 all = 0;
        const size_t n = size_t(t.width) * t.height, step = std::max<size_t>(n / 16384, 1) | 1;
        const u32* px = t.rgba.data();
        for (size_t i = 0; i < n; i += step)
            if ((px[i] >> 24) > 100) ++count[std::max({px[i] & 255, px[i] >> 8 & 255, px[i] >> 16 & 255})], ++all;
        u32 over = 0;
        int v = 255;
        while (v > 0 && (over += count[size_t(v)]) * 20 < all) --v;
        bright[k] = all ? float(v) / 255.0f : 0.0f;
    }
    constexpr u32 kNot = kAdditive | kEnvironmentMap | kMultiplyDest | kAlphaOnly | kDepthOnly | kDestAlphaAdd;
    int marked = 0;
    for (Mesh& mesh : m.meshes)
        for (Primitive& p : mesh.primitives) {
            if (p.texture < 0 || size_t(p.texture) >= bright.size() || (p.flags & kNot) || p.env_kind != 0 || !(p.flags & kUnlit)) continue;
            const float scale = bright[size_t(p.texture)] * (p.flags & kVertexColor2x ? 2.0f : 1.0f) * picture_scale / 255.0f;
            bool lit = false;
            double area = 0, flat = 0;
            u32 triangles = 0;
            for (u32 k = 0; k + 2 < p.index_count; k += 3) {
                const Vertex* v[3];
                for (u32 c = 0; c < 3; ++c) {
                    v[c] = &mesh.vertices[mesh.indices[p.first_index + k + c]];
                    const u32 rgb = v[c]->color;
                    lit |= float(std::max({rgb & 255, rgb >> 8 & 255, rgb >> 16 & 255})) * scale > kBakedLightFrom;
                }
                double a[3], b[3];
                for (int c = 0; c < 3; ++c) a[c] = double(v[1]->pos[c]) - v[0]->pos[c], b[c] = double(v[2]->pos[c]) - v[0]->pos[c];
                const double x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
                const double twice = std::sqrt(x * x + y * y + z * z);
                area += 0.5 * twice, ++triangles;
                if (std::fabs(y) > 0.85 * twice) flat += 0.5 * twice;
            }
            if (!lit || area <= 0) continue;
            const double each = area / triangles; // (m2 a triangle: the sky's are vast, a ceiling lamp's small)
            // (what is only blended is a beam or a pool of light, already light; what lies flat with holes is paint on the road)
            const u32 alpha = p.flags & (kAlphaBlend | kAlphaTest);
            if (each > 800 || alpha == kAlphaBlend || (flat > 0.5 * area && (each > 1 || alpha))) continue;
            p.flags |= kBakedLight, ++marked;
        }
    return marked;
}

} // namespace gt3r::scene
