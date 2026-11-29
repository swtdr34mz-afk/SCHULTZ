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

} // namespace sz_art
