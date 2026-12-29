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

#include "ShapeParser.h"

#include <tikz/core/EdgePath.h>
#include <tikz/core/Node.h>
#include <tikz/core/Pos.h>
#include <tikz/core/Style.h>
#include <tikz/core/Value.h>

#include <tikz/ui/Document.h>
#include <tikz/ui/Editor.h>
#include <tikz/ui/NodeItem.h>

#include <QColor>
#include <QFile>
#include <QMetaEnum>
#include <QMetaProperty>
#include <QRegularExpression>
#include <QTextStream>

// The conversion functions return an invalid QVariant, if the text is not valid.
// They check the text first, since e.g. Value::fromString() and toEnum() assert.

static QVariant toValue(const QString & text)
{
    static const QRegularExpression re("^[-+]?(\\d+\\.?\\d*|\\.\\d+)\\s*(pt|mm|cm|in)$");
    return re.match(text).hasMatch() ? QVariant::fromValue(tikz::Value::fromString(text)) : QVariant();
}

static QVariant toPos(const QString & text)
{
    static const QRegularExpression re("^\\(([^,()]+),([^,()]+)\\)$");
    const auto match = re.match(text);
    const QVariant x = toValue(match.captured(1).trimmed());
    const QVariant y = toValue(match.captured(2).trimmed());
    if (!x.isValid() || !y.isValid()) {
        return QVariant();
    }
    return QVariant::fromValue(tikz::Pos(x.value<tikz::Value>(), y.value<tikz::Value>()));
}

template <typename T>
static QVariant enumFromTikz(const QString & text)
{
    const auto metaEnum = QMetaEnum::fromType<T>();
    for (int i = 0; i < metaEnum.keyCount(); ++i) {
        const T value = static_cast<T>(metaEnum.value(i));
        if (tikz::toString(value) == text) {
            return QVariant::fromValue(value);
        }
    }
    return QVariant();
}

static QVariant toVariant(QMetaType type, const QString & text)
{
    if (type == QMetaType::fromType<QString>()) {
        return text;
    } else if (type == QMetaType::fromType<bool>()) {
        return text == "true" ? QVariant(true) : text == "false" ? QVariant(false) : QVariant();
    } else if (type == QMetaType::fromType<qreal>()) {
        bool ok = false;
        const qreal number = text.toDouble(&ok);
        return ok ? QVariant(number) : QVariant();
    } else if (type == QMetaType::fromType<QColor>()) {
        const QColor color(text);
        return color.isValid() ? QVariant(color) : QVariant();
    } else if (type == QMetaType::fromType<tikz::Value>()) {
        return toValue(text);
    } else if (type == QMetaType::fromType<tikz::Pos>()) {
        return toPos(text);
    } else if (type == QMetaType::fromType<tikz::Shape>()) {
        return enumFromTikz<tikz::Shape>(text);
    } else if (type == QMetaType::fromType<tikz::PenStyle>()) {
        return enumFromTikz<tikz::PenStyle>(text);
    } else if (type == QMetaType::fromType<tikz::Arrow>()) {
        return enumFromTikz<tikz::Arrow>(text);
    } else if (type == QMetaType::fromType<tikz::TextAlignment>()) {
        return enumFromTikz<tikz::TextAlignment>(text);
    }
    return QVariant();
}

std::unique_ptr<tikz::ui::Document> ShapeParser::parse(const QString & fileName)
{
    m_nodes.clear();
    m_entity = nullptr;
    m_style = nullptr;
    m_error.clear();

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = fileName + ": " + file.errorString();
        return nullptr;
    }

    std::unique_ptr<tikz::ui::Document> doc(tikz::ui::Editor::instance()->createDocument(nullptr));
    m_doc = doc.get();

    QTextStream stream(&file);
    for (int lineNumber = 1; !stream.atEnd(); ++lineNumber) {
        const QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }

        if (!parseLine(line)) {
            m_error = QString("%1:%2: %3").arg(fileName).arg(lineNumber).arg(m_error);
            return nullptr;
        }
    }

    return doc;
}

