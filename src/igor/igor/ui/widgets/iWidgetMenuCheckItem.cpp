// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/widgets/iWidgetMenuCheckItem.h>

namespace igor
{
    iWidgetMenuCheckItem::iWidgetMenuCheckItem(bool checked, const iWidgetPtr parent)
        : iWidgetButton(parent)
    {
        setCheckable(true);
        setChecked(checked);
        getClickEvent().add(iClickDelegate(this, &iWidgetMenuCheckItem::onToggle));
    }

    bool iWidgetMenuCheckItem::hasCheckBox() const
    {
        return isCheckable();
    }

    void iWidgetMenuCheckItem::onToggle(const iWidgetPtr source)
    {
        setChecked(!isChecked());
    }
} // namespace igor
