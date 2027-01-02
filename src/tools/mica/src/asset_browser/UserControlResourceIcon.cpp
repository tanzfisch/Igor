// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlResourceIcon.h"

#include <igor/resources/texture/iThumbnailCache.h>
#include <igor/resources/shader/iShaderUtils.h>
#include <iaux/system/iaFile.h>

UserControlResourceIcon::UserControlResourceIcon(const iaString &filename, const iaString &referencePath, const iWidgetPtr parent, bool engineAsset)
    : iUserControl(iWidgetType::iUserControl, parent), _engineAsset(engineAsset), _filename(filename), _referencePath(referencePath)
{
    setGrowingByContent(false);
    setIgnoreChildEventConsumption(true);
    setSelectable(true);
    setAcceptDrag(true);

    onInitUI();
    updateUI();
}

void UserControlResourceIcon::onInitUI()
{
    getContextMenuEvent().add(iContextMenuDelegate(this, &UserControlResourceIcon::OnContextMenu));

    iWidgetBoxLayoutPtr vBoxLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
    vBoxLayout->setHorizontalAlignment(iHorizontalAlignment::Center);
    vBoxLayout->setVerticalAlignment(iVerticalAlignment::Top);

    _picture = new iWidgetPicture(vBoxLayout);
    _picture->setHorizontalAlignment(iHorizontalAlignment::Center);
    _picture->setMaxSize(128, 128);

    _dictPicture = new iWidgetPicture(_picture);
    _dictPicture->setVerticalAlignment(iVerticalAlignment::Center);
    _dictPicture->setHorizontalAlignment(iHorizontalAlignment::Center);
    _dictPicture->setMinSize(90, 90);
    _dictPicture->setMaxSize(90, 90);
    _dictPicture->setTexture("igor_icon_no_dictionary");

    if (_engineAsset)
    {
        auto lock = new iWidgetPicture(_picture);
        lock->setHorizontalAlignment(iHorizontalAlignment::Right);
        lock->setVerticalAlignment(iVerticalAlignment::Top);
        lock->setMinSize(20, 20);
        lock->setMaxSize(20, 20);
        lock->setTexture("igor_icon_write_protected");
        lock->setTooltip("Write protected");
    }

    _labelFilename = new iWidgetLabel(vBoxLayout);
    _labelFilename->setHorizontalAlignment(iHorizontalAlignment::Center);
    _labelFilename->setMaxTextWidth(128);

    _labelReferencePath = new iWidgetLabel(vBoxLayout);
    _labelReferencePath->setHorizontalAlignment(iHorizontalAlignment::Center);
}

iResourceID UserControlResourceIcon::getResourceID() const
{
    return _resourceID;
}

void UserControlResourceIcon::onAddDictionary(iWidgetPtr source)
{
    if (_engineAsset)
    {
        return;
    }
    iResourceManager::getInstance().addToDictionary(_filename);
    updateUI();
}

void UserControlResourceIcon::onRemoveDictionary(iWidgetPtr source)
{
    if (_engineAsset)
    {
        return;
    }
    const iResourceID id = iResourceManager::getInstance().getResourceID(_filename);
    iResourceManager::getInstance().removeFromDictionary(id);
    updateUI();
}

void UserControlResourceIcon::OnContextMenu(iWidgetPtr source)
{
    _contextMenu.clear();
    if (_engineAsset)
    {
        return;
    }

    _contextMenu.setPos(iMouse::getInstance().getPosition());

    const iResourceID id = iResourceManager::getInstance().getResourceID(_filename);
    if (id != iResourceID(IGOR_INVALID_ID))
    {
        _contextMenu.addCallback(iClickDelegate(this, &UserControlResourceIcon::onRemoveDictionary), "Unregister Asset", "Remove asset from resource dictionary", "igor_icon_no_dictionary");
    }
    else
    {
        _contextMenu.addCallback(iClickDelegate(this, &UserControlResourceIcon::onAddDictionary), "Register Asset", "Add asset to resource dictionary", "igor_icon_dictionary");
    }

    _contextMenu.open();
}

