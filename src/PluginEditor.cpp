/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#include "PluginEditor.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>

using namespace sz_ui;
using juce::Colour;
using juce::Rectangle;

namespace {
constexpr float PI = 3.14159265f;
const Colour PRINT(0xffeeeeea), DARK(0xff26282c), LED_ON(0xff36dcf2);

/* the matrix's geometry (panel units, from the photos) */
/* the matrix's print, a size up from the Pulse's own so it reads at the window's size (users found it too small) */
constexpr float CELL_PRINT = 12.6f;
constexpr float COL0 = 1055.0f, COLW = 125.0f, MRIGHT = 1845.0f, ROWH = 22.0f, LEDX = 997.0f, ENC_Y = 296.0f, ENC_D = 62.0f;
inline float colLeft(int c) { return COL0 + COLW * (float)c; }
inline float rowY(int r) { return 25.0f + 41.4f * (float)r; }

/* what is printed in each cell: the main name and, orange, the shifted one */
struct Cell { const char *main, *alt; };
const Cell CELLS[6][6] = {
    { { "Semitone", "Tune" }, { "Shape", "PW" }, { "Semitone", "Tune" }, { "Shape", "PW" }, { "Semitone", "Tune" }, { "Shape", nullptr } },
    { { "LFO1 Speed", "Shape" }, { "LFO2 Speed", "Delay" }, { "Sync", "Keytrack" }, { "Osc 1", nullptr }, { "Osc 2", nullptr }, { "Osc 3", "Noise" } },
    { { "Attack", nullptr }, { "Decay", nullptr }, { "Sustain", nullptr }, { "Release", nullptr }, { "Keytrack", nullptr }, { "Trigger", nullptr } },
    { { "Pitch Mod", "Source" }, { "Portamento", "Mode" }, { "Select", nullptr }, { "Source", nullptr }, { "Amount", nullptr }, { "Destination", nullptr } },
    { { "Active", "Range" }, { "Tempo", "Clock" }, { "Mode", nullptr }, { "Pitchbend Scale", nullptr }, { "Mastertune", "Control X" }, { "Voices", "Quality" } },
    { { "Cutoff", "Keytrack" }, { "Env1 Sens", "Velo Sens" }, { "Cutoff Mod", "Source" }, { "Resonance", nullptr }, { "Volume", "Velo Sens" }, { "Panning", nullptr } },
};
struct Group { int r, c0, c1; const char *tag; bool orange; };
const Group GROUPS[] = {
    { 0, 0, 1, "OSC1", false }, { 0, 2, 3, "OSC2", false }, { 0, 4, 5, "OSC3", false },
    { 1, 3, 5, "MIX", false }, { 2, 0, 5, "ENV1/2", false }, { 3, 2, 5, "MOD", false },
    { 4, 0, 2, "ARP", false }, { 4, 4, 5, "GLB", true }, { 5, 0, 3, "VCF", false }, { 5, 4, 5, "VCA", false },
};
const char *const SOURCES[16] = { "0 off", "1 LFO1", "2 LFO1 \xe2\x80\xa2 Modw.", "3 LFO1 \xe2\x80\xa2 Aftert.", "4 LFO2",
                                  "5 LFO2 \xe2\x80\xa2 Env1", "6 Envelope 1", "7 Envelope 2", "8 Velocity", "9 Keytrack",
                                  "10 Pitch Follow", "11 Pitchbend", "12 Modwheel", "13 Aftertouch", "14 Breath Ctr.", "15 Control X" };
const char *const DESTS[16] = { "0 Pitch", "1 Osc1 Pitch", "2 Osc2 Pitch", "3 Osc3 Pitch", "4 Pulsewidth1", "5 Pulsewidth2",
                                "6 Osc1 Level", "7 Osc2 Level", "8 Osc3 Level", "9 Noise Level", "10 Cutoff", "11 Resonance",
                                "12 Volume", "13 Panning", "14 LFO1 Speed", "15 Mod1 Amount" };
/* the oval around the table and the display */
constexpr float OCX = 461.0f, OCY = 128.0f, ORX = 340.0f, ORY = 100.0f, IRX = 150.0f, IRY = 76.0f;
}

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->semi = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        fonts->bold = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
UiResources::~UiResources() { Fonts::release(); sz_art::releaseCaches(); }
juce::Font Fonts::print(float h) const { return juce::Font(juce::FontOptions(semi).withHeight(h)).withHorizontalScale(0.80f); }
juce::Font Fonts::tag(float h) const { return juce::Font(juce::FontOptions(bold).withHeight(h)).withHorizontalScale(0.86f).italicised(); }

static float textW(const juce::Font &f, const juce::String &s) { return juce::GlyphArrangement::getStringWidth(f, s); }

/* ---------------------------------------------------------------------------------- encoder --- */
void Encoder::paint(juce::Graphics &g)
{
    /* only the dot: the body is the panel's (a turning cylinder looks the same) */
    float cx = (float)getWidth() * 0.5f - 0.8f, cy = (float)getHeight() * 0.5f - 2.2f, r = ENC_D * 0.5f * 0.68f;
    float x = cx + std::sin(angle) * r, y = cy - std::cos(angle) * r;
    g.setColour(Colour(0x55ffffff)); g.fillEllipse(x - 2.1f, y - 1.6f, 4.2f, 4.2f);
    g.setColour(Colour(0xff17181a)); g.fillEllipse(x - 2.0f, y - 2.0f, 4.0f, 4.0f);
}
void Encoder::mouseDown(const juce::MouseEvent &e)
{
    menu = e.mods.isPopupMenu();
    int p = panel.paramAt(panel.row, col, panel.shift);
    if (menu) { if (p >= 0) panel.hostMenu(p); return; }
    dragParam = p; acc = 0; lastY = (float)e.position.y;
    if (p >= 0) { panel.proc.param(p)->beginChangeGesture(); panel.touched(p); }
    else if (p == -2) panel.touched(-2);
}
void Encoder::mouseDrag(const juce::MouseEvent &e)
{
    if (menu || dragParam == -1) return;
    float dy = lastY - (float)e.position.y;
    lastY = (float)e.position.y;
    float per = dragParam >= 0 && sz_param_info(dragParam)->kind == PK_CHOICE ? 12.0f : (e.mods.isShiftDown() ? 9.0f : 2.5f);
    if (dragParam == -2) per = 14.0f;
    acc += dy / per;
    int st = (int)acc;
    if (st != 0) { acc -= (float)st; angle += (float)st * 0.21f; panel.step(dragParam, st); repaint(); }
}
void Encoder::mouseUp(const juce::MouseEvent &)
{
    if (!menu && dragParam >= 0) panel.proc.param(dragParam)->endChangeGesture();
    dragParam = -1; menu = false;
}
void Encoder::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    int p = panel.paramAt(panel.row, col, panel.shift);
    if (p < 0) return;
    float def[SZ_NPARAM];
    sz_preset_values(0, def);
    panel.proc.param(p)->beginChangeGesture();
    panel.setParam(p, def[p]);
    panel.proc.param(p)->endChangeGesture();
}
void Encoder::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    int p = panel.paramAt(panel.row, col, panel.shift);
    int st = w.deltaY > 0 ? 1 : -1;
    if (p >= 0) panel.proc.param(p)->beginChangeGesture();
    panel.step(p, st);
    if (p >= 0) panel.proc.param(p)->endChangeGesture();
    angle += (float)st * 0.21f; repaint();
}
juce::String Encoder::getTooltip()
{
    int p = panel.paramAt(panel.row, col, panel.shift);
    if (p == -2) return "MOD Select: unit " + juce::String(panel.slot + 1);
    if (p < 0) return {};
    return juce::String(sz_param_info(p)->name) + ": " + szValueText(p, panel.proc.value(p));
}

/* -------------------------------------------------------------------------------------- key --- */
void Key::paint(juce::Graphics &g)
{
    if (!down) return;
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(Colour(0x40000000));
    if (round) g.fillEllipse(b); else g.fillRoundedRectangle(b, std::min(b.getWidth(), b.getHeight()) * 0.5f);
}

