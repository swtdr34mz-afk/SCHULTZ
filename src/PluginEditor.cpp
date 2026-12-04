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
const Colour PRINT(0xffeeeeea), DARK(0xff26282c), LED_ON(0xff56c8ff);
/* the display's colours, as the late-90s multi-colour ones had them: amber text, blue icons and frames, a spectrum
   from green over yellow to red */
const Colour AMB(0xffffb347), BLU(0xff56c8ff);
inline Colour specColour(int k, int n) { float t = (float)k / (float)(n - 1); return t < 0.55f ? Colour(0xff4cff6a).interpolatedWith(Colour(0xfff6ff4a), t / 0.55f) : Colour(0xfff6ff4a).interpolatedWith(Colour(0xffff3b2e), (t - 0.55f) / 0.45f); }

/* the car-radio front's geometry (panel units) */
constexpr float KNOB_CX = 192.0f, KNOB_CY = 178.0f, KNOB_D = 196.0f;          /* the DATA knob */
constexpr float LCD_X = 360.0f, LCD_Y = 48.0f, LCD_W = 1060.0f, LCD_H = 180.0f;  /* the LCD's glass */
constexpr float KEYS_Y = 280.0f, KEYS_H = 42.0f;                                /* the preset keys under it */
constexpr float RX = 1466.0f;                                                   /* the right-hand block */
/* the LCD's lines: the status icons and the spectrum, the big name, the six columns */
constexpr float LA_Y = 12.0f, LB_Y = 42.0f, LB_P = 8.0f, LC_Y = 118.0f;

const char *const BAND[6] = { "OSC", "LFO/MIX", "ENV 1/2", "MOD", "ARP/GLB", "VCF/VCA" };
/* each column's name on the LCD, and with F (nullptr: F changes nothing there) */
struct Cell { const char *main, *alt; };
const Cell CELLS[6][6] = {
    { { "O1 SEMI", "O1 TUNE" }, { "O1 SHAPE", "O1 PW" }, { "O2 SEMI", "O2 TUNE" }, { "O2 SHAPE", "O2 PW" }, { "O3 SEMI", "O3 TUNE" }, { "O3 SHAPE", nullptr } },
    { { "LFO1 SPD", "LFO1 SHP" }, { "LFO2 SPD", "LFO2 DLY" }, { "O2 SYNC", "O2 KEYTR" }, { "MIX O1", nullptr }, { "MIX O2", nullptr }, { "MIX O3", "NOISE" } },
    { { "E1 ATTACK", "E2 ATTACK" }, { "E1 DECAY", "E2 DECAY" }, { "E1 SUSTN", "E2 SUSTN" }, { "E1 RELSE", "E2 RELSE" }, { "E1 KEYTR", "E2 KEYTR" }, { "E1 TRIG", "E2 TRIG" } },
    { { "PITCH MOD", "PM SOURCE" }, { "PORTA", "PORTA MOD" }, { "MOD UNIT", nullptr }, { "M SOURCE", nullptr }, { "M AMOUNT", nullptr }, { "M DEST", nullptr } },
    { { "ARP", "ARP RANGE" }, { "TEMPO", "CLOCK" }, { "ARP MODE", nullptr }, { "BEND", nullptr }, { "MASTER", "CTRL X" }, { "VOICES", "QUALITY" } },
    { { "CUTOFF", "F KEYTRK" }, { "ENV1 SENS", "F VELO" }, { "CUT MOD", "MOD SRC" }, { "RESONANCE", nullptr }, { "VOLUME", "A VELO" }, { "PAN", nullptr } },
};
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


