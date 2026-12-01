/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#include "Art.h"
#include <cmath>
#include <map>
#include <vector>

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;

struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }   /* 0..1 */
    float bi() { return next() * 2.0f - 1.0f; }
};
inline juce::uint8 clamp8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }

/* smooth value noise (for the coat's slow unevenness and where the lamp's reflection shows) */
float vnoise(float x, float y, juce::uint32 seed)
{
    auto h = [seed](int i, int j) {
        juce::uint32 n = (juce::uint32)i * 374761393u + (juce::uint32)j * 668265263u + seed * 2246822519u;
        n = (n ^ (n >> 13)) * 1274126177u;
        return (float)((n ^ (n >> 16)) & 0xffff) / 65535.0f;
    };
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = h(xi, yi), b = h(xi + 1, yi), c = h(xi, yi + 1), d = h(xi + 1, yi + 1);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
} // namespace

namespace sz_art {

static std::map<long, Image> *cache = nullptr;
void releaseCaches() { delete cache; cache = nullptr; }
static std::map<long, Image> &theCache() { if (!cache) cache = new std::map<long, Image>(); return *cache; }

Image front(int w, int h)
{
    /* the coat: a dark slate grey with a hint of blue, a fine sprayed grain, slow unevenness; lit from the top left; a
       lamp's reflection to the upper right, showing only where the coat is a touch smoother */
    Image img(Image::RGB, (int)((float)w * SCALE), (int)((float)h * SCALE), false);
    {
        Image::BitmapData bd(img, Image::BitmapData::writeOnly);
        Rng rng(0x5C407Au);
        const int W = img.getWidth(), H = img.getHeight();
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                float u = (float)x / (float)W, v = (float)y / (float)H;
                float b = 66.0f - 8.0f * v - 5.0f * u;                                   /* the room's light */
                b += 3.0f * (vnoise(u * 9.0f, v * 2.0f, 7) - 0.5f) + 2.0f * (vnoise(u * 40.0f, v * 8.0f, 9) - 0.5f);
                float lx = (u - 0.74f) / 0.09f, ly = (v - 0.12f) / 0.5f;
                float lamp = std::exp(-(lx * lx + ly * ly));
                float patch = juce::jlimit(0.0f, 1.0f, (vnoise(u * 60.0f, v * 11.0f, 3) - 0.42f) * 3.0f);
                b += lamp * (5.0f + 16.0f * patch);
                b += rng.bi() * 3.2f;                                                     /* the sprayed grain */
                if (rng.next() < 0.004f) b += rng.next() * 9.0f;                          /* (a coarser fleck now and then) */
                bd.setPixelColour(x, y, Colour(clamp8(b * 0.95f), clamp8(b * 0.98f), clamp8(b * 1.04f + 1.0f)));
            }
    }
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    const float W = (float)w, H = (float)h;
    /* the folded edges: a lit top, a dark bottom, the ends' chamfers */
    g.setColour(Colour(0x55ffffff)); g.drawLine(0, 0.6f, W, 0.6f, 1.2f);
    g.setColour(Colour(0x22ffffff)); g.drawLine(0, 2.0f, W, 2.0f, 1.0f);
    g.setColour(Colour(0x90000000)); g.drawLine(0, H - 0.7f, W, H - 0.7f, 1.4f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(0.6f, 0, 0.6f, H, 1.0f);
    g.setColour(Colour(0x70000000)); g.drawLine(W - 0.6f, 0, W - 0.6f, H, 1.2f);
    /* the paint worn through at the corners and along the edges (where it was carried and racked) */
    Rng r(0xC0FFEEu);
    for (int i = 0; i < 90; i++) {
        float t = r.next();
        float x, y;
        int side = (int)(r.next() * 4.0f);
        if (side == 0) { x = t * W; y = r.next() * 2.0f; }
        else if (side == 1) { x = t * W; y = H - r.next() * 2.0f; }
        else if (side == 2) { x = r.next() * 2.5f; y = t * H; }
        else { x = W - r.next() * 2.5f; y = t * H; }
        if (r.next() < 0.6f && side < 2) x = (r.next() < 0.5f ? r.next() * 60.0f : W - r.next() * 60.0f);
        float s = 0.4f + r.next() * 1.4f;
        g.setColour(Colour(0xff8e9297).withAlpha(0.25f + 0.4f * r.next()));
        g.fillEllipse(x - s, y - s * 0.6f, 2 * s, 1.2f * s);
    }
    return img;
}

Image encoder(float d, bool red, juce::uint32 variant)
{
    long key = (long)std::lround(d * 10.0f) * 1000003L + (long)(variant % 99991u) * 2L + (red ? 1 : 0);
    auto &c = theCache();
    if (auto it = c.find(key); it != c.end()) return it->second;
    Rng rv(variant * 2654435761u + 0x0E1Cu);
    const float bright = 1.0f + rv.bi() * 0.05f, warm = rv.bi() * 0.03f;
    float size = d + 24.0f;
    Image img(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    float cx = size * 0.5f, cy = size * 0.5f - 1.0f, R = d * 0.5f;
    auto tint = [&](int r0, int g0, int b0) {
        return Colour(clamp8((float)r0 * bright * (1 + warm)), clamp8((float)g0 * bright), clamp8((float)b0 * bright * (1 - warm)));
    };
    Colour base = red ? tint(196, 44, 36) : tint(92, 94, 97);
    /* its shadow on the panel (the light from the top left) */
    juce::Path disc; disc.addEllipse(cx - R, cy - R, d, d);
    juce::DropShadow(Colour(0xc0000000), 10, { 4, 6 }).drawForPath(g, disc);
    juce::DropShadow(Colour(0x80000000), 3, { 1, 2 }).drawForPath(g, disc);
    /* the cylinder's wall, seen a little from above: a darker ring, lighter where the light falls */
    juce::ColourGradient wall(base.brighter(0.25f), cx - R, cy - R, base.darker(0.85f), cx + R, cy + R, false);
    g.setGradientFill(wall); g.fillEllipse(cx - R, cy - R, d, d);
    /* the top: a matte plastic face, slightly domed */
    float rt = R * 0.86f;
    juce::Rectangle<float> top(cx - rt - 0.8f, cy - rt - 1.2f, 2 * rt, 2 * rt);
    juce::ColourGradient face(base.brighter(red ? 0.35f : 0.42f), top.getX() + rt * 0.5f, top.getY() + rt * 0.4f,
                              base.darker(0.25f), top.getRight(), top.getBottom(), true);
    g.setGradientFill(face); g.fillEllipse(top);
    /* the matte grain, and a soft sheen where fingers have polished it */
    Rng rg(variant * 31u + 7u);
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path tp; tp.addEllipse(top);
        g.reduceClipRegion(tp);
        for (int i = 0; i < (int)(d * d * 0.9f); i++) {
            float a = rg.next() * 2 * PI, rr = std::sqrt(rg.next()) * rt;
            g.setColour((rg.next() < 0.5f ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.03f + 0.03f * rg.next()));
            g.fillRect(cx - 0.8f + std::cos(a) * rr, cy - 1.2f + std::sin(a) * rr, 0.35f, 0.35f);
        }
        float sx = top.getCentreX() + rv.bi() * rt * 0.25f, sy = top.getCentreY() + rv.bi() * rt * 0.25f;
        juce::ColourGradient sheen(Colour(0xffffffff).withAlpha(0.07f + 0.08f * rv.next()), sx, sy, Colour(0x00ffffff), sx + rt * 0.7f, sy, true);
        g.setGradientFill(sheen); g.fillEllipse(top);
        for (int i = 0, n = 2 + (int)(rv.next() * 5); i < n; i++) {   /* fine scuffs */
            float a = rv.next() * 2 * PI, rr = rt * (0.2f + 0.7f * rv.next()), len = 0.2f + rv.next() * 0.7f;
            juce::Path arc; arc.addCentredArc(cx - 0.8f, cy - 1.2f, rr, rr, 0, a, a + len, true);
            g.setColour(Colour(0xffffffff).withAlpha(0.05f + 0.07f * rv.next()));
            g.strokePath(arc, juce::PathStrokeType(0.3f));
        }
    }
    /* the top's edge: a fine highlight top left, a shadow bottom right */
    juce::ColourGradient rim(Colour(0x70ffffff), top.getX(), top.getY(), Colour(0x30000000), top.getRight(), top.getBottom(), false);
    g.setGradientFill(rim); g.drawEllipse(top.reduced(0.3f), 0.8f);
    g.setColour(Colour(0x50000000)); g.drawEllipse(cx - R + 0.4f, cy - R + 0.4f, d - 0.8f, d - 0.8f, 0.8f);
    /* dust in the groove between wall and top, and a speck or two on top */
    for (int i = 0, n = 4 + (int)(rv.next() * 7); i < n; i++) {
        float a = rv.next() * 2 * PI, rr = rt + (R - rt) * rv.next() * 0.8f, sz = 0.15f + rv.next() * 0.25f;
        g.setColour(Colour(0xffd6d3cb).withAlpha(0.25f + 0.35f * rv.next()));
        g.fillEllipse(cx + std::cos(a) * rr - sz, cy + std::sin(a) * rr - sz, 2 * sz, 2 * sz);
    }
    c[key] = img;
    return img;
}

Image rubberKey(float w, float h, Colour col, juce::uint32 variant)
{
    long key = 900000000L + (long)std::lround(w * 10) * 10007L + (long)std::lround(h * 10) * 31L + (long)(col.getARGB() % 977u) + (long)(variant % 7919u) * 3L;
    auto &c = theCache();
    if (auto it = c.find(key); it != c.end()) return it->second;
    Rng rv(variant * 2246822519u + 0x4B1Du);
    float pad = 10.0f;
    Image img(Image::ARGB, (int)((w + 2 * pad) * SCALE), (int)((h + 2 * pad) * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    juce::Rectangle<float> b(pad, pad, w, h);
    float rad = std::min(w, h) * 0.5f;
    juce::Path p; p.addRoundedRectangle(b, rad);
    /* the gap around it in the panel */
    g.setColour(Colour(0xc0000000)); g.fillRoundedRectangle(b.expanded(1.6f), rad + 1.6f);
    juce::DropShadow(Colour(0xa0000000), 6, { 2, 4 }).drawForPath(g, p);
    /* the soft rubber: matte, a broad light on its top left half */
    juce::ColourGradient body(col.brighter(0.32f), b.getX() + w * 0.3f, b.getY() + h * 0.25f, col.darker(0.55f), b.getRight(), b.getBottom(), true);
    g.setGradientFill(body); g.fillPath(p);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(p);
        Rng rg(variant + 99u);
        for (int i = 0; i < (int)(w * h * 0.8f); i++) {
            g.setColour((rg.next() < 0.5f ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.025f + 0.03f * rg.next()));
            g.fillRect(b.getX() + rg.next() * w, b.getY() + rg.next() * h, 0.4f, 0.4f);
        }
        float sx = b.getCentreX() + rv.bi() * w * 0.1f, sy = b.getCentreY() + rv.bi() * h * 0.1f;   /* a thumb's polish */
        juce::ColourGradient th(Colour(0xffffffff).withAlpha(0.06f + 0.06f * rv.next()), sx, sy, Colour(0x00ffffff), sx + std::min(w, h) * 0.45f, sy, true);
        g.setGradientFill(th); g.fillPath(p);
    }
    juce::ColourGradient rim(Colour(0x55ffffff), b.getX(), b.getY(), Colour(0x00ffffff), b.getCentreX(), b.getCentreY(), false);
    g.setGradientFill(rim); g.strokePath(p, juce::PathStrokeType(0.8f));
    for (int i = 0, n = 2 + (int)(rv.next() * 4); i < n; i++) {   /* lint in the gap */
        float a = rv.next() * 2 * PI;
        float x = b.getCentreX() + std::cos(a) * (w * 0.5f + 0.8f), y = b.getCentreY() + std::sin(a) * (h * 0.5f + 0.8f);
        g.setColour(Colour(0xffd6d3cb).withAlpha(0.3f + 0.3f * rv.next()));
        g.fillEllipse(x - 0.3f, y - 0.3f, 0.6f, 0.6f);
    }
    c[key] = img;
    return img;
}

/* the seven segments: a b c d e f g as bits 0..6 */
static int segs(juce::juce_wchar ch)
{
    switch (ch) {
    case '0': case 'O': case 'D': return 0x3f;
    case '1': case 'I': return 0x06;
    case '2': case 'Z': return 0x5b;
    case '3': return 0x4f;
    case '4': return 0x66;
    case '5': case 'S': case 's': return 0x6d;
    case '6': case 'G': return 0x7d;
    case '7': return 0x07;
    case '8': case 'B': return 0x7f;
    case '9': return 0x6f;
    case 'A': case 'a': return 0x77;
    case 'b': return 0x7c;
    case 'C': return 0x39;
    case 'c': return 0x58;
    case 'd': return 0x5e;
    case 'E': case 'e': return 0x79;
    case 'F': case 'f': return 0x71;
    case 'H': return 0x76;
    case 'h': return 0x74;
    case 'i': return 0x04;
    case 'J': case 'j': return 0x1e;
    case 'L': case 'l': return 0x38;
    case 'M': case 'm': return 0x37;   /* (as the hardware shows an M: an n with a roof) */
    case 'n': case 'N': return 0x54;
    case 'o': return 0x5c;
    case 'P': case 'p': return 0x73;
    case 'r': case 'R': return 0x50;
    case 't': case 'T': return 0x78;
    case 'U': case 'W': return 0x3e;
    case 'u': case 'v': case 'w': case 'V': return 0x1c;
    case 'y': case 'Y': return 0x6e;
    case '-': return 0x40;
    case '_': return 0x08;
    default: return 0;
    }
}

void sevenSeg(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text, Colour on)
{
    /* the characters, each with its point; right-aligned in three places, as the display does it */
    struct Cell { int s; bool dot; };
    std::vector<Cell> cells;
    for (int i = 0; i < text.length(); i++) {
        auto ch = text[i];
        if (ch == '.' && !cells.empty()) { cells.back().dot = true; continue; }
        cells.push_back({ segs(ch), false });
    }
    while (cells.size() > 3) cells.erase(cells.begin());
    while (cells.size() < 3) cells.insert(cells.begin(), Cell{ 0, false });
    const float cw = r.getWidth() / 3.0f, hgt = r.getHeight();
    const float t = hgt * 0.11f, sk = hgt * 0.10f;   /* the segment's thickness, the slant */
    for (int c = 0; c < 3; c++) {
        float x0 = r.getX() + cw * (float)c + cw * 0.14f, w = cw * 0.62f, y0 = r.getY(), hh = hgt * 0.5f;
        auto P = [&](float x, float y) { return juce::Point<float>(x0 + x + sk * (1.0f - (y - y0) / hgt), y); };
        auto seg = [&](int i) {
            juce::Path p;
            float g2 = t * 0.18f;
            switch (i) {
            case 0: { auto a = P(g2, y0), b = P(w - g2, y0), cc = P(w - t - g2, y0 + t), d = P(t + g2, y0 + t); p.startNewSubPath(a); p.lineTo(b); p.lineTo(cc); p.lineTo(d); break; }
            case 3: { float y = y0 + hgt; auto a = P(t + g2, y - t), b = P(w - t - g2, y - t), cc = P(w - g2, y), d = P(g2, y); p.startNewSubPath(a); p.lineTo(b); p.lineTo(cc); p.lineTo(d); break; }
            case 6: { float y = y0 + hh; auto a = P(g2 + t * 0.5f, y), b = P(t + g2, y - t * 0.5f), cc = P(w - t - g2, y - t * 0.5f), d = P(w - g2 - t * 0.5f, y), e = P(w - t - g2, y + t * 0.5f), f = P(t + g2, y + t * 0.5f);
                      p.startNewSubPath(a); p.lineTo(b); p.lineTo(cc); p.lineTo(d); p.lineTo(e); p.lineTo(f); break; }
            default: {
                bool right = i == 1 || i == 2, upper = i == 1 || i == 5;
                float xa = right ? w - t : 0, ya = upper ? y0 + g2 : y0 + hh + g2, yb = upper ? y0 + hh - g2 : y0 + hgt - g2;
                p.startNewSubPath(P(xa, ya + (right ? t : 0)));
                p.lineTo(P(xa + t, ya + (right ? 0 : t)));
                p.lineTo(P(xa + t, yb - (right ? t * 0.5f : t * 0.5f)));
                p.lineTo(P(xa, yb));
                break;
            }
            }
            p.closeSubPath();
            return p;
        };
        for (int i = 0; i < 7; i++) {
            auto p = seg(i);
            bool lit = (cells[(size_t)c].s >> i) & 1;
            if (lit) {
                g.setColour(on.withAlpha(0.18f)); g.strokePath(p, juce::PathStrokeType(t * 0.9f));
                g.setColour(on); g.fillPath(p);
                g.setColour(on.brighter(0.6f).withAlpha(0.5f)); g.strokePath(p, juce::PathStrokeType(0.3f));
            } else { g.setColour(on.withAlpha(0.06f)); g.fillPath(p); }
        }
        auto dp = P(w + t * 0.4f, y0 + hgt - t);
        g.setColour(cells[(size_t)c].dot ? on : on.withAlpha(0.06f));
        g.fillEllipse(dp.x, dp.y, t, t);
    }
}

Image grime(int w, int h, float scale, juce::uint32 seed)
{
    Image img(Image::ARGB, (int)((float)w * scale), (int)((float)h * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    Rng r(seed);
    const float W = (float)w, H = (float)h;
    /* smudges: never round, a streak of overlapping traces, a wipe's faint arcs, now and then a print */
    for (int i = 0, n = 7 + (int)(r.next() * 5.0f); i < n; i++) {
        float x = r.next() * W, y = H * (0.12f + 0.84f * r.next()), len = 30.0f + r.next() * 80.0f, rot = r.bi() * 1.4f;
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::rotation(rot, x, y));
        for (int b = 0, nb = 5 + (int)(r.next() * 6.0f); b < nb; b++) {
            float bx = x + (r.next() - 0.5f) * len, by = y + r.bi() * len * 0.12f;
            float rx = 6.0f + r.next() * len * 0.35f, ry = rx * (0.3f + 0.4f * r.next());
            juce::ColourGradient sm(Colour(0x0cffffff), bx, by, Colour(0x00ffffff), bx + rx, by, true);
            g.setGradientFill(sm); g.fillEllipse(bx - rx, by - ry, 2 * rx, 2 * ry);
        }
        if (r.next() < 0.5f) {                                     /* a cloth's wipe: faint parallel arcs */
            for (int a = 0; a < 7; a++) {
                juce::Path arc;
                float rr = len * (0.6f + 0.05f * (float)a);
                arc.addCentredArc(x, y + rr * 0.9f, rr, rr * 0.9f, 0.0f, -0.5f, 0.5f, true);
                g.setColour(Colour(0xffffffff).withAlpha(0.012f + 0.01f * r.next()));
                g.strokePath(arc, juce::PathStrokeType(0.5f + r.next()));
            }
        }
        if (r.next() < 0.55f) {                                    /* a print */
            float fw = 7.0f + r.next() * 5.0f, cx = x + r.bi() * len * 0.3f, cy = y + r.bi() * 4.0f;
            juce::ColourGradient pg(Colour(0x0affffff), cx, cy, Colour(0x00ffffff), cx + fw * 1.4f, cy, true);
            g.setGradientFill(pg); g.fillEllipse(cx - fw * 1.2f, cy - fw * 1.6f, fw * 2.4f, fw * 3.2f);
            g.setColour(Colour(0x09ffffff));
            for (float q = 1.0f; q < fw; q += 0.8f) {
                juce::Path ridge;
                ridge.addCentredArc(cx, cy, q, q * 1.35f, 0.0f, -2.6f + r.bi() * 0.2f, 2.6f + r.bi() * 0.2f, true);
                g.strokePath(ridge, juce::PathStrokeType(0.28f));
            }
        }
    }
    /* scratches */
    for (int i = 0, n = 26 + (int)(r.next() * 14.0f); i < n; i++) {
        float x = r.next() * W, y = r.next() * H, len = 6.0f + r.next() * r.next() * 70.0f, a = r.bi() * 0.6f + (r.next() < 0.5f ? 0.0f : 1.57f);
        float x2 = x + std::cos(a) * len, y2 = y + std::sin(a) * len;
        g.setColour(Colour(0xffffffff).withAlpha(0.035f + 0.07f * r.next()));
        g.drawLine(x, y, x2, y2, 0.35f);
        g.setColour(Colour(0xff000000).withAlpha(0.05f));
        g.drawLine(x, y + 0.5f, x2, y2 + 0.5f, 0.3f);
    }
    /* dust: specks, denser toward the bottom and the corners */
    int n = (int)(W * H / 700.0f);
    for (int i = 0; i < n; i++) {
        float x = r.next() * W, y = r.next() * H;
        float ex = std::min(x, W - x) / (W * 0.5f), ey = y / H;
        float keep = 0.35f + 0.45f * ey + 0.35f * (1.0f - ex);
        if (r.next() > keep) continue;
        float sz = 0.18f + r.next() * r.next() * 0.9f;
        g.setColour(Colour(0xffdcd9d0).withAlpha(0.10f + 0.32f * r.next()));
        g.fillEllipse(x - sz, y - sz, 2 * sz, 2 * sz);
    }
    for (int i = 0, m = (int)(W * H / 60000.0f); i < m; i++) {    /* lint */
        float x = r.next() * W, y = H * (0.3f + 0.7f * r.next()), len = 3.0f + r.next() * 9.0f, a = r.next() * 6.28f;
        juce::Path p;
        p.startNewSubPath(x, y);
        p.quadraticTo(x + std::cos(a) * len * 0.5f + r.bi() * 3.0f, y + std::sin(a) * len * 0.5f + r.bi() * 3.0f, x + std::cos(a) * len, y + std::sin(a) * len);
        g.setColour(Colour(0xffd8d4ca).withAlpha(0.12f + 0.12f * r.next()));
        g.strokePath(p, juce::PathStrokeType(0.3f));
    }
    return img;
}

/* ------------------------------------------------------------------------------ the palette --- */
namespace {
struct V3 { float x, y, z; };
inline V3 norm3(V3 a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float smooth(float a, float b, float x) { float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
}
/* the lamp over the panel's top right, a little in front of it; the eye in front of the middle */
const Light LAMP = { 1500.0f, 40.0f, 700.0f, 1000.0f, 700.0f, 2600.0f };

/* the cap: a height field (the dished top with its grip ridges, rounded edges; its front face), shaded pixel by pixel:
   moulded dark grey plastic, satin, the lamp's highlight, the painted line (worn by thumbs), a speck of dust; each cap
   its own (tint, wear, how it sits) */
Image cap(juce::uint32 seed, float scale, float px0, float py0)
{
    long key = 700000000L + (long)(int)(scale * 4) * 1000003L + (long)(seed % 999983u);
    auto &cc = theCache();
    if (auto it = cc.find(key); it != cc.end()) return it->second;
    Rng rn(seed);
    const int IW = (int)std::ceil(CAP_W * scale), IH = (int)std::ceil(CAP_H * scale);
    Image img(Image::ARGB, IW, IH, true);
    /* the shadow on the panel: soft, away from the lamp */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        for (int i = 0; i < 10; i++) {
            float t = (float)i / 9.0f;
            g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.085f * (1.0f - t)));
            g.fillRoundedRectangle(juce::Rectangle<float>(CAP_CX - 19.0f - 2.5f, CAP_CY - 10.0f + 4.5f, 38.0f, 25.0f).expanded(t * 5.0f), 3.0f + t * 4.0f);
        }
        g.setColour(Colour(0x90000000));
        g.fillRoundedRectangle(juce::Rectangle<float>(CAP_CX - 19.0f - 0.5f, CAP_CY - 10.5f + 2.0f, 38.0f, 25.0f), 3.0f);
    }
    /* the lamp seen from the cap's place, the eye */
    V3 l = norm3({ LAMP.lx - px0, LAMP.ly - py0, LAMP.lz });
    V3 eye = norm3({ LAMP.vx - px0, LAMP.vy - py0, LAMP.vz });
    V3 hv = norm3({ l.x + eye.x, l.y + eye.y, l.z + eye.z });
    const float tilt = rn.bi() * 0.012f, ca = std::cos(tilt), sa = std::sin(tilt);
    const float tint = rn.bi() * 0.018f, wear = rn.next(), polish = 0.3f + 0.5f * rn.next();
    const float A = 19.0f, B = 10.5f, R = 3.0f, FRONT = 4.6f;    /* half width, half depth of the top, its corner; the front face */
    const juce::uint32 ns = seed * 7u + 3u;
    /* the rounded box's signed distance (negative inside) */
    auto sdBox = [](float x, float y, float a, float b, float r) {
        float qx = std::abs(x) - a + r, qy = std::abs(y) - b + r;
        float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
        return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
    };
    auto height = [&](float x, float y) {
        float d = sdBox(x, y, A, B, R);
        float dy = y / B;
        float z = 4.0f + 0.85f * dy * dy;                                       /* the dish: lower in the middle */
        float ady = std::abs(dy);
        if (ady > 0.42f && ady < 0.93f) {                                       /* the grip: ridges across */
            float ph = (ady - 0.42f) / 0.51f * 3.0f;
            float r0 = std::sin(ph * PI);
            z += 0.16f * r0 * r0 * smooth(0.0f, 1.2f, -d);
        }
        if (-d < 1.6f) { float t = 1.6f - std::max(0.0f, -d); z -= t * t * 0.55f; }   /* the rounded edge */
        z += 0.015f * vnoise(x * 6.0f, y * 6.0f, ns);                          /* (moulded: never perfectly smooth) */
        return z;
    };
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
    const int SS = 2;                                                           /* (2 x 2 samples a pixel) */
    for (int yy = 0; yy < IH; yy++)
        for (int xx = 0; xx < IW; xx++) {
            float cr = 0, cg = 0, cb = 0, ca2 = 0;
            for (int sy = 0; sy < SS; sy++)
                for (int sx = 0; sx < SS; sx++) {
                    float ux = ((float)xx + ((float)sx + 0.5f) / SS) / scale - CAP_CX, uy = ((float)yy + ((float)sy + 0.5f) / SS) / scale - CAP_CY;
                    float x = ux * ca + uy * sa, y = -ux * sa + uy * ca;       /* (how it sits: a hair askew) */
                    float r, g2, b2;
                    float dTop = sdBox(x, y, A, B, R);
                    if (dTop <= 0) {
                        const float e = 0.08f;
                        float h0 = height(x, y);
                        V3 n = norm3({ -(height(x + e, y) - h0) / e, -(height(x, y + e) - h0) / e, 1.0f });
                        float alb = 0.15f + tint;
                        bool line = std::abs(y) < 0.8f && std::abs(x) < A - 2.2f;
                        float gl = polish * (1.0f - smooth(0.0f, 0.8f, std::abs(y) / B));   /* (thumbs polish the middle) */
                        if (line) {
                            /* the paint: thinner in the middle where thumbs pass, here and there a little gone */
                            float thin = wear * (1.0f - smooth(2.0f, 9.0f, std::abs(x))) * smooth(0.55f, 0.85f, vnoise(x * 0.7f, 0.5f, ns + 9));
                            alb = (0.82f - 0.1f * vnoise(x * 3.0f, y * 3.0f, ns + 2)) * (1.0f - 0.6f * thin) + (0.15f + tint) * 0.6f * thin;
                        }
                        float diff = std::max(0.0f, dot3(n, l));
                        float nh = std::max(0.0f, dot3(n, hv));
                        float fres = std::pow(1.0f - std::max(0.0f, dot3(n, eye)), 4.0f);
                        float bevel = 1.0f - smooth(0.0f, 1.6f, -dTop);                 /* (the rounded edge: catches the lamp) */
                        float spec = (0.22f + 0.4f * gl) * std::pow(nh, 22.0f + 70.0f * gl) + 0.06f * std::pow(nh, 5.0f) + 0.12f * fres
                                   + 0.55f * bevel * std::pow(nh, 14.0f);
                        if (line) spec *= 0.5f;
                        float lv = alb * (0.38f + 0.85f * diff);
                        r = lv + spec; g2 = lv + spec * 0.97f; b2 = lv * 1.04f + spec * 0.9f;
                    } else if (std::abs(x) < A && y > 0 && y < B + FRONT && sdBox(x, y - FRONT * 0.5f, A, B + FRONT * 0.5f, 2.0f) <= 0) {
                        /* the front face: facing the eye and down - in its own shadow, a sheen along it */
                        V3 n = norm3({ 0.0f, 0.85f, 0.5f });
                        float t = (y - B) / FRONT;
                        float diff = std::max(0.0f, dot3(n, l));
                        float side = std::abs(x) > A - 2.0f ? (std::abs(x) - (A - 2.0f)) / 2.0f : 0.0f;
                        float lv = (0.12f + tint) * (0.32f + 0.6f * diff) * (1.0f - 0.35f * t) * (1.0f - 0.4f * side);
                        float spec = 0.05f * (1.0f - t) + 0.08f * std::pow(std::max(0.0f, dot3(n, hv)), 8.0f);
                        r = lv + spec; g2 = lv + spec; b2 = lv * 1.04f + spec * 0.92f;
                    } else continue;
                    cr += r; cg += g2; cb += b2; ca2 += 1.0f;
                }
            if (ca2 <= 0) continue;
            float a = ca2 / (float)(SS * SS);
            Colour c = Colour::fromFloatRGBA(juce::jlimit(0.0f, 1.0f, cr / ca2), juce::jlimit(0.0f, 1.0f, cg / ca2), juce::jlimit(0.0f, 1.0f, cb / ca2), 1.0f);
            Colour under = bd.getPixelColour(xx, yy);
            bd.setPixelColour(xx, yy, under.interpolatedWith(c, a).withAlpha(juce::jmax(under.getFloatAlpha(), a)));
        }
    /* a speck of dust on some caps */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        if (rn.next() > 0.45f) {
            float x = CAP_CX + rn.bi() * 14.0f, y = CAP_CY + rn.bi() * 7.0f;
            g.setColour(Colour(0x70c8c8c4)); g.fillEllipse(x, y, 0.35f + rn.next() * 0.4f, 0.3f + rn.next() * 0.3f);
        }
    }
    cc[key] = img;
    return img;
}

void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r)
{
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r, r.getWidth() * 0.5f);
    g.setColour(Colour(0x60000000)); g.drawRoundedRectangle(r.expanded(0.8f), r.getWidth() * 0.5f, 1.2f);
    g.setColour(Colour(0x1effffff)); g.drawLine(r.getRight() + 0.9f, r.getY() + 3, r.getRight() + 0.9f, r.getBottom() - 3, 0.6f);
}

