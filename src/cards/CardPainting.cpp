// SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
// SPDX-License-Identifier: MIT

#include "cards/CardPainting.h"

#include "cards/CardMenu.h"
#include "cards/CardPreview.h"
#include "cards/VideoDelegate.h"
#include "cards/VideoView.h"
#include "comments/CommentsDialog.h"
#include "folders/PlaylistFolder.h"
#include "media/Thumbnails.h"
#include "theme/Glyphs.h"
#include "theme/Metrics.h"
#include "transcripts/TranscriptMenu.h"

#include <QCache>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QScrollBar>
#include <QStaticText>
#include <QTextLayout>
#include <QTimer>

#include <cmath>
using namespace Qt::StringLiterals;

/// Narrow panels get smaller pictures; full-width lists slightly larger ones.
int CardPainting::thumbWidth(int rowWidth)
{
    const double s = Metrics::unit() * qBound(0.75, Metrics::cardScale(), 1.5);
    return rowWidth > 620 ? int(qMin(rowWidth * 0.34, 200 * s)) : qBound(84, int(rowWidth * 0.40), int(168 * s));
}

QColor CardPainting::faded(const QPalette &p)
{
    QColor c = p.color(QPalette::Text);
    c.setAlphaF(0.68f);
    return c;
}

namespace
{
// A moving list paints every card again in every frame, and its pictures and titles are the same each time. Rounding
// the pictures and laying out the titles were two thirds of that work, so both are kept.
QPixmap rounded(const QPixmap &pm, QSize size, qreal dpr)
{
    static QCache<QString, QPixmap> made(96 * 1024); // in KB: a few screens full of cards
    const QString key = u"%1/%2/%3/%4"_s.arg(pm.cacheKey()).arg(size.width()).arg(size.height()).arg(dpr);
    if (const QPixmap *known = made.object(key))
        return *known;
    QImage out((QSizeF(size) * dpr).toSize().expandedTo({1, 1}), QImage::Format_ARGB32_Premultiplied);
    out.setDevicePixelRatio(dpr);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(QPointF(), QSizeF(size)), 8, 8);
    p.setClipPath(clip);
    p.drawPixmap(QRect(QPoint(), size), pm);
    p.end();
    out.setDevicePixelRatio(1); // drawRounded() thinks in the screen's pixels
    const QPixmap done = QPixmap::fromImage(out);
    made.insert(key, new QPixmap(done), qMax(1, int(out.sizeInBytes() / 1024)));
    return done;
}

/// Pixel for pixel: asked to fill `r`, whose edges fall between pixels at a scale like 1.4, the painter would
/// stretch the picture by a fraction of a pixel, in every frame, for eight times the work.
void drawRounded(QPainter *p, const QRect &r, const QPixmap &pm)
{
    const qreal dpr = p->device()->devicePixelRatio();
    p->save();
    p->translate(r.topLeft());
    p->scale(1 / dpr, 1 / dpr);
    p->drawPixmap(QPointF(), rounded(pm, r.size(), dpr));
    p->restore();
}

QList<QStaticText> wrapped(const QString &text, const QFont &f, double width, int lines)
{
    static QCache<QString, QList<QStaticText>> made(600);
    const QString key = u"%1/%2/%3/%4"_s.arg(f.key()).arg(width).arg(lines).arg(text);
    if (const auto *known = made.object(key))
        return *known;
    auto *out = new QList<QStaticText>;
    QTextLayout tl(text, f);
    QTextOption wrap;
    wrap.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    tl.setTextOption(wrap);
    const QFontMetricsF fm(f);
    tl.beginLayout();
    for (int n = 0; n < lines; ++n) {
        QTextLine l = tl.createLine();
        if (!l.isValid())
            break;
        l.setLineWidth(width);
        const bool more = l.textStart() + l.textLength() < text.size();
        QStaticText line(
            fm.elidedText(n == lines - 1 && more ? text.mid(l.textStart()) : text.mid(l.textStart(), l.textLength()).trimmed(), Qt::ElideRight, width));
        line.setTextFormat(Qt::PlainText);
        *out << line;
    }
    tl.endLayout();
    const QList<QStaticText> result = *out;
    made.insert(key, out);
    return result;
}
}

/// Word-wrapped text limited to `lines`, the last one elided. A word too long for a line is broken
/// inside it, so it never runs into the card beside. Returns the lines used.
int CardPainting::drawLines(QPainter *p, const QRectF &r, const QString &text, const QFont &f, int lines)
{
    const QList<QStaticText> all = wrapped(text, f, r.width(), lines);
    const double height = QFontMetricsF(f).height();
    p->setFont(f);
    for (int n = 0; n < all.size(); ++n)
        p->drawStaticText(QPointF(r.x(), r.y() + n * height), all[n]);
    return int(all.size());
}

void CardPainting::drawThumb(QPainter *p, const QRect &r, const QPixmap &pm, bool hover, const QString &badge, bool live, double watched, const QPalette &pal,
                             const QWidget *widget)
{
    QPainterPath clip;
    clip.addRoundedRect(r, 8, 8);
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setRenderHint(QPainter::SmoothPixmapTransform);
    const bool waiting = Thumbnails::isPlaceholder(pm);
    drawRounded(p, r, pm);
    if (waiting || hover || watched > 0)
        p->setClipPath(clip);
    if (waiting) { // a soft light passing over what is still on its way
        auto *view = const_cast<VideoView *>(qobject_cast<const VideoView *>(widget));
        const double at = view ? std::fmod(view->property("shimmer").toDouble() * 0.75, 1.6) - 0.3 : 0;
        QLinearGradient g(r.left() + r.width() * (at - 0.3), 0, r.left() + r.width() * (at + 0.3), r.height() * 0.4);
        QColor c = pal.color(QPalette::WindowText);
        c.setAlpha(0);
        g.setColorAt(0, c);
        c.setAlpha(26);
        g.setColorAt(0.5, c);
        c.setAlpha(0);
        g.setColorAt(1, c);
        p->fillRect(r, g);
        if (view)
            view->noteWaiting();
    }
    if (hover)
        p->fillRect(r, QColor(255, 255, 255, 28));
    if (watched > 0) {
        p->fillRect(QRect(r.left(), r.bottom() - 3, r.width(), 4), QColor(0, 0, 0, 140));
        p->fillRect(QRect(r.left(), r.bottom() - 3, int(r.width() * watched), 4), pal.color(QPalette::Highlight));
    }
    p->setClipping(false);
    if (!badge.isEmpty()) {
        QFont f = p->font();
        f.setPointSizeF(f.pointSizeF() * 0.85);
        f.setBold(true);
        p->setFont(f);
        const QSize s = p->fontMetrics().size(0, badge) + QSize(10, 3);
        const QRect b(r.right() - s.width() - 5, r.bottom() - s.height() - 7, s.width(), s.height());
        p->setPen(Qt::NoPen);
        p->setBrush(live ? QColor(200, 40, 50, 230) : QColor(0, 0, 0, 180)); // text over a picture, not themed
        p->drawRoundedRect(b, 4, 4);
        p->setPen(Qt::white);
        p->drawText(b, Qt::AlignCenter, badge);
    }
    p->restore();
}
