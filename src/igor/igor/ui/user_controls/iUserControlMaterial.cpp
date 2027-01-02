// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/user_controls/iUserControlMaterial.h>

#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/texture/iThumbnailCache.h>
#include <igor/data/iMimeData.h>
#include <igor/ui/iDrag.h>

#include <iaux/system/iaFile.h>
using namespace iaux;

namespace igor
{

    iUserControlMaterial::iUserControlMaterial(const iWidgetPtr parent)
        : iUserControl(iWidgetType::iUserControlMaterial, parent)
    {
        setAcceptDrop(true);

        onInitUI();
    }

    iUserControlMaterial::~iUserControlMaterial()
    {
    }

    void iUserControlMaterial::onInitUI()
    {
        iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, this);
        iWidgetBoxLayoutPtr labelLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, layout);

        _picture = new iWidgetMaterialPreview(layout);

        _labelID = new iWidgetLabel(labelLayout);
        _labelID->setHorizontalAlignment(iHorizontalAlignment::Left);
        _labelID->setVerticalAlignment(iVerticalAlignment::Center);
        _labelID->setText("None");

        _labelAlias = new iWidgetLabel(labelLayout);
        _labelAlias->setHorizontalAlignment(iHorizontalAlignment::Left);
        _labelAlias->setVerticalAlignment(iVerticalAlignment::Center);
        _labelAlias->setText("");
        _labelAlias->setVisible(false);
        _picture->setMaxSize(64, 64);
        _picture->setMinSize(64, 64);
    }

    void iUserControlMaterial::setID(iResourceID materialID)
    {
        _materialID = materialID;
        _picture->setPreviewMaterialID(materialID);

        if (!_materialID.isValid())
        {
            _picture->setTexture(iTexturePtr());
            _labelID->setText("None");
            _labelAlias->setText("");
            _labelAlias->setVisible(false);
            return;
        }

        const iaString alias = iResourceManager::getInstance().getAlias(_materialID);
        if (alias.isEmpty())
        {
            _labelID->setText(_materialID.toString());
            _labelAlias->setText("");
            _labelAlias->setVisible(false);
        }
        else
        {
            _labelID->setText(alias);
            _labelAlias->setText(_materialID.toString());
            _labelAlias->setVisible(true);
        }

        _change(this);
    }

    const iResourceID& iUserControlMaterial::getID() const
    {
        return _materialID;
    }

    void iUserControlMaterial::onDragMove(iDrag &drag, const iaVector2f &mousePos)
    {
        const iMimeData &mimeData = drag.getMimeData();
        if (!mimeData.hasResourceID())
        {
            drag.reject();
            return;
        }

        iResourceID id = mimeData.getResourceID();

        const iaString resourceType = iResourceManager::getInstance().getType(id);
        if (resourceType != IGOR_RESOURCE_MATERIAL)
        {
            drag.reject();
            return;
        }

        drag.accept();
    }

    void iUserControlMaterial::onDrop(const iDrag &drag, const iaVector2f &mousePos)
    {
        const iMimeData &mimeData = drag.getMimeData();
        if (!mimeData.hasResourceID())
        {
            return;
        }

        iResourceID id = mimeData.getResourceID();

        const iaString resourceType = iResourceManager::getInstance().getType(id);
        if (resourceType != IGOR_RESOURCE_MATERIAL)
        {
            return;
        }

        setID(id);
    }

} // namespace igor