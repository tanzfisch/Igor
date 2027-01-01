// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/layouts/iWidgetBoxLayout.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>

namespace igor
{
    iWidgetBoxLayout::iWidgetBoxLayout(iWidgetBoxLayoutType layoutType, const iWidgetPtr parent)
        : iWidget(iWidgetType::iWidgetBoxLayout, iWidgetKind::Layout, parent), _layoutType(layoutType)
    {
        setVerticalAlignment(iVerticalAlignment::Top);
        setHorizontalAlignment(iHorizontalAlignment::Left);

        getSelectionChangedEvent().block();
    }

    void iWidgetBoxLayout::addWidget(iWidgetPtr widget)
    {
        iWidget::addWidget(widget);
    }

    void iWidgetBoxLayout::removeWidget(iWidgetPtr widget)
    {
        iWidget::removeWidget(widget);
    }

    void iWidgetBoxLayout::calcMinSize()
    {
        int32 minWidth = 0;
        int32 minHeight = 0;

        if (!isGrowingByContent() ||
            getChildren().empty() ||
            !isVisible())
        {
            updateMinSize(minWidth, minHeight);
            return;
        }

        bool first = true;
        for (const auto child : getChildren())
        {
            if (_layoutType == iWidgetBoxLayoutType::Vertical)
            {
                minWidth = std::max(minWidth, child->getMinWidth());
                minHeight += child->getMinHeight();
                if (!first)
                {
                    minHeight += _spacing * getScale();
                }
            }
            else
            {
                minHeight = std::max(minHeight, child->getMinHeight());
                minWidth += child->getMinWidth();

                if (!first)
                {
                    minWidth += _spacing * getScale();
                }
            }

            first = false;
        }

        minWidth = std::max(minWidth, getConfiguredMinWidth());
        minHeight = std::max(minHeight, getConfiguredMinHeight());

        setClientArea(0, 0, 0, 0);
        updateMinSize(minWidth, minHeight);
    }

    void iWidgetBoxLayout::calcChildOffsets(std::vector<iaRectanglef> &offsets)
    {
        if (_children.empty())
        {
            return;
        }

        iaRectanglef clientRect;
        float32 offsetPos = 0;
        uint32 index = 0;

        auto &children = getChildren();

        bool first = true;
        for (auto child : children)
        {
            if (!first)
            {
                offsetPos += _spacing * getScale();
            }

            if (_layoutType == iWidgetBoxLayoutType::Vertical)
            {
                clientRect.setX(0);
                clientRect.setY(offsetPos);
                clientRect.setWidth(getActualWidth());
                clientRect.setHeight(child->getMinHeight());

                offsetPos += child->getMinHeight();
            }
            else
            {
                clientRect.setX(offsetPos);
                clientRect.setY(0);
                clientRect.setWidth(child->getMinWidth());
                clientRect.setHeight(getActualHeight());

                offsetPos += child->getMinWidth();
            }

            offsets.push_back(clientRect);
            first = false;
        }

        if (getVerticalAlignment() == iVerticalAlignment::Stretch &&
            _layoutType == iWidgetBoxLayoutType::Vertical &&
            _stretchIndex >= 0 && _stretchIndex < children.size())
        {
            const float32 extra = getActualHeight() - offsetPos;
            offsets[_stretchIndex].adjust(0, 0, 0, extra);

            if (extra > 0.0f)
            {
                for (uint32 i = _stretchIndex + 1; i < offsets.size(); ++i)
                {
                    offsets[i].adjust(0, extra, 0, 0);
                }
            }
        }

        if (getHorizontalAlignment() == iHorizontalAlignment::Stretch &&
            _layoutType == iWidgetBoxLayoutType::Horizontal &&
            _stretchIndex >= 0 && _stretchIndex < children.size())
        {
            const float32 extra = getActualWidth() - offsetPos;
            offsets[_stretchIndex].adjust(0, 0, extra, 0);

            if (extra > 0.0f)
            {
                for (uint32 i = _stretchIndex + 1; i < offsets.size(); ++i)
                {
                    offsets[i].adjust(extra, 0, 0, 0);
                }
            }
        }
    }

    void iWidgetBoxLayout::setStretchIndex(int32 index)
    {
        _stretchIndex = index;
    }

    int32 iWidgetBoxLayout::getStretchIndex() const
    {
        return _stretchIndex;
    }

    std::wostream &operator<<(std::wostream &stream, const iWidgetBoxLayoutType &type)
    {
        const static std::wstring text[] = {
            L"Vertical",
            L"Horizontal"};

        stream << text[static_cast<int>(type)];

        return stream;
    }

    void iWidgetBoxLayout::setSpacing(uint32 spacing)
    {
        _spacing = spacing;
    }

    uint32 iWidgetBoxLayout::getSpacing() const
    {
        return _spacing;
    }

} // namespace igor