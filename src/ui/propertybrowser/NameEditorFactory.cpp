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

#include "NameEditorFactory.h"

#include <QLineEdit>

namespace tikz {
namespace ui {

NameEditorFactory::NameEditorFactory(QObject *parent)
    : QtLineEditFactory(parent)
{
}

QWidget *NameEditorFactory::createEditor(QtStringPropertyManager *manager,
        QtProperty *property, QWidget *parent)
{
    auto editor = qobject_cast<QLineEdit *>(QtLineEditFactory::createEditor(manager, property, parent));
    Q_ASSERT(editor);
    editor->setPlaceholderText(QStringLiteral("unset"));

    // do not apply the text on each key press
    disconnect(editor, SIGNAL(textEdited(QString)), this, nullptr);

    connect(editor, &QLineEdit::editingFinished, manager, [manager, property, editor]() {
        // the property may already be gone, if the editor is closed by changing the selection
        if (manager->properties().contains(property)) {
            manager->setValue(property, editor->text());
        }
    });

    return editor;
}

}
}

// kate: indent-width 4; replace-tabs on;
