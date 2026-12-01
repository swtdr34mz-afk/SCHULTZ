/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The front panel's materials, drawn once and kept as images (at 2x, sharp when the window is scaled up): the
 * powder-coated 2U rack front, the grey plastic encoders (the first one red), the rubber keys, the dust and the wear.
 * The light comes from the top left; a desk lamp's reflection shows on the coat in places. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace sz_art {

constexpr float SCALE = 2.0f;            /* the images' pixels per panel unit */

juce::Image front(int w, int h);         /* the rack front: the coat, its edges, the ears' slots with their wear */
juce::Image encoder(float d, bool red, juce::uint32 variant);   /* an encoder seen from the front, without its dot */
juce::Image rubberKey(float w, float h, juce::Colour c, juce::uint32 variant);   /* a rubber key (round or long) */
juce::Image grime(int w, int h, float scale, juce::uint32 seed);   /* dust, smudges, scratches on the coat */
void releaseCaches();

/* the 3-digit LED display: up to three characters, a '.' after one lights its point */
void sevenSeg(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text, juce::Colour on);

/* the 90s car-radio front: the faceplate's moulded black plastic, the big DATA knob, the hard plastic buttons */
juce::Image radioFace(int w, int h);
juce::Image bigKnob(float d, juce::uint32 variant);          /* seen from the front, d + 40 units square, centre in the middle */
juce::Image radioButton(float w, float h, juce::uint32 variant);   /* w + 16 by h + 16 units, the button centred */
/* a 5 x 7 dot-matrix line, as a backlit LCD shows it: lit dots, the unlit ones faintly there; pitch = a dot's step */
void dotText(juce::Graphics &g, float x, float y, float pitch, const juce::String &text, juce::Colour on, int maxChars = -1);   /* maxChars: cells drawn (unlit past the text); -1: the text's length */
float dotWidth(float pitch, int chars);

/* the palette below the front (as on JD-NEIN): slider caps lit by the lamp, the slots, LEDs, the printed bands */
struct Light { float lx, ly, lz, vx, vy, vz; };
extern const Light LAMP;
juce::Image cap(juce::uint32 seed, float scale, float cx, float cy);   /* 52 x 44 units, the cap's centre at (26, 20) */
constexpr float CAP_W = 52, CAP_H = 44, CAP_CX = 26, CAP_CY = 20;
void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r);
void led(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float on);
void stripe(juce::Graphics &g, juce::Rectangle<float> r, juce::Colour c, juce::uint32 seed);

} // namespace sz_art
