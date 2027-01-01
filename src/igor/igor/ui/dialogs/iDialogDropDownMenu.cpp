// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/dialogs/iDialogDropDownMenu.h>

#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidgetLabel.h>
#include <igor/ui/widgets/iWidgetPicture.h>
#include <igor/ui/layouts/iWidgetGridLayout.h>
#include <igor/resources/iResourceManager.h>

namespace igor
{

	iDialogDropDownMenu::iDialogDropDownMenu(const iWidgetPtr parent)
		: iDialog(iWidgetType::iDialogDropDownMenu, parent)
	{
		setGrowingByContent(true);
		setHeaderEnabled(false);
        setResizeable(false);		
	}

	void iDialogDropDownMenu::open(iDialogCloseDelegate dialogCloseDelegate, std::vector<iaString> &texts)
	{
		std::vector<iaString> pictures;
		open(dialogCloseDelegate, texts, pictures);
	}

	void iDialogDropDownMenu::open(iDialogCloseDelegate dialogCloseDelegate, std::vector<iaString> &texts, std::vector<iaString> &pictures)
	{
		iDialog::open(dialogCloseDelegate, true);

		clearChildren();
		_returnValue = -1;

		if (pictures.empty())
		{
			onInitUI(texts);
		}
		else
		{
			onInitUI(texts, pictures);
		}
	}

	void iDialogDropDownMenu::onInitUI(std::vector<iaString> &texts)
	{
		setEnabled();
		setVisible();
		setMinHeight(0);
		setAcceptOutOfBoundsClicks();

		getMouseOffClickEvent().add(iMouseOffClickDelegate(this, &iDialogDropDownMenu::onMouseOffClick));

		iWidgetGridLayoutPtr grid = new iWidgetGridLayout();
		grid->appendRows(static_cast<uint32>(texts.size()) - 1);
		grid->setHorizontalAlignment(iHorizontalAlignment::Left);
		grid->setVerticalAlignment(iVerticalAlignment::Top);
		grid->setSelectMode(iSelectionMode::Row);
		grid->setCellSpacing(4);
		grid->setBorder(4);
		grid->getChangeEvent().add(iChangeDelegate(this, &iDialogDropDownMenu::onChange));
		addWidget(grid);

		for (int i = 0; i < texts.size(); ++i)
		{
			iWidgetLabel *label = new iWidgetLabel();
			label->setHorizontalAlignment(iHorizontalAlignment::Left);
			label->setText(texts[i]);
			grid->addWidget(label, 0, i);
		}
	}

	void iDialogDropDownMenu::onInitUI(std::vector<iaString> &texts, std::vector<iaString> &pictures)
	{
		con_assert_sticky(texts.size() == pictures.size(), "invalid data");

		setEnabled();
		setVisible();
		setMinHeight(0);
		setAcceptOutOfBoundsClicks();

		getMouseOffClickEvent().add(iMouseOffClickDelegate(this, &iDialogDropDownMenu::onMouseOffClick));

		iWidgetGridLayoutPtr grid = new iWidgetGridLayout();
		grid->appendColumns(1);
		grid->appendRows(static_cast<uint32>(texts.size()) - 1);
		grid->setHorizontalAlignment(iHorizontalAlignment::Left);
		grid->setVerticalAlignment(iVerticalAlignment::Top);
		grid->setSelectMode(iSelectionMode::Row);
		grid->setCellSpacing(4);
		grid->setBorder(4);
		grid->getChangeEvent().add(iChangeDelegate(this, &iDialogDropDownMenu::onChange));
		addWidget(grid);

		for (int i = 0; i < texts.size(); ++i)
		{
			if (!pictures[i].isEmpty())
			{
				iWidgetPicture *picture = new iWidgetPicture();
				picture->setTexture(iResourceManager::getInstance().loadResource<iTexture>(pictures[i]));
				picture->setMaxSize(20, 20);
				grid->addWidget(picture, 0, i);
			}

			iWidgetLabel *label = new iWidgetLabel();
			label->setHorizontalAlignment(iHorizontalAlignment::Left);
			label->setText(texts[i]);
			grid->addWidget(label, 1, i);
		}
	}

	int32 iDialogDropDownMenu::getSelectionIndex() const
	{
		return _returnValue;
	}

	void iDialogDropDownMenu::onMouseOffClick(const iWidgetPtr source)
	{
		close();
	}

	void iDialogDropDownMenu::onChange(const iWidgetPtr source)
	{
		_returnValue = static_cast<iWidgetGridLayoutPtr>(source)->getSelectedRow();
		close();
	}

} // namespace igor