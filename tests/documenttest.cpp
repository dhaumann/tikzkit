#include "documenttest.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QUndoStack>
#include <QUrl>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/EdgePath.h>
#include <tikz/core/MetaPos.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/UndoSetProperty.h>

QTEST_MAIN(DocumentTest)

void DocumentTest::initTestCase()
{
    // ../data/properties.json is loaded relative to the current directory
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("documenttest.cpp")).absolutePath()));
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

void DocumentTest::testEntityOrderAfterLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("order.tikzkit"));

    tikz::core::Document doc;
    QVector<qint64> nodeIds;
    QVector<qint64> pathIds;
    for (int i = 0; i < 20; ++i) {
        auto node = doc.createNode();
        node->setText(QString("text %1").arg(i));
        nodeIds.append(node->uid().id());
        pathIds.append(doc.createPath()->uid().id());
    }
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));

    auto toIds = [](const QVector<tikz::core::Uid> & uids) {
        QVector<qint64> ids;
        for (const auto & uid : uids) {
            ids.append(uid.id());
        }
        return ids;
    };
    QCOMPARE(toIds(doc.nodes()), nodeIds);
    QCOMPARE(toIds(doc.paths()), pathIds);
    QCOMPARE(toIds(loaded.nodes()), nodeIds);
    QCOMPARE(toIds(loaded.paths()), pathIds);
    QCOMPARE(loaded.tikzCode(), doc.tikzCode());
}

void DocumentTest::testTikzCodeNodeNames()
{
    tikz::core::Document doc;
    auto a = doc.createNode();
    auto b = doc.createNode();
    auto c = doc.createNode();
    a->setText("a");
    b->setText("b");
    c->setText("c");

    auto edge = qobject_cast<tikz::core::EdgePath *>(doc.createPath());
    QVERIFY(edge);
    edge->setStartNode(b);
    edge->setEndNode(c);
    edge->setEndAnchor("north east");

    // by default, nodes are named n1, n2, n3, ..., independent of their Uid
    QString code = doc.tikzCode();
    QVERIFY(code.contains("(n1) at (0pt, 0pt) {a};"));
    QVERIFY(code.contains("(n2) at (0pt, 0pt) {b};"));
    QVERIFY(code.contains("(n3) at (0pt, 0pt) {c};"));
    QVERIFY(code.contains("(n2) -- (n3.north east);"));

    // coordinates that do not refer to a node are not affected
    edge->setStartPos(tikz::Pos(1, 2, tikz::Unit::Centimeter));
    QVERIFY(doc.tikzCode().contains("(1cm, 2cm) -- (n3.north east);"));
    edge->setStartNode(b);

    // deleting a node does not rename other nodes
    const auto uid = a->uid();
    doc.deleteEntity(a);
    code = doc.tikzCode();
    QVERIFY(!code.contains("(n1)"));
    QVERIFY(code.contains("(n2) at (0pt, 0pt) {b};"));
    QVERIFY(code.contains("(n3) at (0pt, 0pt) {c};"));
    QVERIFY(code.contains("(n2) -- (n3.north east);"));

    // undo restores the name
    doc.undo();
    QCOMPARE(uid.entity<tikz::core::Node>()->objectName(), QString("n1"));

    // a new node gets the first free name
    doc.deleteEntity(b);
    QCOMPARE(doc.createNode()->objectName(), QString("n2"));
    QCOMPARE(doc.createNode()->objectName(), QString("n4"));

    // changing the name updates the document
    QSignalSpy spy(&doc, &tikz::core::Document::changed);
    c->setObjectName("server");
    QVERIFY(spy.count() > 0);
    QVERIFY(doc.tikzCode().contains("(server) at (0pt, 0pt) {c};"));
    QVERIFY(doc.tikzCode().contains("(server.north east);"));
}

