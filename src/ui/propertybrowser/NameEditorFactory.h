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

#ifndef TIKZ_UI_NAME_EDITOR_FACTORY_H
#define TIKZ_UI_NAME_EDITOR_FACTORY_H

#include <qteditorfactory.h>

namespace tikz {
namespace ui {

/**
 * Line edit factory that applies the text when editing is finished.
 *
 * In contrast, QtLineEditFactory applies the text on each key press. This is not
 * suitable for names, since the text may be invalid while typing.
 */
class NameEditorFactory : public QtLineEditFactory
{
    Q_OBJECT
public:
    explicit NameEditorFactory(QObject *parent = nullptr);

protected:
    QWidget *createEditor(QtStringPropertyManager *manager, QtProperty *property,
                QWidget *parent) override;
};

}
}

#endif // TIKZ_UI_NAME_EDITOR_FACTORY_H

// kate: indent-width 4; replace-tabs on;
