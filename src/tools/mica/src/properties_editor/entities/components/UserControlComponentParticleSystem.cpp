// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentParticleSystem.h"

#include "UserControlEmitterSelection.h"

#include <igor/entities/components/iParticleSystemComponent.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
    const int32 s_particleLabelWidth = 125;

    iaString formatParticleFloat(float32 value)
    {
        char buffer[128];
        if (std::isfinite(value) && std::abs(value) < 1.0e9f)
        {
            for (int precision = 0; precision <= 12; ++precision)
            {
                std::snprintf(buffer, sizeof(buffer), "%.*f", precision, value);
                if (std::strtof(buffer, nullptr) == value)
                {
                    return iaString(buffer);
                }
            }
        }
        for (int precision = 1; precision <= 9; ++precision)
        {
            std::snprintf(buffer, sizeof(buffer), "%.*g", precision, value);
            if (std::strtof(buffer, nullptr) == value)
            {
                break;
            }
        }
        return iaString(buffer);
    }

    struct ParticleGradientInfo
    {
        const char *_name;
        const char *_title;
        const char *_tip;
        const char *_axis;
        bool _range;
        float32 _yMin;
        float32 _yMax;
        float32 _yStep;
        int32 _afterPoint;
    };

    const ParticleGradientInfo s_gradientInfo[] = {
        {"Emission", "Edit Emission Gradient", "Particles emitted per simulation frame over the emission cycle.", "Rate", false, 0.0f, 100.0f, 0.01f, 3},
        {"Size Scale", "Edit Size Scale Gradient", "Size factor over the remaining lifetime of a particle (1 at birth, 0 at death).", "Factor", false, 0.0f, 100.0f, 0.01f, 3},
        {"Start Age", "Edit Start Age Gradient", "Minimum and maximum particle lifetime in seconds over the emission cycle.", "", true, 0.0f, 100.0f, 0.01f, 3},
        {"Start Size", "Edit Start Size Gradient", "Minimum and maximum particle size at birth over the emission cycle.", "", true, 0.0f, 100.0f, 0.01f, 3},
        {"Start Velocity", "Edit Start Velocity Gradient", "Minimum and maximum particle velocity at birth over the emission cycle.", "", true, -100.0f, 100.0f, 0.001f, 4},
        {"Start Lift", "Edit Start Lift/Weight Gradient", "Minimum and maximum particle lift (positive) or weight (negative) over the emission cycle.", "", true, -5.0f, 5.0f, 0.0001f, 4},
        {"Start Angle", "Edit Start Orientation Gradient", "Minimum and maximum particle orientation at birth in degrees over the emission cycle.", "", true, -360.0f, 360.0f, 1.0f, 2},
        {"Start Rotation", "Edit Start Orientation Rate Gradient", "Minimum and maximum particle rotation in degrees per simulation frame over the emission cycle.", "", true, -360.0f, 360.0f, 0.1f, 2}};

    bool sameGradientPoints(const std::vector<std::vector<iaVector2f>> &a, const std::vector<std::vector<iaVector2f>> &b)
    {
        if (a.size() != b.size())
        {
            return false;
        }
        for (size_t i = 0; i < a.size(); ++i)
        {
            if (a[i].size() != b[i].size())
            {
                return false;
            }
            for (size_t j = 0; j < a[i].size(); ++j)
            {
                if (a[i][j]._x != b[i][j]._x || a[i][j]._y != b[i][j]._y)
                {
                    return false;
                }
            }
        }
        return true;
    }
}

UserControlComponentParticleSystem::UserControlComponentParticleSystem(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iParticleSystemComponent::getDisplayName(), parent)
{
}

UserControlComponentParticleSystem::~UserControlComponentParticleSystem()
{
    delete _graphDialog;
    delete _colorGradientDialog;
}

iParticleSystemComponent *UserControlComponentParticleSystem::getComponent() const
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return nullptr;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return nullptr;
    return entity->getComponent<iParticleSystemComponent>();
}