QString ShapeParser::errorString() const
{
    return m_error;
}

bool ShapeParser::fail(const QString & error)
{
    m_error = error;
    return false;
}

bool ShapeParser::parseLine(const QString & line)
{
    // properties first, since e.g. the text of a node may contain anything
    static const QRegularExpression property("^(\\w+)\\s*=\\s*(.*)$");
    const auto match = property.match(line);
    if (match.hasMatch()) {
        return parseProperty(match.captured(1), match.captured(2));
    }

    if (line == "document") {
        m_entity = nullptr;
        m_style = m_doc->style();
        return true;
    } else if (line.startsWith("node ")) {
        return parseNode(line.mid(5).trimmed());
    } else if (line.startsWith("edge ")) {
        return parseEdge(line.mid(5).trimmed());
    }

    return fail(QString("Expected 'document', 'node', 'edge' or 'key = value', got '%1'").arg(line));
}

bool ShapeParser::parseNode(const QString & name)
{
    auto node = m_doc->createNode();
    QString error;
    if (!m_doc->renameEntity(node->uid(), name, &error)) {
        return fail(QString("Invalid node name '%1': %2").arg(name, error));
    }

    m_nodes.insert(name, node);
    m_entity = node;
    m_style = node->style();
    return true;
}

bool ShapeParser::parseEdge(const QString & definition)
{
    const QStringList ends = definition.split("->");
    if (ends.size() != 2) {
        return fail("Expected 'edge start -> end'");
    }

    auto edge = qobject_cast<tikz::core::EdgePath *>(m_doc->createPath());
    Q_ASSERT(edge);

    for (int i = 0; i < 2; ++i) {
        const bool isStart = i == 0;
        const QString end = ends[i].trimmed();

        // either a coordinate...
        if (end.startsWith('(')) {
            const QVariant pos = toPos(end);
            if (!pos.isValid()) {
                return fail(QString("Invalid position '%1'").arg(end));
            }
            isStart ? edge->setStartPos(pos.value<tikz::Pos>())
                    : edge->setEndPos(pos.value<tikz::Pos>());
            continue;
        }

        // ... or a node with an optional anchor
        const QString name = end.section('.', 0, 0);
        const QString anchor = end.section('.', 1);
        auto node = m_nodes.value(name);
        if (!node) {
            return fail(QString("Unknown node '%1'").arg(name));
        }
        for (auto item : m_doc->nodeItems()) {
            if (item->node() == node && !item->supportedAnchors().contains(anchor)) {
                return fail(QString("Unknown anchor '%1' of node '%2'").arg(anchor, name));
            }
        }
        isStart ? edge->setStartNode(node) : edge->setEndNode(node);
        isStart ? edge->setStartAnchor(anchor) : edge->setEndAnchor(anchor);
    }

    m_entity = nullptr;
    m_style = edge->style();
    return true;
}

bool ShapeParser::parseProperty(const QString & key, const QString & value)
{
    if (!m_style) {
        return fail(QString("Property '%1' outside of 'document', 'node' or 'edge'").arg(key));
    }

    // these are set by the parser itself
    if (key != "uid" && key != "style" && key != "objectName" && key != "parentStyle") {
        for (QObject * object : {static_cast<QObject *>(m_entity), static_cast<QObject *>(m_style)}) {
            const int index = object ? object->metaObject()->indexOfProperty(key.toLatin1().constData()) : -1;
            if (index < 0) {
                continue;
            }

            const auto property = object->metaObject()->property(index);
            const QVariant variant = toVariant(property.metaType(), value);
            if (!variant.isValid() || !property.write(object, variant)) {
                return fail(QString("Invalid value '%1' for property '%2'").arg(value, key));
            }
            return true;
        }
    }

    return fail(QString("Unknown property '%1'").arg(key));
}

// kate: indent-width 4; replace-tabs on;
