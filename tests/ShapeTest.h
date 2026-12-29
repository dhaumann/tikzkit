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

#ifndef TIKZKIT_SHAPE_TEST_H
#define TIKZKIT_SHAPE_TEST_H

#include <QObject>

/**
 * Creates a document for each tests/data/shapes/<name>.tkz, and writes the
 * following files to tests/data/shapes/ in the build folder:
 * - <name>.ref: generated TikZ code
 * - <name>.png: drawn by TikzKit
 * - <name>.tex.png: drawn by pdflatex, created from <name>.ref. This is slow, and
 *   can be turned off with: cmake -DSHAPE_TEST_PDFLATEX=OFF
 *
 * The TeX tools run in the subfolder tex/, which is cleared at each start.
 *
 * <name>.ref has to be equal to the one in the source folder. Then, the images
 * are compared, see ImageDiffer:
 * - <name>.png with <name>.png in the source folder: did our drawing change?
 * - <name>.png with <name>.tex.png in the source folder: do we draw like TikZ?
 * - <name>.tex.png with <name>.tex.png in the source folder: did TeX change?
 * If images differ, the differences are saved as <name>.diff.png,
 * <name>.diff-tex.png, and <name>.tex.diff.png, respectively.
 *
 * The images are cropped. To be able to align them, the text "Origin" in the
 * png file contains the position of the TikZ coordinate (0, 0) in pixels.
 *
 * To accept the generated files as new references: make update_shapes
 */
class ShapeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();

    void testParserErrors_data();
    void testParserErrors();

    void testImageDiffer_data();
    void testImageDiffer();

    void testShapes_data();
    void testShapes();
};

#endif // TIKZKIT_SHAPE_TEST_H

// kate: indent-width 4; replace-tabs on;
