// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#include "player/StatsPanel.h"

#include "media/VideoSurface.h"
#include "widgets/FlatButton.h"

#include <QGridLayout>
#include <QLabel>
#include <QToolButton>
using namespace Qt::StringLiterals;

StatsPanel::StatsPanel(VideoSurface *video, QWidget *overlay)
    : FloatingPanel(FloatingPanel::Dark, overlay)
    , m_video(video)
{
    // It lies over a picture: light words on a shade in any theme.
    QPalette p = palette();
    for (auto role : {QPalette::WindowText, QPalette::ButtonText, QPalette::Text})
        p.setColor(role, QColor(255, 255, 255, 235));
    setPalette(p);
    auto *grid = new QGridLayout(this);
    grid->setContentsMargins(14, 8, 10, 10);
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(2);
    auto *title = new QLabel(tr("Playback statistics"));
    QFont bold = font();
    bold.setBold(true);
    title->setFont(bold);
    grid->addWidget(title, 0, 0, 1, 2);
    auto *shut = flatButton("window-close", {}, tr("Close"));
    grid->addWidget(shut, 0, 2);
    connect(shut, &QToolButton::clicked, this, &QWidget::hide);
    const std::pair<QString, QString> rows[] = {{u"size"_s, tr("Resolution")},
                                                {u"frames"_s, tr("Shown / Frames")},
                                                {u"video"_s, tr("Video")},
                                                {u"sound"_s, tr("Sound")},
                                                {u"color"_s, tr("Colors")},
                                                {u"buffer"_s, tr("Loaded ahead")},
                                                {u"speed"_s, tr("Download speed")},
                                                {u"apart"_s, tr("Sound and picture")}};
    for (const auto &[name, text] : rows) {
        const int row = grid->rowCount();
        grid->addWidget(new QLabel(text), row, 0);
        grid->addWidget(m_values[name] = new QLabel, row, 1, 1, 2);
    }
    m_every.setInterval(500);
    connect(&m_every, &QTimer::timeout, this, &StatsPanel::refresh);
    connect(m_video, &VideoSurface::stateChanged, this, [this] {
        if (m_video->ended())
            hide();
    });
    move(8, 8);
    hide();
}

QString StatsPanel::value(const QString &name) const
{
    const QLabel *l = m_values.value(name);
    return l ? l->text() : QString();
}

void StatsPanel::showEvent(QShowEvent *)
{
    refresh();
    m_every.start();
}

void StatsPanel::set(const QString &name, const QString &value)
{
    m_values[name]->setText(value.isEmpty() ? u"–"_s : value);
}

void StatsPanel::refresh()
{
    set(u"frames"_s, frames());
    set(u"size"_s, size());
    set(u"video"_s, video());
    set(u"sound"_s, m_video->property("audio-codec-name"));
    set(u"color"_s, color());
    const QString ahead = m_video->property("demuxer-cache-duration");
    set(u"buffer"_s, ahead.isEmpty() ? QString() : tr("%1 s").arg(ahead.toDouble(), 0, 'f', 1));
    set(u"speed"_s, download());
    set(u"apart"_s, apart());
    // Only ever wider: numbers that come and go would make it twitch.
    resize(sizeHint().expandedTo({width(), 0}).boundedTo(parentWidget()->size()));
}

/// Out of all frames of this video so far, through seeks too.
QString StatsPanel::frames() const
{
    if (m_video->property("video-format").isEmpty())
        return {};
    const qint64 dropped = m_video->framesLost("dropped"), skipped = m_video->framesLost("skipped"), late = m_video->framesLost("late");
    const qint64 total = m_video->framesShown() + dropped + skipped;
    const double part = total > 0 ? 100.0 * (dropped + skipped) / total : 0;
    const QSize shown = (m_video->pictureRect().size() * m_video->devicePixelRatioF()).toSize();
    return tr("%1×%2 / %3 of %4 dropped (%5%), %6 late")
        .arg(shown.width())
        .arg(shown.height())
        .arg(dropped + skipped)
        .arg(total)
        .arg(part, 0, 'f', 2)
        .arg(late);
}

/// As youtube.com writes it: 3840×2160@60.
QString StatsPanel::size() const
{
    const QString w = m_video->property("video-params/w"), h = m_video->property("video-params/h");
    if (w.isEmpty())
        return {};
    const double should = m_video->property("container-fps").toDouble(), now = m_video->property("estimated-vf-fps").toDouble();
    const QString size = u"%1×%2@%3"_s.arg(w, h).arg(qRound(should));
    return now > 0 ? tr("%1 (measured %2 fps)").arg(size).arg(now, 0, 'f', 2) : size;
}

QString StatsPanel::video() const
{
    const QString codec = m_video->property("video-format"), gpu = m_video->gpuDecoder();
    if (codec.isEmpty())
        return {};
    const double mbits = m_video->property("video-bitrate").toDouble() / 1e6;
    const QString who = gpu.isEmpty() ? tr("%1, decoded by the processor").arg(codec) : tr("%1, decoded by the graphics card (%2)").arg(codec, gpu);
    return mbits > 0 ? tr("%1, %2 Mbit/s").arg(who).arg(mbits, 0, 'f', 1) : who;
}

QString StatsPanel::color() const
{
    const QString gamma = m_video->property("video-params/gamma");
    if (gamma.isEmpty())
        return {};
    const QString colors = u"%1 (%2, %3)"_s.arg(m_video->dynamicRange(), m_video->property("video-params/primaries"), gamma);
    return m_video->peakMeasuringOff() ? tr("%1, peak measuring off (graphics card busy)").arg(colors) : colors;
}

/// What arrives, beside what this part of the video needs: a download slower than the video shows here first.
/// With enough loaded ahead nothing is fetched for a while, and a speed would only look too low.
QString StatsPanel::download() const
{
    if (m_video->property("demuxer-cache-duration").isEmpty())
        return {};
    if (m_video->property("paused-for-cache") == u"yes"_s)
        return tr("waiting for data");
    if (m_video->property("demuxer-cache-idle") == u"yes"_s)
        return tr("Buffer Full");
    const double speed = m_video->property("cache-speed").toDouble() * 8 / 1e6, needs = m_video->property("video-bitrate").toDouble() / 1e6;
    return needs > 0 ? tr("%1 Mbit/s (the video needs %2)").arg(speed, 0, 'f', 1).arg(needs, 0, 'f', 1) : tr("%1 Mbit/s").arg(speed, 0, 'f', 1);
}

/// How far the picture is from the sound it belongs to. Nobody sees less than about 40 ms.
QString StatsPanel::apart() const
{
    const QString s = m_video->property("avsync");
    return s.isEmpty() ? QString() : tr("%1 ms apart").arg(qRound(qAbs(s.toDouble()) * 1000));
}
