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

#ifndef TIKZKIT_SHAPE_PARSER_H
#define TIKZKIT_SHAPE_PARSER_H

#include <QHash>
#include <QString>

#include <memory>

namespace tikz {
namespace core {
class Entity;
class Node;
class Style;
}
namespace ui {
class Document;
}
}

/**
 * Creates a document from a *.tkz file. Example:
 *
 * @code
 * # lines starting with '#' are comments
 * document
 *     lineWidth = 1pt
 *
 * node a
 *     pos = (0cm, 0cm)
 *     shape = circle
 *
 * node b
 *     pos = (3cm, 1cm)
 *     fillColor = #ffcccc
 *
 * edge a -> b.north west
 *     penStyle = dashed
 *
 * edge (0cm, 0cm) -> (1cm, 2cm)
 * @endcode
 *
 * - The keys are the names of the Qt properties of the Node or its Style. For
 *   'document' and 'edge', only the properties of the Style are available.
 * - Enum values are the TikZ names, e.g. "densely dotted".
 * - Nodes must be defined before they are used by an edge.
 * - The '->' only separates start and end. Use the properties 'arrowTail' and
 *   'arrowHead' for arrows.
 */
class ShapeParser
{
public:
    /**
     * Create a document from the file @p fileName.
     * @return the document, or a null pointer on error, see errorString().
     */
    std::unique_ptr<tikz::ui::Document> parse(const QString & fileName);

    /**
     * Returns the reason and the line of the last error.
     */
    QString errorString() const;

private:
    // All functions return false on error, and set m_error.
    bool parseLine(const QString & line);
    bool parseNode(const QString & name);
    bool parseEdge(const QString & definition);
    bool parseProperty(const QString & key, const QString & value);
    bool fail(const QString & error);

private:
    tikz::ui::Document * m_doc = nullptr;
    QHash<QString, tikz::core::Node *> m_nodes;

    // targets of the properties in the current block
    tikz::core::Entity * m_entity = nullptr;
    tikz::core::Style * m_style = nullptr;

    QString m_error;
};

#endif // TIKZKIT_SHAPE_PARSER_H

// kate: indent-width 4; replace-tabs on;
