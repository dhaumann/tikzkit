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

#include "ShapeTest.h"
#include "ImageDiffer.h"
#include "ShapeParser.h"

#include <tikz/core/Node.h>
#include <tikz/core/PropertyManager.h>

#include <tikz/ui/Document.h>
#include <tikz/ui/NodeItem.h>
#include <tikz/ui/PathItem.h>

#include <QtTest/QTest>
#include <QColorSpace>
#include <QDir>
#include <QGraphicsScene>
#include <QImage>
#include <QPainter>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <cmath>

QTEST_MAIN(ShapeTest)

// resolution of the images. The factor converts from pt to pixels.
static const int s_dpi = 300;
static const qreal s_scale = s_dpi / 72.27;

// white border in pt around the drawing before cropping, so that nothing is cut off
static const qreal s_border = 20;

// all TeX tools run in this folder, since they create a lot of files
static const QString s_texDir = QStringLiteral(SHAPES_BUILD_DIR "/tex");

// The same program draws the same pixels. Only allow rounding differences.
static const ImageDiffer s_strictDiffer(0, 8, 0);

// TikzKit and TeX use different anti-aliasing. All correct images had at most 3
// wrong pixels, whereas a single misplaced edge has more than 200.
static const ImageDiffer s_texDiffer(1, 64, 10);

static bool writeFile(const QString & fileName, const QString & text)
{
    QFile file(fileName);
    return file.open(QIODevice::WriteOnly | QIODevice::Text) && file.write(text.toUtf8()) >= 0;
}

/**
 * Run @p program in @p workingDir. Returns the exit code, or -1 on failure.
 */
static int run(const QString & program, const QStringList & args, const QString & workingDir, QString * output)
{
    QProcess process;
    process.setWorkingDirectory(workingDir);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start(program, args);
    const bool finished = process.waitForFinished(60000);
    *output = QString::fromUtf8(process.readAll());
    if (!finished || process.exitStatus() != QProcess::NormalExit) {
        *output += process.errorString();
        return -1;
    }
    return process.exitCode();
}

/**
 * Remove the white border of @p image and save it. @p origin is the position of
 * the TikZ coordinate (0, 0) in @p image.
 */
static bool saveCropped(const QImage & image, const QPointF & origin, const QString & fileName)
{
    const QImage rgb = image.convertToFormat(QImage::Format_RGB32);
    QRect rect;
    for (int y = 0; y < rgb.height(); ++y) {
        auto line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
        for (int x = 0; x < rgb.width(); ++x) {
            if (line[x] != qRgb(255, 255, 255)) {
                rect |= QRect(x, y, 1, 1);
            }
        }
    }
    if (rect.isEmpty()) {
        qWarning() << "Nothing drawn:" << fileName;
        return false;
    }

    QImage cropped = rgb.copy(rect);
    cropped.setColorSpace(QColorSpace()); // no color profile, all images are sRGB
    const QPointF pos = origin - rect.topLeft();
    cropped.setText("Origin", QString("%1 %2").arg(pos.x(), 0, 'f', 2).arg(pos.y(), 0, 'f', 2));
    return cropped.save(fileName);
}

/**
 * Draw @p doc with TikzKit.
 */
static bool renderScene(tikz::ui::Document * doc, const QString & fileName)
{
    QGraphicsScene * scene = nullptr;
    QRectF rect;
    for (auto item : doc->nodeItems()) {
        scene = item->scene();
        rect |= item->sceneBoundingRect();
    }
    for (auto item : doc->pathItems()) {
        scene = item->scene();
        rect |= item->sceneBoundingRect();
    }
    if (!scene) {
        qWarning() << "Empty document:" << fileName;
        return false;
    }

    // align the origin with the pixel grid
    const int left = std::floor((rect.left() - s_border) * s_scale);
    const int right = std::ceil((rect.right() + s_border) * s_scale);
    const int bottom = std::floor((rect.top() - s_border) * s_scale);
    const int top = std::ceil((rect.bottom() + s_border) * s_scale);
    const QSize size(right - left, top - bottom);

    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    // the y axis of TikZ points upwards
    painter.translate(0, size.height());
    painter.scale(1, -1);
    scene->render(&painter, QRectF(QPointF(0, 0), size),
                  QRectF(left / s_scale, bottom / s_scale, size.width() / s_scale, size.height() / s_scale));
    painter.end();

    return saveCropped(image, QPointF(-left, top), fileName);
}

