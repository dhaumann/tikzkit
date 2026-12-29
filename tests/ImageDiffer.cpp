/* This file is part of the TikZKit project.
 *
 * Copyright (C) 2026 Dominik Haumann <dhaumann@kde.org>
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

#include "ImageDiffer.h"

#include <QPainter>
#include <QStringList>

#include <algorithm>

/**
 * Read the position of the TikZ coordinate (0, 0).
 */
static bool readOrigin(const QImage & image, QPointF * origin)
{
    const QStringList values = image.text("Origin").split(' ');
    if (values.size() != 2) {
        return false;
    }
    bool okX = false;
    bool okY = false;
    *origin = QPointF(values[0].toDouble(&okX), values[1].toDouble(&okY));
    return okX && okY;
}

/**
 * Returns the part @p rect of @p image. Everything outside of the image is white.
 */
static QImage placed(const QImage & image, const QRect & rect)
{
    QImage result(rect.size(), QImage::Format_RGB32);
    result.fill(Qt::white);
    QPainter painter(&result);
    painter.drawImage(-rect.topLeft(), image);
    return result;
}

static QRgb pixelAt(const QImage & image, int x, int y)
{
    return reinterpret_cast<const QRgb *>(image.constScanLine(y))[x];
}

ImageDiffer::ImageDiffer(int radius, int tolerance, int maxWrongPixels)
    : m_radius(radius)
    , m_tolerance(tolerance)
    , m_maxWrongPixels(maxWrongPixels)
{
}

QString ImageDiffer::errorString() const
{
    return m_errorString;
}

QImage ImageDiffer::diffImage() const
{
    return m_diffImage;
}

bool ImageDiffer::compare(const QString & fileName, const QString & refFileName)
{
    m_diffImage = QImage();

    const QImage image(fileName);
    const QImage refImage(refFileName);
    if (image.isNull() || refImage.isNull()) {
        m_errorString = "Cannot load " + (image.isNull() ? fileName : refFileName);
        return false;
    }
    return compare(image, refImage);
}

bool ImageDiffer::compare(const QImage & image, const QImage & refImage)
{
    m_errorString.clear();
    m_diffImage = QImage();

    QPointF origin;
    QPointF refOrigin;
    if (!readOrigin(image, &origin) || !readOrigin(refImage, &refOrigin)) {
        m_errorString = "The text 'Origin' is missing in the image";
        return false;
    }

    // align the origins, and add a border for the neighbors
    const QPoint offset = (origin - refOrigin).toPoint();
    const QRect rect = (image.rect() | refImage.rect().translated(offset))
                           .adjusted(-m_radius, -m_radius, m_radius, m_radius);
    const QImage a = placed(image, rect);
    const QImage b = placed(refImage, rect.translated(-offset));

    m_diffImage = QImage(rect.size(), QImage::Format_RGB32);
    m_diffImage.fill(Qt::white);

    int extra = 0;
    int missing = 0;
    for (int y = m_radius; y < rect.height() - m_radius; ++y) {
        auto diffLine = reinterpret_cast<QRgb *>(m_diffImage.scanLine(y));
        for (int x = m_radius; x < rect.width() - m_radius; ++x) {
            // skip the background, this is a lot faster
            if (pixelAt(a, x, y) == qRgb(255, 255, 255) && pixelAt(b, x, y) == qRgb(255, 255, 255)) {
                continue;
            }

            const bool isExtra = isWrong(a, b, x, y);
            const bool isMissing = isWrong(b, a, x, y);
            extra += isExtra;
            missing += isMissing;

            if (isExtra || isMissing) {
                diffLine[x] = qRgb(isMissing ? 255 : 0, 0, isExtra ? 255 : 0);
            } else if (isDrawn(pixelAt(a, x, y)) || isDrawn(pixelAt(b, x, y))) {
                diffLine[x] = qRgb(200, 200, 200);
            }
        }
    }

    if (extra + missing > m_maxWrongPixels) {
        m_errorString = QString("%1 wrong pixels (%2 extra, %3 missing), allowed are %4")
                            .arg(extra + missing).arg(extra).arg(missing).arg(m_maxWrongPixels);
        return false;
    }
    return true;
}

bool ImageDiffer::isWrong(const QImage & image, const QImage & other, int x, int y) const
{
    const QRgb pixel = pixelAt(image, x, y);
    if (!isDrawn(pixel)) {
        return false;
    }

    // range of the colors in the other image
    int minRed = 255, minGreen = 255, minBlue = 255;
    int maxRed = 0, maxGreen = 0, maxBlue = 0;
    for (int j = y - m_radius; j <= y + m_radius; ++j) {
        for (int i = x - m_radius; i <= x + m_radius; ++i) {
            const QRgb p = pixelAt(other, i, j);
            minRed = std::min(minRed, qRed(p));
            maxRed = std::max(maxRed, qRed(p));
            minGreen = std::min(minGreen, qGreen(p));
            maxGreen = std::max(maxGreen, qGreen(p));
            minBlue = std::min(minBlue, qBlue(p));
            maxBlue = std::max(maxBlue, qBlue(p));
        }
    }

    const auto inRange = [this](int value, int min, int max) {
        return value >= min - m_tolerance && value <= max + m_tolerance;
    };
    return !inRange(qRed(pixel), minRed, maxRed)
        || !inRange(qGreen(pixel), minGreen, maxGreen)
        || !inRange(qBlue(pixel), minBlue, maxBlue);
}

bool ImageDiffer::isDrawn(QRgb pixel) const
{
    return std::min({qRed(pixel), qGreen(pixel), qBlue(pixel)}) < 255 - m_tolerance;
}

// kate: indent-width 4; replace-tabs on;
