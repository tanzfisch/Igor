// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentLODSwitch.h"

#include <igor/entities/components/iLODSwitchComponent.h>

UserControlComponentLODSwitch::UserControlComponentLODSwitch(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iLODSwitchComponent::getDisplayName(), parent)
{
}

void UserControlComponentLODSwitch::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    const iaString tip("Comma-separated max distances per child entity in order (e.g. 20, 50, 100 assigns [0..20), [20..50), [50..100)).");
    iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setStretchIndex(1);
    iWidgetLabelPtr label = new iWidgetLabel(layout);
    label->setText("Ranges");
    label->setTooltip(tip);
    label->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    label->setHorizontalAlignment(iHorizontalAlignment::Left);
    _thresholds = new iWidgetLineTextEdit(layout);
    _thresholds->setTooltip(tip);
    _thresholds->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _thresholds->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentLODSwitch::onValueChanged));
}

void UserControlComponentLODSwitch::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentLODSwitch::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iLODSwitchComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    iaString text;
    const auto &thresholds = comp->getThresholds();
    const auto &children = entity->getChildren();
    bool first = true;
    for (auto child : children)
    {
        auto iter = thresholds.find(child->getID());
        if (iter != thresholds.end())
        {
            if (!first) text += ", ";
            text += iaString::toString(iter->second._max, 2);
            first = false;
        }
    }
    _thresholds->setText(text);
    _ignoreUpdate = false;
}

void UserControlComponentLODSwitch::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iLODSwitchComponent>();
    if (comp == nullptr) return;

    std::vector<iaString> tokens;
    _thresholds->getText().split(',', tokens);
    const auto &children = entity->getChildren();
    float64 prevMax = 0.0;
    size_t idx = 0;
    for (const auto &tok : tokens)
    {
        if (tok.isEmpty() || idx >= children.size())
        {
            continue;
        }
        const float64 maxDist = iaString::toFloat(tok);
        comp->setThresholds(children[idx]->getID(), prevMax, maxDist);
        prevMax = maxDist;
        ++idx;
    }
}

void UserControlComponentLODSwitch::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iLODSwitchComponent>();
}
