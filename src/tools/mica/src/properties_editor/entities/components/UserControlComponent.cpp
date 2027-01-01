// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponent.h"

#include <set>

namespace
{
    std::set<iaString> &collapsedComponentTypes()
    {
        static std::set<iaString> types;
        return types;
    }
}

UserControlComponent::UserControlComponent(const iEntitySceneID &scene, const iEntityID &entity, const iaString &typeName, const iWidgetPtr parent)
    : iUserControl(iWidgetType::iUserControl, parent), _sceneID(scene), _entityID(entity), _typeName(typeName)
{
    con_assert(iEntitySystemModule::getInstance().getScene(_sceneID) != nullptr, "invalid scene id");
    con_assert(iEntitySystemModule::getInstance().getScene(_sceneID)->getEntity(_entityID) != nullptr, "invalid entity id");
}

void UserControlComponent::onInit()
{
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetGroupBoxPtr groupBox = new iWidgetGroupBox(this);
    groupBox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    groupBox->setText(_typeName);
    groupBox->setHeaderOnly();
    groupBox->setCollapsible(true);

    _layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, groupBox);
    _layout->setSpacing(5);
    _layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _layout->setVerticalAlignment(iVerticalAlignment::Top);

    _buttonlayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal);
    _buttonlayout->setHorizontalAlignment(iHorizontalAlignment::Right);
    groupBox->setHeaderWidget(_buttonlayout);

    iWidgetButtonPtr deleteButton = new iWidgetButton(_buttonlayout);
    deleteButton->setIcon("igor_icon_delete");
    deleteButton->getClickEvent().add(iClickDelegate(this, &UserControlComponent::onClickDelete));

    groupBox->setCollapsed(collapsedComponentTypes().count(_typeName) > 0);
    groupBox->getChangeEvent().add(iChangeDelegate(this, &UserControlComponent::onCollapseChanged));
}

void UserControlComponent::onCollapseChanged(iWidgetPtr source)
{
    auto groupBox = static_cast<iWidgetGroupBoxPtr>(source);
    if (groupBox->isCollapsed())
    {
        collapsedComponentTypes().insert(_typeName);
    }
    else
    {
        collapsedComponentTypes().erase(_typeName);
    }
}

void UserControlComponent::onClickDelete(iWidgetPtr source)
{
    auto scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if(scene == nullptr)
    {
        return;
    }

    auto entity = scene->getEntity(_entityID);
    if(entity == nullptr)
    {
        return;
    }

    onDestroyComponent(entity);
}

void UserControlComponent::onUpdateUI()
{
    // nothing to do
}

void UserControlComponent::onUpdateComponent()
{
    // nothing to do
}
