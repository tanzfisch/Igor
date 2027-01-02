// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlResource.h"

#include "../../MicaDefines.h"

UserControlResource::UserControlResource(iResourceID resourceID, const iWidgetPtr parent)
    : iUserControl(iWidgetType::iUserControl, parent), _resourceID(resourceID)
{
    con_assert(_resourceID.isValid(), "invalid resource id");
}

void UserControlResource::onInit()
{
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetGroupBox *mainGroupBox = new iWidgetGroupBox(this);
    mainGroupBox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    mainGroupBox->setText("Resource");
    mainGroupBox->setHeaderOnly();

    _layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, mainGroupBox);
    _layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _layout->setVerticalAlignment(iVerticalAlignment::Top);

    iWidgetBoxLayoutPtr typeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    typeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    typeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelType = new iWidgetLabel(typeLayout);
    labelType->setText("Type");
    labelType->setTooltip("Read-only type of the selected resource, such as a material, texture or shader.");
    labelType->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelType->setHorizontalAlignment(iHorizontalAlignment::Left);

    _textType = new iWidgetLineTextEdit(typeLayout);
    _textType->setHorizontalTextAlignment(iHorizontalAlignment::Left);
    _textType->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _textType->setEnabled(false);

    iWidgetBoxLayoutPtr sourceLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    sourceLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    sourceLayout->setStretchIndex(1);
    iWidgetLabelPtr labelSource = new iWidgetLabel(sourceLayout);
    labelSource->setText("Source");
    labelSource->setTooltip("Read-only file name of the source from which this resource is loaded.");
    labelSource->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelSource->setHorizontalAlignment(iHorizontalAlignment::Left);

    _textSource = new iWidgetLineTextEdit(sourceLayout);
    _textSource->setMaxTextLength(256);
    _textSource->setHorizontalTextAlignment(iHorizontalAlignment::Left);
    _textSource->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _textSource->setEnabled(false);

    iWidgetBoxLayoutPtr idLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    idLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    idLayout->setStretchIndex(1);
    iWidgetLabelPtr labelID = new iWidgetLabel(idLayout);
    labelID->setText("ID");
    labelID->setTooltip("Read-only unique identifier of this resource.");
    labelID->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelID->setHorizontalAlignment(iHorizontalAlignment::Left);

    _textID = new iWidgetLineTextEdit(idLayout);
    _textID->setMaxTextLength(256);
    _textID->setHorizontalTextAlignment(iHorizontalAlignment::Left);
    _textID->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _textID->setEnabled(false);

    iWidgetBoxLayoutPtr aliasLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    aliasLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    aliasLayout->setStretchIndex(1);
    iWidgetLabelPtr labelAlias = new iWidgetLabel(aliasLayout);
    labelAlias->setText("Alias");
    labelAlias->setTooltip("Alternative name for this resource, up to 256 characters. The alias can be used instead of the file name to look up and load the resource.");
    labelAlias->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelAlias->setHorizontalAlignment(iHorizontalAlignment::Left);

    _textAlias = new iWidgetLineTextEdit(aliasLayout);
    _textAlias->setMaxTextLength(256);
    _textAlias->setHorizontalTextAlignment(iHorizontalAlignment::Left);
    _textAlias->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _textAlias->getChangeEvent().add(iChangeDelegate(this, &UserControlResource::onAliasChanged));    
}

iWidgetBoxLayoutPtr UserControlResource::getLayout()
{
    return _layout;
}

void UserControlResource::onUpdateUI()
{
    _textType->setText(iResourceManager::getInstance().getType(getResourceID()));
    _textType->setTooltip("Read-only type of the selected resource, such as a material, texture or shader.");
    _textAlias->setText(iResourceManager::getInstance().getAlias(getResourceID()));
    _textAlias->setTooltip("Alternative name for this resource, up to 256 characters. The alias can be used instead of the file name to look up and load the resource.");
    _textID->setText(getResourceID().toString());
    _textID->setTooltip("Read-only unique identifier of this resource.");
    _textSource->setText(iResourceManager::getInstance().getFilename(getResourceID()));
    _textSource->setTooltip("Read-only file name of the source from which this resource is loaded.");
}

void UserControlResource::onUpdateResource()
{
}

void UserControlResource::updateWriteProtection()
{
    if (!iResourceManager::getInstance().isEngineResource(_resourceID))
    {
        return;
    }

    _textAlias->setEnabled(false);
    _textAlias->setWriteProtected(true);

    auto protection = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    protection->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    auto lock = new iWidgetPicture(protection);
    lock->setMinSize(20, 20);
    lock->setMaxSize(20, 20);
    lock->setTexture("igor_icon_write_protected");
    auto label = new iWidgetLabel(protection);
    label->setText("Write protected");
    label->setTooltip("Built-in engine assets are read-only.");

    const iaString type = iResourceManager::getInstance().getType(_resourceID);
    if (type == IGOR_RESOURCE_MATERIAL ||
        type == IGOR_RESOURCE_SHADER ||
        type == IGOR_RESOURCE_SPRITE)
    {
        const auto &children = _layout->getChildren();
        for (size_t i = 4; i + 1 < children.size(); ++i)
        {
            children[i]->setEnabled(false);
        }
    }
}

void UserControlResource::onAliasChanged(const iWidgetPtr source)
{
    if (iResourceManager::getInstance().isEngineResource(_resourceID))
    {
        return;
    }

    iResourceManager::getInstance().setAlias(getResourceID(), _textAlias->getText());
    // TODO #400 iResourceManager::getInstance().saveResourceDictionary();
}

iResourceID UserControlResource::getResourceID() const
{
    return _resourceID;
}