/* ---------------------------------------------------------------------------------- display --- */
void Display::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    /* the window: smoked red acrylic, set into the panel */
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r, 2.0f);
    juce::ColourGradient glass(Colour(0xff0a1619), r.getX(), r.getY(), Colour(0xff050b0d), r.getRight(), r.getBottom(), false);
    g.setGradientFill(glass); g.fillRoundedRectangle(r.reduced(2.5f), 1.5f);
    sz_art::sevenSeg(g, r.reduced(13.0f, 12.0f).translated(-3.0f, 0), panel.ledText(), LED_ON);
    /* the reflection over it: the room's light from the top left, faint */
    juce::ColourGradient refl(Colour(0x16ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX() + r.getWidth() * 0.55f, r.getBottom(), false);
    g.setGradientFill(refl); g.fillRoundedRectangle(r.reduced(2.5f), 1.5f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(r.getX() + 3, r.getBottom() + 0.6f, r.getRight() - 3, r.getBottom() + 0.6f, 0.8f);
    g.setColour(Colour(0xff000000)); g.drawRoundedRectangle(r, 2.0f, 1.2f);
}
void Display::mouseDown(const juce::MouseEvent &) { panel.programMenu(); }


/* ---------------------------------------------------------------------------------- palette --- */
static float normOf(int p, float v) { float lo = sz_param_min(p), hi = sz_param_max(p); return hi > lo ? (v - lo) / (hi - lo) : 0.0f; }
static juce::uint32 hashOf(const juce::String &s, int x, int y) { return (juce::uint32)s.hashCode() * 2654435761u ^ (juce::uint32)(x * 73856093 ^ y * 19349663); }

void Fader::paint(juce::Graphics &g)
{
    auto t = track();
    float v = panel.proc.value(prm);
    shown = v;
    float y = t.getBottom() - normOf(prm, v) * t.getHeight();
    float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
    float sc = juce::jlimit(1.0f, 4.0f, std::ceil(phys * 2.0f) / 2.0f);
    auto img = sz_art::cap(hashOf(label, getX(), getY()), sc, (float)getX() + t.getCentreX(), (float)getY() + t.getCentreY());
    g.drawImage(img, Rectangle<float>(t.getCentreX() - sz_art::CAP_CX, y - sz_art::CAP_CY, sz_art::CAP_W, sz_art::CAP_H), juce::RectanglePlacement::stretchToFit);
}
void Fader::mouseDown(const juce::MouseEvent &e)
{
    menu = e.mods.isPopupMenu();
    if (menu) { panel.hostMenu(prm); return; }
    startV = normOf(prm, panel.proc.value(prm));
    panel.proc.param(prm)->beginChangeGesture();
    panel.touched(prm);
}
void Fader::mouseDrag(const juce::MouseEvent &e)
{
    if (menu) return;
    float sens = track().getHeight() * (e.mods.isShiftDown() ? 5.0f : 1.0f);
    float f = juce::jlimit(0.0f, 1.0f, startV - (float)e.getDistanceFromDragStartY() / sens);
    panel.setParam(prm, sz_param_min(prm) + std::round(f * (sz_param_max(prm) - sz_param_min(prm))));
}
void Fader::mouseUp(const juce::MouseEvent &) { if (!menu) panel.proc.param(prm)->endChangeGesture(); menu = false; }
void Fader::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    float def[SZ_NPARAM];
    sz_preset_values(0, def);
    panel.proc.param(prm)->beginChangeGesture(); panel.setParam(prm, def[prm]); panel.proc.param(prm)->endChangeGesture();
}
void Fader::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    panel.proc.param(prm)->beginChangeGesture();
    panel.step(prm, w.deltaY > 0 ? 1 : -1);
    panel.proc.param(prm)->endChangeGesture();
}
juce::String Fader::getTooltip() { return juce::String(sz_param_info(prm)->name) + ": " + szValueText(prm, panel.proc.value(prm)); }

void LedList::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(panel.proc.value(prm));
    shown = (float)sel;
    auto f = Fonts::get().print(17.0f);
    g.setFont(f);
    for (int i = 0; i < (int)names.size(); i++) {
        float y = 8.0f + 17.0f * (float)i;
        sz_art::led(g, { 12.0f, y }, 3.2f, LED_ON, i == sel ? 1.0f : 0.0f);
        g.setColour(i == sel ? PRINT : PRINT.withAlpha(0.6f));
        g.drawFittedText(names[(size_t)i], Rectangle<int>(21, (int)y - 9, getWidth() - 21, 18), juce::Justification::centredLeft, 1, 0.75f);
    }
}
void LedList::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { panel.hostMenu(prm); return; }
    int i = juce::jlimit(0, (int)names.size() - 1, (int)((e.position.y + 0.5f) / 17.0f));
    panel.proc.param(prm)->beginChangeGesture(); panel.setParam(prm, (float)i); panel.proc.param(prm)->endChangeGesture();
    repaint();
}
juce::String LedList::getTooltip() { return juce::String(sz_param_info(prm)->name) + ": " + szValueText(prm, panel.proc.value(prm)); }

void Select::paint(juce::Graphics &g)
{
    float v = panel.proc.value(prm);
    shown = v;
    auto r = getLocalBounds().toFloat();
    g.setColour(Colour(0xff040405)); g.fillRoundedRectangle(r, 2.5f);
    juce::ColourGradient gl(Colour(0xff0a1619), r.getX(), r.getY(), Colour(0xff050b0d), r.getRight(), r.getBottom(), false);
    g.setGradientFill(gl); g.fillRoundedRectangle(r.reduced(2.0f), 2.0f);
    auto f = Fonts::get().print(16.0f);
    g.setFont(f);
    juce::String t = szValueText(prm, v).toUpperCase();
    if (sz_param_info(prm)->kind == PK_CHOICE && (prm == P_PM_SRC || prm == P_F_MODSRC || (prm >= P_MOD1 && prm <= P_MOD_END)))
        t = juce::String((int)std::lround(v)) + "  " + t;   /* (the number as in the table on the front) */
    g.setColour(LED_ON.withAlpha(0.25f)); g.drawFittedText(t, r.reduced(8, 0).toNearestInt().translated(0, 1), juce::Justification::centredLeft, 1, 0.7f);
    g.setColour(LED_ON); g.drawFittedText(t, r.reduced(8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    /* the small arrows: there is a list */
    g.setColour(PRINT.withAlpha(0.5f));
    juce::Path p; float x = r.getRight() - 11, y = r.getCentreY();
    p.addTriangle(x - 3.5f, y - 1.5f, x + 3.5f, y - 1.5f, x, y + 2.5f);
    g.fillPath(p);
    juce::ColourGradient refl(Colour(0x14ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX(), r.getCentreY(), false);
    g.setGradientFill(refl); g.fillRoundedRectangle(r.reduced(2.0f), 2.0f);
}
void Select::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { panel.hostMenu(prm); return; }
    juce::PopupMenu m;
    auto *d = sz_param_info(prm);
    int cur = (int)std::lround(panel.proc.value(prm));
    for (int i = d->min; i <= d->max; i++) {
        juce::String n = szValueText(prm, (float)i);
        if (prm == P_PM_SRC || prm == P_F_MODSRC || (prm >= P_MOD1 && prm <= P_MOD_END)) n = juce::String(i) + "  " + n;
        m.addItem(i + 1 - d->min, n, true, i == cur);
    }
    juce::Component::SafePointer<Select> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, d](int r) {
        if (r <= 0 || !self) return;
        int p = self->prm;
        self->panel.proc.param(p)->beginChangeGesture();
        self->panel.setParam(p, (float)(r - 1 + d->min));
        self->panel.proc.param(p)->endChangeGesture();
        self->repaint();
    });
}
void Select::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0.0f) return;
    panel.proc.param(prm)->beginChangeGesture();
    panel.step(prm, w.deltaY > 0 ? 1 : -1);
    panel.proc.param(prm)->endChangeGesture();
    repaint();
}
juce::String Select::getTooltip() { return juce::String(sz_param_info(prm)->name) + ": " + szValueText(prm, panel.proc.value(prm)); }