void UserControlComponentParticleSystem::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetBoxLayoutPtr currentLayout = _layout;
    auto addSection = [&](const iaString &title)
    {
        iWidgetGroupBoxPtr section = new iWidgetGroupBox(_layout);
        section->setText(title);
        section->setHeaderOnly();
        section->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        section->setVerticalAlignment(iVerticalAlignment::Top);
        currentLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, section);
        currentLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        currentLayout->setVerticalAlignment(iVerticalAlignment::Top);
        currentLayout->setSpacing(5);
        section->setCollapsible(true);
        section->setCollapsed(_layout->getChildren().size() > 1);
    };

    auto addRow = [&](const iaString &name, const iaString &tip) -> iWidgetBoxLayoutPtr
    {
        iWidgetBoxLayoutPtr row = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, currentLayout);
        row->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        row->setStretchIndex(1);
        iWidgetLabelPtr label = new iWidgetLabel(row);
        label->setText(name);
        label->setTooltip(tip);
        label->setMinWidth(s_particleLabelWidth);
        label->setHorizontalAlignment(iHorizontalAlignment::Left);
        return row;
    };

    auto addText = [&](const iaString &name, const iaString &tip) -> iWidgetLineTextEditPtr
    {
        iWidgetLineTextEditPtr edit = new iWidgetLineTextEdit(addRow(name, tip));
        edit->setTooltip(tip);
        edit->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        edit->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));
        return edit;
    };

    addSection("General");
    const iaString matTip("Material used to render particle billboards.");
    _material = new iUserControlMaterial(addRow("Material", matTip));
    _material->setTooltip(matTip);
    _material->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _material->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString emitterTip("Particle emitter supplying spawn positions and directions.");
    _emitterID = new UserControlEmitterSelection(_sceneID, _entityID, addRow("Emitter ID", emitterTip));
    _emitterID->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    const iaString maxTip("Maximum concurrent live particles (0 for unlimited).");
    _maxParticles = new iWidgetLineTextEdit(addRow("Max Count", maxTip));
    _maxParticles->setTooltip(maxTip);
    _maxParticles->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _maxParticles->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString periodTip("Duration of one emission cycle in seconds.");
    _periodTime = new iWidgetLineTextEdit(addRow("Period", periodTip));
    _periodTime->setTooltip(periodTip);
    _periodTime->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _periodTime->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString dragTip("Air drag factor slowing particle velocity over time (0.0 to 1.0).");
    _airDrag = new iWidgetLineTextEdit(addRow("Air Drag", dragTip));
    _airDrag->setTooltip(dragTip);
    _airDrag->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _airDrag->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString loopTip("When enabled, the emission cycle repeats indefinitely.");
    _loop = new iWidgetCheckBox(addRow("Loop", loopTip));
    _loop->setTooltip(loopTip);
    _loop->setHorizontalAlignment(iHorizontalAlignment::Left);
    _loop->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString velTip("Aligns particle quad orientation with particle velocity direction.");
    _velocityOriented = new iWidgetCheckBox(addRow("Vel. Orient", velTip));
    _velocityOriented->setTooltip(velTip);
    _velocityOriented->setHorizontalAlignment(iHorizontalAlignment::Left);
    _velocityOriented->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    iWidgetBoxLayoutPtr btnRow = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, currentLayout);
    btnRow->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr startBtn = new iWidgetButton(btnRow);
    startBtn->setText("Start");
    startBtn->setTooltip("Starts or resumes particle emission and simulation.");
    startBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onStartClicked));
    iWidgetButtonPtr stopBtn = new iWidgetButton(btnRow);
    stopBtn->setText("Stop");
    stopBtn->setTooltip("Pauses particle emission and simulation.");
    stopBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onStopClicked));
    iWidgetButtonPtr resetBtn = new iWidgetButton(btnRow);
    resetBtn->setText("Reset");
    resetBtn->setTooltip("Clears all active particles and resets the cycle timer.");
    resetBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onResetClicked));
    addSection("Texture");
    _textureColumns = addText("Columns", "Number of horizontal tiles in the first particle texture (1 to 255).");
    _textureRows = addText("Rows", "Number of vertical tiles in the first particle texture (1 to 255).");
    _tileIncrement = addText("Tile Increment", "Amount the texture tile index advances per simulation frame.");
    _secondTextureRotation = addText("2nd Rotation", "Rotation of the second texture in radians per simulation frame.");
    _thirdTextureRotation = addText("3rd Rotation", "Rotation of the third texture in radians per simulation frame.");

    addSection("Vortex");
    _vortexToParticleRate = addText("Vortex Rate", "Fraction of particles that become vortices (0 to 1; 0.01 = 1%).");
    _vortexTorqueMin = addText("Min Torque", "Minimum torque of vortex particles.");
    _vortexTorqueMax = addText("Max Torque", "Maximum torque of vortex particles.");
    _vortexRangeMin = addText("Min Range", "Minimum distance in which a vortex affects other particles.");
    _vortexRangeMax = addText("Max Range", "Maximum distance in which a vortex affects other particles.");
    _vorticityConfinement = addText("Confinement", "Vorticity confinement force.");
    _vortexCheckRange = addText("Check Range", "Number of neighboring particles a vortex checks (0 to 255).");

    addSection("Gradients");
    const iaString colorTip("Color and opacity over the remaining lifetime of a particle (1 at birth, 0 at death). Click to edit.");
    _colorGradient = new iWidgetColorGradient(addRow("Color", colorTip));
    _colorGradient->setTooltip(colorTip);
    _colorGradient->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _colorGradient->setMinHeight(30);
    _colorGradient->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onGradientClicked));

    for (int32 i = 0; i < GradientCount; ++i)
    {
        const ParticleGradientInfo &info = s_gradientInfo[i];
        const iaString tip = iaString(info._tip) + iaString(" Click to edit.");
        iWidgetBoxLayoutPtr row = addRow(info._name, tip);
        iWidgetGraphPtr graph = new iWidgetGraph(row);
        graph->setTooltip(tip);
        graph->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        graph->setMinHeight(50);
        graph->setExtrapolateData();
        graph->setViewGrid();
        if (info._range)
        {
            graph->setLineColor(0, iaColor4f(1.0f, 0.0f, 0.0f, 1.0f));
            graph->setLineColor(1, iaColor4f(0.0f, 1.0f, 0.0f, 1.0f));
        }
        else
        {
            graph->setLineColor(0, iaColor4f(0.0f, 0.0f, 1.0f, 1.0f));
        }
        graph->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onGradientClicked));
        _gradients[i] = graph;
    }
}

