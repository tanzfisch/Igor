//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com


#ifndef ASSET_BROWSER_FOLDER_DIALOG_H
#define ASSET_BROWSER_FOLDER_DIALOG_H

#include <igor/igor.h>
#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/widgets/iWidgetLineTextEdit.h>

#include <functional>

using namespace igor;
using namespace iaux;

/*! dialog that asks for the name of a project folder
 */
class AssetBrowserFolderDialog : public iDialog
{
public:
    /*! callback that applies the entered name and returns an error message on failure
     */
    typedef std::function<bool(const iaString &, iaString &)> Submit;

    /*! opens the dialog

    \param title dialog title
    \param initial initial folder name
    \param action text of the confirm button
    \param submit callback that applies the entered name
     */
    void open(const iaString &title, const iaString &initial, const iaString &action, Submit submit)
    {
        iDialog::open(iDialogCloseDelegate(), true);
        clearChildren();

        _submit = std::move(submit);
        setTitle(title);
        setHorizontalAlignment(iHorizontalAlignment::Center);
        setVerticalAlignment(iVerticalAlignment::Center);
        setResizeable(false);
        setEnabled();
        setVisible();

        auto layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
        layout->setHorizontalAlignment(iHorizontalAlignment::Center);
        layout->setVerticalAlignment(iVerticalAlignment::Center);

        auto label = new iWidgetLabel(layout);
        label->setText("Folder name:");
        label->setHorizontalAlignment(iHorizontalAlignment::Left);

        auto edit = new NameEdit(layout, this);
        _edit = edit;
        _edit->setMinSize(340, 30);
        _edit->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        _edit->setText(initial);

        _error = new iWidgetLabel(layout);
        _error->setMaxTextWidth(340);
        _error->setHorizontalAlignment(iHorizontalAlignment::Left);

        auto buttons = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, layout);
        buttons->setHorizontalAlignment(iHorizontalAlignment::Right);

        auto ok = new iWidgetButton(buttons);
        ok->setText(action);
        ok->setMinSize(70, 28);
        ok->getClickEvent().add(iClickDelegate(this, &AssetBrowserFolderDialog::onOK));

        auto cancel = new iWidgetButton(buttons);
        cancel->setText("Cancel");
        cancel->setMinSize(70, 28);
        cancel->getClickEvent().add(iClickDelegate(this, &AssetBrowserFolderDialog::onCancel));

        edit->focus();
        _edit->selectAll();
    }

private:
    /*! input field that gives itself keyboard focus when the dialog opens
     */
    class NameEdit : public iWidgetLineTextEdit
    {
    public:
        /*! creates the input field

        \param parent parent widget
        \param dialog owning dialog
         */
        NameEdit(iWidgetPtr parent, AssetBrowserFolderDialog *dialog)
            : iWidgetLineTextEdit(parent), _dialog(dialog)
        {
        }

        /*! gives keyboard focus to the input field
         */
        void focus()
        {
            setKeyboardFocus();
        }

    protected:
        /*! submits the entered name when enter is pressed

        \param event the key down event
        eturns true if the event was consumed
         */
        bool onKeyDown(const iEventKeyDown &event) override
        {
            if (isEnabled() && hasKeyboardFocus() &&
                (event.getKey() == iKeyCode::Enter || event.getKey() == iKeyCode::Return))
            {
                _dialog->onOK(this);
                return true;
            }
            return iWidgetLineTextEdit::onKeyDown(event);
        }

    private:
        /*! owning dialog
         */
        AssetBrowserFolderDialog *_dialog;
    };

    /*! input field for the folder name
     */
    iWidgetLineTextEditPtr _edit = nullptr;

    /*! label showing why the folder name was rejected
     */
    iWidgetLabelPtr _error = nullptr;

    /*! callback that applies the entered name
     */
    Submit _submit;

    /*! applies the entered name and closes the dialog on success

    \param source the source widget
     */
    void onOK(iWidgetPtr source)
    {
        if (!isOpen() || !_submit)
        {
            return;
        }
        iaString error;
        const iaString name = _edit->getText();
        Submit submit = _submit;
        if (submit(name, error))
        {
            _submit = nullptr;
            close();
        }
        else
        {
            _error->setText(error);
        }
    }

    /*! closes the dialog without changes

    \param source the source widget
     */
    void onCancel(iWidgetPtr source)
    {
        _submit = nullptr;
        close();
    }
};

#endif