/* the palette's layout: three rows of sections, each a band with its name over its controls */
void Panel::buildPalette()
{
    const float PY = (float)RACK_H + 30.0f, ROWSTEP = 250.0f, GAP = 14.0f;
    const Colour C_OSC(0xffeaa02c), C_MIX(0xffd7b45a), C_VCF(0xffd2412f), C_VCA(0xff9aa1a8), C_ENV(0xffc9c3b3),
                 C_LFO(0xff2a8f9c), C_PIT(0xffd8c26a), C_MOD(0xffe08a2a), C_ARP(0xff3f9aa6), C_GLB(0xffa3a7ad);
    float x = 60.0f, top = PY;
    std::vector<juce::String> labels;
    struct Col { int kind; int p, p2; juce::String l, l2; std::vector<juce::String> names; };   /* kind 0 fader, 1 leds, 2 select(s), 3 two led lists */
    auto widthOf = [](const Col &c) { return c.kind == 0 ? 56.0f : c.kind == 2 ? 134.0f : 78.0f; };
    std::vector<std::pair<size_t, size_t>> rowSecs;   /* this row's sections: where their controls start in pal */
    auto spread = [&] {                                 /* the row's sections widened to fill the full width */
        size_t s0 = sections.size() - rowSecs.size();
        float extra = (float)W - 60.0f - sections.back().r.getRight(), total = 0;
        for (size_t i = 0; i < rowSecs.size(); i++) total += sections[s0 + i].r.getWidth();
        float off = 0;
        for (size_t i = 0; i < rowSecs.size(); i++) {
            auto &r = sections[s0 + i].r;
            float add = extra * r.getWidth() / total, x0 = r.getX(), w0 = r.getWidth();
            size_t end = i + 1 < rowSecs.size() ? rowSecs[i + 1].second : pal.size();
            for (size_t k = rowSecs[i].second; k < end; k++) {
                float local = (float)pal[k]->getX() - x0;   /* (each column moved by its share: the section's controls spread out) */
                pal[k]->setTopLeftPosition((int)std::lround(x0 + off + local * (w0 + add) / w0), pal[k]->getY());
            }
            r = Rectangle<float>(x0 + off, r.getY(), w0 + add, r.getHeight());
            off += add;
        }
        rowSecs.clear();
    };
    auto section = [&](const juce::String &title, Colour col, std::vector<Col> cols) {
        rowSecs.push_back({ sections.size(), pal.size() });
        float w = 12.0f;
        for (auto &c : cols) w += widthOf(c);
        sections.push_back({ title, { x, top, w, 18.0f }, col });
        float cx = x + 6.0f, cy = top + 30.0f;
        for (auto &c : cols) {
            float cw = widthOf(c);
            if (c.kind == 0) {
                auto f = std::make_unique<Fader>(*this, c.p, c.l);
                f->setBounds((int)cx, (int)cy, (int)cw, 186);
                addAndMakeVisible(*f); pal.push_back(std::move(f));
            } else if (c.kind == 1 || c.kind == 3) {
                auto l = std::make_unique<LedList>(*this, c.p, c.l, c.names);
                l->setBounds((int)cx + 2, (int)cy + 26, (int)cw - 4, (int)(17 * c.names.size()) + 4);
                addAndMakeVisible(*l); pal.push_back(std::move(l));
                if (c.kind == 3) {
                    auto l2 = std::make_unique<LedList>(*this, c.p2, c.l2, std::vector<juce::String>{ "OFF", "ON" });
                    l2->setBounds((int)cx + 2, (int)cy + 26 + 92, (int)cw - 4, 38);
                    addAndMakeVisible(*l2); pal.push_back(std::move(l2));
                }
            } else {
                auto s1 = std::make_unique<Select>(*this, c.p, c.l);
                s1->setBounds((int)cx + 4, (int)cy + 30, (int)cw - 10, 28);
                addAndMakeVisible(*s1); pal.push_back(std::move(s1));
                if (c.p2 >= 0) {
                    auto s2 = std::make_unique<Select>(*this, c.p2, c.l2);
                    s2->setBounds((int)cx + 4, (int)cy + 100, (int)cw - 10, 28);
                    addAndMakeVisible(*s2); pal.push_back(std::move(s2));
                }
            }
            cx += cw;
        }
        x += w + GAP;
    };
    auto F = [](int p, const char *l) { return Col{ 0, p, -1, l, {}, {} }; };
    auto L = [](int p, const char *l, std::vector<juce::String> n) { return Col{ 1, p, -1, l, {}, std::move(n) }; };
    auto S = [](int p, const char *l, int p2 = -1, const char *l2 = "") { return Col{ 2, p, p2, l, l2, {} }; };
    const std::vector<juce::String> SH3 = { "PULSE", "SAW", "TRI" };

    /* row 1: the sound's path */
    section("OSC 1", C_OSC, { L(P_O1_SHAPE, "SHAPE", SH3), F(P_O1_SEMI, "SEMI"), F(P_O1_TUNE, "TUNE"), F(P_O1_PW, "PW") });
    section("OSC 2", C_OSC, { L(P_O2_SHAPE, "SHAPE", { "PULSE", "SAW", "TRI", "XMOD" }), F(P_O2_SEMI, "SEMI"), F(P_O2_TUNE, "TUNE"),
                              F(P_O2_PW, "PW"), Col{ 3, P_O2_SYNC, P_O2_KEY, "SYNC", "KEYTRACK", { "OFF", "ON" } } });
    section("OSC 3", C_OSC, { L(P_O3_SHAPE, "SHAPE", SH3), F(P_O3_SEMI, "SEMI"), F(P_O3_TUNE, "TUNE") });
    section("MIX", C_MIX, { F(P_MX_O1, "OSC 1"), F(P_MX_O2, "OSC 2"), F(P_MX_O3, "OSC 3"), F(P_MX_NOISE, "NOISE") });
    section("VCF", C_VCF, { F(P_CUTOFF, "CUTOFF"), F(P_RES, "RESO"), F(P_F_KEY, "KEYTRK"), F(P_F_ENV, "ENV 1"), F(P_F_VEL, "VELO"),
                            F(P_F_MOD, "MOD"), S(P_F_MODSRC, "MOD SOURCE") });
    section("VCA", C_VCA, { F(P_VOLUME, "VOLUME"), F(P_A_VEL, "VELO"), F(P_PAN, "PAN") });
    spread();
    /* row 2: the modulators */
    x = 60.0f; top = PY + ROWSTEP;
    const std::vector<juce::String> TRIG = { "SINGLE 1", "SINGLE 2", "RETRIG 1", "RETRIG 2" };
    section("ENV 1  FILTER", C_ENV, { F(P_E1_A, "ATTACK"), F(P_E1_D, "DECAY"), F(P_E1_S, "SUSTAIN"), F(P_E1_R, "RELEASE"), F(P_E1_KEY, "KEYTRK"), L(P_E1_TRIG, "TRIGGER", TRIG) });
    section("ENV 2  AMP", C_ENV, { F(P_E2_A, "ATTACK"), F(P_E2_D, "DECAY"), F(P_E2_S, "SUSTAIN"), F(P_E2_R, "RELEASE"), F(P_E2_KEY, "KEYTRK"), L(P_E2_TRIG, "TRIGGER", TRIG) });
    section("LFO 1", C_LFO, { F(P_L1_SPEED, "SPEED"), L(P_L1_SHAPE, "SHAPE", { "SINE", "TRI", "SAW", "PULSE", "S + H", "TRI CLK", "SAW CLK", "PLS CLK" }) });
    section("LFO 2", C_LFO, { F(P_L2_SPEED, "SPEED"), F(P_L2_DELAY, "DELAY") });
    section("PITCH", C_PIT, { F(P_PM_AMT, "PITCH MOD"), S(P_PM_SRC, "SOURCE"), F(P_PORTA, "PORTA"), L(P_PORTA_MODE, "MODE", { "NORMAL", "FINGER" }), F(P_BEND, "BEND") });
    spread();
    /* row 3: the matrix, the arpeggiator, the global settings */
    x = 60.0f; top = PY + 2 * ROWSTEP;
    for (int u = 0; u < SZ_UNITS; u++)
        section("MOD " + juce::String(u + 1), C_MOD, { F(MUP(u, MU_AMT), "AMOUNT"), S(MUP(u, MU_SRC), "SOURCE", MUP(u, MU_DEST), "DESTINATION") });
    section("ARP", C_ARP, { L(P_AR_ACTIVE, "ACTIVE", { "OFF", "ON", "HOLD" }), F(P_AR_RANGE, "RANGE"), F(P_AR_TEMPO, "TEMPO"), S(P_AR_CLOCK, "CLOCK", P_AR_MODE, "MODE") });
    section("GLB", C_GLB, { F(P_MASTER, "MASTER"), F(P_CTRLX, "CTRL X"), L(P_VOICES, "VOICES", { "MONO", "PARA" }), L(P_QUALITY, "QUALITY", { "ECO 1X", "HIGH 2X", "ULTRA 4X", "MAX 8X", "RENDER" }) });
    spread();
}

