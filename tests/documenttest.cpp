#include "documenttest.h"

#include <QtTest/QTest>
#include <QDebug>
#include <QTemporaryDir>
#include <QUndoStack>
#include <QUrl>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>

QTEST_MAIN(DocumentTest)

void DocumentTest::initTestCase()
{
}

void DocumentTest::cleanupTestCase()
{
}

void DocumentTest::documentTest()
{
#if 0
    tikz::core::Document doc;

    QCOMPARE(doc.toJson(), QByteArray("[  ]"));

    tikz::core::Node * node = doc.createNode();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 } ]"));

    node = doc.createNode();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 } ]"));

    doc.undoManager()->undo();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 } ]"));

    doc.undoManager()->redo();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 } ]"));

    tikz::PathType * path = doc.createPath();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 }, { \"edge\" : 3 } ]"));

    edge->setStartNode(doc.nodeFromId(1));
    edge->setEndNode(doc.nodeFromId(2));
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 1 }, { \"node\" : 2 }, { \"edge\" : 3 } ]"));

    node = doc.nodeFromId(1);
    doc.deleteNode(node);
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 2 }, { \"edge\" : 3 } ]"));

    QVERIFY(edge->startNode() == 0);
    QCOMPARE(edge->endNode(), doc.nodeFromId(2));

    doc.undoManager()->undo();
    QCOMPARE(QString(doc.toJson()), QString("[ { \"node\" : 2 }, { \"node\" : 1 }, { \"edge\" : 3 } ]"));

    QCOMPARE(edge->startNode(), doc.nodeFromId(1));
    QCOMPARE(edge->endNode(), doc.nodeFromId(2));
#endif
}

void DocumentTest::testLoadEmptyDocument()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("empty.tikzkit"));

    tikz::core::Document doc;
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QVERIFY(loaded.entities().isEmpty());
}

void DocumentTest::testLoadWithoutPaths()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("nodes.tikzkit"));

    tikz::core::Document doc;
    auto node = doc.createNode();
    node->setPos(tikz::Pos(1, 2, tikz::Unit::Centimeter));
    node->setText("text");
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(loaded.entities().size(), doc.entities().size());
    QCOMPARE(loaded.nodes().size(), 1);
    QVERIFY(loaded.paths().isEmpty());

    auto loadedNode = loaded.nodes().first().entity<tikz::core::Node>();
    QVERIFY(loadedNode);
    QCOMPARE(loadedNode->uid().id(), node->uid().id());
    QCOMPARE(loadedNode->styleUid().id(), node->styleUid().id());
    QCOMPARE(loadedNode->pos(), node->pos());
    QCOMPARE(loadedNode->text(), node->text());
}

void DocumentTest::testCreateEntityAfterLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("document.tikzkit"));

    tikz::core::Document doc;
    doc.createNode();
    doc.createNode();
    doc.createPath();
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    const auto loadedUids = loaded.entities();
    QCOMPARE(loadedUids.size(), doc.entities().size());

    // new entities must not reuse the uid of any loaded entity
    auto node = loaded.createNode();
    QVERIFY(node);
    QVERIFY(!loadedUids.contains(node->uid()));
    QVERIFY(!loadedUids.contains(node->styleUid()));
    QCOMPARE(loaded.entities().size(), loadedUids.size() + 2);
}

// kate: indent-width 4; replace-tabs on;