/* ---------------------------------------------------------------------------------- encoder --- */
int Encoder::column() const { return col < 0 ? panel.col : col; }
void Encoder::paint(juce::Graphics &g)
{
    /* only the pointer: the knob is the panel's (it turns, but looks the same all round) - a groove in the
       aluminium cap with a white fill, from near the centre to its edge */
    float cx = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f, R = (float)getWidth() * 0.5f;
    float sx = std::sin(angle), sy = -std::cos(angle);
    float r0 = R * 0.30f, r1 = R * 0.80f;
    g.setColour(Colour(0x70ffffff));   /* (the groove's lower lip catches the light) */
    g.drawLine(cx + sx * r0 + 0.6f, cy + sy * r0 + 0.9f, cx + sx * r1 + 0.6f, cy + sy * r1 + 0.9f, 3.4f);
    g.setColour(Colour(0xff15161a));
    g.drawLine(cx + sx * r0, cy + sy * r0, cx + sx * r1, cy + sy * r1, 3.2f);
}
void Encoder::mouseDown(const juce::MouseEvent &e)
{
    menu = e.mods.isPopupMenu();
    int p = panel.paramAt(panel.row, column(), panel.shift);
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
    if (st != 0) { acc -= (float)st; angle += (float)st * 0.12f; panel.step(dragParam, st); repaint(); }
}
void Encoder::mouseUp(const juce::MouseEvent &)
{
    if (!menu && dragParam >= 0) panel.proc.param(dragParam)->endChangeGesture();
    dragParam = -1; menu = false;
}
void Encoder::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    int p = panel.paramAt(panel.row, column(), panel.shift);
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
    int p = panel.paramAt(panel.row, column(), panel.shift);
    int st = w.deltaY > 0 ? 1 : -1;
    if (p >= 0) panel.proc.param(p)->beginChangeGesture();
    panel.step(p, st);
    if (p >= 0) panel.proc.param(p)->endChangeGesture();
    angle += (float)st * 0.12f; repaint();
}
juce::String Encoder::getTooltip()
{
    int p = panel.paramAt(panel.row, column(), panel.shift);
    if (p == -2) return "MOD Select: unit " + juce::String(panel.slot + 1);
    if (p < 0) return {};
    return juce::String(sz_param_info(p)->name) + ": " + szValueText(p, panel.proc.value(p));
}

/* -------------------------------------------------------------------------------------- key --- */
void Key::paint(juce::Graphics &g)
{
    if (!down) return;
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(Colour(0x55000000));
    if (round) g.fillEllipse(b); else g.fillRoundedRectangle(b, std::min(6.0f, b.getHeight() * 0.22f));
}