/* ------------------------------------------------------------------------------------ panel --- */
Panel::Panel(SzProcessor &p) : proc(p)
{
    setSize(W, H);
    /* PHONE: the phone remote's QR code, on the rack right of the encoders */
    phone = proc.remote.makeButton(juce::Colour(0xffe0e0dc), juce::Colour(0xff26272a));
    phone->setBounds(1806, 286, 110, 30);
    addAndMakeVisible(*phone);
    for (int c = 0; c < 6; c++) {
        enc[c] = std::make_unique<Encoder>(*this, c);
        addAndMakeVisible(*enc[c]);
        enc[c]->setBounds((int)(colLeft(c) + 58.0f - ENC_D * 0.5f - 6.0f), (int)(ENC_Y - ENC_D * 0.5f - 6.0f), (int)ENC_D + 12, (int)ENC_D + 12);
        enc[c]->angle = (float)((c * 2654435761u) % 628u) / 100.0f;   /* (each left where it was turned last) */
    }
    for (auto *k : { &store, &compare, &mode, &shiftKey }) addAndMakeVisible(*k);
    store.setBounds(386, 238, 62, 62);
    compare.setBounds(468, 238, 62, 62);
    mode.round = false;
    mode.setBounds(876, 70, 58, 122);
    shiftKey.setBounds(876, 267, 58, 58);
    store.onPress = [this] {
        if (shift) { shift = false; storeDialog(); return; }
        int n = proc.numSounds();
        proc.loadSound((proc.currentSound() + n - 1) % n);
        lastTouched = -1; repaint();
    };
    compare.onPress = [this] { proc.loadSound((proc.currentSound() + 1) % proc.numSounds()); lastTouched = -1; repaint(); };
    mode.onPress = [this] { row = shift ? (row + 5) % 6 : (row + 1) % 6; repaint(); };
    shiftKey.onPress = [this] { shift = !shift; repaint(); };
    addAndMakeVisible(display);
    display.setBounds(381, 92, 160, 72);
    display.setTooltip("Click: the programs");
    tag = juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    layout();
    buildPalette();
    shownProgram = proc.currentSound();
    startTimerHz(30);
}
Panel::~Panel() = default;

int Panel::paramAt(int r, int c, bool alt) const
{
    static const int T[6][6][2] = {
        { { P_O1_SEMI, P_O1_TUNE }, { P_O1_SHAPE, P_O1_PW }, { P_O2_SEMI, P_O2_TUNE }, { P_O2_SHAPE, P_O2_PW }, { P_O3_SEMI, P_O3_TUNE }, { P_O3_SHAPE, -1 } },
        { { P_L1_SPEED, P_L1_SHAPE }, { P_L2_SPEED, P_L2_DELAY }, { P_O2_SYNC, P_O2_KEY }, { P_MX_O1, -1 }, { P_MX_O2, -1 }, { P_MX_O3, P_MX_NOISE } },
        { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { P_PM_AMT, P_PM_SRC }, { P_PORTA, P_PORTA_MODE }, { -2, -2 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
        { { P_AR_ACTIVE, P_AR_RANGE }, { P_AR_TEMPO, P_AR_CLOCK }, { P_AR_MODE, -1 }, { P_BEND, -1 }, { P_MASTER, P_CTRLX }, { P_VOICES, P_QUALITY } },
        { { P_CUTOFF, P_F_KEY }, { P_F_ENV, P_F_VEL }, { P_F_MOD, P_F_MODSRC }, { P_RES, -1 }, { P_VOLUME, P_A_VEL }, { P_PAN, -1 } },
    };
    if (r < 0 || r > 5 || c < 0 || c > 5) return -1;
    if (r == 2) return P_E(alt ? 1 : 0, c);                    /* ENV1/2: Shift is ENV 2 */
    if (r == 3 && c >= 3) return MUP(slot, c - 3);             /* MOD: the unit Select points at */
    int p = T[r][c][alt ? 1 : 0];
    return p == -1 ? T[r][c][0] : p;                          /* (no orange parameter: Shift changes nothing) */
}

void Panel::setParam(int p, float v)
{
    if (p < 0) return;
    auto *rp = proc.param(p);
    rp->setValueNotifyingHost(rp->convertTo0to1(juce::jlimit(sz_param_min(p), sz_param_max(p), v)));
    edited = true;
    touched(p);
}
void Panel::step(int p, int steps)
{
    if (p == -2) { slot = juce::jlimit(0, SZ_UNITS - 1, slot + steps); touched(-2); repaint(); return; }
    if (p < 0) return;
    setParam(p, proc.value(p) + (float)steps);
}
void Panel::touched(int p) { lastTouched = p; touchedAt = now(); display.repaint(); }

juce::String Panel::ledText() const
{
    if (lastTouched != -1 && now() - touchedAt < 2500) {
        if (lastTouched == -2) return juce::String(slot + 1);
        char t[16];
        sz_value_led(lastTouched, proc.value(lastTouched), t, (int)sizeof t);
        return t;
    }
    int n = proc.currentSound() + 1;                    /* the program: P.07, E.07 once edited */
    return juce::String(edited ? "E." : "P.") + (n < 100 ? juce::String(n).paddedLeft('0', 2) : juce::String(n % 100).paddedLeft('0', 2));
}

void Panel::hostMenu(int p)
{
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto *host = ed->getHostContext())
            if (auto m = host->getContextMenuForParameter(proc.param(p)))
                m->showNativeMenu(ed->getMouseXYRelative());
}

void Panel::storeDialog()
{
    auto *w = new juce::AlertWindow("STORE", "A name for this sound:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", proc.soundName(proc.currentSound()));
    w->addButton("STORE", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int r) {
        if (r == 1) {
            if (proc.savePreset(w->getTextEditorContents("name")) < 0)
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "STORE", "Could not save it.");
            else edited = false;
        }
        lastTouched = -1;
    }), true);
}

void Panel::programMenu(juce::Component *target)
{
    juce::PopupMenu m;
    juce::String cat;
    juce::PopupMenu sub;
    auto flush = [&] { if (sub.getNumItems() > 0) m.addSubMenu(cat, sub); sub = juce::PopupMenu(); };
    int inGroup = 0;
    for (int i = 0; i < proc.numSounds(); i++) {
        juce::String c = proc.soundGroup(i);
        if (c != cat) {
            flush(); cat = c; inGroup = 0;
            if (i == SZ_NPRESETS) m.addSectionHeader("YOUR SOUNDS AND BANKS");   /* (after the factory ones) */
        }
        inGroup++;
        int shownNo = i < SZ_NPRESETS ? i + 1 : inGroup;   /* (a bank counts from 01, as on the hardware) */
        sub.addItem(i + 1, juce::String(shownNo).paddedLeft('0', 2) + "  " + proc.soundName(i), true, i == proc.currentSound());
    }
    flush();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target ? target : (juce::Component *)&display), [this](int r) {
        if (r > 0) { proc.loadSound(r - 1); lastTouched = -1; repaint(); }
    });
}

/* where the printed parameters sit (for the clicks and the drags) */
void Panel::layout()
{
    hits.clear();
    auto f = Fonts::get().print(CELL_PRINT);
    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 6; c++) {
            auto &cell = CELLS[r][c];
            float x = colLeft(c) + 7.0f, y = rowY(r) - ROWH * 0.5f;
            float wm = textW(f, cell.main);
            Hit h{ { x - 4, y, wm + 8, ROWH }, {}, r, c };
            if (cell.alt) h.alt = { x + wm + 2, y, textW(f, juce::String(" / ") + cell.alt) + 6, ROWH };
            hits.push_back(h);
        }
}
const Hit *Panel::hitAt(juce::Point<float> p, bool &alt) const
{
    for (auto &h : hits) {
        if (h.main.contains(p)) { alt = false; return &h; }
        if (!h.alt.isEmpty() && h.alt.contains(p)) { alt = true; return &h; }
    }
    return nullptr;
}