/**
 * Draw @p tikzCode with pdflatex. The files in the tex folder are called @p name.
 */
static bool renderTex(const QString & tikzCode, const QString & name, const QString & fileName)
{
    const QDir dir(s_texDir);
    const QString texCode = QString(R"(\documentclass[border=%1pt]{standalone}
\renewcommand*{\familydefault}{\sfdefault}
\usepackage{amsmath}
\usepackage{amssymb}
\usepackage{amsfonts}
\usepackage{tikz}
\usetikzlibrary{shapes,arrows}
\makeatletter
\tikzset{every picture/.append style={execute at end picture={
    \typeout{TikzKit: \the\pgf@picminx, \the\pgf@picmaxy;}}}}
\makeatother
\begin{document}
\small
%2
\end{document}
)").arg(s_border).arg(tikzCode);

    if (!writeFile(dir.filePath(name + ".tex"), texCode)) {
        qWarning() << "Cannot write" << dir.filePath(name + ".tex");
        return false;
    }

    QString output;
    if (run("pdflatex", {"-halt-on-error", "-interaction=nonstopmode", name + ".tex"}, dir.path(), &output) != 0) {
        qWarning().noquote() << "pdflatex failed:\n" << output;
        return false;
    }

    // upper left corner of the picture without border
    static const QRegularExpression re("TikzKit: (-?[\\d.]+)pt, (-?[\\d.]+)pt;");
    const auto match = re.match(output);
    if (!match.hasMatch()) {
        qWarning() << "Position of the picture not found in the output of pdflatex";
        return false;
    }
    const QPointF origin(s_border - match.captured(1).toDouble(), s_border + match.captured(2).toDouble());

    if (run("pdftocairo", {"-png", "-singlefile", "-r", QString::number(s_dpi), name + ".pdf", name},
            dir.path(), &output) != 0) {
        qWarning().noquote() << "pdftocairo failed:\n" << output;
        return false;
    }

    return saveCropped(QImage(dir.filePath(name + ".png")), origin * s_scale, fileName);
}

/**
 * Compare the image @p fileName with @p refFileName. Returns an empty string if
 * they match. Otherwise, the differences are saved to @p diffFileName.
 */
static QString compareImages(ImageDiffer differ, const QString & fileName, const QString & refFileName,
                             const QString & diffFileName)
{
    if (!QFile::exists(refFileName)) {
        return refFileName + " is missing. Run ShapeTest with -DSHAPE_TEST_PDFLATEX=ON, then: make update_shapes\n";
    }
    if (differ.compare(fileName, refFileName)) {
        return QString();
    }

    QString error = QString("%1\n    image:     %2\n    reference: %3\n")
                        .arg(differ.errorString(), fileName, refFileName);
    if (differ.diffImage().save(diffFileName)) {
        error += "    diff:      " + diffFileName + '\n';
    }
    return error;
}

static bool hasProgram(const QString & program)
{
    return !QStandardPaths::findExecutable(program).isEmpty();
}

void ShapeTest::initTestCase()
{
    // load ../data/properties.json, which is relative to the current folder
    QVERIFY(QDir::setCurrent(SHAPES_SOURCE_DIR "/../.."));
    QVERIFY(tikz::core::propertyManager().info("text").isValid());

    // start with an empty tex folder, so that old files are never used
    QVERIFY(QDir(s_texDir).removeRecursively());
    QVERIFY(QDir().mkpath(s_texDir));

    // the text of nodes creates temporary files in the current folder
    QVERIFY(QDir::setCurrent(s_texDir));
}

