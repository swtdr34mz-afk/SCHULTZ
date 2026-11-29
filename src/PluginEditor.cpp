/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#include "PluginEditor.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>

using namespace sz_ui;
using juce::Colour;

namespace {
const Colour C_TEXT(0xffd7d8da), C_DIM(0xff8c8e92), C_WHITE(0xffeeeeec), C_OLED(0xffff4636);
constexpr float PI = 3.14159265f;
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
juce::Font Fonts::label(float h) const { return juce::Font(juce::FontOptions(semi).withHeight(h)).withExtraKerningFactor(0.06f); }
juce::Font Fonts::heading(float h) const { return juce::Font(juce::FontOptions(semi).withHeight(h)).withExtraKerningFactor(0.26f); }
juce::Font Fonts::oled(float h) const { return juce::Font(juce::FontOptions(mono).withHeight(h)).withExtraKerningFactor(0.08f); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Panel &p, int pr, juce::String l) : label(std::move(l)), panel(p), param(pr) {}
int Control::index() const { return alt >= 0 && panel.shift ? alt : param; }
juce::String Control::shownLabel() const { return alt >= 0 && panel.shift ? altLabel : label; }
float Control::value() const { return panel.proc.value(index()); }
void Control::setValue(float v)
{
    auto *p = panel.proc.param(index());
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, sz_param_max(index()), v)));
    panel.touched(index());
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto *host = ed->getHostContext())
            if (auto menu = host->getContextMenuForParameter(panel.proc.param(index())))
                menu->showNativeMenu(ed->getMouseXYRelative());
    return true;
}
void Control::begin() { panel.proc.param(index())->beginChangeGesture(); panel.touched(index()); }
void Control::end() { panel.proc.param(index())->endChangeGesture(); }
bool Control::changed()
{
    float v = value();
    if (v == drawn && index() == drawnIndex) return false;
    drawn = v; drawnIndex = index();
    return true;
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Panel &p, int pr, juce::String l, int s) : Control(p, pr, std::move(l)), size(s) {}

void Knob::paint(juce::Graphics &g)
{
    float d = diameter(), R = d * 0.5f, ring = d + 14.0f;
    float cx = (float)getWidth() * 0.5f, cy = ring * 0.5f + 1.0f;
    float a = -0.75f * PI + 1.5f * PI * (value() / sz_param_max(index()));
    float rc = R * (size ? 0.64f : 0.6f);
    float sx = std::sin(a), sy = -std::cos(a);
    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.drawLine(cx + sx * (rc + 1.5f) + 0.6f, cy + sy * (rc + 1.5f) + 0.8f, cx + sx * (R - 1.0f) + 0.6f, cy + sy * (R - 1.0f) + 0.8f, 2.6f);
    /* the pointer's paint: not every one as fresh (a little worn, a shade warmer) */
    juce::uint32 v = (juce::uint32)(label.hashCode() ^ (getX() * 31 + getY())) * 2654435761u;
    float wear = (float)((v >> 8) & 255) / 255.0f;
    g.setColour(Colour(0xfff7f7f5).interpolatedWith(Colour(0xffe9e2d2), wear * 0.6f).withAlpha(0.86f + 0.14f * (1.0f - wear)));
    g.drawLine(cx + sx * (rc + 1.5f), cy + sy * (rc + 1.5f), cx + sx * (R - 1.0f), cy + sy * (R - 1.0f), size == 2 ? 2.6f : 2.1f);
    g.setColour(Colour(0x55000000));
    g.fillEllipse(cx + sx * (rc - 3.2f) - 1.3f, cy + sy * (rc - 3.2f) - 1.3f, 2.6f, 2.6f);
}

void Knob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = value(); begin(); }
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float range = sz_param_max(index());
    float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    if (sz_param_info(index())->kind == PK_CHOICE) sens = 36.0f * range;
    setValue(startV - (float)e.getDistanceFromDragStartY() / sens * range);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(index());
    begin(); p->setValueNotifyingHost(p->getDefaultValue()); end();
}
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (sz_param_info(index())->kind == PK_CHOICE) {
        if (w.deltaY != 0) { begin(); setValue(value() + (w.deltaY > 0 ? 1.0f : -1.0f)); end(); }
        return;
    }
    begin(); setValue(value() + w.deltaY * 0.05f); end();
}

/* ----------------------------------------------------------------------------------- button --- */
Button::Button(Panel &p, Kind k, int pr, juce::String l, int rv) : Control(p, pr, std::move(l)), kind(k), radioValue(rv) {}

bool Button::isLit() const
{
    switch (kind) {
    case SWITCH: return value() > 0.5f;
    case RADIO: return (int)std::lround(value()) == radioValue;
    case CYCLE: return false;
    default: return lit && lit();
    }
}

