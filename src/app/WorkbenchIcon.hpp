// SPDX-License-Identifier: MIT
#pragma once

#include <QImage>
#include <QPainter>
#include <QStringView>

namespace st::retro {

// The two settings frontends share these paths on a 16-unit grid. Rasterize
// at the requested device scale, with the same ink as the adjacent label.
inline QImage workbenchIcon(QStringView route, QColor ink, int pixels)
{
    if (!ink.isValid() || pixels <= 0 || pixels > 256)
        return {};
    QImage image(pixels, pixels, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter pen(&image);
    pen.setRenderHint(QPainter::Antialiasing);
    pen.scale(pixels / 16.0, pixels / 16.0);
    pen.setPen(QPen(ink, 1.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (route == u"typing") {
        pen.drawRoundedRect(QRectF(1.5, 3.5, 13, 9), 1, 1);
        for (qreal y : {6.0, 8.0})
            for (qreal x : {3.5, 6.5, 9.5, 12.5})
                pen.drawPoint(QPointF(x, y));
        pen.drawLine(QLineF(5.5, 10.5, 10.5, 10.5));
    } else if (route == u"languages") {
        pen.drawEllipse(QRectF(1.5, 1.5, 13, 13));
        pen.drawEllipse(QRectF(5, 1.5, 6, 13));
        pen.drawLine(QLineF(1.5, 8, 14.5, 8));
    } else if (route == u"preferences") {
        for (const QPointF center : {QPointF(5, 3.5), QPointF(11, 8), QPointF(7, 12.5)}) {
            pen.drawLine(QLineF(1.5, center.y(), center.x() - 1.5, center.y()));
            pen.drawLine(QLineF(center.x() + 1.5, center.y(), 14.5, center.y()));
            pen.drawEllipse(center, 1.5, 1.5);
        }
    } else if (route == u"applications") {
        pen.drawPolyline(QPolygonF{{1.5, 9.5}, {1.5, 1.5}, {11.5, 1.5}});
        pen.drawRect(QRectF(4.5, 4.5, 10, 9));
        pen.drawLine(QLineF(4.5, 7.5, 14.5, 7.5));
    } else if (route == u"setup") {
        pen.drawPolyline(QPolygonF{{1, 8.5}, {4, 8.5}, {6, 2}, {9, 14}, {11.5, 8.5}, {15, 8.5}});
    } else if (route == u"about") {
        pen.drawEllipse(QRectF(1.5, 1.5, 13, 13));
        pen.drawPoint(QPointF(8, 4.5));
        pen.drawPolyline(QPolygonF{{6.5, 7.5}, {8, 7.5}, {8, 11.5}});
        pen.drawLine(QLineF(6.5, 11.5, 9.5, 11.5));
    } else {
        return {};
    }
    pen.end();
    return image;
}

} // namespace st::retro