void Panel::mouseDown(const juce::MouseEvent &e)
{
    auto p = e.position;
    dragParam = -1;
    /* an LED, or anywhere along a row: that row */
    for (int r = 0; r < 6; r++)
        if (std::abs(p.y - rowY(r)) < ROWH * 0.6f && p.x > LEDX - 14.0f && p.x < MRIGHT + 4.0f) {
            bool alt = false;
            const Hit *h = hitAt(p, alt);
            row = r;
            if (h) {
                shift = alt;
                int prm = paramAt(r, h->col, alt);
                if (e.mods.isPopupMenu()) { if (prm >= 0) hostMenu(prm); repaint(); return; }
                dragParam = prm; dragAcc = 0; dragLast = p.y;
                if (prm >= 0) { proc.param(prm)->beginChangeGesture(); touched(prm); }
                else if (prm == -2) touched(-2);
            }
            repaint();
            return;
        }
}
void Panel::mouseDrag(const juce::MouseEvent &e)
{
    if (dragParam == -1) return;
    float dy = dragLast - e.position.y;
    dragLast = e.position.y;
    float per = dragParam >= 0 && sz_param_info(dragParam)->kind == PK_CHOICE ? 12.0f : (e.mods.isShiftDown() ? 9.0f : 2.5f);
    if (dragParam == -2) per = 14.0f;
    dragAcc += dy / per;
    int st = (int)dragAcc;
    if (st != 0) { dragAcc -= (float)st; step(dragParam, st); }
}
void Panel::mouseUp(const juce::MouseEvent &)
{
    if (dragParam >= 0) proc.param(dragParam)->endChangeGesture();
    dragParam = -1;
}
void Panel::mouseDoubleClick(const juce::MouseEvent &e)
{
    bool alt = false;
    if (const Hit *h = hitAt(e.position, alt)) {
        int p = paramAt(h->row, h->col, alt);
        if (p < 0) return;
        float def[SZ_NPARAM];
        sz_preset_values(0, def);
        proc.param(p)->beginChangeGesture(); setParam(p, def[p]); proc.param(p)->endChangeGesture();
    }
}
juce::String Panel::getTooltip()
{
    auto p = getMouseXYRelative().toFloat();
    bool alt = false;
    if (const Hit *h = hitAt(p, alt)) {
        int prm = paramAt(h->row, h->col, alt);
        if (prm == -2) return "MOD Select: unit " + juce::String(slot + 1);
        if (prm >= 0) return juce::String(sz_param_info(prm)->name) + ": " + szValueText(prm, proc.value(prm)) + "   (drag to change)";
    }
    return {};
}

juce::Component *Panel::paletteControl(int param) const
{
    for (auto &c : pal) {
        if (auto *f = dynamic_cast<Fader *>(c.get())) { if (f->prm == param) return f; }
        else if (auto *l = dynamic_cast<LedList *>(c.get())) { if (l->prm == param) return l; }
        else if (auto *se = dynamic_cast<Select *>(c.get())) { if (se->prm == param) return se; }
    }
    return nullptr;
}

void Panel::turn(int col, int steps)
{
    int p = paramAt(row, col, shift);
    step(p, steps);
    enc[col]->angle += (float)steps * 0.21f;
}

void Panel::timerCallback()
{
    if (int p = watch.poll(proc); p >= 0 && p < SZ_NPARAM) touched(p);
    blink++;
    if (proc.currentSound() != shownProgram) { shownProgram = proc.currentSound(); edited = false; }
    if (proc.soundArrived.load() != lastArrived) { lastArrived = proc.soundArrived.load(); edited = true; lastTouched = -1; }
    int m = proc.midiSeen.load();
    if (m != lastMidi) { lastMidi = m; midiAt = now(); }
    for (auto &c : pal) {
        if (auto *f = dynamic_cast<Fader *>(c.get())) { if (proc.value(f->prm) != f->shown) f->repaint(); }
        else if (auto *l = dynamic_cast<LedList *>(c.get())) { if (proc.value(l->prm) != l->shown) l->repaint(); }
        else if (auto *se = dynamic_cast<Select *>(c.get())) { if (proc.value(se->prm) != se->shown) se->repaint(); }
    }
    display.repaint();
    repaint(juce::Rectangle<int>((int)LEDX - 10, 0, 20, RACK_H));   /* the LEDs (Shift: the row's flashes) */
    repaint(juce::Rectangle<int>(330, 118, 22, 22));           /* the MIDI LED */
}

/* ------------------------------------------------------------------------------------ paint --- */
static void ledDome(juce::Graphics &g, float cx, float cy, float r, bool on)
{
    g.setColour(Colour(0xff0c0c0d)); g.fillEllipse(cx - r - 1.6f, cy - r - 1.6f, 2 * r + 3.2f, 2 * r + 3.2f);
    juce::ColourGradient bez(Colour(0xff9da1a5), cx - r, cy - r, Colour(0xff3a3c40), cx + r, cy + r, false);
    g.setGradientFill(bez); g.fillEllipse(cx - r - 0.9f, cy - r - 0.9f, 2 * r + 1.8f, 2 * r + 1.8f);
    if (on) {
        for (int i = 4; i >= 1; i--) { g.setColour(LED_ON.withAlpha(0.08f)); g.fillEllipse(cx - r - (float)i * 1.6f, cy - r - (float)i * 1.6f, 2 * r + (float)i * 3.2f, 2 * r + (float)i * 3.2f); }
        juce::ColourGradient lg(Colour(0xffc8f6ff), cx - r * 0.3f, cy - r * 0.35f, LED_ON.darker(0.2f), cx + r, cy + r, true);
        g.setGradientFill(lg);
    } else {
        juce::ColourGradient lg(Colour(0xff7b6a68), cx - r * 0.3f, cy - r * 0.35f, Colour(0xff2a2324), cx + r, cy + r, true);
        g.setGradientFill(lg);
    }
    g.fillEllipse(cx - r, cy - r, 2 * r, 2 * r);
    g.setColour(Colour(0x99ffffff)); g.fillEllipse(cx - r * 0.45f, cy - r * 0.55f, r * 0.55f, r * 0.4f);
}

static void paintPalette(juce::Graphics &g, const std::vector<Section> &sections, const std::vector<std::unique_ptr<juce::Component>> &pal,
                         const juce::Image &coat, const juce::Image &grime, int W, int top, int H);

