// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#pragma once
#include <QtGlobal>

#include <cmath>

/// Says when mpv's HDR peak measuring (hdr-compute-peak) has to go because the graphics card cannot keep up.
/// The measuring looks at every frame to tone-map each scene on its own. On a weak integrated GPU that can be the
/// part that does not fit: a 4K60 HLG video on an Intel Core Ultra 7 155U lost 3.4 to 11 % of its frames with it and
/// none without, and side by side the picture looked the same (a 597-nit screen).
/// Steady overload loses a few frames in most seconds; a full-screen switch or a seek loses dozens at once and then
/// none. So it counts the seconds of playback that lost any frame: enough of them within a stretch means the card
/// is out of breath, and a single burst never does.
class PeakBudget
{
public:
    /// Takes the playback position (seconds) and the frames dropped so far in this video. True: stop measuring.
    bool overBudget(double pos, qint64 dropped)
    {
        if (m_over)
            return true;
        if (m_lastPos < 0 || pos < m_lastPos - 0.5 || pos > m_lastPos + Jump) { // start or seek: begin again
            m_settleUntil = pos + Settle;
            m_second = -1;
            m_bad = 0;
            m_seconds = 0;
        }
        m_lastPos = pos;
        if (pos < m_settleUntil) {
            m_droppedAt = dropped;
            return false;
        }
        const qint64 second = qint64(std::floor(pos));
        if (second == m_second)
            return false;
        if (m_second >= 0) { // one second of playback is over: did it lose any frame?
            const bool lost = dropped > m_droppedAt;
            m_bad = (m_bad << 1 | (lost ? 1u : 0u)) & ((1u << Stretch) - 1);
            m_seconds = qMin(m_seconds + 1, Stretch);
            m_over = m_seconds == Stretch && __builtin_popcount(m_bad) >= BadSeconds;
        }
        m_second = second;
        m_droppedAt = dropped;
        return m_over;
    }

private:
    static constexpr int Stretch = 20; // seconds of playback looked at together
    static constexpr int BadSeconds = 8; // of those, how many may lose frames before the measuring goes
    static constexpr double Settle = 3.0; // after a start or a seek the first frames are often late anyway
    static constexpr double Jump = 2.0; // a position step larger than this is a seek, not playback
    double m_lastPos = -1, m_settleUntil = 0;
    qint64 m_second = -1, m_droppedAt = 0;
    unsigned m_bad = 0; // one bit per second, newest lowest
    int m_seconds = 0;
    bool m_over = false;
};