void UserControlComponentParticleSystem::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentParticleSystem::onStartClicked(iWidgetPtr source)
{
    if (auto *comp = getComponent()) comp->start();
}

void UserControlComponentParticleSystem::onStopClicked(iWidgetPtr source)
{
    if (auto *comp = getComponent()) comp->stop();
}

void UserControlComponentParticleSystem::onResetClicked(iWidgetPtr source)
{
    if (auto *comp = getComponent()) comp->reset();
}

std::vector<std::vector<iaVector2f>> UserControlComponentParticleSystem::getGradientPoints(const iParticleSystem &ps, int32 gradient) const
{
    std::vector<std::vector<iaVector2f>> points;

    if (gradient == Emission || gradient == SizeScale)
    {
        iaKeyFrameGraphf graph;
        if (gradient == Emission)
        {
            ps.getEmissionGradient(graph);
        }
        else
        {
            ps.getSizeScaleGradient(graph);
        }
        points.resize(1);
        for (const auto &value : graph.getValues())
        {
            points[0].push_back(iaVector2f(static_cast<float32>(value.first), value.second));
        }
        return points;
    }

    iaKeyFrameGraphVector2f graph;
    switch (gradient)
    {
    case StartAge:
        ps.getStartAgeGradient(graph);
        break;
    case StartSize:
        ps.getStartSizeGradient(graph);
        break;
    case StartVelocity:
        ps.getStartVelocityGradient(graph);
        break;
    case StartLift:
        ps.getStartLiftGradient(graph);
        break;
    case StartOrientation:
        ps.getStartOrientationGradient(graph);
        break;
    case StartOrientationRate:
        ps.getStartOrientationRateGradient(graph);
        break;
    default:
        return points;
    }

    const float32 scale = (gradient == StartOrientation || gradient == StartOrientationRate) ? static_cast<float32>(180.0 / M_PI) : 1.0f;
    points.resize(2);
    for (const auto &value : graph.getValues())
    {
        points[0].push_back(iaVector2f(static_cast<float32>(value.first), value.second._x * scale));
        points[1].push_back(iaVector2f(static_cast<float32>(value.first), value.second._y * scale));
    }
    return points;
}

void UserControlComponentParticleSystem::updateGradients(const iParticleSystem &ps)
{
    _colorGradient->setGradient(ps.getColorGradient());
    for (int32 i = 0; i < GradientCount; ++i)
    {
        const auto points = getGradientPoints(ps, i);
        _gradients[i]->clearPoints();
        for (size_t j = 0; j < points.size(); ++j)
        {
            _gradients[i]->setPoints(j, points[j]);
        }
    }
}

