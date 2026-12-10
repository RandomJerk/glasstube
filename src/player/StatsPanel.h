// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#pragma once
#include "player/FloatingPanel.h"

#include <QHash>
#include <QTimer>
class QLabel;
class VideoSurface;

/// How playback is going, in numbers, like "Stats for nerds" on youtube.com: dropped frames, decoder, buffer.
class StatsPanel : public FloatingPanel
{
    Q_OBJECT
public:
    StatsPanel(VideoSurface *video, QWidget *overlay);
    QString value(const QString &name) const; // "frames", "video", "size", …

protected:
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override { m_every.stop(); }

private:
    void refresh();
    void set(const QString &name, const QString &value);
    QString size() const;
    QString video() const;
    QString frames() const;
    QString color() const;
    QString download() const;
    QString apart() const;
    VideoSurface *m_video;
    QHash<QString, QLabel *> m_values;
    QTimer m_every; // asks mpv only while the panel can be seen
};
