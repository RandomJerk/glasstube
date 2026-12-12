// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#pragma once

/// Says when frames that come too late are to be left out, from how far the picture is behind the sound.
/// mpv's own rule leaves a frame out when the one before it was taken so late that this one's time is already over.
/// Drawn through Qt, a frame is taken only when the window is next repainted. On some machines that is often late
/// enough for the rule, although the screen still had a turn for the frame that goes: 4 to 13 % of all frames went on
/// two machines with Intel graphics, on 60 Hz and on 144 Hz screens, with the picture in step with the sound.
/// Leaving none out is no answer either: a machine that cannot keep up then falls behind the sound for good
/// (8 seconds after 90 on one of the two).
/// So nothing is left out while the picture keeps up with the sound. Once it stays behind, mpv's rule applies until it
/// has caught up. This cannot bring back a refresh the screen itself missed: there one frame has no turn either way.
class LateFrames
{
public:
    /// Takes one reading of how far the picture is behind the sound, in seconds. True: leave late frames out now.
    bool leaveOut(double behind)
    {
        m_behindFor = behind > Behind ? m_behindFor + 1 : 0;
        m_leavingOut = m_leavingOut ? behind > Caught : m_behindFor >= Readings || behind > FarBehind;
        return m_leavingOut;
    }

private:
    // One late frame reads as a little over 40 ms and is gone by the next reading. Only a gap that stays for this many
    // readings in a row is being behind; answering every single one cost frames for nothing.
    static constexpr double Behind = 0.040;
    static constexpr int Readings = 6;
    // A tenth of a second is no single late frame. While a window changes size nothing can be drawn and the readings
    // come a fifth of a second apart: waiting for six of them let the picture fall two thirds of a second behind.
    static constexpr double FarBehind = 0.100;
    static constexpr double Caught = 0.010; // close enough to be in step again
    int m_behindFor = 0; // readings in a row above Behind
    bool m_leavingOut = false;
};