void UserControlComponentParticleSystem::onUpdateUI()
{
    auto *comp = getComponent();
    if (comp == nullptr) return;
    iParticleSystem &ps = comp->getParticleSystem();

    _ignoreUpdate = true;
    _material->setID(comp->getMaterial() != nullptr ? comp->getMaterial()->getID() : iResourceID::getInvalid());
    _emitterID->refreshEmitters();
    _maxParticles->setText(iaString::toString(comp->getMaxParticleCount()));
    _periodTime->setText(iaString::toString(ps.getPeriodTime(), 3));
    _airDrag->setText(iaString::toString(ps.getAirDrag(), 3));
    _loop->setChecked(comp->isLooped());
    _velocityOriented->setChecked(ps.getVelocityOriented());
    _textureColumns->setText(iaString::toString(static_cast<uint32>(ps.getTextureColumns())));
    _textureRows->setText(iaString::toString(static_cast<uint32>(ps.getTextureRows())));
    _tileIncrement->setText(formatParticleFloat(ps.getTileIncrement()));
    _secondTextureRotation->setText(formatParticleFloat(ps.getSecondTextureRotation()));
    _thirdTextureRotation->setText(formatParticleFloat(ps.getThirdTextureRotation()));
    _vortexToParticleRate->setText(formatParticleFloat(ps.getVortexToParticleRate()));
    _vortexTorqueMin->setText(formatParticleFloat(ps.getVortexTorqueMin()));
    _vortexTorqueMax->setText(formatParticleFloat(ps.getVortexTorqueMax()));
    _vortexRangeMin->setText(formatParticleFloat(ps.getVortexRangeMin()));
    _vortexRangeMax->setText(formatParticleFloat(ps.getVortexRangeMax()));
    _vorticityConfinement->setText(formatParticleFloat(ps.getVorticityConfinement()));
    _vortexCheckRange->setText(iaString::toString(static_cast<uint32>(ps.getVortexCheckRange())));
    updateGradients(ps);
    _ignoreUpdate = false;
}

void UserControlComponentParticleSystem::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    auto *comp = getComponent();
    if (comp == nullptr) return;
    iParticleSystem &ps = comp->getParticleSystem();

    const iResourceID matID = _material->getID();
    const iResourceID currentMatID = comp->getMaterial() != nullptr ? comp->getMaterial()->getID() : iResourceID::getInvalid();
    if (!(matID == currentMatID))
    {
        comp->setMaterial(matID.isValid() ? iResourceManager::getInstance().requestResource<iMaterial>(matID) : nullptr);
    }

    auto readRoundedFloat = [](iWidgetLineTextEditPtr edit, float32 current) -> float32
    {
        if (edit->getText() == iaString::toString(current, 3))
        {
            return current;
        }
        const float32 value = static_cast<float32>(iaString::toFloat(edit->getText()));
        return std::isfinite(value) ? value : current;
    };

    auto readFloat = [](iWidgetLineTextEditPtr edit, float32 current) -> float32
    {
        if (edit->getText() == formatParticleFloat(current))
        {
            return current;
        }
        const float32 value = static_cast<float32>(iaString::toFloat(edit->getText()));
        return std::isfinite(value) ? value : current;
    };

    const uint16 maxParticles = static_cast<uint16>(std::clamp<int64>(iaString::toInt(_maxParticles->getText()), 0, 65535));
    if (comp->getMaxParticleCount() != maxParticles)
    {
        comp->setMaxParticleCount(maxParticles);
    }

    const float32 period = readRoundedFloat(_periodTime, ps.getPeriodTime());
    if (period != ps.getPeriodTime()) ps.setPeriodTime(period);
    const float32 airDrag = readRoundedFloat(_airDrag, ps.getAirDrag());
    if (airDrag != ps.getAirDrag()) ps.setAirDrag(airDrag);
    if (comp->isLooped() != _loop->isChecked()) comp->setLoop(_loop->isChecked());
    if (ps.getVelocityOriented() != _velocityOriented->isChecked()) ps.setVelocityOriented(_velocityOriented->isChecked());

    const uint8 columns = static_cast<uint8>(std::clamp<int64>(iaString::toInt(_textureColumns->getText()), 1, 255));
    const uint8 rows = static_cast<uint8>(std::clamp<int64>(iaString::toInt(_textureRows->getText()), 1, 255));
    if (columns != ps.getTextureColumns() || rows != ps.getTextureRows()) ps.setTextureTiling(columns, rows);
    ps.setTileIncrement(readFloat(_tileIncrement, ps.getTileIncrement()));
    ps.setSecondTextureRotation(readFloat(_secondTextureRotation, ps.getSecondTextureRotation()));
    ps.setThirdTextureRotation(readFloat(_thirdTextureRotation, ps.getThirdTextureRotation()));

    const float32 vortexRate = readFloat(_vortexToParticleRate, ps.getVortexToParticleRate());
    if (vortexRate != ps.getVortexToParticleRate()) ps.setVortexToParticleRate(std::clamp(vortexRate, 0.0f, 1.0f));
    const float32 torqueMin = readFloat(_vortexTorqueMin, ps.getVortexTorqueMin());
    const float32 torqueMax = readFloat(_vortexTorqueMax, ps.getVortexTorqueMax());
    if (torqueMin != ps.getVortexTorqueMin() || torqueMax != ps.getVortexTorqueMax()) ps.setVortexTorque(torqueMin, torqueMax);
    const float32 rangeMin = readFloat(_vortexRangeMin, ps.getVortexRangeMin());
    const float32 rangeMax = readFloat(_vortexRangeMax, ps.getVortexRangeMax());
    if (rangeMin != ps.getVortexRangeMin() || rangeMax != ps.getVortexRangeMax()) ps.setVortexRange(rangeMin, rangeMax);
    const float32 confinement = readFloat(_vorticityConfinement, ps.getVorticityConfinement());
    if (confinement != ps.getVorticityConfinement()) ps.setVorticityConfinement(confinement);
    ps.setVortexCheckRange(static_cast<uint8>(std::clamp<int64>(iaString::toInt(_vortexCheckRange->getText()), 0, 255)));
}