void led(juce::Graphics &g, juce::Point<float> c, float r, Colour col, float on)
{
    on = juce::jlimit(0.0f, 1.0f, on);
    if (on > 0.02f) {
        juce::ColourGradient glow(col.withAlpha(0.55f * on), c.x, c.y, col.withAlpha(0.0f), c.x + r * 4.5f, c.y, true);
        g.setGradientFill(glow); g.fillEllipse(c.x - r * 4.5f, c.y - r * 4.5f, r * 9, r * 9);
    }
    g.setColour(Colour(0xc0000000)); g.fillEllipse(c.x - r - 0.8f, c.y - r - 0.6f, r * 2 + 1.6f, r * 2 + 1.6f);
    Colour off = col.withMultipliedBrightness(0.28f).withMultipliedSaturation(0.7f);
    Colour lit = off.interpolatedWith(col.brighter(0.25f), on);
    juce::ColourGradient body(lit.brighter(0.3f), c.x + r * 0.3f, c.y - r * 0.4f, lit.darker(0.5f), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x90ffffff).withAlpha(0.35f + 0.4f * on));
    g.fillEllipse(c.x + r * 0.05f, c.y - r * 0.62f, r * 0.55f, r * 0.4f);
}

void stripe(juce::Graphics &g, juce::Rectangle<float> r, Colour c, juce::uint32 seed)
{
    Rng rn(seed);
    g.setColour(c.withAlpha(0.92f)); g.fillRect(r);
    juce::ColourGradient sh(Colour(0x18ffffff), r.getX(), r.getY(), Colour(0x14000000), r.getX(), r.getBottom(), false);
    g.setGradientFill(sh); g.fillRect(r);
    /* the print worn: little gaps and scuffs where the coat shows through */
    for (int k = 0; k < (int)(r.getWidth() / 9.0f); k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour(0xff2b2c2f).withAlpha(0.25f + 0.4f * rn.next()));
        g.fillEllipse(x, y, 0.5f + rn.next() * 1.6f, 0.4f + rn.next() * 0.8f);
    }
}


