// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#pragma once
#include <QPixmap>
#include <QPointer>
#include <QWidget>
class VideoSurface;

/// Things that fly: a thumbnail growing into the player, a card hopping into the queue, sparks.
class Hero : public QWidget
{
    Q_OBJECT
public:
    /// Remembered at the click; used if that video opens right after.
    static void remember(const QString &id, const QPixmap &pm, const QRect &global);
    /// Grows the remembered picture into `target` and keeps it there until a picture arrives.
    static void enter(const QString &id, QWidget *page, const QRect &target, VideoSurface *video);
    /// The picture hops to `global` and shrinks away.
    static void fly(QWidget *window, const QPixmap &pm, const QRect &from, const QPoint &to);
    /// The other way: a picture shrinks into its card.
    static void back(QWidget *window, const QPixmap &pm, const QRect &from, const QRect &to);
    /// The video's last picture goes from where it was to where `video` is now, then fades: the video itself is
    /// given its new size once, not at every step. `content` is the video's own size, for the bars beside it.
    static void morph(QWidget *window, const QPixmap &pm, const QRect &from, QWidget *video, const QSize &content);
    /// A little burst of sparks around a point.
    static void burst(QWidget *near, const QColor &c);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    enum Kind { Enter, Fly, Burst, Back, Morph };
    Hero(Kind k, QWidget *window);
    QRectF picture() const;
    /// Asks for the part of the window that the moving thing covers now or covered a frame ago.
    void redraw();
    Kind m_kind;
    QRect m_drawn;
    QPixmap m_pm;
    QRectF m_from, m_to;
    QColor m_color;
    QSize m_content;
    QPointer<QWidget> m_target;
    double m_t = 0, m_fade = 1;
    bool m_leaving = false; // the video has its own picture: fade away
};