/* ---------------------------------------------------------------------------------- display --- */
void Display::paint(juce::Graphics &g)
{
    using sz_art::dotText;
    auto r = getLocalBounds().toFloat();
    const Colour on = AMB, dim = AMB.withAlpha(0.06f), blue = BLU, bdim = BLU.withAlpha(0.08f);
    /* the glass: black with a cold blue depth */
    juce::ColourGradient bg(Colour(0xff0a1220), r.getCentreX(), r.getCentreY(), Colour(0xff020306), r.getX(), r.getY(), true);
    g.setGradientFill(bg); g.fillRoundedRectangle(r, 14.0f);
    const auto t = panel.now();
    auto icon = [&](const char *txt, float x, bool lit) {
        auto f = juce::Font(juce::FontOptions(Fonts::get().bold).withHeight(16.0f)).withHorizontalScale(0.9f).italicised();
        g.setFont(f);
        g.setColour(lit ? blue : bdim);
        g.drawText(txt, juce::Rectangle<float>(x, LA_Y - 2, 120, 22), juce::Justification::centredLeft);
        return x + juce::GlyphArrangement::getStringWidth(f, txt) + 16.0f;
    };
    float x = 22.0f;
    x = icon("MIDI", x, t - panel.midiAt < 120);
    x = icon("F", x, panel.shift);
    x = icon("EDIT", x, panel.edited);
    x = icon("ARP", x, panel.proc.value(P_AR_ACTIVE) > 0.5f);
    x = icon("PARA", x, panel.proc.value(P_VOICES) > 0.5f);
    /* the spectrum: 16 bars, 8 segments each, green to red, a peak that falls slowly */
    for (int i = 0; i < 16; i++) {
        float bx = 420.0f + (float)i * 23.0f;
        int lit = (int)std::lround(juce::jlimit(0.0f, 1.0f, panel.spec[i]) * 8.0f);
        for (int k = 0; k < 8; k++) {
            g.setColour(k < lit ? specColour(k, 8) : specColour(k, 8).withAlpha(0.07f));
            g.fillRect(bx, LA_Y + 20.0f - (float)k * 3.3f, 17.0f, 2.4f);
        }
    }
    {
        auto bf = juce::Font(juce::FontOptions(Fonts::get().bold).withHeight(18.0f)).withHorizontalScale(0.9f).italicised();
        g.setFont(bf);
        juce::Rectangle<float> band(LCD_W - 206.0f, LA_Y - 3, 188.0f, 24.0f);
        g.setColour(blue.withAlpha(0.18f)); g.fillRoundedRectangle(band, 12.0f);
        g.setColour(blue); g.drawRoundedRectangle(band, 12.0f, 1.4f);
        g.drawText(juce::String("BAND  ") + BAND[panel.row], band, juce::Justification::centred);
        int n = panel.proc.currentSound() + 1;
        juce::String pn = juce::String(panel.edited ? "E" : "P") + juce::String(n % 100).paddedLeft('0', 2);
        sz_art::sevenSeg(g, juce::Rectangle<float>(LCD_W - 204.0f, LB_Y - 4.0f, 184.0f, 66.0f), pn, on);
    }
    {
        juce::String s;
        const int CH = 15;
        if (panel.lastTouched != -1 && t - panel.touchedAt < 2500) {
            juce::String nm, val;
            if (panel.lastTouched == -2) { nm = "MOD UNIT"; val = juce::String(panel.slot + 1); }
            else { nm = juce::String(sz_param_info(panel.lastTouched)->name); val = szValueText(panel.lastTouched, panel.proc.value(panel.lastTouched)).toUpperCase(); }
            if (nm.length() + val.length() + 1 > CH) {
                if (val.length() + 1 < CH) nm = nm.substring(0, CH - val.length() - 1).trimEnd(); else nm = {};
            }
            s = nm + juce::String::repeatedString(" ", juce::jmax(1, CH - nm.length() - val.length())) + val;
        } else {
            s = panel.proc.soundName(panel.proc.currentSound()).toUpperCase();
            if (s.length() > CH) {
                juce::String loop = s + "    ";
                int off = (int)((t / 350) % (juce::uint32)loop.length());
                s = (loop + loop).substring(off, off + CH);
            }
        }
        dotText(g, 22.0f, LB_Y, LB_P, s, on, CH);
    }
    /* the row's six columns: names in blue, values in amber, bars blue to white */
    for (int c = 0; c < 6; c++) {
        float cx = (float)c * CW + 14.0f;
        int p = panel.paramAt(panel.row, c, panel.shift);
        bool sel = c == panel.col;
        dotText(g, cx, LC_Y, 2.15f, panel.lcdName(panel.row, c, panel.shift), sel ? blue : blue.withAlpha(0.7f), 11);
        juce::String val;
        float norm = -1.0f, lo = 0, hi = 1;
        if (p == -2) { val = juce::String(panel.slot + 1); norm = (float)panel.slot / 3.0f; }
        else if (p >= 0) {
            char t3[16]; sz_value_led(p, panel.proc.value(p), t3, (int)sizeof t3);
            val = juce::String(t3).removeCharacters(".");
            lo = sz_param_min(p); hi = sz_param_max(p);
            norm = hi > lo ? (panel.proc.value(p) - lo) / (hi - lo) : 0.0f;
        }
        bool choice = p >= 0 && sz_param_info(p)->kind == PK_CHOICE;
        if (choice) {
            juce::String w = szValueText(p, panel.proc.value(p)).toUpperCase().replace("TRIANGLE", "TRI").replace("SAWTOOTH", "SAW");
            dotText(g, cx, LC_Y + 26.0f, 2.15f, w.substring(0, 11), on, 11);
        } else {
            dotText(g, cx, LC_Y + 22.0f, 3.0f, val, on, 4);
        }
        if (norm >= 0.0f && !choice) {
            bool bip = p >= 0 && lo < 0 && hi > 0;
            for (int k = 0; k < 10; k++) {
                float a = (float)k / 10.0f, b = (float)(k + 1) / 10.0f;
                bool lit = bip ? ((norm >= 0.5f && a >= 0.5f && a < norm) || (norm < 0.5f && b <= 0.5f && b > norm))
                               : (a < norm - 0.001f || (k == 0 && norm > 0.0f));
                Colour bc = blue.interpolatedWith(Colour(0xffe8f6ff), (float)k / 12.0f);
                g.setColour(lit ? bc : bdim);
                g.fillRect(cx + 80.0f + (float)k * 7.4f, LC_Y + 26.0f + (9.0f - (float)k * 0.9f), 5.6f, 6.0f + (float)k * 0.9f);
            }
        }
        if (sel) {
            bool show = !(panel.shift && (t / 300) % 2);
            g.setColour(show ? blue : bdim);
            g.drawRoundedRectangle(juce::Rectangle<float>((float)c * CW + 5.0f, LC_Y - 7.0f, CW - 10.0f, 58.0f), 10.0f, 1.4f);
        }
        if (c > 0) { g.setColour(bdim); g.fillRect((float)c * CW, LC_Y - 2.0f, 1.0f, 48.0f); }
    }
    /* the smoked glass over it: the window's reflection across the top, the lamp on the right */
    juce::ColourGradient refl(Colour(0x1cffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX(), r.getY() + r.getHeight() * 0.4f, false);
    g.setGradientFill(refl); g.fillRoundedRectangle(r.withHeight(r.getHeight() * 0.4f), 14.0f);
    juce::ColourGradient lamp(Colour(0x14ffffff), r.getRight() - 120.0f, r.getY() + 20.0f, Colour(0x00ffffff), r.getRight() - 380.0f, r.getY() + 150.0f, true);
    g.setGradientFill(lamp); g.fillRoundedRectangle(r, 14.0f);
}

int Display::columnAt(juce::Point<float> p) const
{
    if (p.y < LC_Y - 10.0f || p.y > LC_Y + 56.0f) return -1;
    return juce::jlimit(0, 5, (int)(p.x / CW));
}
void Display::mouseDown(const juce::MouseEvent &e)
{
    dragParam = -1;
    auto p = e.position;
    if (p.y < LB_Y - 6.0f && p.x > LCD_W - 200.0f) {   /* the band: the next row (F: back) */
        panel.row = panel.shift ? (panel.row + 5) % 6 : (panel.row + 1) % 6;
        repaint(); return;
    }
    int c = columnAt(p);
    if (c < 0) { if (!e.mods.isPopupMenu()) panel.programMenu(this); return; }
    panel.col = c;
    int prm = panel.paramAt(panel.row, c, panel.shift);
    if (e.mods.isPopupMenu()) { if (prm >= 0) panel.hostMenu(prm); repaint(); return; }
    dragParam = prm; acc = 0; lastY = p.y;
    if (prm >= 0) { panel.proc.param(prm)->beginChangeGesture(); panel.touched(prm); }
    else if (prm == -2) panel.touched(-2);
    panel.repaint();
}
void Display::mouseDrag(const juce::MouseEvent &e)
{
    if (dragParam == -1) return;
    float dy = lastY - e.position.y;
    lastY = e.position.y;
    float per = dragParam >= 0 && sz_param_info(dragParam)->kind == PK_CHOICE ? 12.0f : (e.mods.isShiftDown() ? 9.0f : 2.5f);
    if (dragParam == -2) per = 14.0f;
    acc += dy / per;
    int st = (int)acc;
    if (st != 0) { acc -= (float)st; panel.step(dragParam, st); }
}
void Display::mouseUp(const juce::MouseEvent &)
{
    if (dragParam >= 0) panel.proc.param(dragParam)->endChangeGesture();
    dragParam = -1;
}
void Display::mouseDoubleClick(const juce::MouseEvent &e)
{
    int c = columnAt(e.position);
    if (c < 0) return;
    int p = panel.paramAt(panel.row, c, panel.shift);
    if (p < 0) return;
    float def[SZ_NPARAM];
    sz_preset_values(0, def);
    panel.proc.param(p)->beginChangeGesture(); panel.setParam(p, def[p]); panel.proc.param(p)->endChangeGesture();
}
void Display::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    int c = columnAt(e.position);
    if (c < 0 || w.deltaY == 0.0f) return;
    int p = panel.paramAt(panel.row, c, panel.shift);
    int st = w.deltaY > 0 ? 1 : -1;
    if (p >= 0) panel.proc.param(p)->beginChangeGesture();
    panel.step(p, st);
    if (p >= 0) panel.proc.param(p)->endChangeGesture();
}
juce::String Display::getTooltip()
{
    auto p = getMouseXYRelative().toFloat();
    if (p.y < LB_Y - 6.0f && p.x > LCD_W - 200.0f) return "BAND: the next row (F: back)";
    int c = columnAt(p);
    if (c < 0) return "Click: the programs";
    int prm = panel.paramAt(panel.row, c, panel.shift);
    if (prm == -2) return "MOD unit " + juce::String(panel.slot + 1) + "   (drag to change)";
    if (prm < 0) return {};
    return juce::String(sz_param_info(prm)->name) + ": " + szValueText(prm, panel.proc.value(prm)) + "   (drag to change)";
}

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
    juce::ColourGradient gl(Colour(0xff1a0b0c), r.getX(), r.getY(), Colour(0xff0b0607), r.getRight(), r.getBottom(), false);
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
    /* the bands in the 90s car-audio colours: neon cyan, mint, magenta, violet, lime, blue, pink */
    const Colour C_OSC(0xff46c9d2), C_MIX(0xff7fd8ad), C_VCF(0xffe0568e), C_VCA(0xff9aa1a8), C_ENV(0xffc2c6cb),
                 C_LFO(0xff9a86e6), C_PIT(0xffb9d65e), C_MOD(0xff58a9ea), C_ARP(0xffe068c4), C_GLB(0xffa3a7ad);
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
    /* PHONE: the phone remote's QR code, bottom right on the face */
    phone = proc.remote.makeButton(juce::Colour(0xffd8dcde), juce::Colour(0xff17181a));
    phone->setBounds((int)RX + 362, 290, 112, 30);
    addAndMakeVisible(*phone);
    knob = std::make_unique<Encoder>(*this, -1);
    addAndMakeVisible(*knob);
    knob->setBounds((int)(KNOB_CX - KNOB_D * 0.5f), (int)(KNOB_CY - KNOB_D * 0.5f), (int)KNOB_D, (int)KNOB_D);
    knob->angle = 0.7f;
    for (auto *k : { &store, &compare, &mode, &shiftKey, &memo, &disp }) { k->round = false; addAndMakeVisible(*k); }
    /* the right block: SEEK down / up, DISP, MEMO; BAND and F under them */
    store.setBounds((int)RX, 150, 118, 44);
    compare.setBounds((int)RX + 130, 150, 118, 44);
    disp.setBounds((int)RX + 260, 150, 104, 44);
    memo.setBounds((int)RX + 376, 150, 104, 44);
    mode.setBounds((int)RX, 210, 118, 44);
    shiftKey.setBounds((int)RX + 130, 210, 80, 44);
    for (int c = 0; c < 6; c++) {
        preset[c].round = false;
        addAndMakeVisible(preset[c]);
        preset[c].setBounds((int)(LCD_X + (float)c * Display::CW + 14.0f), (int)KEYS_Y, (int)(Display::CW - 28.0f), (int)KEYS_H);
        preset[c].onPress = [this, c] { col = c; touched(paramAt(row, col, shift)); repaint(); };
    }
    store.onPress = [this] {
        int n = proc.numSounds();
        proc.loadSound((proc.currentSound() + n - 1) % n);
        lastTouched = -1; repaint();
    };
    compare.onPress = [this] { proc.loadSound((proc.currentSound() + 1) % proc.numSounds()); lastTouched = -1; repaint(); };
    mode.onPress = [this] { row = shift ? (row + 5) % 6 : (row + 1) % 6; repaint(); };
    shiftKey.onPress = [this] { shift = !shift; repaint(); };
    memo.onPress = [this] { storeDialog(); };
    disp.onPress = [this] { programMenu(&display); };
    addAndMakeVisible(display);
    display.setBounds((int)LCD_X, (int)LCD_Y, (int)LCD_W, (int)LCD_H);
    tag = juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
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