/* ------------------------------------------------------------------------- the car-radio front --- */
Image radioFace(int w, int h)
{
    /* the dash's opening (near black), the faceplate in it: moulded black plastic with a fine spark-eroded texture,
       its edges rounded off, lit from the top left; the lamp's reflection to the upper right, broken up by the texture */
    Image img(Image::RGB, (int)((float)w * SCALE), (int)((float)h * SCALE), false);
    const float FX0 = 14, FY0 = 12, FX1 = (float)w - 14, FY1 = (float)h - 12, RAD = 26;
    {
        Image::BitmapData bd(img, Image::BitmapData::writeOnly);
        Rng rng(0x90CA4u);
        const int W = img.getWidth(), H = img.getHeight();
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                float px = (float)x / SCALE, py = (float)y / SCALE;
                float u = px / (float)w, v = py / (float)h;
                /* inside the faceplate's rounded outline? (and how far from its edge, for the rounded-off rim) */
                float dx = std::max({ FX0 + RAD - px, 0.0f, px - (FX1 - RAD) }), dy = std::max({ FY0 + RAD - py, 0.0f, py - (FY1 - RAD) });
                float out = std::sqrt(dx * dx + dy * dy) - RAD;           /* < 0 inside */
                float b;
                if (out > 0) {                                             /* the dash: dull, darker, a soft shadow below the face */
                    b = 13.0f + 3.0f * (vnoise(u * 30, v * 6, 5) - 0.5f) + rng.bi() * 1.5f;
                    if (py > FY1 - 4) b -= 6.0f * std::exp(-out / 6.0f);
                } else {
                    float e = -out;                                        /* depth into the face from its edge */
                    b = 30.0f - 6.0f * v - 3.0f * u;
                    float tex = vnoise(px * 0.9f, py * 0.9f, 11) - 0.5f;   /* the spark-eroded grain */
                    b += tex * 5.0f + rng.bi() * 2.2f;
                    float lx = (u - 0.80f) / 0.11f, ly = (v - 0.20f) / 0.35f;
                    float lamp = std::exp(-(lx * lx + ly * ly));
                    float patch = juce::jlimit(0.0f, 1.0f, (vnoise(px * 0.08f, py * 0.12f, 3) - 0.40f) * 2.6f);
                    b += lamp * (6.0f + 22.0f * patch) * (0.6f + 0.8f * std::max(0.0f, tex + 0.3f));
                    if (e < 7.0f) {                                        /* the rounded rim: lit where it faces up-left */
                        float t = 1.0f - e / 7.0f;
                        float nx = dx > 0 ? (px < (float)w * 0.5f ? -1.0f : 1.0f) : 0.0f, ny = dy > 0 ? (py < (float)h * 0.5f ? -1.0f : 1.0f) : 0.0f;
                        if (dx == 0 && dy == 0) { nx = 0; ny = 0; }
                        float lit = -(nx * 0.45f + ny * 0.9f);
                        b += t * t * (lit * 34.0f - 6.0f);
                    }
                }
                bd.setPixelColour(x, y, Colour(clamp8(b * 0.97f), clamp8(b), clamp8(b * 1.06f + 1.0f)));
            }
    }
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    /* the parting line of the mould, a hair inside the rim */
    g.setColour(Colour(0x18ffffff));
    g.drawRoundedRectangle(FX0 + 9, FY0 + 9, FX1 - FX0 - 18, FY1 - FY0 - 18, RAD - 9, 0.7f);
    /* worn spots: where thumbs rest beside the knob and under the buttons, the texture polished a little */
    Rng r(0xBEEFu);
    for (int i = 0; i < 40; i++) {
        float x = (r.next() < 0.5f ? 60.0f + r.next() * 260.0f : 340.0f + r.next() * 1600.0f), y = 255.0f + r.next() * 80.0f;
        float s = 2.0f + r.next() * 7.0f;
        g.setColour(Colour(0xffffffff).withAlpha(0.012f + 0.02f * r.next()));
        g.fillEllipse(x - s, y - s * 0.5f, 2 * s, s);
    }
    return img;
}