void Button::paint(juce::Graphics &g)
{
    bool on = isLit();
    if (blink && blink()) on = (panel.blinkPhase / 8) % 2 == 0;
    auto ac = panel.amber;
    juce::Rectangle<float> b(((float)getWidth() - 34.0f) * 0.5f, 4.0f, 34.0f, 17.0f);
    const float rad = 3.0f;
    g.setColour(Colour(0xff040405)); g.fillRoundedRectangle(b.expanded(1.8f), rad + 1.5f);
    g.setColour(Colour(0x22ffffff)); g.drawLine(b.getX() - 1, b.getBottom() + 2.1f, b.getRight() + 1, b.getBottom() + 2.1f, 0.8f);
    if (on) {
        for (int i = 4; i >= 1; i--) {
            g.setColour(ac.withAlpha(0.09f + 0.05f * (float)(4 - i)));
            g.fillRoundedRectangle(b.expanded((float)i * 0.9f + 0.6f), rad + (float)i);
        }
        juce::ColourGradient body(Colour(0xffffffff).interpolatedWith(ac, 0.4f), b.getCentreX(), b.getCentreY(), ac.darker(0.2f), b.getRight(), b.getBottom(), true);
        g.setGradientFill(body); g.fillRoundedRectangle(b, rad);
        g.setColour(Colour(0x80ffffff)); g.drawLine(b.getX() + 2, b.getY() + 1.0f, b.getRight() - 2, b.getY() + 1.0f, 0.8f);
    } else {
        /* unlit: a dark rubber cap, the amber lens just showing; each cap a little different (worn shinier, dustier) */
        juce::uint32 h = (juce::uint32)(label.hashCode() ^ (getX() * 131 + getY())) * 2654435761u;
        float var = (float)((h >> 9) & 255) / 255.0f - 0.5f;
        juce::ColourGradient body(Colour(0xff36332e).withMultipliedBrightness(1.0f + 0.12f * var), 0, b.getY(),
                                  Colour(0xff1a1918).withMultipliedBrightness(1.0f + 0.10f * var), 0, b.getBottom(), false);
        g.setGradientFill(body); g.fillRoundedRectangle(b, rad);
        g.setColour(ac.withAlpha(0.10f)); g.fillRoundedRectangle(b.reduced(5.0f, 5.0f), 1.5f);
        juce::ColourGradient sheen(Colour(0xffffffff).withAlpha(0.10f + 0.07f * var), 0, b.getY(), Colour(0x00ffffff), 0, b.getCentreY(), false);
        g.setGradientFill(sheen); g.fillRoundedRectangle(b.reduced(1.0f, 0.5f), rad);
        g.setColour(Colour(0x40ffffff)); g.drawLine(b.getX() + 2, b.getY() + 0.8f, b.getRight() - 2, b.getY() + 0.8f, 0.7f);
        if (var > 0.25f) {                     /* (a thumb's shine in the middle of a much-pressed cap) */
            juce::ColourGradient th(Colour(0x14ffffff), b.getCentreX(), b.getCentreY(), Colour(0x00ffffff), b.getCentreX() + b.getWidth() * 0.4f, b.getCentreY(), true);
            g.setGradientFill(th); g.fillRoundedRectangle(b.reduced(2.0f), rad);
        }
    }
    g.setColour(Colour(0xff020202)); g.drawRoundedRectangle(b, rad, 0.8f);
    g.setFont(Fonts::get().label(10.5f));
    if (kind == CYCLE && showValue) {
        g.setColour(C_TEXT);
        g.drawFittedText(label, 0, (int)b.getBottom() + 4, getWidth(), 12, juce::Justification::centredTop, 1, 0.7f);
        g.setFont(Fonts::get().oled(10.5f));
        g.setColour(panel.amber.brighter(0.2f));
        g.drawFittedText(szValueText(index(), value()), 0, (int)b.getBottom() + 17, getWidth(), 12, juce::Justification::centredTop, 1, 0.6f);
        return;
    }
    g.setColour(on ? C_WHITE : Colour(0xffb4b6b9));
    g.drawFittedText(label, 0, (int)b.getBottom() + 4, getWidth(), 13, juce::Justification::centredTop, 1, 0.7f);
}

void Button::mouseDown(const juce::MouseEvent &e)
{
    if (kind != ACTION && hostMenu(e)) return;
    if (kind == ACTION && e.mods.isPopupMenu()) return;
    switch (kind) {
    case SWITCH: begin(); setValue(value() > 0.5f ? 0.0f : 1.0f); end(); break;
    case RADIO: begin(); setValue((float)radioValue); end(); break;
    case CYCLE: {
        int n = (int)sz_param_max(index()) + 1, v = (int)std::lround(value());
        v = e.mods.isShiftDown() ? (v + n - 1) % n : (v + 1) % n;
        begin(); setValue((float)v); end();
        break;
    }
    default: if (onPress) onPress(); break;
    }
    repaint();
}