void ShapeTest::testParserErrors_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("error");

    QTest::newRow("unknown block") << "nodes a" << ":1: Expected 'document'";
    QTest::newRow("no block") << "# comment\n\nshape = circle" << ":3: Property 'shape' outside";
    QTest::newRow("unknown property") << "node a\nshapes = circle" << ":2: Unknown property 'shapes'";
    QTest::newRow("internal property") << "node a\nuid = 3" << ":2: Unknown property 'uid'";
    QTest::newRow("node property in edge") << "edge (0cm, 0cm) -> (1cm, 0cm)\ntext = a" << ":2: Unknown property 'text'";
    QTest::newRow("invalid enum") << "node a\nshape = circel" << ":2: Invalid value 'circel'";
    QTest::newRow("invalid color") << "node a\nfillColor = redd" << ":2: Invalid value 'redd'";
    QTest::newRow("missing unit") << "node a\nlineWidth = 3" << ":2: Invalid value '3'";
    QTest::newRow("invalid position") << "node a\npos = (1cm 2cm)" << ":2: Invalid value '(1cm 2cm)'";
    QTest::newRow("duplicate node") << "node a\nnode a" << ":2: Invalid node name 'a'";
    QTest::newRow("unknown node") << "node a\nedge a -> b" << ":2: Unknown node 'b'";
    QTest::newRow("unknown anchor") << "node a\nedge a -> a.top" << ":2: Unknown anchor 'top'";
    QTest::newRow("incomplete edge") << "node a\nedge a" << ":2: Expected 'edge start -> end'";
}

void ShapeTest::testParserErrors()
{
    QFETCH(QString, text);
    QFETCH(QString, error);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString fileName = dir.filePath("error.tkz");
    QVERIFY(writeFile(fileName, text));

    ShapeParser parser;
    QVERIFY(!parser.parse(fileName));
    QVERIFY2(parser.errorString().startsWith(fileName + error), qPrintable(parser.errorString()));
}

void ShapeTest::testImageDiffer_data()
{
    QTest::addColumn<QRect>("rect");
    QTest::addColumn<QColor>("color");
    QTest::addColumn<QString>("origin");
    QTest::addColumn<bool>("strictResult");
    QTest::addColumn<bool>("texResult");

    // the reference is a black rectangle (10, 10, 20 x 20), with the origin at (5, 5)
    const QRect rect(10, 10, 20, 20);
    QTest::newRow("equal") << rect << QColor(0, 0, 0) << "5 5" << true << true;
    QTest::newRow("rounding") << rect << QColor(8, 8, 8) << "5 5" << true << true;
    QTest::newRow("similar color") << rect << QColor(0, 0, 60) << "5 5" << false << true;
    QTest::newRow("wrong color") << rect << QColor(0, 0, 80) << "5 5" << false << false;
    QTest::newRow("moved by 1") << rect.translated(1, 0) << QColor(0, 0, 0) << "5 5" << false << true;
    QTest::newRow("moved by 2") << rect.translated(2, 0) << QColor(0, 0, 0) << "5 5" << false << false;
    QTest::newRow("moved with origin") << rect.translated(7, 3) << QColor(0, 0, 0) << "12 8" << true << true;
    QTest::newRow("too large") << rect.adjusted(0, 0, 2, 0) << QColor(0, 0, 0) << "5 5" << false << false;
    QTest::newRow("too small") << rect.adjusted(0, 0, -2, 0) << QColor(0, 0, 0) << "5 5" << false << false;
    QTest::newRow("nothing drawn") << QRect() << QColor(0, 0, 0) << "5 5" << false << false;
    QTest::newRow("no origin") << rect << QColor(0, 0, 0) << QString() << false << false;
}