void Panel::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    if (!front.isValid()) {
        front = sz_art::front(W, RACK_H);
        grimeImg = sz_art::grime(W, RACK_H, 2.0f, 0x51C7u);
        palCoat = sz_art::front(W, H - RACK_H);
        palGrime = sz_art::grime(W, H - RACK_H, 2.0f, 0x9A11u);
    }
    g.drawImage(front, Rectangle<float>(0, 0, (float)W, (float)RACK_H), juce::RectanglePlacement::stretchToFit);
    /* the dust, smudges and scratches: on the coat, under everything mounted on it */
    g.drawImage(grimeImg, Rectangle<float>(0, 0, (float)W, (float)RACK_H), juce::RectanglePlacement::stretchToFit);

    /* the rack ears' slots, the coat rubbed round them by the screws' washers */
    for (float x : { 28.0f, (float)W - 28.0f })
        for (float y : { 24.0f, (float)RACK_H - 24.0f }) {
            juce::Random rr((juce::int64)(x * 7 + y));
            for (int i = 0; i < 9; i++) {
                float a = rr.nextFloat() * 2 * PI, len = 0.6f + rr.nextFloat() * 1.6f, rad = 11.5f + rr.nextFloat() * 3.0f;
                juce::Path arc; arc.addCentredArc(x, y, rad, rad * 0.85f, 0, a, a + len, true);
                g.setColour(Colour(0xffa9adb2).withAlpha(0.10f + 0.18f * rr.nextFloat()));
                g.strokePath(arc, juce::PathStrokeType(0.5f + rr.nextFloat() * 0.9f));
            }
            Rectangle<float> slot(x - 11.0f, y - 7.5f, 22.0f, 15.0f);
            g.setColour(Colour(0x50ffffff)); g.fillRoundedRectangle(slot.translated(0, 1.0f), 7.5f);
            g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(slot, 7.5f);
            juce::ColourGradient in(Colour(0xff000000), slot.getX(), slot.getY(), Colour(0xff26272a), slot.getX(), slot.getBottom(), false);
            g.setGradientFill(in); g.fillRoundedRectangle(slot.reduced(1.2f), 6.3f);
        }

    const Colour OR = orange();
    /* ---- the oval: the modulation table round the display ---- */
    {
        /* the band along the top: MOD SOURCES, DESTINATIONS */
        auto band = [&](float x0, float x1) {
            juce::Path p;
            const int N = 48;
            for (int i = 0; i <= N; i++) {
                float x = x0 + (x1 - x0) * (float)i / (float)N, u = (x - OCX) / ORX;
                float y = OCY - ORY * std::sqrt(std::max(0.0f, 1 - u * u));
                if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
            }
            for (int i = N; i >= 0; i--) {
                float x = x0 + (x1 - x0) * (float)i / (float)N, u = (x - OCX) / (ORX - 4.0f);
                float y = OCY + 6.0f - (ORY - 22.0f) * std::sqrt(std::max(0.0f, 1 - u * u));
                p.lineTo(x, y);
            }
            p.closeSubPath();
            g.setColour(OR); g.fillPath(p);
        };
        band(OCX - ORX * 0.86f, OCX + ORX * 0.86f);   /* (one band over the top, the inner oval drawn across it) */
        /* the two names along the band */
        auto arcText = [&](const juce::String &s, float xc) {
            auto f = F.tag(13.0f);
            float w = textW(f, s), x = xc - w * 0.5f;
            for (int i = 0; i < s.length(); i++) {
                juce::String ch = s.substring(i, i + 1);
                float cw = textW(f, ch), mx = x + cw * 0.5f, u = (mx - OCX) / ORX;
                float y = OCY - ORY * std::sqrt(std::max(0.0f, 1 - u * u)) + 12.5f;
                float slope = ORY / ORX * u / std::sqrt(std::max(0.05f, 1 - u * u));   /* dy/dx along the oval */
                juce::Graphics::ScopedSaveState ss(g);
                g.addTransform(juce::AffineTransform::rotation(std::atan(slope) * 0.9f, mx, y));
                g.setFont(f); g.setColour(DARK);
                g.drawText(ch, Rectangle<float>(mx - cw, y - 8, cw * 2, 16), juce::Justification::centred);
                x += cw;
            }
        };
        arcText("MOD SOURCES", OCX - 214.0f);
        arcText("DESTINATIONS", OCX + 214.0f);
        g.setColour(OR);
        g.drawEllipse(OCX - ORX, OCY - ORY, 2 * ORX, 2 * ORY, 2.2f);
        g.drawEllipse(OCX - IRX, OCY - IRY, 2 * IRX, 2 * IRY, 2.0f);
        /* the tables */
        auto f = F.print(10.8f);
        g.setFont(f); g.setColour(PRINT);
        for (int i = 0; i < 16; i++) {
            float x = i < 7 ? 166.0f : 238.0f, y = 92.0f + 11.2f * (float)(i < 7 ? i : i - 7);
            g.drawText(juce::String::fromUTF8(SOURCES[i]), Rectangle<float>(x, y - 0.5f, 110, 12), juce::Justification::left);
        }
        for (int i = 0; i < 16; i++) {
            float x = i < 9 ? 622.0f : 690.0f, y = 92.0f + 11.2f * (float)(i < 9 ? i : i - 9);
            g.drawText(DESTS[i], Rectangle<float>(x, y - 0.5f, 110, 12), juce::Justification::left);
        }
        /* the MIDI LED */
        bool midi = now() - midiAt < 90;
        ledDome(g, 341.0f, 128.0f, 3.2f, midi);
        g.setFont(F.print(9.5f)); g.setColour(PRINT);
        g.drawText("MIDI", Rectangle<float>(321, 136, 40, 12), juce::Justification::centred);
    }

    /* ---- the logo: a pulse in orange, the name across it ---- */
    {
        juce::Path pl;
        pl.startNewSubPath(118, 300); pl.lineTo(150, 300); pl.lineTo(156, 300);
        pl.lineTo(160, 236); pl.lineTo(166, 300); pl.lineTo(176, 300);
        pl.lineTo(176, 282); pl.lineTo(196, 282); pl.lineTo(196, 300); pl.lineTo(262, 300);
        g.setColour(OR); g.strokePath(pl, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        auto lf = juce::Font(juce::FontOptions(F.bold).withHeight(34.0f)).withHorizontalScale(0.92f).italicised();
        g.setFont(lf); g.setColour(Colour(0x66000000));
        g.drawText("Schultz", Rectangle<float>(171, 262, 150, 36), juce::Justification::left);
        g.setColour(PRINT);
        g.drawText("Schultz", Rectangle<float>(170, 260, 150, 36), juce::Justification::left);
        g.setFont(F.print(9.6f).withExtraKerningFactor(0.55f));
        g.drawText("SYNTHESIZER", Rectangle<float>(126, 306, 160, 12), juce::Justification::left);
    }

    /* ---- the keys and their print ---- */
    {
        auto key = [&](Rectangle<int> b, Colour c, juce::uint32 v) {
            auto img = sz_art::rubberKey((float)b.getWidth() - 4.0f, (float)b.getHeight() - 4.0f, c, v);
            g.drawImage(img, b.toFloat().expanded(10.0f - 2.0f), juce::RectanglePlacement::stretchToFit);
        };
        key(store.getBounds(), Colour(0xff55585c), 11u);
        key(compare.getBounds(), Colour(0xff57595d), 12u);
        key(mode.getBounds(), Colour(0xff595c60), 13u);
        key(shiftKey.getBounds(), Colour(0xff1f7f8c), 14u);
        auto pr = F.print(11.0f);
        auto tri = [&](float cx, float cy, bool down) {
            juce::Path p;
            if (down) { p.startNewSubPath(cx - 5, cy - 3.5f); p.lineTo(cx + 5, cy - 3.5f); p.lineTo(cx, cy + 4); }
            else { p.startNewSubPath(cx - 5, cy + 3.5f); p.lineTo(cx + 5, cy + 3.5f); p.lineTo(cx, cy - 4); }
            p.closeSubPath();
            g.setColour(PRINT); g.fillPath(p);
        };
        tri(417, 312, true); tri(499, 312, false);
        g.setFont(pr); g.setColour(OR);
        g.drawText("Store", Rectangle<float>(387, 322, 60, 14), juce::Justification::centred);
        g.drawText("Compare", Rectangle<float>(464, 322, 70, 14), juce::Justification::centred);
        g.setColour(PRINT); g.drawText("Mode", Rectangle<float>(875, 202, 60, 14), juce::Justification::centred);
        g.setColour(OR); g.drawText("Dump", Rectangle<float>(875, 215, 60, 14), juce::Justification::centred);
        g.drawText("Shift", Rectangle<float>(875, 333, 60, 14), juce::Justification::centred);
    }
    /* the maker's tag, where a hardware maker prints its name */
    if (tag.isValid()) {
        float th = 17.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
        g.setOpacity(0.9f);
        g.drawImage(tag, Rectangle<float>(718.0f - tw * 0.5f, 320.0f, tw, th), juce::RectanglePlacement::centred);
        g.setOpacity(1.0f);
    }

    /* ---- the matrix: the rows' LEDs, the boxes, the print ---- */
    for (int r = 0; r < 6; r++) {
        bool on = r == row && !(shift && (now() / 200) % 2);
        ledDome(g, LEDX, rowY(r), 3.6f, on);
    }
    auto boxTop = [](int r) { return rowY(r) - ROWH * 0.5f; };
    for (auto &gr : GROUPS) {
        float x1 = colLeft(gr.c0), x2 = gr.c1 == 5 ? MRIGHT : colLeft(gr.c1 + 1) - 8.0f;
        Rectangle<float> b(x1, boxTop(gr.r), x2 - x1, ROWH);
        Colour line = gr.orange ? OR : PRINT;
        /* the tag at the box's end: filled, the name in dark italics */
        auto tf = F.tag(14.0f);
        juce::String t = gr.tag;
        bool env = t == "ENV1/2";
        float tw = textW(tf, env ? juce::String("ENV1/2") : t) + 12.0f;
        Rectangle<float> tg(b.getRight() - tw, b.getY(), tw, ROWH);
        g.setColour(line); g.fillRect(tg);
        g.setFont(tf);
        if (env) {
            float w1 = textW(tf, "ENV1");
            g.setColour(DARK); g.drawText("ENV1", Rectangle<float>(tg.getX() + 6, tg.getY(), w1 + 2, ROWH), juce::Justification::centredLeft);
            g.setColour(Colour(0xffd9711b)); g.drawText("/2", Rectangle<float>(tg.getX() + 6 + w1, tg.getY(), 20, ROWH), juce::Justification::centredLeft);
        } else {
            g.setColour(DARK); g.drawText(t, tg, juce::Justification::centred);
        }
        g.setColour(line); g.drawRect(b, 1.2f);
    }
    {   /* OSC2's frame reaches down round Sync / Keytrack (its sync and its keytrack) */
        float x1 = colLeft(2), x2 = colLeft(3) - 8.0f, y0 = boxTop(0) + ROWH, y1 = boxTop(1) + ROWH;
        g.setColour(PRINT);
        g.drawLine(x1, y0, x1, y1, 1.2f); g.drawLine(x1, y1, x2, y1, 1.2f); g.drawLine(x2, y1, x2, y0, 1.2f);
    }
    {
        auto f = F.print(CELL_PRINT);
        g.setFont(f);
        for (auto &h : hits) {
            auto &cell = CELLS[h.row][h.col];
            float x = colLeft(h.col) + 7.0f, y = rowY(h.row) - ROWH * 0.5f;
            g.setColour(PRINT);
            g.drawText(cell.main, Rectangle<float>(x, y, 200, ROWH), juce::Justification::centredLeft);
            if (cell.alt) {
                float wm = textW(f, cell.main);
                g.drawText(" /", Rectangle<float>(x + wm, y, 20, ROWH), juce::Justification::centredLeft);
                g.setColour(OR);
                g.drawText(juce::String(" ") + cell.alt, Rectangle<float>(x + wm + textW(f, " /"), y, 200, ROWH), juce::Justification::centredLeft);
            }
        }
        /* the print wears at the top row's edge where the hands reach for the encoders (a few lines a little faded) */
        juce::Random rr(77);
        for (int i = 0; i < 14; i++) {
            float x = COL0 + rr.nextFloat() * (MRIGHT - COL0), y = rowY(5) + ROWH * 0.5f;
            g.setColour(Colour(0xff35373c).withAlpha(0.5f + 0.4f * rr.nextFloat()));
            g.fillRect(x, y - 0.8f, 1.5f + rr.nextFloat() * 5.0f, 1.6f);
        }
    }

    /* ---- the encoders' bodies, and the - + under each ---- */
    for (int c = 0; c < 6; c++) {
        float cx = colLeft(c) + 58.0f;
        auto img = sz_art::encoder(ENC_D, c == 0, (juce::uint32)(c * 7919 + 3));
        float size = ENC_D + 24.0f;
        g.setOpacity(1.0f);   /* (an image takes the last colour's alpha: the part must not be see-through) */
        g.drawImage(img, Rectangle<float>(cx - size * 0.5f, ENC_Y - size * 0.5f + 1.0f, size, size), juce::RectanglePlacement::stretchToFit);
        for (int s = 0; s < 2; s++) {
            float x = cx + (s ? 22.0f : -22.0f), y = ENC_Y + ENC_D * 0.5f + 12.0f;
            g.setColour(PRINT); g.fillEllipse(x - 5, y - 5, 10, 10);
            g.setColour(DARK);
            g.fillRect(x - 3.2f, y - 0.8f, 6.4f, 1.6f);
            if (s) g.fillRect(x - 0.8f, y - 3.2f, 1.6f, 6.4f);
        }
    }
    paintPalette(g, sections, pal, palCoat, palGrime, W, RACK_H, H);
}


