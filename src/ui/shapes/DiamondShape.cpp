/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2014 Dominik Haumann <dhaumann@kde.org>
 *
 * This library is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Library General Public License as published
 * by the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, see
 * <http://www.gnu.org/licenses/>.
 */

#include "DiamondShape.h"
#include "NodeItem.h"

#include <tikz/core/Style.h>
#include <tikz/core/tikz.h>

#include <cmath>

namespace tikz {
namespace ui {

class DiamondShapePrivate
{
    public:
};

DiamondShape::DiamondShape(NodeItem * node)
    : AbstractShape(node)
    , d(new DiamondShapePrivate())
{
}

DiamondShape::~DiamondShape()
{
    delete d;
}

tikz::Shape DiamondShape::type() const
{
    return tikz::Shape::ShapeDiamond;
}

void DiamondShape::adjustShapeRect(const QRectF & textRect, QRectF & shapeRect) const
{
    // see pgflibraryshapes.geometric.code.tex

    // calculate radius of textRect
    const qreal s = node()->style()->innerSep().toPoint();
    const qreal w = textRect.width();
    const qreal h = textRect.height();

    // FIXME: /pgf/aspect is not supported right now
    const qreal d = w + h + 4 * s;
    QRectF r(-d/2, -d/2, d, d);

    if (r.width() > shapeRect.width()) {
        shapeRect.setWidth(r.width());
    }
    if (r.height() > shapeRect.height()) {
        shapeRect.setHeight(r.height());
    }
}

QPainterPath DiamondShape::shape() const
{
    const QSizeF size = drawnSize();
    const qreal rx = size.width();
    const qreal ry = size.height();

    // same start and direction as in pgf, this matters for dashed lines
    QPainterPath path;
    path.moveTo(rx, 0);
    path.lineTo(0, ry);
    path.lineTo(-rx, 0);
    path.lineTo(0, -ry);
    path.closeSubpath();
    return path;
}

QPainterPath DiamondShape::outline() const
{
    const QSizeF size = drawnSize();
    qreal rx = size.width();
    qreal ry = size.height();

    // Move the borders by half of the line width to the outside. The corners
    // move further, since they are pointed.
    if (rx > 0 && ry > 0) {
        const qreal lw = node()->style()->penWidth().toPoint() / 2.0;
        const qreal hypotenuse = std::hypot(rx, ry);
        const qreal dx = lw * hypotenuse / ry;
        const qreal dy = lw * hypotenuse / rx;
        rx += dx;
        ry += dy;
    }

    QPainterPath path;
    path.moveTo(-rx, 0);
    path.lineTo(0, ry);
    path.lineTo(rx, 0);
    path.lineTo(0, -ry);
    path.closeSubpath();
    return path;
}

QStringList DiamondShape::supportedAnchors() const
{
    // by default, just return NoAnchor
    const QStringList anchors = QStringList()
        << QString()
        << QStringLiteral("center")
        << QStringLiteral("north")
        << QStringLiteral("north east")
        << QStringLiteral("east")
        << QStringLiteral("south east")
        << QStringLiteral("south")
        << QStringLiteral("south west")
        << QStringLiteral("west")
        << QStringLiteral("north west");
    return anchors;
}

QPointF DiamondShape::anchorPos(const QString & anchor) const
{
    if (anchor.isEmpty()) {
        return QPointF(0, 0);
    }

    const QSizeF size = anchorSize();
    const qreal rx = size.width();
    const qreal ry = size.height();

    if (anchor == QStringLiteral("center")) {
        return QPointF(0, 0);
    } else if (anchor == QStringLiteral("north")) {
        return QPointF(0, ry);
    } else if (anchor == QStringLiteral("north east")) {
        return QPointF(rx, ry) * 0.5;
    } else if (anchor == QStringLiteral("east")) {
        return QPointF(rx, 0);
    } else if (anchor == QStringLiteral("south east")) {
        return QPointF(rx, -ry) * 0.5;
    } else if (anchor == QStringLiteral("south")) {
        return QPointF(0, -ry);
    } else if (anchor == QStringLiteral("south west")) {
        return QPointF(-rx, -ry) * 0.5;
    } else if (anchor == QStringLiteral("west")) {
        return QPointF(-rx, 0);
    } else if (anchor == QStringLiteral("north west")) {
        return QPointF(-rx, ry) * 0.5;
    }

    tikz::warn("The shape 'diamond' does not support anchor '" + anchor + "'.");

    return QPointF(0, 0);
}

QPointF DiamondShape::contactPoint(const QString & anchor, qreal rad) const
{
    if (! anchor.isEmpty()) {
        return anchorPos(anchor);
    }

    const QSizeF size = anchorSize();
    const qreal rx = size.width();
    const qreal ry = size.height();
    const qreal len = qMax(rx, ry);

    // create line to intersect with
    const qreal x = std::cos(rad);
    const qreal y = std::sin(rad);
    const QLineF radLine(0, 0, len * x, len * y);

    // create 4 lines of the rect and find intersection
    const QLineF l1(-rx, 0, 0, ry);
    const QLineF l2(0, ry, rx, 0);
    const QLineF l3(rx, 0, 0, -ry);
    const QLineF l4(0, -ry, -rx, 0);

    QPointF intersectionPoint;
    if ((l1.intersects(radLine, &intersectionPoint) == QLineF::BoundedIntersection) ||
        (l2.intersects(radLine, &intersectionPoint) == QLineF::BoundedIntersection) ||
        (l3.intersects(radLine, &intersectionPoint) == QLineF::BoundedIntersection) ||
        (l4.intersects(radLine, &intersectionPoint) == QLineF::BoundedIntersection)
    ) {
        return intersectionPoint;
    }

    Q_ASSERT(false);
    return intersectionPoint;
}

QSizeF DiamondShape::anchorSize() const
{
    // see pgflibraryshapes.geometric.code.tex, \outernortheast
    const qreal sep = node()->style()->outerSep().toPoint();
    return node()->shapeRect().size() / 2.0 + QSizeF(sep, sep);
}

QSizeF DiamondShape::drawnSize() const
{
    // see pgflibraryshapes.geometric.code.tex, \backgroundpath
    const qreal sep = 1.414213 * node()->style()->outerSep().toPoint();
    return anchorSize() - QSizeF(sep, sep);
}

}
}

// kate: indent-width 4; replace-tabs on;