juce::String Panel::lcdName(int r, int c, bool alt) const
{
    if (r < 0 || r > 5 || c < 0 || c > 5) return {};
    auto &cell = CELLS[r][c];
    juce::String n = alt && cell.alt ? cell.alt : cell.main;
    if (r == 3 && c >= 3) n = "M" + juce::String(slot + 1) + n.substring(1);   /* (MOD: the unit chosen) */
    return n;
}

/* the front itself takes no clicks: the knob, the keys and the LCD do */
void Panel::mouseDown(const juce::MouseEvent &) {}
void Panel::mouseDrag(const juce::MouseEvent &) {}
void Panel::mouseUp(const juce::MouseEvent &) {}
void Panel::mouseDoubleClick(const juce::MouseEvent &) {}
juce::String Panel::getTooltip()
{
    auto p = getMouseXYRelative().toFloat();
    auto in = [&](const juce::Component &k) { return k.getBounds().toFloat().contains(p); };
    if (in(store)) return "SEEK: the program before";
    if (in(compare)) return "SEEK: the next program";
    if (in(disp)) return "DISP: all programs";
    if (in(memo)) return "MEMO: save the sound";
    if (in(mode)) return "BAND: the next row (F: back)";
    if (in(shiftKey)) return "F: the second parameter of each column";
    for (int c = 0; c < 6; c++)
        if (in(preset[c])) {
            int prm = paramAt(row, c, shift);
            return juce::String(c + 1) + ": " + (prm >= 0 ? juce::String(sz_param_info(prm)->name) : lcdName(row, c, shift)) + " on the DATA knob";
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

void Panel::turn(int c, int steps)
{
    col = juce::jlimit(0, 5, c);
    int p = paramAt(row, col, shift);
    step(p, steps);
    knob->angle += (float)steps * 0.12f;
    knob->repaint();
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
    {   /* the LCD's spectrum: 16 bands of the last output (Goertzel on 1024 samples), falling slowly */
        const int N = 1024;
        float buf[N];
        int w = proc.scopeW.load();
        for (int i = 0; i < N; i++) buf[i] = proc.scope[(w - N + i + SzProcessor::SCOPE) & (SzProcessor::SCOPE - 1)];
        double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
        for (int b = 0; b < 16; b++) {
            double f = 60.0 * std::pow(2.0, (double)b * 0.48), k = 2.0 * std::cos(2.0 * juce::MathConstants<double>::pi * f / sr);
            double s1 = 0, s2 = 0;
            for (int i = 0; i < N; i++) {
                double hw = 0.5 - 0.5 * std::cos(2.0 * juce::MathConstants<double>::pi * i / (N - 1));
                double s0 = buf[i] * hw + k * s1 - s2; s2 = s1; s1 = s0;
            }
            double pw = s1 * s1 + s2 * s2 - k * s1 * s2;
            float db = (float)(10.0 * std::log10(pw / (N * N * 0.0625) + 1e-12));
            float v = juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 48.0f);
            spec[b] = v > spec[b] ? v : spec[b] - 0.06f;
        }
    }
    display.repaint();
    repaint(juce::Rectangle<int>(36, 26, 70, 30));   /* the MIDI LED */
    {   /* the knob's ring, when the value under it changed */
        int p = paramAt(row, col, shift);
        float v = p >= 0 ? proc.value(p) : (float)slot;
        if (v != ringShown || p != ringParam) {
            ringShown = v; ringParam = p;
            int rr = (int)(KNOB_D * 0.5f + 30.0f);
            repaint(juce::Rectangle<int>((int)KNOB_CX - rr, (int)KNOB_CY - rr, 2 * rr, 2 * rr));
        }
    }
}

/* ------------------------------------------------------------------------------------ paint --- */
static void paintPalette(juce::Graphics &g, const std::vector<Section> &sections, const std::vector<std::unique_ptr<juce::Component>> &pal,
                         const juce::Image &coat, const juce::Image &grime, int W, int top, int H);

void Panel::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    if (!front.isValid()) {
        front = sz_art::radioFace(W, RACK_H);
        grimeImg = sz_art::grime(W, RACK_H, 2.0f, 0x51C7u);
        palCoat = sz_art::front(W, H - RACK_H);
        palGrime = sz_art::grime(W, H - RACK_H, 2.0f, 0x9A11u);
    }
    g.drawImage(front, Rectangle<float>(0, 0, (float)W, (float)RACK_H), juce::RectanglePlacement::stretchToFit);
    /* the dust and the smudges: on the face, under everything set into it */
    g.setOpacity(0.75f);
    g.drawImage(grimeImg, Rectangle<float>(0, 0, (float)W, (float)RACK_H), juce::RectanglePlacement::stretchToFit);
    g.setOpacity(1.0f);
    const Colour lit = lcd(), print(0xffc9ccd0);
    auto bold = [&](float h) { return juce::Font(juce::FontOptions(F.bold).withHeight(h)).withHorizontalScale(0.9f); };

    /* ---- the display's window: a smoked, rounded frame sunk into the gloss ---- */
    {
        Rectangle<float> glass(LCD_X, LCD_Y, LCD_W, LCD_H), bez = glass.expanded(14.0f, 12.0f);
        juce::Path bp; bp.addRoundedRectangle(bez, 26.0f);
        g.setColour(Colour(0x60ffffff)); g.strokePath(bp, juce::PathStrokeType(1.2f), juce::AffineTransform::translation(0, 1.2f));   /* (the edge's lit lip) */
        g.setColour(Colour(0xff030304)); g.fillPath(bp);
        juce::ColourGradient in(Colour(0xff000000), bez.getX(), bez.getY(), Colour(0xff15171b), bez.getX(), bez.getBottom(), false);
        g.setGradientFill(in); g.fillRoundedRectangle(bez.reduced(3.0f), 23.0f);
        g.setColour(Colour(0xff000000)); g.fillRoundedRectangle(glass.expanded(2.0f), 16.0f);
    }

    /* ---- the volume-style DATA knob: chrome bezel, black dome, a ring of blue segments round it showing the value ---- */
    {
        int p = paramAt(row, col, shift);
        float norm = 0.0f;
        if (p >= 0) { float lo = sz_param_min(p), hi = sz_param_max(p); norm = hi > lo ? (proc.value(p) - lo) / (hi - lo) : 0.0f; }
        else if (p == -2) norm = (float)slot / 3.0f;
        const int SEG = 31;
        float rr = KNOB_D * 0.5f + 19.0f;
        for (int i = 0; i < SEG; i++) {
            float a = -2.4f + 4.8f * (float)i / (float)(SEG - 1);
            bool l = (float)i / (float)(SEG - 1) <= norm + 0.001f && (p >= 0 || p == -2);
            float sx = std::sin(a), sy = -std::cos(a);
            if (l) {
                g.setColour(BLU.withAlpha(0.22f));
                g.drawLine(KNOB_CX + sx * (rr - 6), KNOB_CY + sy * (rr - 6), KNOB_CX + sx * (rr + 6), KNOB_CY + sy * (rr + 6), 8.0f);
            }
            g.setColour(l ? BLU : Colour(0xff1c2a38));
            g.drawLine(KNOB_CX + sx * (rr - 4), KNOB_CY + sy * (rr - 4), KNOB_CX + sx * (rr + 4), KNOB_CY + sy * (rr + 4), 3.6f);
        }
        auto img = sz_art::bigKnob(KNOB_D, 3u);
        float size = KNOB_D + 40.0f;
        g.setOpacity(1.0f);   /* (drawImage takes the current colour's opacity) */
        g.drawImage(img, Rectangle<float>(KNOB_CX - size * 0.5f, KNOB_CY - size * 0.5f, size, size), juce::RectanglePlacement::stretchToFit);
        g.setFont(bold(14.0f).italicised()); g.setColour(print.withAlpha(0.8f));
        g.drawText("DATA", Rectangle<float>(KNOB_CX - 60, KNOB_CY + KNOB_D * 0.5f + 26, 120, 18), juce::Justification::centred);
        bool midi = now() - midiAt < 90;
        sz_art::led(g, { 50.0f, 40.0f }, 3.6f, Colour(0xffff3020), midi ? 1.0f : 0.0f);
        g.setFont(bold(12.0f)); g.setColour(print.withAlpha(0.7f));
        g.drawText("MIDI", Rectangle<float>(60, 32, 50, 16), juce::Justification::centredLeft);
    }

    /* ---- the keys: glossy pills, white print; the presets' numbers lit amber when chosen ---- */
    {
        auto key = [&](const juce::Component &k, juce::uint32 v) {
            auto b = k.getBounds().toFloat();
            auto img = sz_art::radioButton(b.getWidth(), b.getHeight(), v);
            g.setOpacity(1.0f);
            g.drawImage(img, b.expanded(8.0f), juce::RectanglePlacement::stretchToFit);
        };
        auto label = [&](const juce::Component &k, const juce::String &t, float h, Colour c, bool glow) {
            auto b = k.getBounds().toFloat().reduced(6.0f, 0).translated(0, 1.0f);
            g.setFont(bold(h).italicised());
            if (glow) {
                g.setColour(c.withAlpha(0.35f));
                for (auto o : { juce::Point<float>(-1.2f, 0), { 1.2f, 0 }, { 0, -1.2f }, { 0, 1.2f } })
                    g.drawFittedText(t, b.translated(o.x, o.y).toNearestInt(), juce::Justification::centred, 1, 0.8f);
            }
            g.setColour(c);
            g.drawFittedText(t, b.toNearestInt(), juce::Justification::centred, 1, 0.8f);
        };
        juce::uint32 v = 21;
        for (auto *k : { &store, &compare, &disp, &memo, &mode, &shiftKey }) key(*k, v++);
        for (int c = 0; c < 6; c++) key(preset[c], v++);
        const Colour wh(0xffe9ecef);
        label(store, juce::String::fromUTF8("\xe2\x97\x80\xe2\x97\x80"), 17.0f, wh, false);
        label(compare, juce::String::fromUTF8("\xe2\x96\xb6\xe2\x96\xb6"), 17.0f, wh, false);
        label(disp, "DISP", 17.0f, wh, false);
        label(memo, "MEMO", 17.0f, wh, false);
        label(mode, "BAND", 17.0f, wh, false);
        label(shiftKey, "F", 20.0f, shift ? AMB : wh, shift);
        g.setFont(bold(11.0f)); g.setColour(print.withAlpha(0.6f));
        g.drawText("SEEK", Rectangle<float>((float)store.getX(), (float)store.getY() - 16.0f, (float)(compare.getRight() - store.getX()), 14.0f), juce::Justification::centred);
        for (int c = 0; c < 6; c++) {
            label(preset[c], juce::String(c + 1), 24.0f, c == col ? AMB : wh.withAlpha(0.85f), c == col);
            auto b = preset[c].getBounds().toFloat();   /* the chosen one's little blue lamp in it */
            sz_art::led(g, { b.getX() + 22.0f, b.getCentreY() }, 2.6f, BLU, c == col ? 1.0f : 0.0f);
        }
    }

    /* ---- the brand, the model, the badge ---- */
    {
        Rectangle<float> nb(RX - 4, 26, 480, 66);
        auto lf = juce::Font(juce::FontOptions(F.bold).withHeight(62.0f)).withHorizontalScale(1.12f).italicised().withExtraKerningFactor(0.04f);
        g.setFont(lf);
        g.setColour(Colour(0xc0000000)); g.drawText("SCHULTZ", nb.translated(1.5f, 2.5f), juce::Justification::centredLeft);
        {
            juce::GlyphArrangement ga;
            ga.addLineOfText(lf, "SCHULTZ", nb.getX(), nb.getCentreY() + lf.getAscent() * 0.5f - 6.0f);
            juce::Path tp; ga.createPath(tp);
            juce::ColourGradient ch(Colour(0xfff4f6f8), 0, nb.getY() + 10, Colour(0xff6c7178), 0, nb.getBottom() - 8, false);
            ch.addColour(0.48, Colour(0xffd9dde2)); ch.addColour(0.53, Colour(0xff3a3e44)); ch.addColour(0.78, Colour(0xffa8adb3));
            g.setGradientFill(ch); g.fillPath(tp);
            g.setColour(Colour(0x60ffffff)); g.strokePath(tp, juce::PathStrokeType(0.6f));
        }
        g.setFont(bold(14.0f).italicised().withExtraKerningFactor(0.16f)); g.setColour(print.withAlpha(0.85f));
        g.drawText("SZ-99X   MONO SYNTHESIZER", Rectangle<float>(RX, 96, 300, 18), juce::Justification::centredLeft);
        {   /* the badge, red, as the power ratings were printed */
            Rectangle<float> bd(RX + 300, 95, 120, 20);
            g.setColour(Colour(0xffd8262a)); g.fillRoundedRectangle(bd, 3.0f);
            g.setFont(bold(13.0f).italicised()); g.setColour(Colour(0xfff4f4f4));
            g.drawText("PARA 8 VOICE", bd, juce::Justification::centred);
        }
        g.setFont(bold(12.5f).withExtraKerningFactor(0.12f)); g.setColour(print.withAlpha(0.55f));
        g.drawText(juce::String::fromUTF8("3 OSC  \xc2\xb7  24 dB LADDER  \xc2\xb7  ARP  \xc2\xb7  SYSEX MEMORY"), Rectangle<float>(RX, 300, 360, 16), juce::Justification::centredLeft);
        if (tag.isValid()) {
            float th = 17.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
            g.setOpacity(0.85f);
            g.drawImage(tag, Rectangle<float>(RX + 230, 222, tw, th), juce::RectanglePlacement::xLeft);
            g.setOpacity(1.0f);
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
            g.setColour(Panel::lcd()); g.setFont(juce::Font(juce::FontOptions(F.mono).withHeight(24.0f)));
            g.drawFittedText(shown, r.reduced(14, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            g.setColour(Panel::lcd().withAlpha(0.5f)); g.setFont(F.print(15.0f));
            g.drawText(juce::String::fromUTF8("\xe2\x96\xbe"), r.removeFromRight(26.0f), juce::Justification::centred);
            continue;
        }
        juce::ColourGradient kg(juce::Colour(lit ? 0xff5ce8d4 : over ? 0xff4a4e55 : 0xff3a3d43), r.getX(), r.getY(),
                                juce::Colour(lit ? 0xff2f9e92 : over ? 0xff34373d : 0xff27292e), r.getX(), r.getBottom(), false);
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
    addAndMakeVisible(help);
    help.place(0.615f, 0.021f, 0.016f);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        
        return f;
    });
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
    help.place(0.615f, 0.021f, 0.016f);
    float s = (float)getWidth() / (float)sz_ui::Panel::W;
    auto a = viewArea(proc.view.load());
    int barH = (int)std::lround(sz_ui::Bar::H * s);
    bar.setTransform(juce::AffineTransform::scale(s));
    bar.setBounds(0, 0, sz_ui::Panel::W, sz_ui::Bar::H);
    holder.setBounds(0, barH, getWidth(), juce::jmax(1, getHeight() - barH));
    panel.setTransform(juce::AffineTransform::translation(0.0f, (float)-a.getY()).scaled(s));
    panel.setBounds(0, 0, sz_ui::Panel::W, sz_ui::Panel::H);
    if (ready) proc.viewScale[proc.view.load()].store(s);
}