/* the palette: its coat, the bands, the slots and scales, the names */
static void paintPalette(juce::Graphics &g, const std::vector<Section> &sections, const std::vector<std::unique_ptr<juce::Component>> &pal,
                         const juce::Image &coat, const juce::Image &grime, int W, int top, int H)
{
    auto &F = Fonts::get();
    Rectangle<float> area(0, (float)top, (float)W, (float)(H - top));
    g.drawImage(coat, area, juce::RectanglePlacement::stretchToFit);
    g.drawImage(grime, area, juce::RectanglePlacement::stretchToFit);
    /* the seam between the rack and the palette */
    g.setColour(Colour(0xff050506)); g.fillRect(0.0f, (float)top, (float)W, 3.0f);
    g.setColour(Colour(0x22ffffff)); g.drawLine(0, (float)top + 3.5f, (float)W, (float)top + 3.5f, 1.0f);
    juce::uint32 sd = 5;
    for (auto &s : sections) {
        sz_art::stripe(g, s.r, s.c, sd++);
        g.setFont(F.tag(15.5f));
        g.setColour(Colour(0xff17181a).withAlpha(0.9f));
        g.drawText(s.title, s.r.reduced(8, 0), juce::Justification::centredLeft);
        g.setColour(s.c.withAlpha(0.35f));
        g.drawLine(s.r.getX(), s.r.getBottom(), s.r.getX(), s.r.getBottom() + 214.0f, 1.0f);
    }
    auto lf = F.print(19.0f);   /* (the palette's names: readable on a 1080p screen, the window at ~78 %) */
    for (auto &c : pal) {
        auto b = c->getBounds().toFloat();
        if (auto *f = dynamic_cast<Fader *>(c.get())) {
            auto t = f->track().translated(b.getX(), b.getY());
            sz_art::sliderSlot(g, t.expanded(1.0f, 4.0f));
            for (int i = 0; i <= 10; i++) {
                float y = t.getBottom() - t.getHeight() * (float)i / 10.0f;
                bool major = i == 0 || i == 10 || i == 5;
                g.setColour(PRINT.withAlpha(major ? 0.75f : 0.4f));
                float l = major ? 9.0f : 6.0f;
                g.drawLine(t.getX() - 5.0f - l, y, t.getX() - 5.0f, y, major ? 1.0f : 0.7f);
            }
            if (sz_param_min(f->prm) < 0) { g.setColour(PRINT.withAlpha(0.8f)); g.drawLine(t.getRight() + 5.0f, t.getCentreY(), t.getRight() + 12.0f, t.getCentreY(), 1.0f); }
            g.setFont(lf); g.setColour(PRINT);
            g.drawFittedText(f->label, Rectangle<int>((int)b.getX() - 6, (int)b.getY() - 8, (int)b.getWidth() + 12, 22), juce::Justification::centred, 1, 0.65f);
        } else if (auto *l = dynamic_cast<LedList *>(c.get())) {
            g.setFont(lf); g.setColour(PRINT);
            g.drawFittedText(l->label, Rectangle<int>((int)b.getX(), (int)b.getY() - 23, (int)b.getWidth() + 10, 18), juce::Justification::centredLeft, 1, 0.7f);
        } else if (auto *se = dynamic_cast<Select *>(c.get())) {
            g.setFont(lf); g.setColour(PRINT);
            g.drawText(se->label, Rectangle<float>(b.getX(), b.getY() - 20.0f, b.getWidth(), 18.0f), juce::Justification::centredLeft);
            g.setColour(Colour(0x30ffffff)); g.drawLine(b.getX() + 3, b.getBottom() + 0.7f, b.getRight() - 3, b.getBottom() + 0.7f, 0.8f);
        }
    }
}

