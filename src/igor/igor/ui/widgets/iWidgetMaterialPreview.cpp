// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/widgets/iWidgetMaterialPreview.h>

#include <igor/resources/iResourceManager.h>
#include <igor/resources/shader/iShaderUtils.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>

namespace igor
{

    iWidgetMaterialPreview::iWidgetMaterialPreview(const iWidgetPtr parent)
        : iWidgetPicture(parent)
    {
        setKeepAspectRatio(false);
        setCheckerBoard(false);
    }

    void iWidgetMaterialPreview::setPreviewMaterial(iMaterialPtr material)
    {
        if (_previewMaterial != material)
        {
            setTexture(iTexturePtr());
        }
        _previewMaterial = material;
        _previewByID = false;
    }

    const iMaterialPtr &iWidgetMaterialPreview::getPreviewMaterial() const
    {
        return _previewMaterial;
    }

    void iWidgetMaterialPreview::setPreviewMaterialID(const iResourceID &materialID)
    {
        if (_previewByID && _previewMaterialID == materialID)
        {
            return;
        }
        _previewMaterial = nullptr;
        _previewMaterialID = materialID;
        _previewByID = true;
        _previewRequested = false;
        setTexture(iTexturePtr());
    }

    void iWidgetMaterialPreview::draw()
    {
        if (!isVisible())
        {
            return;
        }

        if (_previewByID && _previewMaterialID.isValid())
        {
            iResourceManager &resources = iResourceManager::getInstance();
            iMaterialPtr material = resources.getResource<iMaterial>(_previewMaterialID);
            if (material == nullptr && !_previewRequested)
            {
                _previewRequested = true;
                material = resources.requestResource<iMaterial>(_previewMaterialID, iResourceCacheMode::Free);
            }
            if (material != nullptr && material != _previewMaterial)
            {
                _previewMaterial = material;
            }
        }

        setTexture(iShaderUtils::getMaterialPreview(_previewMaterial, true));
        iWidgetManager::getInstance().getTheme()->draw(this);

        for (const auto child : _children)
        {
            child->draw();
        }
    }

}