void UserControlResourceIcon::onRefresh()
{
    if (_material != nullptr)
    {
        return;
    }

    iaFile file(_engineAsset ? iaPath::fixPath(iResourceManager::getInstance().getEngineDataFolder() + IGOR_PATHSEPARATOR + _filename) : iResourceManager::getInstance().resolvePath(_filename));
    iTexturePtr texture = iThumbnailCache::getInstance().getThumbnail(file.getFullFileName());

    if (texture == nullptr)
    {
        return;
    }

    _picture->setTexture(texture);
}

void UserControlResourceIcon::updateDictionaryState()
{
    if (_resourceID.isValid())
    {
        _picture->setForeground(iaColor4f::white);
        _dictPicture->setVisible(false);
    }
    else
    {
        _dictPicture->setVisible(true);
        _picture->setForeground(iaColor4f(1.0, 1.0, 1.0, 0.5));
    }
}

void UserControlResourceIcon::updateUI()
{
    auto &resources = iResourceManager::getInstance();
    _resourceID = _engineAsset ? resources.getEngineResourceID(_filename) : resources.getResourceID(_filename);
    const iaString type = resources.getType(_filename);

    updateDictionaryState();

    iaFile file(_engineAsset ? iaPath::fixPath(resources.getEngineDataFolder() + IGOR_PATHSEPARATOR + _filename) : resources.resolvePath(_filename));
    setTooltip(_engineAsset ? file.getFullFileName() + " (write protected)" : file.getFullFileName());
    _labelFilename->setText(file.getName());
    _labelReferencePath->setText(_referencePath);

    iTexturePtr texture = iThumbnailCache::getInstance().getThumbnail(file.getFullFileName());

    if (texture == nullptr)
    {
        if (type == "texture")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_texture");
        }
        else if (type == IGOR_RESOURCE_SHADER)
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_material");
        }
        else if (type == "animation")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_animation");
        }
        else if (type == "sound")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_sound");
        }
        else if (type == "sprite")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_sprite");
        }
        else if (type == "script")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_script");
        }
        else if (type == "model")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file_model");
        }
        else if (type == "prefab")
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_prefab");
        }
        else
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>("igor_icon_file");
        }
    }
    else
    {
        _picture->setCheckerBoard(true);
    }

    _picture->setTexture(texture);

    if (_material == nullptr || _material->getID() != _resourceID)
    {
        _material = nullptr;
        _materialRequested = false;
    }
}

void UserControlResourceIcon::draw()
{
    if (!isVisible())
    {
        return;
    }

    if (_resourceID.isValid())
    {
        iResourceManager &resources = iResourceManager::getInstance();
        if (!_materialRequested)
        {
            _materialRequested = true;
            if (resources.getType(_resourceID) == IGOR_RESOURCE_MATERIAL)
            {
                _material = resources.getResource<iMaterial>(_resourceID);
                if (_material == nullptr)
                {
                    _material = resources.requestResource<iMaterial>(_resourceID, iResourceCacheMode::Free);
                }
            }
        }
        if (_material != nullptr)
        {
            iMaterialPtr current = resources.getResource<iMaterial>(_resourceID);
            if (current != nullptr)
            {
                _material = current;
            }
            iTexturePtr preview = iShaderUtils::getMaterialPreview(_material, true);
            if (preview != nullptr)
            {
                _picture->setCheckerBoard(false);
                _picture->setTexture(preview);
            }
        }
    }

    if (isSelected())
    {
        iWidgetManager::getInstance().getTheme()->drawSelection(getActualRect());
    }

    for (const auto child : _children)
    {
        child->draw();
    }
}

void UserControlResourceIcon::onDrag()
{
    if (!getResourceID().isValid())
    {
        return;
    }

    iDrag drag(this);
    iMimeData mimeData;
    mimeData.setResourceID(getResourceID());
    iaFile file(_filename);
    mimeData.setText(file.getStem());
    drag.setMimeData(mimeData);
    drag.setTexture(_picture->getTexture());
    drag.execute();
}