void ShapeTest::testImageDiffer()
{
    QFETCH(QRect, rect);
    QFETCH(QColor, color);
    QFETCH(QString, origin);
    QFETCH(bool, strictResult);
    QFETCH(bool, texResult);

    const auto createImage = [](const QRect & rect, const QColor & color, const QString & origin) {
        QImage image(50, 40, QImage::Format_RGB32);
        image.fill(Qt::white);
        QPainter(&image).fillRect(rect, color);
        image.setText("Origin", origin);
        return image;
    };
    const QImage refImage = createImage(QRect(10, 10, 20, 20), Qt::black, "5 5");
    const QImage image = createImage(rect, color, origin);

    ImageDiffer strictDiffer(s_strictDiffer);
    QCOMPARE(strictDiffer.compare(image, refImage), strictResult);
    QCOMPARE(strictDiffer.errorString().isEmpty(), strictResult);

    ImageDiffer texDiffer(s_texDiffer);
    QCOMPARE(texDiffer.compare(image, refImage), texResult);
    QCOMPARE(texDiffer.errorString().isEmpty(), texResult);
}

void ShapeTest::testShapes_data()
{
    QTest::addColumn<QString>("name");

    const auto files = QDir(SHAPES_SOURCE_DIR).entryInfoList({"*.tkz"}, QDir::Files, QDir::Name);
    QVERIFY(!files.isEmpty());
    for (const auto & file : files) {
        QTest::newRow(qPrintable(file.completeBaseName())) << file.completeBaseName();
    }
}

void ShapeTest::testShapes()
{
    QFETCH(QString, name);

    const QString source = QDir(SHAPES_SOURCE_DIR).filePath(name);
    const QString build = QDir(SHAPES_BUILD_DIR).filePath(name);

    // never keep results of previous runs
    for (const char * suffix : {".ref", ".png", ".tex.png", ".diff.png", ".diff-tex.png", ".tex.diff.png"}) {
        QFile::remove(build + suffix);
    }

    ShapeParser parser;
    const auto doc = parser.parse(source + ".tkz");
    QVERIFY2(doc, qPrintable(parser.errorString()));

    const QString tikzCode = doc->tikzCode();
    QVERIFY(writeFile(build + ".ref", tikzCode));

    // the text of nodes is created in the background by latex and dvisvgm
    for (auto item : doc->nodeItems()) {
        if (!item->node()->text().isEmpty()) {
            if (!hasProgram("latex") || !hasProgram("dvisvgm")) {
                QSKIP("latex and dvisvgm are required for text");
            }
            QCOMPARE(item->childItems().size(), 1);
            QTRY_VERIFY_WITH_TIMEOUT(item->childItems().first()->boundingRect().width() > 1, 30000);
        }
    }
    QVERIFY(renderScene(doc.get(), build + ".png"));

    if (!SHAPES_PDFLATEX) {
        // disabled by the CMake option SHAPE_TEST_PDFLATEX
    } else if (hasProgram("pdflatex") && hasProgram("pdftocairo")) {
        QVERIFY(renderTex(tikzCode, name, build + ".tex.png"));
    } else {
        qInfo() << "pdflatex or pdftocairo not found, not creating" << name + ".tex.png";
    }

    // compare the TikZ code
    QVERIFY2(QFile::exists(source + ".ref"),
             qPrintable(source + ".ref is missing. Check the generated files, then run: make update_shapes"));
    QString output;
    const int exitCode = run("diff", {"-u", source + ".ref", build + ".ref"}, SHAPES_BUILD_DIR, &output);
    QVERIFY2(exitCode == 0, qPrintable("diff of the TikZ code:\n" + output));

    // Compare the images. The TikZ code did not change, so the TeX image in the
    // source folder is up to date, even if pdflatex is disabled.
    QString errors;
    QString error = compareImages(s_strictDiffer, build + ".png", source + ".png", build + ".diff.png");
    if (!error.isEmpty()) {
        errors += "\nThe drawing changed: " + error;
    }
    error = compareImages(s_texDiffer, build + ".png", source + ".tex.png", build + ".diff-tex.png");
    if (!error.isEmpty()) {
        errors += "\nThe drawing differs from TeX: " + error;
    }
    if (QFile::exists(build + ".tex.png")) {
        error = compareImages(s_strictDiffer, build + ".tex.png", source + ".tex.png", build + ".tex.diff.png");
        if (!error.isEmpty()) {
            errors += "\nThe output of TeX changed: " + error;
        }
    }
    QVERIFY2(errors.isEmpty(), qPrintable(errors));
}

// kate: indent-width 4; replace-tabs on;
