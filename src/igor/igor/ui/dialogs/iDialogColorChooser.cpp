// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/dialogs/iDialogColorChooser.h>

#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidgetLabel.h>
#include <igor/ui/widgets/iWidgetButton.h>
#include <igor/ui/layouts/iWidgetGridLayout.h>
#include <igor/ui/widgets/iWidgetSpacer.h>
#include <igor/ui/widgets/iWidgetCheckBox.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/user_controls/iUserControlColor.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{

    iDialogColorChooser::iDialogColorChooser(const iWidgetPtr parent)
        : iDialog(iWidgetType::iDialogColorChooser, parent)
    {
    }

    void iDialogColorChooser::open(iDialogCloseDelegate dialogCloseDelegate, const iaColor4f &color, bool useAlpha)
    {
        iDialog::open(dialogCloseDelegate, true);

        _oldColor = color;
        onInitUI(color, useAlpha);
    }

    void iDialogColorChooser::onInitUI(const iaColor4f &color, bool useAlpha)
    {
        clearChildren();
        _userControlColorChooser = nullptr;

        setTitle("Choose Color");
		setVerticalAlignment(iVerticalAlignment::Center);
		setHorizontalAlignment(iHorizontalAlignment::Center);
        setResizeable(false);

        setEnabled();
        setVisible();
        setMinWidth(20);
        setMinHeight(20);

        iWidgetGridLayoutPtr grid = new iWidgetGridLayout(this);
        grid->appendRows(1);
        grid->setHorizontalAlignment(iHorizontalAlignment::Center);
        grid->setVerticalAlignment(iVerticalAlignment::Center);
        grid->setCellSpacing(4);
        grid->setBorder(4);

        _userControlColorChooser = new iUserControlColor();
        _userControlColorChooser->setMode(useAlpha ? iColorChooserMode::RGBA : iColorChooserMode::RGB);
        _userControlColorChooser->setExpand();
        _userControlColorChooser->setHeadlineVisible(false);
        _userControlColorChooser->setColor(color);

        iWidgetGridLayout *buttonGrid = new iWidgetGridLayout();
        buttonGrid->appendColumns(2);
        buttonGrid->setHorizontalAlignment(iHorizontalAlignment::Right);

        iWidgetButton *okButton = new iWidgetButton();
        okButton->setText("OK");
        okButton->setTooltip("Close the dialog and set new color.");
        okButton->getClickEvent().add(iClickDelegate(this, &iDialogColorChooser::onOK));

        iWidgetButton *cancelButton = new iWidgetButton();
        cancelButton->setText("Cancel");
        cancelButton->setTooltip("Close the dialog without changes.");
        cancelButton->getClickEvent().add(iClickDelegate(this, &iDialogColorChooser::onCancel));

        iWidgetButton *resetButton = new iWidgetButton();
        resetButton->setText("Reset");
        resetButton->setTooltip("Resets dialog to previous color.");
        resetButton->getClickEvent().add(iClickDelegate(this, &iDialogColorChooser::onReset));

        grid->addWidget(_userControlColorChooser, 0, 0);
        grid->addWidget(buttonGrid, 0, 1);

        buttonGrid->addWidget(resetButton, 0, 0);
        buttonGrid->addWidget(cancelButton, 1, 0);
        buttonGrid->addWidget(okButton, 2, 0);
    }

    const iaColor4f &iDialogColorChooser::getColor() const
    {
        return _userControlColorChooser->getColor();
    }

    const iaColor4f &iDialogColorChooser::getResetColor() const
    {
        return _oldColor;
    }

    void iDialogColorChooser::onOK(const iWidgetPtr source)
    {
        setReturnState(iDialogReturnState::Ok);
        close();
    }

    void iDialogColorChooser::onCancel(const iWidgetPtr source)
    {
        setReturnState(iDialogReturnState::Cancel);
        close();
    }

    void iDialogColorChooser::onReset(const iWidgetPtr source)
    {
        _userControlColorChooser->setColor(_oldColor);
    }

} // namespace igor