/* ----------------------------------------------------------------------------------- LED row --- */
LedRow::LedRow(Panel &p, int pr, std::vector<juce::String> n) : Control(p, pr, {}), names(std::move(n)) {}
void LedRow::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(value()), n = (int)names.size();
    float cw = (float)getWidth() / (float)n;
    for (int i = 0; i < n; i++) {
        float cx = cw * ((float)i + 0.5f);
        g.setFont(Fonts::get().label(10.5f));
        g.setColour(i == sel ? C_WHITE : C_DIM);
        g.drawText(names[(size_t)i], juce::Rectangle<float>(cx - cw * 0.5f, 0, cw, 13), juce::Justification::centred);
        juce::Rectangle<float> led(cx - 4.5f, 17.0f, 9.0f, 9.0f);
        g.setColour(Colour(0xff050505)); g.fillEllipse(led.expanded(1.5f));
        if (i == sel) {
            for (int r = 5; r >= 1; r--) { g.setColour(panel.amber.withAlpha(0.08f)); g.fillEllipse(led.expanded((float)r)); }
            juce::ColourGradient lg(panel.amber.brighter(0.8f), cx - 1, led.getY() + 2, panel.amber.darker(0.1f), cx, led.getBottom(), true);
            g.setGradientFill(lg); g.fillEllipse(led);
        } else {
            g.setColour(panel.amber.withMultipliedBrightness(0.22f)); g.fillEllipse(led);
            g.setColour(Colour(0x30ffffff)); g.fillEllipse(led.reduced(3.0f).translated(-1, -1));
        }
    }
}
void LedRow::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int n = (int)names.size();
    int i = juce::jlimit(0, n - 1, e.x * n / std::max(1, getWidth()));
    begin(); setValue((float)i); end();
}

/* ---------------------------------------------------------------------------------- display --- */
void sz_ui::paintOled(juce::Graphics &g, juce::Rectangle<float> r) { sz_art::bezel(g, r.reduced(3.0f)); }

void Display::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    paintOled(g, r);
    auto &P = panel.proc;
    int prog = P.getCurrentProgram();
    const juce::String dot = juce::String::fromUTF8("  \xc2\xb7  ");
    bool para = (int)std::lround(P.value(P_VMODE)) == VM_PARA;
    bool arp = P.value(P_AR_ON) > 0.5f;
    juce::String top = (prog < SZ_NPRESETS ? juce::String(SZ_PRESETS[prog].category) : juce::String("USER")) + dot +
                       (para ? "PARA " + juce::String(P.voices.load()) + "/8" : juce::String("MONO")) + (arp ? dot + "ARP" : juce::String()) +
                       dot + szValueText(P_QUALITY, P.value(P_QUALITY));
    juce::String line;
    if (panel.lastTouched >= 0 && juce::Time::getMillisecondCounter() - panel.touchedAt < 2500) {
        auto *p = P.param(panel.lastTouched);
        line = p->getName(40) + "  " + szValueText(panel.lastTouched, P.value(panel.lastTouched));
    } else line = P.getProgramName(prog);
    auto in = r.reduced(12, 8);
    /* the program number: three red LED digits, the unlit segments faintly there */
    auto num = in.removeFromLeft(82.0f);
    g.setFont(Fonts::get().oled(40.0f));
    g.setColour(C_OLED.withAlpha(0.07f));
    g.drawText("888", num, juce::Justification::centredLeft);
    sz_art::glowText(g, juce::String(prog + 1).paddedLeft('0', 3), num, C_OLED, juce::Justification::centredLeft, 0.6f);
    in.removeFromLeft(10.0f);
    g.setColour(C_OLED.withAlpha(0.22f)); g.fillRect(in.getX() - 6.0f, in.getY() + 4.0f, 1.0f, in.getHeight() - 8.0f);
    g.setFont(Fonts::get().oled(10.5f));
    g.setColour(C_OLED.withAlpha(0.6f));
    g.drawText(top, in.removeFromTop(14), juce::Justification::left);
    in.removeFromTop(3);
    g.setFont(Fonts::get().oled(21.0f));
    g.setColour(C_OLED.withAlpha(0.16f));
    g.drawFittedText(line.toUpperCase(), in.translated(0, 0.7f).toNearestInt(), juce::Justification::left, 1, 0.7f);
    g.setColour(C_OLED);
    g.drawFittedText(line.toUpperCase(), in.toNearestInt(), juce::Justification::left, 1, 0.7f);
    sz_art::glass(g, r.reduced(3.0f));
}

void Grime::paint(juce::Graphics &g, int w, int h)
{
    if (!img.isValid()) img = sz_art::grime(w, h, 2.0f, 0x5C47u);
    g.drawImage(img, juce::Rectangle<float>(0, 0, (float)w, (float)h), juce::RectanglePlacement::stretchToFit);
}

/* ------------------------------------------------------------------------------------ panel --- */
Panel::Panel(SzProcessor &p) : proc(p)
{
    setSize(W, H);
    build();
    tag = juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    startTimerHz(30);
}

void Panel::touched(int i) { lastTouched = i; touchedAt = juce::Time::getMillisecondCounter(); display.repaint(); }

Knob *Panel::knob(int param, const char *label, int x, int y, int size)
{
    auto *k = new Knob(*this, param, label, size);
    float d = k->diameter();
    int w = std::max(66, (int)d + 28), h = (int)d + 14 + 18;
    controls.emplace_back(k); addAndMakeVisible(k); knobs.push_back(k);
    k->setBounds(x - w / 2, y, w, h);         /* (x: the knob's centre) */
    return k;
}
Button *Panel::button(Button::Kind kd, int param, const char *label, int x, int y, int radio)
{
    auto *b = new Button(*this, kd, param, label, radio);
    controls.emplace_back(b); addAndMakeVisible(b);
    int w = kd == Button::CYCLE ? 86 : 60;
    b->setBounds(x - w / 2, y, w, kd == Button::CYCLE ? 50 : 38);
    return b;
}
Button *Panel::action(const char *label, int x, int y, std::function<void()> f, std::function<bool()> lit)
{
    auto *b = button(Button::ACTION, 0, label, x, y);
    b->onPress = std::move(f);
    b->lit = std::move(lit);
    return b;
}