void UserControlComponentParticleSystem::onGradientClicked(iWidgetPtr source)
{
    auto *comp = getComponent();
    if (comp == nullptr || !isEnabled() || _graphDialog != nullptr || _colorGradientDialog != nullptr)
    {
        return;
    }
    const iParticleSystem &ps = comp->getParticleSystem();

    if (source == _colorGradient)
    {
        iaKeyFrameGraphColor4f color = ps.getColorGradient();
        if (color.isEmpty())
        {
            color.setValue(0.0, iaColor4f(1.0f, 1.0f, 1.0f, 1.0f));
        }
        _colorGradientDialog = new iDialogColorGradient();
        _colorGradientDialog->setColorGradient(color);
        _colorGradientDialog->open(iDialogCloseDelegate(this, &UserControlComponentParticleSystem::onGradientDialogClosed));
        return;
    }

    for (int32 i = 0; i < GradientCount; ++i)
    {
        if (source != _gradients[i])
        {
            continue;
        }

        const ParticleGradientInfo &info = s_gradientInfo[i];
        auto points = getGradientPoints(ps, i);
        float32 xMax = i == SizeScale ? 1.0f : 100.0f;
        float32 yMin = info._yMin;
        float32 yMax = info._yMax;
        for (const auto &curve : points)
        {
            for (const auto &point : curve)
            {
                xMax = std::max(xMax, point._x);
                yMin = std::min(yMin, point._y);
                yMax = std::max(yMax, point._y);
            }
        }
        if (points.empty() || points[0].empty())
        {
            points.assign(info._range ? 2 : 1, std::vector<iaVector2f>{iaVector2f(0.0f, 1.0f)});
        }

        _editedGradient = i;
        _graphDialog = new iDialogGraph();
        _graphDialog->configureXAxis(0.0f, xMax, 0.001f);
        _graphDialog->configureYAxis(yMin, yMax, info._yStep);
        _graphDialog->setTitle(info._title);
        _graphDialog->setAxisName(0, "Time");
        if (info._range)
        {
            _graphDialog->setAxisName(1, "Min");
            _graphDialog->setAxisName(2, "Max");
        }
        else
        {
            _graphDialog->setAxisName(1, info._axis);
        }
        _graphDialog->setAfterPoint(info._afterPoint);
        _graphDialog->open(iDialogCloseDelegate(this, &UserControlComponentParticleSystem::onGradientDialogClosed), points);
        return;
    }
}