void DocumentTest::testNodeNamesAfterLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("names.tikzkit"));

    // nodes "n2", "n3" and "server"
    tikz::core::Document doc;
    auto first = doc.createNode();
    doc.createNode();
    doc.createNode();
    doc.createNode()->setObjectName("server");
    doc.deleteEntity(first);
    QVERIFY(doc.saveAs(url));

    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QStringList names;
    for (const auto & uid : loaded.nodes()) {
        names.append(uid.entity()->objectName());
    }
    QCOMPARE(names, QStringList({"n2", "n3", "server"}));
}

void DocumentTest::testRenameEntity()
{
    tikz::core::Document doc;
    auto a = doc.createNode();
    auto b = doc.createNode();
    auto path = doc.createPath();
    QString error;

    // valid names, with undo and redo
    QVERIFY(doc.renameEntity(a->uid(), " web server_1-a ", &error));
    QVERIFY(error.isEmpty());
    QCOMPARE(a->objectName(), QString("web server_1-a"));
    QVERIFY(doc.tikzCode().contains("(web server_1-a) at"));
    doc.undo();
    QCOMPARE(a->objectName(), QString("n1"));
    doc.redo();
    QCOMPARE(a->objectName(), QString("web server_1-a"));

    // empty, duplicate and invalid names are rejected
    for (const QString & name : {"", "  ", "n2", "a.b", "a,b", "a:b", "(a", "a)", "a|b", "a{", "a%", "a\\b", "a\nb"}) {
        error.clear();
        QVERIFY2(!doc.renameEntity(a->uid(), name, &error), qPrintable(name));
        QVERIFY(!error.isEmpty());
        QCOMPARE(a->objectName(), QString("web server_1-a"));
    }

    // rejected names do not add undo items
    doc.undo();
    QCOMPARE(a->objectName(), QString("n1"));

    // keeping the name is fine, and does not add an undo item
    QVERIFY(doc.redoAvailable());
    QVERIFY(doc.renameEntity(a->uid(), "n1"));
    QVERIFY(doc.redoAvailable());

    // names are only unique per entity type, and only nodes need a name
    QVERIFY(doc.renameEntity(path->uid(), b->objectName()));
    QVERIFY(doc.renameEntity(path->uid(), ""));
    QVERIFY(path->objectName().isEmpty());

    // the document has no name
    QVERIFY(!doc.renameEntity(doc.uid(), "document"));
}

void DocumentTest::testTextOpacity()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QUrl url = QUrl::fromLocalFile(dir.filePath("opacity.tikzkit"));

    tikz::core::Document doc;
    auto style = doc.createNode()->style();
    QCOMPARE(style->textOpacity(), 1.0);

    // by default, the text uses the fill opacity
    style->setFillOpacity(0.4);
    QCOMPARE(style->textOpacity(), 0.4);
    QVERIFY(!style->textOpacitySet());
    QVERIFY(!doc.tikzCode().contains("text opacity"));

    // the text opacity of the document has precedence over the fill opacity of the node
    doc.style()->setTextOpacity(0.2);
    QCOMPARE(style->textOpacity(), 0.2);

    // the own text opacity has precedence over everything else
    doc.addUndoItem(new tikz::core::UndoSetProperty(style->uid(), "textOpacity", 0.7));
    QCOMPARE(style->textOpacity(), 0.7);
    QVERIFY(doc.tikzCode().contains("text opacity=0.7"));
    doc.undo();
    QCOMPARE(style->textOpacity(), 0.2);
    QVERIFY(!style->textOpacitySet());
    doc.redo();
    QCOMPARE(style->textOpacity(), 0.7);

    // load and save
    QVERIFY(doc.saveAs(url));
    tikz::core::Document loaded;
    QVERIFY(loaded.load(url));
    QCOMPARE(loaded.style()->textOpacity(), 0.2);
    QCOMPARE(loaded.nodes().first().entity<tikz::core::Node>()->style()->textOpacity(), 0.7);

    style->unsetTextOpacity();
    doc.style()->unsetTextOpacity();
    QCOMPARE(style->textOpacity(), 0.4);
}

// kate: indent-width 4; replace-tabs on;