void Panel::build()
{
    using B = Button;
    const int Y = 112, MH = 488, EY = 640, EH = 238;
    auto add = [&](const char *title, int x, int w, bool edit = false) {
        modules.push_back(Module{ title, x, edit ? EY : Y, w, edit ? EH : MH, edit });
        return modules.back();
    };
    auto leds = [&](int param, std::vector<juce::String> names, int x, int y, int w, const char *caption) {
        auto *l = new LedRow(*this, param, std::move(names));
        controls.emplace_back(l); addAndMakeVisible(l);
        l->setBounds(x - w / 2, y, w, 30);
        if (caption) texts.push_back({ { (float)x, (float)y + 42 }, caption });
        return l;
    };
    int x = 64;
    /* ------------------------------------------------------------ OSCILLATORS --- */
    { auto m = add("OSCILLATORS", x, 424);
      static const int OCT[3] = { P_O1_OCT, P_O2_OCT, P_O3_OCT }, SEMI[3] = { P_O1_SEMI, P_O2_SEMI, P_O3_SEMI };
      static const int SH[3] = { P_O1_SHAPE, P_O2_SHAPE, P_O3_SHAPE }, PW[3] = { P_O1_PW, P_O2_PW, P_O3_PW };
      static const char *oscTag[3] = { "#1", "#2", "#3" };
      for (int o = 0; o < 3; o++) {
          int y0 = Y + 30 + o * 154, c0 = m.x + 82;
          texts.push_back({ { (float)m.x + 14, (float)y0 + 6 }, oscTag[o] });
          auto *oc = knob(OCT[o], "OCTAVE", c0, y0 + 10); oc->stepLabels = { "32'", "16'", "8'", "4'", "2'" };
          { auto *q = knob(SEMI[o], "SEMI", c0 + 84, y0 + 10); q->minText = "-12"; q->maxText = "+12"; }
          if (o > 0) knob(o == 1 ? P_O2_DETUNE : P_O3_DETUNE, "DETUNE", c0 + 158, y0 + 10);
          knob(SH[o], "SHAPE", c0 + 232, y0 + 10);
          knob(PW[o], "PW", c0 + 306, y0 + 10);
      }
      /* OSC 1's free place (it has no DETUNE): OSC 2's SYNC, which syncs it to OSC 1 */
      button(B::SWITCH, P_O2_SYNC, "SYNC 2>1", m.x + 82 + 158, Y + 30 + 22);
      x += m.w; }
    /* ------------------------------------------------------------------ MIXER --- */
    { auto m = add("MIXER", x, 196);
      const int ps[5] = { P_LV_O1, P_LV_O2, P_LV_O3, P_LV_NOISE, P_LV_RING };
      const char *nm[5] = { "OSC 1", "OSC 2", "OSC 3", "NOISE", "RING 1x2" };
      for (int i = 0; i < 3; i++) { auto *k = knob(ps[i], nm[i], m.x + 56, Y + 40 + i * 154); k->minText = "0"; k->maxText = "10"; }
      for (int i = 3; i < 5; i++) { auto *k = knob(ps[i], nm[i], m.x + 142, Y + 40 + (i - 3) * 154); k->minText = "0"; k->maxText = "10"; }
      { auto *k = knob(P_DRIVE, "DRIVE", m.x + 142, Y + 40 + 2 * 154 - 6, 1); k->minText = "0"; k->maxText = "10"; }
      x += m.w; }
    /* ----------------------------------------------------------------- FILTER --- */
    { auto m = add("FILTER", x, 238); int c = m.x + m.w / 2, l = m.x + 58, r = m.x + m.w - 58;
      { auto *q = knob(P_CUTOFF, "CUTOFF", c, Y + 30, 2); q->minText = "20Hz"; q->maxText = "20kHz"; }
      { auto *q = knob(P_RES, "RESONANCE", l, Y + 176); q->minText = "0"; q->maxText = "10"; }
      { auto *q = knob(P_F_ENV, "ENV AMOUNT", r, Y + 176); q->minText = "-"; q->maxText = "+"; }
      leds(P_FTYPE, { "LP24", "LP12", "BP", "HP" }, c, Y + 280, 176, "TYPE");
      knob(P_F_KEY, "KEYTRACK", m.x + 44, Y + 366);
      knob(P_F_VEL, "VELOCITY", c, Y + 366);
      { auto *q = knob(P_F_LFO, "LFO 1", m.x + m.w - 44, Y + 366); q->minText = "-"; q->maxText = "+"; }
      x += m.w; }
    /* ------------------------------------------------------------- ENVELOPES --- */
    { auto m = add("ENVELOPES", x, 290);
      const char *kn[4] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
      for (int e = 0; e < 2; e++) {
          int base = e ? P_AE_A : P_FE_A, y0 = Y + 34 + e * 162;
          texts.push_back({ { (float)m.x + 14, (float)y0 + 2 }, e ? "AMP" : "FILTER" });
          for (int i = 0; i < 4; i++) knob(base + i, kn[i], m.x + 50 + i * 64, y0 + 16);
      }
      knob(P_A_VEL, "AMP VELO", m.x + 82, Y + 366);
      button(B::CYCLE, P_TRIG, "TRIGGER", m.x + 206, Y + 378);
      x += m.w; }
    /* ------------------------------------------------------------------ LFO 1 --- */
    { auto m = add("LFO 1", x, 228); int l = m.x + 64, r = m.x + m.w - 60;
      { auto *q = knob(P_L1_RATE, "RATE", l, Y + 30, 1); q->minText = ".05"; q->maxText = "50"; }
      auto *sh = knob(P_L1_SHAPE, "SHAPE", r, Y + 36); sh->stepLabels = { "TRI", "SQR", "SAW", "RMP", "S+H", "S+G" };
      button(B::SWITCH, P_L1_SYNC, "SYNC", l - 30, Y + 146);
      button(B::SWITCH, P_L1_KEY, "KEY SYNC", l + 34, Y + 146);
      knob(P_L1_DELAY, "DELAY", r, Y + 196);
      knob(P_L1_PITCH, "> PITCH", l, Y + 260);
      knob(P_L1_PW, "> PW", l, Y + 366);
      x += m.w; }
    /* ----------------------------------------------------------- LFO 2, WHEEL --- */
    { auto m = add("LFO 2", x, 136); int c = m.x + m.w / 2;
      knob(P_L2_RATE, "RATE", c, Y + 36);
      auto *sh = knob(P_L2_SHAPE, "SHAPE", c, Y + 160); sh->stepLabels = { "TRI", "SQR", "SAW", "RMP", "S+H", "S+G" };
      knob(P_MW_DEPTH, "WHEEL VIB", c, Y + 366);
      x += m.w; }
    /* ------------------------------------------------------- VOICE / OUTPUT --- */
    { auto m = add("VOICE", x, 1816 - x); int c = m.x + m.w / 2;
      leds(P_VMODE, { "MONO", "PARA" }, c, Y + 30, 120, "MODE");
      knob(P_GL_TIME, "GLIDE", c - 48, Y + 106);
      button(B::CYCLE, P_GL_MODE, "GLIDE MODE", c + 50, Y + 118);
      knob(P_VOLUME, "VOLUME", c, Y + 222, 1);
      { auto *q = knob(P_TUNE, "TUNE", c - 48, Y + 366); q->minText = "-"; q->maxText = "+"; }
      action("ALL OFF", c + 50, Y + 378, [this] { proc.panicRequest.store(1); }); }

    /* ---------------------------------------------------------- the EDIT band --- */
    x = 64;
    { auto m = add("ARPEGGIATOR", x, 470, true);
      button(B::SWITCH, P_AR_ON, "ON", m.x + 46, EY + 36);
      button(B::SWITCH, P_AR_LATCH, "LATCH", m.x + 46, EY + 104);
      button(B::SWITCH, P_AR_SYNC, "SYNC", m.x + 46, EY + 172);
      leds(P_AR_MODE, { "UP", "DOWN", "ALT", "RND", "ORDR" }, m.x + 220, EY + 34, 220, "MODE");
      button(B::CYCLE, P_AR_OCT, "OCTAVES", m.x + 400, EY + 30);
      { auto *q = knob(P_AR_RATE, "TEMPO", m.x + 140, EY + 118); q->minText = "40"; q->maxText = "240"; }
      button(B::CYCLE, P_AR_DIV, "CLOCK", m.x + 226, EY + 130);
      knob(P_AR_GATE, "GATE", m.x + 312, EY + 118);
      knob(P_AR_SWING, "SWING", m.x + 400, EY + 118);
      x += m.w; }
    { auto m = add("MOD MATRIX", x, 600, true);
      for (int s = 0; s < SZ_SLOTS; s++) {
          int c = m.x + 100 + s * 200;
          static const char *nm[3] = { "1", "2", "3" };
          texts.push_back({ { (float)c - 92, (float)EY + 36 }, juce::String("#") + nm[s] });
          button(B::CYCLE, MXP(s, MX_SRC), "SOURCE", c - 36, EY + 30)->setBounds(c - 92 + 22, EY + 30, 120, 50);
          button(B::CYCLE, MXP(s, MX_DEST), "DESTINATION", c - 36, EY + 112)->setBounds(c - 92 + 22, EY + 112, 120, 50);
          { auto *q = knob(MXP(s, MX_AMT), "AMOUNT", c + 58, EY + 66); q->minText = "-"; q->maxText = "+"; }
      }
      x += m.w; }
    { auto m = add("KEYS", x, 150, true); int c = m.x + m.w / 2;
      button(B::CYCLE, P_PRIORITY, "PRIORITY", c, EY + 34);
      button(B::CYCLE, P_BEND, "BEND RANGE", c, EY + 128);
      x += m.w; }
    { auto m = add("SPACE", x, 1816 - x, true);
      int l = m.x + 58, r = m.x + 144, c = m.x + m.w - 70;
      knob(P_RV_DECAY, "DECAY", l, EY + 28);
      knob(P_RV_MOD, "MODULATE", r, EY + 28);
      knob(P_RV_TONE, "TONE", l, EY + 126);
      knob(P_RV_MIX, "MIX", r, EY + 126);
      button(B::SWITCH, P_RV_ON, "ON", c, EY + 36);
      button(B::CYCLE, P_RV_TYPE, "TYPE", c, EY + 128)->setBounds(c - 50, EY + 128, 100, 50); }

    /* ------------------------------------------------------------ the header --- */
    addAndMakeVisible(display);
    display.setBounds(1040, 14, 474, 78);
    action("PREV", 1550, 22, [this] { int n = proc.getNumPrograms(); proc.setCurrentProgram((proc.getCurrentProgram() + n - 1) % n); lastTouched = -1; });
    action("NEXT", 1606, 22, [this] { proc.setCurrentProgram((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); lastTouched = -1; });
    action("SAVE", 1662, 22, [this] {
        auto *w = new juce::AlertWindow("SAVE PRESET", "A name for this sound:", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor("name", proc.getProgramName(proc.getCurrentProgram()));
        w->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
        w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int r) {
            if (r == 1 && proc.savePreset(w->getTextEditorContents("name")) < 0)
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "SAVE PRESET", "Could not save it.");
            lastTouched = -1;
        }), true);
    });
    button(B::CYCLE, P_QUALITY, "QUALITY", 1748, 20)->setBounds(1706, 20, 90, 50);
}

