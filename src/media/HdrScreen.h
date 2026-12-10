// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#pragma once
class QScreen;

/// What the compositor says about a screen's brightness (Wayland, the wp_color_management_v1 protocol).
/// Qt has no public way to ask whether a screen is in HDR mode, so this asks the compositor itself, over Qt's own
/// connection. Built only where wayland-scanner and wayland-protocols are found; elsewhere nothing is ever known.
namespace HdrScreen
{
struct Info
{
    bool known = false; // the compositor answered
    double max = 0, reference = 0; // nits: the brightest it shows, and what plain white is shown at
    bool srgb = false; // it names sRGB as the screen's primaries
    /// In HDR mode the screen goes above its white, and its colors are not sRGB's. (KWin: 980 and 191 nits for a
    /// screen in HDR mode, 409 and 348 for an HDR400 panel whose SDR brightness is set high, 200 and 200 for a screen
    /// in SDR mode. The curve it names is the same in both.) The headroom alone does not tell: a screen in SDR mode
    /// whose brightness is turned down has it too, 200 and 81 nits at 39%, and stays sRGB.
    bool hdr() const { return known && !srgb && reference > 0 && max > reference; }
};
/// Asks the compositor now (a few round trips; call it when a video starts, not per frame).
Info of(QScreen *screen);
}