void UserControlComponentParticleSystem::onGradientDialogClosed(iDialogPtr dialog)
{
    auto *comp = getComponent();
    if (dialog == _colorGradientDialog && _colorGradientDialog != nullptr)
    {
        if (comp != nullptr && _colorGradientDialog->getReturnState() == iDialogReturnState::Ok)
        {
            const iaKeyFrameGraphColor4f &edited = _colorGradientDialog->getColorGradient();
            const iaKeyFrameGraphColor4f &current = comp->getParticleSystem().getColorGradient();
            if (edited.getValues() != current.getValues() || edited.getInterpolationMode() != current.getInterpolationMode())
            {
                comp->getParticleSystem().setColorGradient(edited);
            }
        }
        delete _colorGradientDialog;
        _colorGradientDialog = nullptr;
    }
    else if (dialog == _graphDialog && _graphDialog != nullptr)
    {
        if (comp != nullptr && _graphDialog->getReturnState() == iDialogReturnState::Ok && _editedGradient >= 0)
        {
            iParticleSystem &ps = comp->getParticleSystem();
            const auto &points = _graphDialog->getGraphs();
            const int32 gradient = _editedGradient;
            if (!points.empty() && !points[0].empty() &&
                !sameGradientPoints(points, getGradientPoints(ps, gradient)))
            {
                if (gradient == Emission || gradient == SizeScale)
                {
                    iaKeyFrameGraphf graph;
                    if (gradient == Emission)
                    {
                        ps.getEmissionGradient(graph);
                    }
                    else
                    {
                        ps.getSizeScaleGradient(graph);
                    }
                    graph.clear();
                    for (const auto &point : points[0])
                    {
                        graph.setValue(point._x, point._y);
                    }
                    if (gradient == Emission)
                    {
                        ps.setEmissionGradient(graph);
                    }
                    else
                    {
                        ps.setSizeScaleGradient(graph);
                    }
                }
                else if (points.size() > 1 && points[0].size() == points[1].size())
                {
                    const float32 scale = (gradient == StartOrientation || gradient == StartOrientationRate) ? static_cast<float32>(M_PI / 180.0) : 1.0f;
                    iaKeyFrameGraphVector2f rangePrevious;
                    switch (gradient)
                    {
                    case StartAge:
                        ps.getStartAgeGradient(rangePrevious);
                        break;
                    case StartSize:
                        ps.getStartSizeGradient(rangePrevious);
                        break;
                    case StartVelocity:
                        ps.getStartVelocityGradient(rangePrevious);
                        break;
                    case StartLift:
                        ps.getStartLiftGradient(rangePrevious);
                        break;
                    case StartOrientation:
                        ps.getStartOrientationGradient(rangePrevious);
                        break;
                    case StartOrientationRate:
                        ps.getStartOrientationRateGradient(rangePrevious);
                        break;
                    }

                    iaKeyFrameGraphVector2f graph = rangePrevious;
                    graph.clear();
                    const auto previousPoints = getGradientPoints(ps, gradient);
                    for (size_t i = 0; i < points[0].size(); ++i)
                    {
                        float32 x = points[0][i]._x;
                        float64 time = x;
                        iaVector2f value(points[0][i]._y * scale, points[1][i]._y * scale);
                        if (i < rangePrevious.getValues().size() &&
                            previousPoints[0][i]._x == x)
                        {
                            time = rangePrevious.getValues()[i].first;
                        }
                        if (i < rangePrevious.getValues().size())
                        {
                            if (previousPoints[0][i]._y == points[0][i]._y)
                            {
                                value._x = rangePrevious.getValues()[i].second._x;
                            }
                            if (previousPoints[1][i]._y == points[1][i]._y)
                            {
                                value._y = rangePrevious.getValues()[i].second._y;
                            }
                        }
                        graph.setValue(time, value);
                    }

                    switch (gradient)
                    {
                    case StartAge:
                        ps.setStartAgeGradient(graph);
                        break;
                    case StartSize:
                        ps.setStartSizeGradient(graph);
                        break;
                    case StartVelocity:
                        ps.setStartVelocityGradient(graph);
                        break;
                    case StartLift:
                        ps.setStartLiftGradient(graph);
                        break;
                    case StartOrientation:
                        ps.setStartOrientationGradient(graph);
                        break;
                    case StartOrientationRate:
                        ps.setStartOrientationRateGradient(graph);
                        break;
                    }
                }
            }
        }
        delete _graphDialog;
        _graphDialog = nullptr;
        _editedGradient = -1;
    }

    if (comp != nullptr)
    {
        updateGradients(comp->getParticleSystem());
    }
}

UserControlEmitterSelection *UserControlComponentParticleSystem::getEmitterSelection() const
{
    return _emitterID;
}

void UserControlComponentParticleSystem::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iParticleSystemComponent>();
}
