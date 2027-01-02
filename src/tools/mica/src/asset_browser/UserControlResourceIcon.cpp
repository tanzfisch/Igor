// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlResourceIcon.h"

#include "AssetBrowserText.h"

#include <igor/resources/texture/iThumbnailCache.h>
#include <igor/resources/shader/iShaderUtils.h>
#include <iaux/system/iaFile.h>

#include <algorithm>
#include <cmath>

namespace
{
    std::string assetNameToUTF8(const iaString &text)
    {
        std::string result;
        for (int64 i = 0; i < text.getLength(); ++i)
        {
            uint32 c = static_cast<uint32>(text[i]);
            if (c < 0x80)
            {
                result += static_cast<char>(c);
            }
            else if (c < 0x800)
            {
                result += static_cast<char>(0xc0 | (c >> 6));
                result += static_cast<char>(0x80 | (c & 0x3f));
            }
            else if (c < 0x10000)
            {
                result += static_cast<char>(0xe0 | (c >> 12));
                result += static_cast<char>(0x80 | ((c >> 6) & 0x3f));
                result += static_cast<char>(0x80 | (c & 0x3f));
            }
            else
            {
                result += static_cast<char>(0xf0 | (c >> 18));
                result += static_cast<char>(0x80 | ((c >> 12) & 0x3f));
                result += static_cast<char>(0x80 | ((c >> 6) & 0x3f));
                result += static_cast<char>(0x80 | (c & 0x3f));
            }
        }
        return result;
    }

    float32 measureAssetText(const std::string &text)
    {
        auto theme = iWidgetManager::getInstance().getTheme();
        if (theme == nullptr || theme->getFont() == nullptr)
        {
            return 0.0f;
        }
        return theme->getFont()->measureWidth(iaString(text.c_str()), theme->getFontSize());
    }

    float32 measureAssetLabel(iWidgetLabelPtr label)
    {
        return label->isVisible() ? measureAssetText(assetNameToUTF8(label->getText())) : 0.0f;
    }
}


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

    _picture = new iWidgetPicture(this);
    _picture->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _picture->setVerticalAlignment(iVerticalAlignment::Stretch);

    _dictPicture = new iWidgetPicture(this);
    _dictPicture->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _dictPicture->setVerticalAlignment(iVerticalAlignment::Stretch);
    _dictPicture->setTexture("igor_icon_no_dictionary");

    if (_engineAsset)
    {
        _lockPicture = new iWidgetPicture(this);
        _lockPicture->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        _lockPicture->setVerticalAlignment(iVerticalAlignment::Stretch);
        _lockPicture->setTexture("igor_icon_write_protected");
        _lockPicture->setTooltip("Write protected");
    }

    for (auto &label : _labelFilename)
    {
        label = new iWidgetLabel(this);
        label->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        label->setVerticalAlignment(iVerticalAlignment::Stretch);
        label->setVisible(false);
    }

    _labelReferencePath = new iWidgetLabel(this);
    _labelReferencePath->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _labelReferencePath->setVerticalAlignment(iVerticalAlignment::Stretch);

    _labelDetails = new iWidgetLabel(this);
    _labelDetails->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _labelDetails->setVerticalAlignment(iVerticalAlignment::Stretch);
    _labelDetails->setVisible(false);
}

void UserControlResourceIcon::setListView(bool listView)
{
    if (_listView != listView)
    {
        _listView = listView;
        _layoutWidth = -1.0f;
        updateTextLayout();
    }
}