/* a knob's fixed parts: its scale, its body and its label */
void Panel::paintKnob(juce::Graphics &g, Knob &k)
{
    auto b = k.getBounds().toFloat();
    float d = k.diameter(), ring = d + 14.0f;
    float cx = b.getCentreX(), cy = b.getY() + ring * 0.5f + 1.0f;
    auto *info = sz_param_info(k.index());
    bool step = info->kind == PK_CHOICE;
    int n = step ? (int)sz_param_max(k.index()) : 10;
    for (int i = 0; i <= n; i++) {
        float a = -0.75f * PI + 1.5f * PI * (float)i / (float)n;
        bool major = step || i == 0 || i == 10 || i == 5;
        float r0 = ring * 0.5f - (major ? 5.0f : 3.5f), r1 = ring * 0.5f;
        g.setColour(major ? Colour(0xffe4e4e2) : Colour(0xff8e9196));
        g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, major ? 1.4f : 1.0f);
        if (step && i < (int)k.stepLabels.size()) {     /* a rotary switch's positions */
            float rr = r1 + 11.0f;
            g.setFont(Fonts::get().label(9.5f));
            g.setColour(i == (int)std::lround(k.value()) ? C_WHITE : Colour(0xffa7a9ac));
            g.drawText(k.stepLabels[(size_t)i], juce::Rectangle<float>(cx + std::sin(a) * rr - 22, cy - std::cos(a) * rr - 6, 44, 12), juce::Justification::centred);
        }
    }
    if (!step && (k.minText.isNotEmpty() || k.maxText.isNotEmpty())) {   /* the scale's ends, beside it */
        g.setFont(Fonts::get().label(9.0f));
        g.setColour(Colour(0xff9fa2a6));
        float rr = ring * 0.5f + 4.0f;
        if (k.minText.isNotEmpty()) g.drawText(k.minText, juce::Rectangle<float>(cx - rr - 26, cy + rr * 0.42f, 24, 11), juce::Justification::right);
        if (k.maxText.isNotEmpty()) g.drawText(k.maxText, juce::Rectangle<float>(cx + rr + 2, cy + rr * 0.42f, 28, 11), juce::Justification::left);
    }
    auto img = sz_art::knob(d, (juce::uint32)(k.label.hashCode() ^ (k.getX() * 31 + k.getY())));
    float size = d + 26.0f;
    g.drawImage(img, juce::Rectangle<float>(cx - size * 0.5f, cy - size * 0.5f + 2.0f, size, size), juce::RectanglePlacement::stretchToFit);
    g.setColour(Colour(0xffe2e3e5));
    g.setFont(Fonts::get().label(11.5f));
    g.drawFittedText(k.shownLabel(), (int)b.getX() - 8, (int)(b.getY() + ring + 5), (int)b.getWidth() + 16, 14, juce::Justification::centredTop, 1, 0.75f);
}