/* -------------------------------------------------------------------------------------- bar --- */
juce::Rectangle<float> Bar::box(int b) const
{
    static const float X[NB][2] = { { 14, 50 }, { 68, 50 }, { 126, 470 }, { 610, 110 }, { 736, 210 }, { 962, 170 },
                                    { 1336, 56 }, { 1398, 56 }, { 1578, 116 }, { 1700, 116 }, { 1822, 164 } };
    return { X[b][0], 7.0f, X[b][1], (float)H - 14.0f };
}
juce::String Bar::text(int b) const
{
    switch (b) {
    case B_PREV: return juce::String::fromUTF8("\xe2\x97\x80");
    case B_NEXT: return juce::String::fromUTF8("\xe2\x96\xb6");
    case B_STORE: return "STORE";
    case B_IMPORT: return "LOAD .SYX / .MID";
    case B_EXPORT: return "SAVE AS .SYX";
    case B_SMALLER: return "A-";
    case B_BIGGER: return "A+";
    case B_FULL: return "FULL";
    case B_RACK: return "RACK";
    case B_FADERS: return "FADERS";
    default: return {};
    }
}
void Bar::timerCallback()
{
    int n = proc.currentSound();
    auto t = juce::String(n + 1).paddedLeft('0', 2) + "  " + proc.soundName(n) + (panel.edited ? "  (edited)" : "");
    if (t != shown) { shown = t; repaint(); }
}
void Bar::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    juce::ColourGradient bg(juce::Colour(0xff2b2e33), 0, 0, juce::Colour(0xff1c1e22), 0, (float)H, false);
    g.setGradientFill(bg); g.fillAll();
    g.setColour(juce::Colour(0xff0c0d0f)); g.fillRect(0.0f, (float)H - 2.0f, (float)getWidth(), 2.0f);
    auto mouse = getMouseXYRelative().toFloat();
    int v = proc.view.load();
    for (int b = 0; b < NB; b++) {
        auto r = box(b);
        bool lit = (b == B_FULL && v == SzProcessor::VIEW_FULL) || (b == B_RACK && v == SzProcessor::VIEW_RACK) || (b == B_FADERS && v == SzProcessor::VIEW_FADERS);
        bool over = isMouseOver() && r.contains(mouse);
        if (b == B_PROG) {   /* the sound: an LED window */
            g.setColour(juce::Colour(0xff0a0606)); g.fillRoundedRectangle(r, 4.0f);
            g.setColour(juce::Colour(over ? 0xff6a5a50 : 0xff3c3532)); g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.2f);
            g.setColour(juce::Colour(0xffff3b2a)); g.setFont(juce::Font(juce::FontOptions(F.mono).withHeight(24.0f)));
            g.drawFittedText(shown, r.reduced(14, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            g.setColour(juce::Colour(0xff8a2a22)); g.setFont(F.print(15.0f));
            g.drawText(juce::String::fromUTF8("\xe2\x96\xbe"), r.removeFromRight(26.0f), juce::Justification::centred);
            continue;
        }
        juce::ColourGradient kg(juce::Colour(lit ? 0xfff0a22a : over ? 0xff4a4e55 : 0xff3a3d43), r.getX(), r.getY(),
                                juce::Colour(lit ? 0xffb87418 : over ? 0xff34373d : 0xff27292e), r.getX(), r.getBottom(), false);
        g.setGradientFill(kg); g.fillRoundedRectangle(r, 5.0f);
        g.setColour(juce::Colour(0x30ffffff)); g.drawHorizontalLine((int)r.getY() + 1, r.getX() + 4, r.getRight() - 4);
        g.setColour(juce::Colour(0xff0c0d0f)); g.drawRoundedRectangle(r, 5.0f, 1.2f);
        g.setColour(lit ? juce::Colour(0xff1a1206) : juce::Colour(0xffe8e2d6));
        g.setFont(F.tag(19.0f));
        g.drawFittedText(text(b), r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    g.setColour(Panel::orange()); g.setFont(F.tag(17.0f));
    g.drawText("SIZE", juce::Rectangle<float>(1266, 0, 62, (float)H), juce::Justification::centredRight);
    g.drawText("VIEW", juce::Rectangle<float>(1500, 0, 70, (float)H), juce::Justification::centredRight);
}
void Bar::mouseDown(const juce::MouseEvent &e)
{
    int b = -1;
    for (int i = 0; i < NB; i++) if (box(i).contains(e.position)) b = i;
    int n = proc.numSounds();
    auto folder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SCHULTZ");
    switch (b) {
    case B_PREV: proc.loadSound((proc.currentSound() + n - 1) % n); break;
    case B_NEXT: proc.loadSound((proc.currentSound() + 1) % n); break;
    case B_PROG: panel.programMenu(this); break;
    case B_STORE: panel.storeDialog(); break;
    case B_IMPORT:
        chooser = std::make_unique<juce::FileChooser>("Load sounds (SysEx program dumps)", folder, "*.syx;*.mid;*.midi");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser &fc) {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            auto msg = proc.importDumps(f);
            if (msg.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "LOAD", msg);
        });
        break;
    case B_EXPORT: {
        auto name = juce::File::createLegalFileName(proc.soundName(proc.currentSound()).trim());
        chooser = std::make_unique<juce::FileChooser>("Save the sound as SysEx", folder.getChildFile((name.isEmpty() ? "SCHULTZ" : name) + ".syx"), "*.syx");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser &fc) {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            if (!proc.exportSysex(f.withFileExtension("syx")))
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "SAVE AS .SYX", "Could not write " + f.getFullPathName());
        });
        break;
    }
    case B_SMALLER: if (onSize) onSize(-0.1f); break;
    case B_BIGGER: if (onSize) onSize(0.1f); break;
    case B_FULL: case B_RACK: case B_FADERS: if (onView) onView(b - B_FULL); break;
    default: break;
    }
    repaint();
}

/* ----------------------------------------------------------------------------------- editor --- */
static juce::Rectangle<int> viewArea(int v)
{
    using P = sz_ui::Panel;
    if (v == SzProcessor::VIEW_RACK) return { 0, 0, P::W, P::RACK_H };
    if (v == SzProcessor::VIEW_FADERS) return { 0, P::RACK_H, P::W, P::H - P::RACK_H };
    return { 0, 0, P::W, P::H };
}

SzEditor::SzEditor(SzProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(bar);
    addAndMakeVisible(holder);
    holder.addAndMakeVisible(panel);
    bar.onView = [this](int v) { setView(v); };
    bar.onSize = [this](float d) {
        float s = juce::jlimit(0.4f, 2.0f, (float)getWidth() / (float)sz_ui::Panel::W + d);
        auto a = viewArea(proc.view.load());
        setSize((int)std::lround(a.getWidth() * s), (int)std::lround((a.getHeight() + sz_ui::Bar::H) * s));
    };
    setResizable(true, true);
    setView(proc.view.load());
    help.withManual(kManual, juce::String::fromUTF8("SCHULTZ"));
    addAndMakeVisible(help);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        
        return f;
    });
    if (welcome::pending("SCHULTZ")) {
        welcome::Card::Info wi;
        wi.plugin = "SCHULTZ";
        wi.title = "SCHULTZ";
        wi.glow = juce::Colour(0xff2fe3ff);
        for (int i = 1; i < SZ_NPRESETS && i <= 3; i++)
            { juce::String n(SZ_PRESETS[i].name); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<SzEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}
void SzEditor::limits()
{
    auto a = viewArea(proc.view.load());
    double w = a.getWidth(), h = a.getHeight() + sz_ui::Bar::H;
    getConstrainer()->setFixedAspectRatio(w / h);
    setResizeLimits((int)(w * 0.4), (int)(h * 0.4), (int)(w * 2.0), (int)(h * 2.0));
}
void SzEditor::setView(int v)
{
    ready = false;
    proc.view.store(juce::jlimit(0, SzProcessor::NVIEW - 1, v));
    limits();
    const float s = juce::jlimit(0.4f, 2.0f, proc.viewScale[proc.view.load()].load());
    auto a = viewArea(proc.view.load());
    ready = true;
    setSize((int)std::lround(a.getWidth() * s), (int)std::lround((a.getHeight() + sz_ui::Bar::H) * s));
    resized();
    bar.repaint();
}
SzEditor::~SzEditor() { proc.rememberView(); }
void SzEditor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    float s = (float)getWidth() / (float)sz_ui::Panel::W;
    auto a = viewArea(proc.view.load());
    int barH = (int)std::lround(sz_ui::Bar::H * s);
    {   /* the "?": right beside PHONE (on the rack), the same place in every plugin; FADERS (no rack): top right */
        const float d = 30.0f * s;
        if (a.getY() == 0)
            help.setBounds(juce::Rectangle<float>(d, d).withCentre({ (1806.0f + 110.0f + 9.0f) * s + d * 0.5f, (float)barH + (286.0f + 15.0f) * s }).toNearestInt());
        else
            help.place(0.982f, -0.018f, 0.022f);
        help.toFront(false);
    }
    bar.setTransform(juce::AffineTransform::scale(s));
    bar.setBounds(0, 0, sz_ui::Panel::W, sz_ui::Bar::H);
    holder.setBounds(0, barH, getWidth(), juce::jmax(1, getHeight() - barH));
    panel.setTransform(juce::AffineTransform::translation(0.0f, (float)-a.getY()).scaled(s));
    panel.setBounds(0, 0, sz_ui::Panel::W, sz_ui::Panel::H);
    if (ready) proc.viewScale[proc.view.load()].store(s);
}