void UserControlResourceIcon::updateTextLayout()
{
    if (iWidgetManager::getInstance().getTheme() == nullptr)
    {
        return;
    }
    const float32 scale = getScale();
    auto theme = iWidgetManager::getInstance().getTheme();
    const float32 fontSize = theme->getFontSize();
    float32 width = static_cast<float32>(getActualWidth());
    auto grid = dynamic_cast<iWidgetFixedGridLayout *>(getParent());
    if (grid != nullptr && !_listView)
    {
        width = grid->getCellSize()._x * scale;
    }
    width = std::max(1.0f, width - 16.0f * scale);

    if (width == _layoutWidth && fontSize == _layoutFontSize)
    {
        return;
    }
    _layoutWidth = width;
    _layoutFontSize = fontSize;

    std::vector<std::string> lines;
    if (_listView)
    {
        lines.push_back(_displayName);
    }
    else
    {
        lines = AssetBrowserText::wrapFilename(_displayName, width, _labelFilename.size(), measureAssetText);
    }

    for (size_t i = 0; i < _labelFilename.size(); ++i)
    {
        if (i < lines.size())
        {
            std::string line = lines[i];
            while (!line.empty() && line.back() == ' ')
            {
                line.pop_back();
            }
            _labelFilename[i]->setText(iaString(line.c_str()));
            _labelFilename[i]->setVisible(true);
        }
        else
        {
            _labelFilename[i]->setText("");
            _labelFilename[i]->setVisible(false);
        }
    }

    std::string reference = assetNameToUTF8(_referencePath);
    if (!_listView)
    {
        reference = AssetBrowserText::ellipsizeMiddle(reference, reference, width, measureAssetText);
    }
    _labelReferencePath->setText(iaString(reference.c_str()));
    _labelReferencePath->setVisible(!_referencePath.isEmpty());
    _labelDetails->setVisible(_listView && !_details.empty());
}

void UserControlResourceIcon::calcMinSize()
{
    updateTextLayout();
    setClientArea(0, 0, 0, 0);

    if (!_listView)
    {
        auto theme = iWidgetManager::getInstance().getTheme();
        if (theme == nullptr)
        {
            updateMinSize(0, 0);
            return;
        }
        const float32 scale = getScale();
        float32 pictureHeight = 128.0f * scale;
        iTexturePtr texture = _picture->getTexture();
        if (texture != nullptr && texture->getWidth() > 0 && texture->getHeight() > 0)
        {
            const float32 textureWidth = static_cast<float32>(texture->getWidth());
            const float32 textureHeight = static_cast<float32>(texture->getHeight());
            const float32 fit = std::min({128.0f * scale / textureWidth, 128.0f * scale / textureHeight, scale});
            pictureHeight = textureHeight * fit;
        }
        size_t lines = 0;
        for (const auto label : _labelFilename)
        {
            if (label->isVisible())
            {
                ++lines;
            }
        }
        if (!_referencePath.isEmpty())
        {
            ++lines;
        }
        const float32 height = 10.0f * scale + pictureHeight + 10.0f * scale +
                               static_cast<float32>(lines) * std::ceil(theme->getFontSize() * 1.2f) + 10.0f * scale;
        updateMinSize(0, static_cast<int32>(std::ceil(height)));
        return;
    }

    const float32 scale = getScale();
    float32 width = (8.0f + 26.0f + 12.0f + 12.0f) * scale;
    width += measureAssetLabel(_labelFilename[0]);
    if (_labelReferencePath->isVisible())
    {
        width += 16.0f * scale + measureAssetLabel(_labelReferencePath);
    }
    if (_engineAsset)
    {
        width += 28.0f * scale;
    }
    width += 1.0f;
    updateMinSize(static_cast<int32>(std::ceil(width)), static_cast<int32>(std::ceil(36.0f * scale)));
}