void Panel::paint(juce::Graphics &g)
{
    using namespace sz_art;
    if (!face.isValid()) {
        face = sz_art::panel(W - 2 * CHEEK, H);
        cheekL = sidePlate(CHEEK, H, false);
        cheekR = sidePlate(CHEEK, H, true);
    }
    g.drawImage(face, juce::Rectangle<float>((float)CHEEK, 0, (float)(W - 2 * CHEEK), (float)H), juce::RectanglePlacement::stretchToFit);
    /* the dust, the smudges, the scratches: on the steel, under everything mounted on it */
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(CHEEK, 0, W - 2 * CHEEK, H);
        grime.paint(g, W, H);
    }
    g.drawImage(cheekL, juce::Rectangle<float>(0, 0, (float)CHEEK, (float)H), juce::RectanglePlacement::stretchToFit);
    g.drawImage(cheekR, juce::Rectangle<float>((float)(W - CHEEK), 0, (float)CHEEK, (float)H), juce::RectanglePlacement::stretchToFit);
    for (int s = 0; s < 2; s++) {           /* the end plates' shadow on the panel */
        float x0 = s ? (float)(W - CHEEK) : (float)CHEEK;
        juce::ColourGradient sh(Colour(0x80000000), x0, 0, Colour(0x00000000), x0 + (s ? -12.0f : 12.0f), 0, false);
        g.setGradientFill(sh);
        g.fillRect(s ? juce::Rectangle<float>(x0 - 12, 0, 12, (float)H) : juce::Rectangle<float>(x0, 0, 12, (float)H));
    }
    for (float y : { 22.0f, (float)H * 0.5f, (float)H - 22.0f }) {   /* the end plates' screws, each turned its own way */
        screw(g, { (float)CHEEK * 0.5f, y }, 4.4f, 0.3f + y * 0.011f);
        screw(g, { (float)W - (float)CHEEK * 0.5f, y }, 4.4f, 1.2f - y * 0.017f);
    }
    auto &F = Fonts::get();
    /* the header: the name in wide caps, a red bar under its first letter, what it is */
    auto brand = F.heading(38.0f).withExtraKerningFactor(0.36f);
    juce::String nm = "SCHULTZ";
    float nw = juce::GlyphArrangement::getStringWidth(brand, nm);
    g.setFont(brand);
    g.setColour(Colour(0x88000000)); g.drawText(nm, 68, 23, 520, 46, juce::Justification::left);
    g.setColour(Colour(0xfff3f3f1)); g.drawText(nm, 68, 22, 520, 46, juce::Justification::left);
    g.setColour(amber); g.fillRect(70.0f, 66.0f, 26.0f, 3.0f);
    float lx = 68 + nw + 20;
    g.setColour(Colour(0xff5d6066)); g.drawLine(lx, 30, lx, 62, 1.0f);
    g.setColour(Colour(0xffc0c2c6));
    g.setFont(F.heading(11.0f));
    g.drawText("MONO / PARAPHONIC ANALOG MODELLING SYNTHESIZER", (int)lx + 16, 30, 460, 14, juce::Justification::left);
    g.setColour(Colour(0xff82858a));
    g.drawText(juce::String::fromUTF8("3 OSC  \xc2\xb7  RING  \xc2\xb7  DRIVE  \xc2\xb7  LADDER FILTER  \xc2\xb7  PARA 8  \xc2\xb7  ARP"), (int)lx + 16, 48, 460, 14, juce::Justification::left);
    auto groove = [&](float y) {
        g.setColour(Colour(0xcc000000)); g.drawLine((float)CHEEK + 16, y, (float)(W - CHEEK) - 16, y, 1.0f);
        g.setColour(Colour(0x1effffff)); g.drawLine((float)CHEEK + 16, y + 1.0f, (float)(W - CHEEK) - 16, y + 1.0f, 1.0f);
    };
    groove(102.0f);
    /* the sections: printed white lines and names, the plates a shade darker (as silk-screened fields) */
    for (size_t i = 0; i < modules.size(); i++) {
        auto &m = modules[i];
        if (i > 0 && modules[i - 1].y == m.y) {
            g.setColour(Colour(0xaa000000)); g.drawLine((float)m.x, (float)m.y + 2, (float)m.x, (float)(m.y + m.h), 1.0f);
            g.setColour(Colour(0x14ffffff)); g.drawLine((float)m.x + 1, (float)m.y + 2, (float)m.x + 1, (float)(m.y + m.h), 1.0f);
        }
        juce::Rectangle<float> plate((float)m.x + 5.0f, (float)m.y + 20.0f, (float)m.w - 10.0f, (float)m.h - 20.0f);
        g.setColour(Colour(m.edit ? 0x34000000 : 0x1e000000)); g.fillRoundedRectangle(plate, 3.0f);
        g.setColour(Colour(0x3a000000)); g.drawRoundedRectangle(plate, 3.0f, 1.0f);
        g.setColour(Colour(0x10ffffff)); g.drawLine(plate.getX() + 4, plate.getBottom() + 0.5f, plate.getRight() - 4, plate.getBottom() + 0.5f, 1.0f);
        auto hf = F.heading(11.5f);
        float tw = juce::GlyphArrangement::getStringWidth(hf, m.title);
        float cx = (float)m.x + (float)m.w * 0.5f, hy = (float)m.y + 9.0f;
        g.setColour(Colour(0x70e8e8e6));
        g.drawLine((float)m.x + 12, hy, cx - tw * 0.5f - 8, hy, 1.0f);
        g.drawLine(cx + tw * 0.5f + 8, hy, (float)(m.x + m.w) - 12, hy, 1.0f);
        g.setColour(Colour(0xffeeeeec));
        g.setFont(hf);
        g.drawText(m.title, juce::Rectangle<float>(cx - tw * 0.5f - 4, hy - 8, tw + 8, 16), juce::Justification::centred);
    }
    /* the oscillators' rows, the envelopes' rows */
    for (auto &m : modules) {
        std::vector<float> ys;
        if (m.title == "OSCILLATORS") ys = { (float)m.y + 176.0f, (float)m.y + 330.0f };
        if (m.title == "ENVELOPES") ys = { (float)m.y + 172.0f, (float)m.y + 336.0f };
        if (m.title == "MOD MATRIX") for (int s = 1; s < SZ_SLOTS; s++) {
            float xx = (float)m.x + (float)s * 200.0f;
            g.setColour(Colour(0x90000000)); g.drawLine(xx, (float)m.y + 30, xx, (float)(m.y + m.h) - 10, 1.0f);
            g.setColour(Colour(0x14ffffff)); g.drawLine(xx + 1, (float)m.y + 30, xx + 1, (float)(m.y + m.h) - 10, 1.0f);
        }
        for (float y : ys) {
            g.setColour(Colour(0x90000000)); g.drawLine((float)m.x + 16, y, (float)(m.x + m.w) - 16, y, 1.0f);
            g.setColour(Colour(0x14ffffff)); g.drawLine((float)m.x + 16, y + 1, (float)(m.x + m.w) - 16, y + 1, 1.0f);
        }
    }
    groove(624.0f);
    for (auto &t : texts) {
        g.setFont(F.heading(10.0f));
        bool tag2 = t.second.startsWith("#") || t.second == "FILTER" || t.second == "AMP";
        if (tag2) {                                       /* a small boxed tag: #1, #2, FILTER, AMP */
            juce::String s = t.second.startsWith("#") ? t.second.substring(1) : t.second;
            float w = juce::GlyphArrangement::getStringWidth(F.heading(10.0f), s) + 10.0f;
            juce::Rectangle<float> r(t.first.x, t.first.y - 8, w, 16);
            g.setColour(Colour(0xffdedfdc)); g.drawRoundedRectangle(r, 2.0f, 1.0f);
            g.drawText(s, r, juce::Justification::centred);
        } else {
            g.setColour(Colour(0xffcdced0));
            g.drawText(t.second, juce::Rectangle<float>(t.first.x - 70, t.first.y - 7, 140, 14), juce::Justification::centred);
        }
    }
    for (auto *k : knobs) paintKnob(g, *k);
    /* the footer */
    groove((float)H - 46.0f);
    g.setColour(Colour(0xff7f8287));
    g.setFont(F.heading(11.0f));
    g.drawText(juce::String::fromUTF8("EDIT  \xc2\xb7  ARP, MATRIX, KEYS AND SPACE"), 64, 618 - 10, 600, 14, juce::Justification::left);
    g.drawText(juce::String::fromUTF8("VST3  \xc2\xb7  AU  \xc2\xb7  LV2  \xc2\xb7  STANDALONE"), 64, H - 36, 500, 20, juce::Justification::left);
    if (tag.isValid()) {
        float th = 14.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
        g.setOpacity(0.92f);
        g.drawImage(tag, juce::Rectangle<float>((float)(W - CHEEK) - 22.0f - tw, (float)H - 33.0f, tw, th), juce::RectanglePlacement::centred);
        g.setOpacity(1.0f);
    }
}

