// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlResourceTexture.h"

UserControlResourceTexture::UserControlResourceTexture(iResourceID resourceID, const iWidgetPtr parent)
    : UserControlResource(resourceID, parent)
{
}

UserControlResourceTexture::~UserControlResourceTexture()
{
}

void UserControlResourceTexture::onUpdateResource()
{
    // TODO?
}

void UserControlResourceTexture::onUpdateUI()
{
    UserControlResource::onUpdateUI();

    iTexturePtr texture = iResourceManager::getInstance().loadResource<iTexture>(getResourceID());

    std::wstringstream stream;
    stream << "width: " << texture->getWidth() << "px\n";
    stream << "height: " << texture->getHeight() << "px\n";
    stream << "byte/pixel: " << texture->getBpp() << "\n";
    stream << "color format: " << texture->getColorFormat() << "\n";
    stream << "build mode: " << texture->getBuildMode() << "\n";
    stream << "mip levels: " << texture->getMipMapLevels() << "\n";
    stream << "wrap mode: " << texture->getWrapMode();

    _infoLabel->setText(iaString(stream.str().c_str()));
    _infoLabel->setTooltip("Read-only details of this texture, including its dimensions, pixel format, mipmaps and wrap mode.");
    _picture->setTexture(texture);
}

void UserControlResourceTexture::onInit()
{
    UserControlResource::onInit();

    iWidgetGroupBoxPtr group = new iWidgetGroupBox(getLayout());
    group->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    group->setVerticalAlignment(iVerticalAlignment::Top);
    group->setHeaderOnly();
    group->setText("Texture");

    iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, group);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setVerticalAlignment(iVerticalAlignment::Top);
    layout->setStretchIndex(1);

    _infoLabel = new iWidgetLabel(layout);
    _infoLabel->setHorizontalAlignment(iHorizontalAlignment::Left);

    _picture = new iWidgetPicture(layout);
    _picture->setTooltip("Preview of the selected texture.");
    _picture->setCheckerBoard(true);
    _picture->setHorizontalAlignment(iHorizontalAlignment::Center);
    _picture->setMaxSize(256, 256);
    _picture->setMinSize(256, 256);
}