void UserControlResourceIcon::calcChildOffsets(std::vector<iaRectanglef> &offsets)
{
    if (iWidgetManager::getInstance().getTheme() == nullptr)
    {
        iUserControl::calcChildOffsets(offsets);
        return;
    }
    updateTextLayout();

    const float32 scale = getScale();
    const float32 width = static_cast<float32>(getActualWidth());
    const float32 height = static_cast<float32>(getActualHeight());
    const float32 fontSize = iWidgetManager::getInstance().getTheme()->getFontSize();
    const float32 lineHeight = std::ceil(fontSize * 1.2f);
    const float32 boxSize = (_listView ? 26.0f : 128.0f) * scale;

    float32 pictureWidth = boxSize;
    float32 pictureHeight = boxSize;
    iTexturePtr texture = _picture->getTexture();
    if (texture != nullptr && texture->getWidth() > 0 && texture->getHeight() > 0)
    {
        const float32 textureWidth = static_cast<float32>(texture->getWidth());
        const float32 textureHeight = static_cast<float32>(texture->getHeight());
        float32 fit = std::min(boxSize / textureWidth, boxSize / textureHeight);
        if (!_listView)
        {
            fit = std::min(fit, scale);
        }
        pictureWidth = textureWidth * fit;
        pictureHeight = textureHeight * fit;
    }

    const float32 boxX = _listView ? 8.0f * scale : (width - boxSize) * 0.5f;
    const float32 boxY = _listView ? (height - boxSize) * 0.5f : 10.0f * scale;
    iaRectanglef picture(boxX + (boxSize - pictureWidth) * 0.5f,
                         _listView ? boxY + (boxSize - pictureHeight) * 0.5f : boxY,
                         pictureWidth, pictureHeight);

    const float32 dictionarySize = std::min({90.0f * scale, pictureWidth, pictureHeight});
    iaRectanglef dictionary(picture.getX() + (pictureWidth - dictionarySize) * 0.5f,
                            picture.getY() + (pictureHeight - dictionarySize) * 0.5f,
                            dictionarySize, dictionarySize);

    iaRectanglef lock(picture.getX() + pictureWidth - 20.0f * scale, picture.getY(), 20.0f * scale, 20.0f * scale);
    std::array<iaRectanglef, 3> labels;
    iaRectanglef reference;
    iaRectanglef details;

    if (_listView)
    {
        const float32 textY = (height - fontSize * 1.1f) * 0.5f;
        float32 x = (8.0f + 26.0f + 12.0f) * scale;
        if (_engineAsset)
        {
            lock = iaRectanglef(x, (height - 16.0f * scale) * 0.5f, 16.0f * scale, 16.0f * scale);
            x += 28.0f * scale;
        }
        const float32 nameWidth = std::ceil(measureAssetLabel(_labelFilename[0])) + 1.0f;
        labels[0] = iaRectanglef(x, textY, nameWidth, lineHeight);
        x += nameWidth;

        if (_labelReferencePath->isVisible())
        {
            x += 16.0f * scale;
            const float32 referenceWidth = std::ceil(measureAssetLabel(_labelReferencePath)) + 1.0f;
            reference = iaRectanglef(x, textY, referenceWidth, lineHeight);
            x += referenceWidth;
        }

        float32 right = width - 12.0f * scale;
        const float32 available = right - x - 24.0f * scale - 1.0f;
        std::string detailText;
        if (!_details.empty() && available > measureAssetText("..."))
        {
            if (measureAssetText(_details) <= available)
            {
                detailText = _details;
            }
            else
            {
                const std::string type = _details.substr(0, _details.find("    "));
                if (measureAssetText(type) <= available)
                {
                    detailText = type;
                }
            }
        }
        _labelDetails->setText(iaString(detailText.c_str()));
        _labelDetails->setVisible(!detailText.empty());
        if (!detailText.empty())
        {
            const float32 detailsWidth = std::ceil(measureAssetText(detailText)) + 1.0f;
            right -= detailsWidth;
            details = iaRectanglef(right, textY, detailsWidth, lineHeight);
        }
    }
    else
    {
        float32 y = picture.getY() + pictureHeight + 10.0f * scale;
        for (size_t i = 0; i < _labelFilename.size(); ++i)
        {
            if (_labelFilename[i]->isVisible())
            {
                const float32 textWidth = measureAssetLabel(_labelFilename[i]);
                labels[i] = iaRectanglef((width - textWidth) * 0.5f, y, std::ceil(textWidth) + 1.0f, lineHeight);
                y += lineHeight;
            }
        }
        if (_labelReferencePath->isVisible())
        {
            const float32 textWidth = measureAssetLabel(_labelReferencePath);
            reference = iaRectanglef((width - textWidth) * 0.5f, y, std::ceil(textWidth) + 1.0f, lineHeight);
        }
    }

    offsets.clear();
    for (const auto child : _children)
    {
        if (child == _picture)
        {
            offsets.push_back(picture);
        }
        else if (child == _dictPicture)
        {
            offsets.push_back(dictionary);
        }
        else if (child == _lockPicture)
        {
            offsets.push_back(lock);
        }
        else if (child == _labelReferencePath)
        {
            offsets.push_back(reference);
        }
        else if (child == _labelDetails)
        {
            offsets.push_back(details);
        }
        else
        {
            iaRectanglef label;
            for (size_t i = 0; i < _labelFilename.size(); ++i)
            {
                if (child == _labelFilename[i])
                {
                    label = labels[i];
                }
            }
            offsets.push_back(label);
        }
    }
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
    const iaString details = type;
    _details = assetNameToUTF8(details);
    _labelDetails->setText(details);
    if (_resourceID.isValid())
    {
        const iaString alias = resources.getAlias(_resourceID);
        if (!alias.isEmpty())
        {
            iaString tooltip = file.getFullFileName();
            tooltip += " (";
            tooltip += alias;
            tooltip += ")";
            if (_engineAsset)
            {
                tooltip += " (write protected)";
            }
            setTooltip(tooltip);
        }
    }
    _displayName = assetNameToUTF8(file.getName());
    _layoutWidth = -1.0f;
    updateTextLayout();

    for (const auto child : _children)
    {
        if (child != _lockPicture)
        {
            child->setTooltip(getTooltip());
        }
    }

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

    auto &renderer = iRenderer::getInstance();
    const iaRectanglei viewport = renderer.getViewport();
    const iaMatrixd projection = renderer.getProjectionMatrix();
    if (viewport.getWidth() <= 0 || viewport.getHeight() <= 0)
    {
        return;
    }

    const float64 x0 = viewport.getX() + (projection[0] * getActualPosX() + projection[12] + 1.0) * 0.5 * viewport.getWidth();
    const float64 x1 = viewport.getX() + (projection[0] * (getActualPosX() + getActualWidth()) + projection[12] + 1.0) * 0.5 * viewport.getWidth();
    const float64 y0 = viewport.getY() + (projection[5] * getActualPosY() + projection[13] + 1.0) * 0.5 * viewport.getHeight();
    const float64 y1 = viewport.getY() + (projection[5] * (getActualPosY() + getActualHeight()) + projection[13] + 1.0) * 0.5 * viewport.getHeight();

    const int32 left = std::max(viewport.getX(), static_cast<int32>(std::ceil(std::min(x0, x1) - 0.01)));
    const int32 bottom = std::max(viewport.getY(), static_cast<int32>(std::ceil(std::min(y0, y1) - 0.01)));
    const int32 right = std::min(viewport.getX() + viewport.getWidth(), static_cast<int32>(std::floor(std::max(x0, x1) + 0.01)));
    const int32 top = std::min(viewport.getY() + viewport.getHeight(), static_cast<int32>(std::floor(std::max(y0, y1) + 0.01)));
    if (right <= left || top <= bottom)
    {
        return;
    }

    const float64 sx = static_cast<float64>(viewport.getWidth()) / (right - left);
    const float64 sy = static_cast<float64>(viewport.getHeight()) / (top - bottom);
    iaMatrixd clippedProjection = projection;
    clippedProjection[0] = sx * projection[0];
    clippedProjection[12] = sx * projection[12] + sx + 2.0 * (viewport.getX() - left) / (right - left) - 1.0;
    clippedProjection[5] = sy * projection[5];
    clippedProjection[13] = sy * projection[13] + sy + 2.0 * (viewport.getY() - bottom) / (top - bottom) - 1.0;

    renderer.setViewport(iaRectanglei(left, bottom, right - left, top - bottom));
    renderer.setProjectionMatrix(clippedProjection);

    for (const auto child : _children)
    {
        child->draw();
    }

    renderer.setProjectionMatrix(projection);
    renderer.setViewport(viewport);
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