void Panel::timerCallback()
{
    blinkPhase++;
    for (auto &c : controls) {
        auto *b = dynamic_cast<Button *>(c.get());
        if (c->changed() || (b && b->blink)) c->repaint();
    }
    display.repaint();
}

/* the section zoom's sections: each module, its name in the middle of its top line (paint) */
std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    auto hf = Fonts::get().heading(11.5f);
    for (auto &m : modules) {
        float tw = juce::GlyphArrangement::getStringWidth(hf, m.title);
        float cx = (float)m.x + (float)m.w * 0.5f, hy = (float)m.y + 9.0f;
        v.push_back({{(float)m.x, (float)m.y, (float)m.w, (float)m.h}, {cx - tw * 0.5f - 4.0f, hy - 8.0f, tw + 8.0f + 14.0f, 16.0f}});
    }
    return v;
}

/* ----------------------------------------------------------------------------------- editor --- */
SzEditor::SzEditor(SzProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    /* the size: the project's (or, in a new instance, the last one used); read before the limits below, which resize
       the editor on their own and would otherwise overwrite it with their minimum */
    const float s = juce::jlimit(0.4f, 1.5f, proc.uiScale.load());
    addAndMakeVisible(panel);
    zoom.setSections(panel.zoomSections());   /* (the section zoom: a click on a module's name) */
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)sz_ui::Panel::W / sz_ui::Panel::H);
    setResizeLimits(sz_ui::Panel::W * 2 / 5, sz_ui::Panel::H * 2 / 5, sz_ui::Panel::W * 3 / 2, sz_ui::Panel::H * 3 / 2);
    ready = true;
    setSize((int)std::lround(sz_ui::Panel::W * s), (int)std::lround(sz_ui::Panel::H * s));
}

SzEditor::~SzEditor() { SzProcessor::rememberScale(proc.uiScale.load()); }

void SzEditor::resized()
{
    float s = (float)getWidth() / (float)sz_ui::Panel::W;
    zoom.resized();                          /* (the panel's scale, or the zoomed module's) */
    if (ready) proc.uiScale.store(s);    /* (not the sizes the editor passes through while it is made) */
}