Image bigKnob(float d, juce::uint32 variant)
{
    long key = 7000000L + (long)std::lround(d * 10.0f) * 131L + (long)(variant % 997u);
    auto &c = theCache();
    if (auto it = c.find(key); it != c.end()) return it->second;
    float size = d + 40.0f;
    Image img(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    float cx = size * 0.5f, cy = size * 0.5f, R = d * 0.5f;
    juce::Path disc; disc.addEllipse(cx - R, cy - R, d, d);
    juce::DropShadow(Colour(0xd0000000), 16, { 6, 9 }).drawForPath(g, disc);
    juce::DropShadow(Colour(0x90000000), 4, { 1, 3 }).drawForPath(g, disc);
    /* the collar it sits in: a dark ring, a chrome-ish lip */
    g.setColour(Colour(0xff060607)); g.fillEllipse(cx - R - 7, cy - R - 7, d + 14, d + 14);
    juce::ColourGradient lip(Colour(0xff8c9096), cx - R, cy - R, Colour(0xff1a1b1d), cx + R, cy + R, false);
    g.setGradientFill(lip); g.drawEllipse(cx - R - 5, cy - R - 5, d + 10, d + 10, 1.6f);
    /* the rubber grip: knurled all round, the ribs catching the light at the top left */
    juce::ColourGradient grip(Colour(0xff3a3b3e), cx - R, cy - R, Colour(0xff0d0d0e), cx + R, cy + R, false);
    g.setGradientFill(grip); g.fillEllipse(cx - R, cy - R, d, d);
    Rng rv(variant * 2654435761u + 5u);
    const int RIBS = 72;
    for (int i = 0; i < RIBS; i++) {
        float a = 2 * PI * (float)i / (float)RIBS;
        float ca = std::cos(a), sa = std::sin(a);
        float lit = juce::jlimit(0.0f, 1.0f, -(ca * 0.55f + sa * 0.8f) * 0.5f + 0.5f);
        g.setColour(Colour(0xffffffff).withAlpha(0.05f + 0.22f * lit * lit));
        g.drawLine(cx + ca * (R - 13), cy + sa * (R - 13), cx + ca * (R - 1), cy + sa * (R - 1), 1.1f);
        g.setColour(Colour(0xff000000).withAlpha(0.5f));
        float a2 = a + PI / (float)RIBS;
        g.drawLine(cx + std::cos(a2) * (R - 13), cy + std::sin(a2) * (R - 13), cx + std::cos(a2) * (R - 1), cy + std::sin(a2) * (R - 1), 0.9f);
    }
    /* the cap: spun aluminium, fine concentric rings, a cone of light across it */
    float rc = R - 15;
    juce::ColourGradient al(Colour(0xffc7cbd0), cx - rc, cy - rc, Colour(0xff55595e), cx + rc, cy + rc, false);
    g.setGradientFill(al); g.fillEllipse(cx - rc, cy - rc, 2 * rc, 2 * rc);
    for (float rr = 2.0f; rr < rc; rr += 0.9f) {
        g.setColour((((int)(rr * 3.1f) & 1) ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.03f + 0.03f * rv.next()));
        g.drawEllipse(cx - rr, cy - rr, 2 * rr, 2 * rr, 0.45f);
    }
    {   /* the spun metal's anisotropic sheen: two bright wedges across the light's direction */
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path cap; cap.addEllipse(cx - rc, cy - rc, 2 * rc, 2 * rc);
        g.reduceClipRegion(cap);
        for (float base : { -2.35f, 0.79f }) {
            juce::Path w;
            w.startNewSubPath(cx, cy);
            w.addCentredArc(cx, cy, rc, rc, 0, base - 0.22f, base + 0.22f, false);
            w.closeSubPath();
            g.setColour(Colour(0xffffffff).withAlpha(base < 0 ? 0.20f : 0.08f));
            g.fillPath(w);
        }
    }
    g.setColour(Colour(0xff17181a)); g.drawEllipse(cx - rc, cy - rc, 2 * rc, 2 * rc, 1.2f);
    g.setColour(Colour(0x40ffffff)); g.drawEllipse(cx - rc + 1.2f, cy - rc + 1.2f, 2 * rc - 2.4f, 2 * rc - 2.4f, 0.6f);
    /* a few fine scratches on the cap */
    for (int i = 0, n = 3 + (int)(rv.next() * 4); i < n; i++) {
        float a = rv.next() * 2 * PI, l = 6 + rv.next() * 18, x = cx + rv.bi() * rc * 0.6f, y = cy + rv.bi() * rc * 0.6f;
        g.setColour(Colour(0xffffffff).withAlpha(0.10f + 0.12f * rv.next()));
        g.drawLine(x, y, x + std::cos(a) * l, y + std::sin(a) * l, 0.35f);
    }
    c[key] = img;
    return img;
}

Image radioButton(float w, float h, juce::uint32 variant)
{
    long key = 8000000L + (long)std::lround(w) * 4099L + (long)std::lround(h) * 31L + (long)(variant % 29u);
    auto &c = theCache();
    if (auto it = c.find(key); it != c.end()) return it->second;
    Image img(Image::ARGB, (int)((w + 16) * SCALE), (int)((h + 16) * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    Rng rv(variant * 2246822519u + 3u);
    juce::Rectangle<float> b(8, 8, w, h);
    float rad = std::min(7.0f, h * 0.22f);
    /* the slot in the face around it, then the button: hard glossy-ish black plastic, its top a touch convex */
    g.setColour(Colour(0xff040405)); g.fillRoundedRectangle(b.expanded(2.5f), rad + 2.5f);
    juce::Path p; p.addRoundedRectangle(b, rad);
    juce::DropShadow(Colour(0xa0000000), 5, { 1, 3 }).drawForPath(g, p);
    float k = 1.0f + rv.bi() * 0.06f;
    juce::ColourGradient body(Colour(0xff3c3e42).withMultipliedBrightness(k), b.getX(), b.getY(), Colour(0xff121315), b.getX(), b.getBottom(), false);
    g.setGradientFill(body); g.fillPath(p);
    /* the top face, inset, and its sheen */
    auto t = b.reduced(2.2f, 2.2f).withTrimmedBottom(1.5f);
    juce::ColourGradient top(Colour(0xff2c2e31).withMultipliedBrightness(k), t.getX(), t.getY(), Colour(0xff17181a), t.getX(), t.getBottom(), false);
    g.setGradientFill(top); g.fillRoundedRectangle(t, rad - 1.5f);
    juce::ColourGradient sheen(Colour(0x2affffff), t.getX(), t.getY(), Colour(0x00ffffff), t.getX(), t.getY() + t.getHeight() * 0.5f, false);
    g.setGradientFill(sheen); g.fillRoundedRectangle(t, rad - 1.5f);
    g.setColour(Colour(0x40ffffff)); g.drawHorizontalLine((int)(b.getY() + 1), b.getX() + rad, b.getRight() - rad);
    /* polish where the finger presses, a speck or two of dust in the corners */
    float px = t.getCentreX() + rv.bi() * t.getWidth() * 0.15f, py = t.getCentreY() + rv.bi() * 3.0f;
    juce::ColourGradient pol(Colour(0xffffffff).withAlpha(0.04f + 0.04f * rv.next()), px, py, Colour(0x00ffffff), px + t.getWidth() * 0.3f, py, true);
    g.setGradientFill(pol); g.fillRoundedRectangle(t, rad - 1.5f);
    for (int i = 0; i < 3; i++) {
        float x = (rv.next() < 0.5f ? b.getX() + 1 + rv.next() * 3 : b.getRight() - 1 - rv.next() * 3), y = b.getBottom() - 1 - rv.next() * 3;
        g.setColour(Colour(0xffb8b2a6).withAlpha(0.3f + 0.3f * rv.next()));
        g.fillEllipse(x, y, 0.8f, 0.8f);
    }
    c[key] = img;
    return img;
}

/* the 5 x 7 dot-matrix characters (as an LCD controller's ROM has them): seven rows, five bits each */
static const juce::uint8 *glyph(juce::juce_wchar ch)
{
    static const struct { char c; juce::uint8 r[7]; } G[] = {
        { ' ', { 0, 0, 0, 0, 0, 0, 0 } },
        { '0', { 14, 17, 19, 21, 25, 17, 14 } }, { '1', { 4, 12, 4, 4, 4, 4, 14 } }, { '2', { 14, 17, 1, 2, 4, 8, 31 } },
        { '3', { 31, 2, 4, 2, 1, 17, 14 } }, { '4', { 2, 6, 10, 18, 31, 2, 2 } }, { '5', { 31, 16, 30, 1, 1, 17, 14 } },
        { '6', { 6, 8, 16, 30, 17, 17, 14 } }, { '7', { 31, 1, 2, 4, 8, 8, 8 } }, { '8', { 14, 17, 17, 14, 17, 17, 14 } },
        { '9', { 14, 17, 17, 15, 1, 2, 12 } },
        { 'A', { 14, 17, 17, 17, 31, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } }, { 'C', { 14, 17, 16, 16, 16, 17, 14 } },
        { 'D', { 28, 18, 17, 17, 17, 18, 28 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } }, { 'F', { 31, 16, 16, 30, 16, 16, 16 } },
        { 'G', { 14, 17, 16, 23, 17, 17, 15 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } }, { 'I', { 14, 4, 4, 4, 4, 4, 14 } },
        { 'J', { 7, 2, 2, 2, 2, 18, 12 } }, { 'K', { 17, 18, 20, 24, 20, 18, 17 } }, { 'L', { 16, 16, 16, 16, 16, 16, 31 } },
        { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', { 17, 17, 25, 21, 19, 17, 17 } }, { 'O', { 14, 17, 17, 17, 17, 17, 14 } },
        { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'Q', { 14, 17, 17, 17, 21, 18, 13 } }, { 'R', { 30, 17, 17, 30, 20, 18, 17 } },
        { 'S', { 15, 16, 16, 14, 1, 1, 30 } }, { 'T', { 31, 4, 4, 4, 4, 4, 4 } }, { 'U', { 17, 17, 17, 17, 17, 17, 14 } },
        { 'V', { 17, 17, 17, 17, 17, 10, 4 } }, { 'W', { 17, 17, 17, 21, 21, 21, 10 } }, { 'X', { 17, 17, 10, 4, 10, 17, 17 } },
        { 'Y', { 17, 17, 17, 10, 4, 4, 4 } }, { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },
        { '-', { 0, 0, 0, 31, 0, 0, 0 } }, { '+', { 0, 4, 4, 31, 4, 4, 0 } }, { '.', { 0, 0, 0, 0, 0, 12, 12 } },
        { ',', { 0, 0, 0, 0, 12, 4, 8 } }, { ':', { 0, 12, 12, 0, 12, 12, 0 } }, { '/', { 0, 1, 2, 4, 8, 16, 0 } },
        { '*', { 0, 4, 21, 14, 21, 4, 0 } }, { '#', { 10, 10, 31, 10, 31, 10, 10 } }, { '%', { 24, 25, 2, 4, 8, 19, 3 } },
        { '\'', { 12, 4, 8, 0, 0, 0, 0 } }, { '"', { 10, 10, 10, 0, 0, 0, 0 } }, { '(', { 2, 4, 8, 8, 8, 4, 2 } },
        { ')', { 8, 4, 2, 2, 2, 4, 8 } }, { '<', { 2, 4, 8, 16, 8, 4, 2 } }, { '>', { 8, 4, 2, 1, 2, 4, 8 } },
        { '=', { 0, 0, 31, 0, 31, 0, 0 } }, { '!', { 4, 4, 4, 4, 4, 0, 4 } }, { '?', { 14, 17, 1, 2, 4, 0, 4 } },
        { '_', { 0, 0, 0, 0, 0, 0, 31 } }, { '&', { 12, 18, 20, 8, 21, 18, 13 } }, { '^', { 4, 10, 17, 0, 0, 0, 0 } },
        { '~', { 0, 0, 8, 21, 2, 0, 0 } }, { '|', { 4, 4, 4, 4, 4, 4, 4 } },
        { '\x01', { 0, 4, 14, 31, 0, 0, 0 } },   /* (a small up arrow, under the chosen column) */
        { '\x02', { 31, 31, 31, 31, 31, 31, 31 } },
    };
    if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
    for (auto &e : G) if ((juce::juce_wchar)(juce::uint8)e.c == ch) return e.r;
    return G[0].r;
}

float dotWidth(float pitch, int chars) { return pitch * 6.0f * (float)chars - pitch; }

void dotText(juce::Graphics &g, float x, float y, float pitch, const juce::String &text, Colour on, int maxChars)
{
    const float dot = pitch * 0.78f;
    auto ghost = on.withAlpha(0.055f);
    if (maxChars < 0) maxChars = text.length();
    int n = std::min(maxChars, text.length());
    for (int i = 0; i < maxChars; i++) {
        const juce::uint8 *rows = glyph(i < n ? text[i] : ' ');
        float cx = x + pitch * 6.0f * (float)i;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 5; c++) {
                bool lit = (rows[r] >> (4 - c)) & 1;
                g.setColour(lit ? on : ghost);
                g.fillRect(cx + pitch * (float)c, y + pitch * (float)r, dot, dot);
            }
    }
}

} // namespace sz_art

