// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/layouts/iWidgetFixedGridLayout.h>
#include <algorithm>

namespace igor
{
    iWidgetFixedGridLayout::iWidgetFixedGridLayout(const iWidgetPtr parent)
        : iWidget(iWidgetType::iWidgetFixedGridLayout, iWidgetKind::Layout, parent)
    {
    }

    void iWidgetFixedGridLayout::setCellSize(const iaVector2f &cellSize)
    {
        _cellSize = cellSize;
    }

    const iaVector2f &iWidgetFixedGridLayout::getCellSize() const
    {
        return _cellSize;
    }

    void iWidgetFixedGridLayout::setMinCellSpacing(float32 minCellSpacing)
    {
        _minCellSpacing = minCellSpacing;
    }

    float32 iWidgetFixedGridLayout::getMinCellSpacing() const
    {
        return _minCellSpacing;
    }

    void iWidgetFixedGridLayout::setVerticalCellSpacing(float32 spacing)
    {
        _verticalCellSpacing = spacing;
    }

    void iWidgetFixedGridLayout::setScaled(bool scaled)
    {
        _scaled = scaled;
    }

    void iWidgetFixedGridLayout::setListLayout(bool list)
    {
        _listLayout = list;
    }

    void iWidgetFixedGridLayout::calcMinSize()
    {
        if (getParent() != nullptr &&
            !getChildren().empty())
        {
            const float32 scale = _scaled ? getScale() : 1.0f;
            const float32 spacing = _minCellSpacing * scale;
            const float32 verticalSpacing = (_verticalCellSpacing >= 0.0f ? _verticalCellSpacing : _minCellSpacing) * scale;
            float32 cellWidth = _cellSize._x * scale;
            const float32 cellHeight = _cellSize._y * scale;

            if (_listLayout)
            {
                const float32 available = std::max(0.0f, getParent()->getActualWidth() - 2.0f * spacing - 20.0f);
                cellWidth = std::max(cellWidth, available);
                for (const auto child : getChildren())
                {
                    cellWidth = std::max(cellWidth, static_cast<float32>(child->getMinWidth()));
                }
                updateMinSize(cellWidth + 2.0f * spacing,
                              (cellHeight + verticalSpacing) * getChildren().size() + 2.0f * spacing);
                return;
            }

            float32 rowHeight = cellHeight;
            if (_scaled)
            {
                rowHeight = 0.0f;
                for (const auto child : getChildren())
                {
                    rowHeight = std::max(rowHeight, static_cast<float32>(child->getMinHeight()));
                }
            }

            float32 width = getParent()->getActualWidth() - spacing - (_scaled ? 20.0f : 0.0f);
            float32 iconCountX = std::max(1.0f, std::floor(width / (cellWidth + spacing)));
            float32 iconCountY = std::ceil((float32)getChildren().size() / iconCountX);

            updateMinSize((cellWidth + spacing) * iconCountX + spacing,
                          (rowHeight + verticalSpacing) * iconCountY + spacing);
        }
        else
        {
            updateMinSize(0, 0);
        }
    }

    void iWidgetFixedGridLayout::calcChildOffsets(std::vector<iaRectanglef> &offsets)
    {
        const auto &children = getChildren();
        offsets.reserve(children.size());

        const float32 scale = _scaled ? getScale() : 1.0f;
        const float32 spacing = _minCellSpacing * scale;
        const float32 verticalSpacing = (_verticalCellSpacing >= 0.0f ? _verticalCellSpacing : _minCellSpacing) * scale;
        float32 cellWidth = _cellSize._x * scale;
        const float32 cellHeight = _cellSize._y * scale;

        if (_listLayout)
        {
            cellWidth = std::max(cellWidth, getActualWidth() - 2.0f * spacing);
            float32 y = spacing;
            for (size_t i = 0; i < children.size(); ++i)
            {
                offsets.push_back(iaRectanglef(spacing, y, cellWidth, cellHeight));
                y += cellHeight + verticalSpacing;
            }
            return;
        }

        float32 width = getActualWidth();
        if (getParent() != nullptr)
        {
            width = getParent()->getActualWidth() - (_scaled ? 20.0f : 0.0f);
        }

        float32 rowHeight = cellHeight;
        if (_scaled)
        {
            rowHeight = 0.0f;
            for (const auto child : children)
            {
                rowHeight = std::max(rowHeight, static_cast<float32>(child->getMinHeight()));
            }
        }
        const float32 iconCountX = std::max(1.0f, std::floor(width / (cellWidth + spacing)));
        const float32 noneContentWidth = width - (iconCountX * cellWidth);
        const float32 cellSpacing = std::max(spacing, noneContentWidth / (iconCountX + 1.0f));

        iaRectanglef clientRect(0, 0, cellWidth, rowHeight);
        float32 x = cellSpacing;
        float32 y = spacing;

        for (size_t i = 0; i < children.size(); ++i)
        {
            clientRect.setX(x);
            clientRect.setY(y);
            offsets.push_back(clientRect);

            if ((i + 1) % static_cast<size_t>(iconCountX) == 0)
            {
                x = cellSpacing;
                y += rowHeight + verticalSpacing;
            }
            else
            {
                x += cellWidth + cellSpacing;
            }
        }
    }

} // namespace igor
