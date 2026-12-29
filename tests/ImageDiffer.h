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

#ifndef TIKZKIT_IMAGE_DIFFER_H
#define TIKZKIT_IMAGE_DIFFER_H

#include <QImage>
#include <QString>

/**
 * Compares two images on white background.
 *
 * The images may have different sizes. They are aligned by the text "Origin" in
 * the png files, which contains a position in pixels, e.g. "12.00 34.50".
 *
 * Each drawn pixel of one image is compared with the same pixel and its
 * neighbors in the other image: red, green and blue each have to be between the
 * darkest and the brightest value found there, plus/minus a tolerance.
 * Otherwise, the pixel is wrong. This way, anti-aliased edges may differ.
 * This is done in both directions, to find extra and missing pixels.
 *
 * Pixels that differ from white by at most the tolerance count as background.
 */
class ImageDiffer
{
public:
    /**
     * @param radius number of neighbors in each direction, 0 for none
     * @param tolerance allowed difference of each color value (0 - 255)
     * @param maxWrongPixels images with more wrong pixels are different
     */
    ImageDiffer(int radius, int tolerance, int maxWrongPixels);

    /**
     * Compare the png file @p fileName with @p refFileName. Returns false if the
     * images are different or cannot be loaded, see errorString().
     */
    bool compare(const QString & fileName, const QString & refFileName);

    /**
     * Same as above for images that are already loaded.
     */
    bool compare(const QImage & image, const QImage & refImage);

    /**
     * Description of the problem, if compare() returned false.
     */
    QString errorString() const;

    /**
     * Shows the result of compare(): correct pixels are gray, missing ones red,
     * and extra ones blue. Pixels with a wrong color can be both, i.e. purple.
     * The image is null, if the images could not be compared.
     */
    QImage diffImage() const;

private:
    /**
     * Returns true, if pixel (@p x, @p y) of @p image is drawn, but does not
     * match @p other.
     */
    bool isWrong(const QImage & image, const QImage & other, int x, int y) const;

    bool isDrawn(QRgb pixel) const;

private:
    const int m_radius;
    const int m_tolerance;
    const int m_maxWrongPixels;
    QString m_errorString;
    QImage m_diffImage;
};

#endif // TIKZKIT_IMAGE_DIFFER_H

// kate: indent-width 4; replace-tabs on;
