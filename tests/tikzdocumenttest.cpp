#include "tikzdocumenttest.h"

#include <QtTest/QTest>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QToolTip>
#include <QTreeWidget>
#include <QtTreePropertyBrowser>
#include <QUndoStack>

#include <tikz/core/Document.h>
#include <tikz/core/Node.h>
#include <tikz/core/Path.h>
#include <tikz/core/Style.h>
#include <tikz/core/UndoSetProperty.h>

#include <tikz/ui/Editor.h>
#include <tikz/ui/Document.h>
#include <tikz/ui/NodeItem.h>
#include <tikz/ui/PropertyBrowser.h>

QTEST_MAIN(TikzDocumentTest)

void TikzDocumentTest::initTestCase()
{
    // ../data/properties.json is loaded relative to the current directory
    QVERIFY(QDir::setCurrent(QFileInfo(QFINDTESTDATA("tikzdocumenttest.cpp")).absolutePath()));
}

void TikzDocumentTest::cleanupTestCase()
{
}

void TikzDocumentTest::documentTest()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);

    tikz::ui::NodeItem * node = doc->createNodeItem();

    Q_ASSERT(node != nullptr);

//     tikz::core::Node * node = doc.createNode();
}

void TikzDocumentTest::testRenameInPropertyBrowser()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);
    auto node = doc->createNodeItem()->node();
    auto other = doc->createNodeItem()->node();
    QCOMPARE(node->objectName(), QString("n1"));
    QCOMPARE(other->objectName(), QString("n2"));
    const QString styleName = node->style()->objectName();

    tikz::ui::PropertyBrowser browser;
    browser.setItem(node->uid());
    browser.show();

    auto tree = browser.findChild<QTreeWidget *>();
    QVERIFY(tree);
    const auto items = tree->findItems("Name", Qt::MatchExactly);
    QCOMPARE(items.size(), 1);
    auto item = items.first();
    QCOMPARE(item->text(1), QString("n1"));

    auto type = [&](const QString & text) {
        tree->editItem(item, 1);
        auto editor = tree->findChild<QLineEdit *>();
        QVERIFY(editor);
        editor->selectAll();
        QTest::keyClicks(editor, text);
        QCOMPARE(editor->text(), text);
        QTest::keyClick(editor, Qt::Key_Return);
        QTRY_VERIFY(!tree->findChild<QLineEdit *>());
    };

    // starts with the name of the other node, which is fine while typing
    type("n2nd");
    QCOMPARE(node->objectName(), QString("n2nd"));
    QCOMPARE(item->text(1), QString("n2nd"));
    // the name of the style is not affected
    QCOMPARE(node->style()->objectName(), styleName);

    // rejected names: the old name is shown again
    for (const QString & name : {"n2", "a.b"}) {
        type(name);
        QCOMPARE(node->objectName(), QString("n2nd"));
        QCOMPARE(item->text(1), QString("n2nd"));
        QTRY_VERIFY(QToolTip::text().contains("name"));
        QVERIFY(QToolTip::isVisible());
        QToolTip::hideText();
    }

    // a single undo step for the whole name
    doc->undo();
    QCOMPARE(node->objectName(), QString("n1"));

    // the document has no name
    browser.setItem(doc->uid());
    QVERIFY(tree->findItems("Name", Qt::MatchExactly).isEmpty());
}

void TikzDocumentTest::testPropertyBrowserUndoRedo()
{
    auto doc = tikz::ui::Editor::instance()->createDocument(nullptr);
    auto node = doc->createNodeItem()->node();
    const auto uid = node->uid();

    tikz::ui::PropertyBrowser browser;
    browser.setItem(uid);
    auto tree = browser.findChild<QTreeWidget *>();
    QVERIFY(tree);

    auto item = [tree](const QString & title) {
        const auto items = tree->findItems(title, Qt::MatchExactly);
        return items.size() == 1 ? items.first() : nullptr;
    };
    QVERIFY(item("Name"));
    QVERIFY(item("Line Width"));
    const QString oldWidth = item("Line Width")->text(1);

    // whether a property is marked as modified, i.e. shown in bold
    auto propertyBrowser = browser.findChild<QtTreePropertyBrowser *>();
    QVERIFY(propertyBrowser);
    auto isModified = [propertyBrowser](const QString & title) {
        for (auto property : propertyBrowser->properties()) {
            if (property->propertyName() == title) {
                return property->isModified();
            }
        }
        return false;
    };
    QVERIFY(!isModified("Line Width"));

    // name
    QVERIFY(doc->renameEntity(uid, "server"));
    QCOMPARE(item("Name")->text(1), QString("server"));
    doc->undo();
    QCOMPARE(item("Name")->text(1), QString("n1"));
    // showing the values must not add undo items, i.e. redo is still possible
    QVERIFY(doc->redoAvailable());
    doc->redo();
    QCOMPARE(item("Name")->text(1), QString("server"));

    // style property, including whether it is marked as modified
    doc->addUndoItem(new tikz::core::UndoSetProperty(node->style()->uid(), "lineWidth",
        QVariant::fromValue(tikz::Value(3, tikz::Unit::Point))));
    QVERIFY(item("Line Width")->text(1) != oldWidth);
    QVERIFY(isModified("Line Width"));
    const QString newWidth = item("Line Width")->text(1);
    doc->undo();
    QCOMPARE(item("Line Width")->text(1), oldWidth);
    QVERIFY(!isModified("Line Width"));
    QVERIFY(doc->redoAvailable());
    doc->redo();
    QCOMPARE(item("Line Width")->text(1), newWidth);

    // the text opacity shows the fill opacity, unless it is set
    QVERIFY(item("Text Opacity"));
    node->style()->setFillOpacity(0.4);
    QCOMPARE(item("Text Opacity")->text(1), item("Fill Opacity")->text(1));
    QVERIFY(!isModified("Text Opacity"));
    node->style()->setTextOpacity(1.0);
    QVERIFY(item("Text Opacity")->text(1) != item("Fill Opacity")->text(1));
    QVERIFY(isModified("Text Opacity"));
    node->style()->unsetTextOpacity();
    node->style()->unsetFillOpacity();

    // undo and redo delete and recreate the node
    while (doc->undoAvailable()) {
        doc->undo();
    }
    QVERIFY(!doc->entity(uid));
    while (doc->redoAvailable()) {
        doc->redo();
    }
    QVERIFY(doc->entity(uid));
    QCOMPARE(item("Name")->text(1), QString("server"));
    QCOMPARE(item("Line Width")->text(1), newWidth);

    // deleting the document while its node is still shown
    delete doc;
}

// kate: indent-width 4; replace-tabs on;
