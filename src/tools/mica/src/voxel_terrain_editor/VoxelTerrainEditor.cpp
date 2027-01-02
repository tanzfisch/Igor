// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "VoxelTerrainEditor.h"

#include <igor/ui/widgets/iWidgetSplitter.h>
#include <igor/ui/widgets/iWidgetScroll.h>

#include "../MicaDefines.h"

#include <igor/resources/texture/iPixmap.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/threading/iTaskManager.h>
#include <igor/threading/tasks/iTask.h>

#include <mutex>
#include <vector>

#include <algorithm>
#include <cmath>
#include <cstdlib>

const float64 PREVIEW_DEBOUNCE_MS = 150.0;

bool sameSettings(const iVoxelTerrainGeneratorSettings &a, const iVoxelTerrainGeneratorSettings &b)
{
    return a._seed == b._seed &&
           a._noiseMode == b._noiseMode &&
           a._seaLevel == b._seaLevel &&
           a._baseElevation == b._baseElevation &&
           a._reliefAmplitude == b._reliefAmplitude &&
           a._octaves == b._octaves &&
           a._frequency == b._frequency &&
           a._persistence == b._persistence &&
           a._lacunarity == b._lacunarity &&
           a._domainWarp == b._domainWarp &&
           a._ridgeWeight == b._ridgeWeight &&
           a._ridgeSharpness == b._ridgeSharpness &&
           a._slopeWarp == b._slopeWarp &&
           a._detailFalloff == b._detailFalloff &&
           a._detailMaxAmplitude == b._detailMaxAmplitude &&
           a._ridgeFeedbackLimit == b._ridgeFeedbackLimit &&
           a._heightExponent == b._heightExponent &&
           a._derivativeDamping == b._derivativeDamping &&
           a._gullyStrength == b._gullyStrength &&
           a._gullyScale == b._gullyScale &&
           a._gullyDetail == b._gullyDetail &&
           a._terraceStrength == b._terraceStrength &&
           a._terraceStepHeight == b._terraceStepHeight &&
           a._maskStrength == b._maskStrength &&
           a._maskScale == b._maskScale &&
           a._maskCoverage == b._maskCoverage &&
           a._basinDepth == b._basinDepth &&
           a._shelfDepth == b._shelfDepth &&
           a._shelfWidth == b._shelfWidth &&
           a._shoreApronWidth == b._shoreApronWidth &&
           a._cellProfile == b._cellProfile &&
           a._cellWeight == b._cellWeight &&
           a._cellSize == b._cellSize &&
           a._cellHeight == b._cellHeight &&
           a._cellCoverage == b._cellCoverage &&
           a._cellWallSteepness == b._cellWallSteepness &&
           a._cellRadialCarve == b._cellRadialCarve &&
           a._cellRimWidth == b._cellRimWidth &&
           a._cellBasinDepth == b._cellBasinDepth &&
           a._channelWeight == b._channelWeight &&
           a._channelScale == b._channelScale &&
           a._channelDepth == b._channelDepth &&
           a._channelBankHeight == b._channelBankHeight &&
           a._overhangStrength == b._overhangStrength &&
           a._overhangScale == b._overhangScale &&
           a._notchDepth == b._notchDepth &&
           a._notchHeight == b._notchHeight &&
           a._caveStrength == b._caveStrength &&
           a._caveScale == b._caveScale &&
           a._sculptOnlyCells == b._sculptOnlyCells &&
           a._warpScale == b._warpScale &&
           a._warpOctaves == b._warpOctaves &&
           a._warpPersistence == b._warpPersistence &&
           a._warpType == b._warpType &&
           a._warp2Amplitude == b._warp2Amplitude &&
           a._warp2Scale == b._warp2Scale &&
           a._verticalWarp == b._verticalWarp &&
           a._verticalWarpScale == b._verticalWarpScale &&
           a._caveStyle == b._caveStyle &&
           a._caveOctaves == b._caveOctaves &&
           a._caveThreshold == b._caveThreshold &&
           a._caveWidth == b._caveWidth &&
           a._caveVerticalStretch == b._caveVerticalStretch &&
           a._caveMinDepth == b._caveMinDepth &&
           a._caveMaxDepth == b._caveMaxDepth &&
           a._caveDepthFade == b._caveDepthFade &&
           a._caveMinHeightOffset == b._caveMinHeightOffset &&
           a._caveMaxHeightOffset == b._caveMaxHeightOffset &&
           a._caveEntranceStrength == b._caveEntranceStrength &&
           a._caveSeedOffset == b._caveSeedOffset;
}

struct VoxelTerrainPreviewResult
{
    std::mutex _mutex;

    bool _done = false;

    iVoxelTerrainPreviewImage _image;
    float64 _milliseconds = 0.0;
};

class VoxelTerrainPreviewTask : public iTask
{
public:
    VoxelTerrainPreviewTask(const iVoxelTerrainGeneratorSettings &settings, const std::shared_ptr<VoxelTerrainPreviewResult> &result)
        : _settings(settings), _result(result)
    {
    }

private:
    iVoxelTerrainGeneratorSettings _settings;
    std::shared_ptr<VoxelTerrainPreviewResult> _result;

    void run() override
    {
        const iaTime start = iTimer::getInstance().getTime();
        iVoxelTerrainPreviewSettings previewSettings;
        previewSettings._width = 256;
        previewSettings._height = 256;
        iVoxelTerrainPreviewImage image = iVoxelTerrainPreview::render(_settings, previewSettings);
        const float64 milliseconds = (iTimer::getInstance().getTime() - start).getMilliseconds();

        std::lock_guard<std::mutex> lock(_result->_mutex);
        _result->_image = std::move(image);
        _result->_milliseconds = milliseconds;
        _result->_done = true;
    }
};

VoxelTerrainEditor *VoxelTerrainEditor::s_instance = nullptr;

namespace
{
    uint64 parseUInt64(const iaString &text, uint64 fallback)
    {
        char buffer[128];
        text.getData(buffer, sizeof(buffer));
        if (buffer[0] == '\0')
        {
            return fallback;
        }

        char *endPtr = nullptr;
        const unsigned long long parsed = std::strtoull(buffer, &endPtr, 10);
        if (endPtr == buffer)
        {
            return fallback;
        }

        return static_cast<uint64>(parsed);
    }

    bool isPersistentMaterial(const iMaterialPtr &material)
    {
        if (material == nullptr || !material->getID().isValid() || !iResourceManager::isInstantiated())
        {
            return false;
        }

        return !iResourceManager::getInstance().getFilename(material->getID()).isEmpty() ||
               !iResourceManager::getInstance().getAlias(material->getID()).isEmpty() ||
               !material->getSource().isEmpty();
    }

    const int32 DIALOG_PADDING = 6;
    const int32 PREVIEW_SIZE = 48;
    const int32 PREVIEW_PANEL_SIZE = 256;

    float64 parseFloat64(const iaString &text, float64 fallback)
    {
        char buffer[128];
        text.getData(buffer, sizeof(buffer));
        if (buffer[0] == '\0')
        {
            return fallback;
        }
        char *endPtr = nullptr;
        const double parsed = std::strtod(buffer, &endPtr);
        if (endPtr == buffer || !std::isfinite(parsed))
        {
            return fallback;
        }
        return static_cast<float64>(parsed);
    }

    int32 scaled(int32 value)
    {
        return static_cast<int32>(static_cast<float32>(value) * iWidget::getScale());
    }

    void updateScaledSizes(iWidgetPtr widget)
    {
        if (widget->getWidgetType() == iWidgetType::iWidgetPicture &&
            widget->getConfiguredMinWidth() == PREVIEW_PANEL_SIZE)
        {
            static_cast<iWidgetPicturePtr>(widget)->setMaxSize(scaled(PREVIEW_PANEL_SIZE), scaled(PREVIEW_PANEL_SIZE));
        }
        else if (widget->getWidgetType() == iWidgetType::iWidgetPicture &&
            widget->getConfiguredMinWidth() != PREVIEW_PANEL_SIZE &&
            (widget->getMinWidth() <= PREVIEW_SIZE || widget->getConfiguredMinWidth() <= PREVIEW_SIZE))
        {
            iWidgetPicturePtr picture = static_cast<iWidgetPicturePtr>(widget);
            picture->setMinSize(PREVIEW_SIZE, PREVIEW_SIZE);
            picture->setMaxSize(scaled(PREVIEW_SIZE), scaled(PREVIEW_SIZE));
        }
        else if (widget->getWidgetType() == iWidgetType::iWidgetGroupBox)
        {
            static_cast<iWidgetGroupBoxPtr>(widget)->setBorder(scaled(8));
        }

        for (const auto child : widget->getChildren())
        {
            updateScaledSizes(child);
        }
    }

    /*! shared label column width of one terrain editor

    every parameter label registers its text, so all rows and sections use the width of the widest label
    */
    struct TerrainLabelGroup
    {
        /*! texts of all parameter labels
         */
        std::vector<iaString> _texts;

        /*! font the cached width was measured with
         */
        iTextureFontPtr _font;

        /*! font size the cached width was measured with
         */
        float32 _fontSize = 0.0f;

        /*! UI scale the cached width was measured with
         */
        float32 _scale = 0.0f;

        /*! true if the cached width is up to date
         */
        bool _valid = false;

        /*! cached column width
         */
        float32 _width = 0.0f;

        /*! adds a parameter label text and invalidates the cached width

        \param text the label text
        */
        void add(const iaString &text)
        {
            _texts.push_back(text);
            _valid = false;
        }

        /*! \returns the width of the shared label column
         */
        float32 getWidth()
        {
            const auto theme = iWidgetManager::getInstance().getTheme();
            const auto font = theme->getFont();
            const float32 fontSize = theme->getFontSize();
            const float32 scale = iWidget::getScale();

            if (!_valid || _font != font || _fontSize != fontSize || _scale != scale)
            {
                _width = static_cast<float32>(scaled(MICA_REGULAR_LABEL_SIZE + 20));
                for (const auto &text : _texts)
                {
                    _width = std::max(_width, font->measureWidth(text, fontSize));
                }
                _width += static_cast<float32>(scaled(10));
                _font = font;
                _fontSize = fontSize;
                _scale = scale;
                _valid = true;
            }

            return _width;
        }
    };

    /*! parameter label sharing its width with the other parameter labels of the editor
     */
    class TerrainLabel : public iWidgetLabel
    {
    public:
        /*! creates a parameter label

        \param parent parent widget
        \param text label text
        \param group shared label column of the editor
        */
        TerrainLabel(const iWidgetPtr parent, const iaString &text, const std::shared_ptr<TerrainLabelGroup> &group)
            : iWidgetLabel(parent),
              _group(group)
        {
            setText(text);
            setHorizontalAlignment(iHorizontalAlignment::Left);
            setVerticalAlignment(iVerticalAlignment::Center);
            _group->add(text);
        }

    protected:
        /*! sets the minimum size to the shared label column width and the height of the text
         */
        void calcMinSize() override
        {
            const auto theme = iWidgetManager::getInstance().getTheme();
            const float32 fontSize = theme->getFontSize();
            const int32 height = static_cast<int32>(theme->getFont()->measureHeight(getText(), fontSize, 0.0f));
            updateMinSize(static_cast<int32>(std::ceil(_group->getWidth())), height);
        }

    private:
        /*! shared label column of the editor
         */
        std::shared_ptr<TerrainLabelGroup> _group;
    };

    class TerrainPaddedContainer : public iWidget
    {
    public:
        TerrainPaddedContainer(const iWidgetPtr parent, int32 padding)
            : iWidget(iWidgetType::iUserControl, iWidgetKind::Layout, parent),
              _padding(padding)
        {
            setHorizontalAlignment(iHorizontalAlignment::Stretch);
            setVerticalAlignment(iVerticalAlignment::Stretch);
        }

    protected:
        void calcMinSize() override
        {
            const int32 padding = scaled(_padding);
            setClientArea(padding, padding, padding, padding);

            int32 width = 0;
            int32 height = 0;
            if (!getChildren().empty())
            {
                width = getChildren().front()->getMinWidth();
                height = getChildren().front()->getMinHeight();
            }

            if (_scroll != nullptr &&
                !_scroll->getChildren().empty())
            {
                width = std::max(width, _scroll->getChildren().front()->getMinWidth() + _scroll->getScollbarWidth() + 4);
            }

            updateMinSize(width, height);
        }

        void updateAlignment(int32 clientWidth, int32 clientHeight) override
        {
            iWidgetPtr parent = getParent();
            if (parent != nullptr &&
                parent->getWidgetType() == iWidgetType::iWidgetScroll)
            {
                iWidgetScrollPtr scroll = static_cast<iWidgetScrollPtr>(parent);
                setHorizontalAlignment(iHorizontalAlignment::Stretch);
                iWidget::updateAlignment(std::max(getMinWidth(), clientWidth - scroll->getScollbarWidth() - 4), clientHeight);
                setHorizontalAlignment(iHorizontalAlignment::Left);
                return;
            }

            iWidget::updateAlignment(clientWidth, clientHeight);
        }

        void onUpdate() override
        {
            updateScaledSizes(this);
        }

    public:
        /*! scroll area whose content determines the width of this container
         */
        iWidgetScrollPtr _scroll = nullptr;

    private:
        /*! padding around the content in logical pixels
         */
        int32 _padding;
    };

}

    const std::vector<std::pair<iaString, iaString>> &terrainTooltips()
    {
        static const std::vector<std::pair<iaString, iaString>> tips = {
            {"Preset", "Copies a built-in preset's parameters into the fields. Presets never change; only the settings in the fields are applied and saved. Shows Custom when the settings do not exactly match a preset."},
            {"Seed", "Seed of the noise functions. Any integer; changing it gives a different but statistically similar landscape."},
            {"Noise Mode", "Simple Perlin is smooth rolling noise. Multifractal adds domain warping, ridges and slope feedback, which gives mountains, islands and cliffs."},
            {"Sea Level", "Height of the sea surface in world units. It is added to the generated height, so raising it lifts both the terrain and the water."},
            {"Base Elevation", "Base height of the relief above sea level, in world units. Raising it lifts the whole terrain relative to the sea."},
            {"Relief Amplitude", "Height range of the base noise in world units, typically 10 to 250. Raising it makes hills and mountains taller."},
            {"Octaves", "Number of noise layers, typically 1 to 8. More octaves add finer detail; each extra octave is smaller by the persistence."},
            {"Frequency", "Base noise frequency in cycles per world unit, typically 0.001 to 0.01. Raising it makes features smaller and more numerous."},
            {"Persistence", "Amplitude kept by each following octave, 0 to 1, typically around 0.5. Raising it makes fine detail stronger and the surface rougher."},
            {"Lacunarity", "Frequency multiplier between octaves, typically around 2. Raising it spaces octave detail further apart in scale."},
            {"Domain Warp", "Distance in world units by which the noise domain is displaced, typically 0 to 60. Raising it bends ridges and coastlines into more twisted shapes."},
            {"Ridge Weight", "Blend from smooth noise (0) to ridged noise (1). Raising it turns rounded hills into sharp mountain ridges."},
            {"Ridge Sharpness", "Exponent of the ridge profile, typically 1 to 3. Raising it makes ridge crests narrower and sharper."},
            {"Slope Warp", "Feedback of the accumulated slope into later octaves, typically 0 to 0.3. Raising it makes detail follow and steepen the slopes."},
            {"Detail Falloff", "Extra amplitude falloff of higher octaves, 0 or more, typically 0 to 1. Raising it reduces fine detail so high levels of detail do not get tall spikes."},
            {"Detail Max Amplitude", "Maximum amplitude of octaves above the first, in world units. 0 means unlimited. Lowering it caps the height of fine spikes."},
            {"Ridge Feedback Limit", "Limit of the slope fed back into later octaves. 0 means unlimited. Lowering it stops sharp ridges from amplifying later octaves."},
            {"Height Exponent", "Exponent applied to the normalized noise, typically 1 to 2. Raising it flattens low areas and makes peaks stand out more."},
            {"Warp Scale", "Frequency of the domain warp relative to the base frequency, typically 0.2 to 2. Raising it makes the warping vary over shorter distances."},
            {"Warp Octaves", "Number of noise layers in the domain warp, 1 to 8. More octaves add smaller bends to the warped shapes."},
            {"Warp Persistence", "Amplitude kept by each following warp octave, 0 to 1. Raising it makes the smaller warp bends stronger."},
            {"Warp Type", "Shape of the warp noise. Gradient is smooth, Ridged gives sharper creases, Turbulent gives folded, billowy distortions."},
            {"Second Warp Amplitude", "Distance in world units of a second warp applied to the already warped domain. 0 disables it. Raising it adds swirls within the warped shapes."},
            {"Second Warp Scale", "Frequency of the second warp relative to the first warp, typically 1 to 4. Raising it makes the second warp vary over shorter distances."},
            {"Vertical Warp", "Horizontal displacement in world units used to resample the column height in 3D. 0 disables it. Raising it makes cliffs and overhangs lean and twist. It affects voxel density only, not the 2D column height."},
            {"Vertical Warp Scale", "Frequency of the vertical warp noise in cycles per world unit, typically 0.005 to 0.05. Raising it makes the leaning vary over shorter distances."},
            {"Derivative Damping", "Damping of later octaves on steep slopes, typically 0 to 1. Raising it smooths detail on steep faces."},
            {"Gully Strength", "Depth of slope gullies in world units, typically 0 to 15. Raising it carves deeper channels into slopes."},
            {"Gully Scale", "Frequency of the gully pattern in cycles per world unit, typically 0.002 to 0.02. Raising it makes gullies narrower and closer together."},
            {"Gully Detail", "Amount of fine variation in the gullies, 0 to 1. Raising it makes gullies more irregular."},
            {"Terrace Strength", "Blend toward terraced heights, 0 to 1. Raising it makes flat steps more pronounced."},
            {"Terrace Step Height", "Height of one terrace step in world units, typically 5 to 40. Raising it makes fewer, taller steps."},
            {"Mask Strength", "Blend toward the land and basin mask, 0 to 1. Raising it separates islands from the sea floor more strongly."},
            {"Mask Scale", "Frequency of the land mask in cycles per world unit, typically 0.0005 to 0.002. Raising it makes islands smaller and more numerous."},
            {"Mask Coverage", "Fraction of the area that becomes land, 0.05 to 0.95. Raising it makes islands larger and leaves less sea."},
            {"Basin Depth", "Depth of the sea floor below sea level in world units, typically 10 to 80. Raising it makes the basins deeper."},
            {"Shelf Depth", "Depth of the shallow shelf around islands in world units, typically 2 to 20. Raising it lowers the shelf."},
            {"Shelf Width", "Width of the shelf transition in mask units, typically 0.05 to 0.4. Raising it widens the shallow shelf around islands."},
            {"Shore Apron Width", "Width of the shore apron in mask units, typically 0.02 to 0.3. Raising it widens the gentle slope at the shoreline."},
            {"Cell Profile", "Shape placed in Voronoi cells: none, steep columns, radial cones or ring rims."},
            {"Cell Weight", "Blend of the cellular feature layer, 0 to 1. Raising it makes columns, cones or rims stronger."},
            {"Cell Size", "Size of one Voronoi cell in world units, at least 8, typically 100 to 500. Raising it makes features larger and farther apart."},
            {"Cell Height", "Height of the cellular features in world units, typically 5 to 200. Raising it makes columns, cones or rims taller."},
            {"Cell Coverage", "Fraction of cells that contain a feature, 0 to 1. Raising it adds more columns, cones or rings."},
            {"Wall Steepness", "Steepness of column walls or cone flanks, typically 0.5 to 8. Raising it makes the walls steeper."},
            {"Radial Carve", "Strength of radial valleys on cones, 0 to 1. Raising it cuts deeper spokes into the cone flanks."},
            {"Rim Width", "Half width of a ring rim relative to the cell size, 0.02 to 0.45. Raising it makes the ring wider."},
            {"Cell Basin Depth", "Depth of the lagoon inside a ring rim in world units, typically 5 to 30. Raising it deepens the lagoon."},
            {"Channel Weight", "Blend of the braided channel layer, 0 to 1. Raising it makes channels and banks stronger."},
            {"Channel Scale", "Frequency of the channel pattern in cycles per world unit. Raising it makes channels narrower and closer together."},
            {"Channel Depth", "Depth of the channels in world units. Raising it cuts the channels deeper."},
            {"Channel Bank Height", "Height of the channel banks in world units. Raising it raises the banks beside the channels."},
            {"Overhang Strength", "Amplitude of 3D overhang displacement in world units, typically 0 to 20. Raising it makes cliffs bulge out and undercut more."},
            {"Overhang Scale", "Frequency of the overhang noise in cycles per world unit, typically 0.01 to 0.08. Raising it makes overhangs smaller and more frequent."},
            {"Notch Depth", "Horizontal undercut depth at sea level in world units, typically 0 to 15. Raising it cuts a deeper notch into the waterline."},
            {"Notch Height", "Vertical half height of the waterline notch in world units, typically 1 to 6. Raising it makes the notch taller."},
            {"Sculpt Only Cells", "If checked, overhangs and notches are limited to cellular feature walls. If unchecked, they apply everywhere."},
            {"Cave Style", "None disables caves. Cheese makes rounded hollows, Spaghetti makes winding tunnels, Both combines them."},
            {"Cave Strength", "Strength of the caves, 0 to 1. 0 disables caves. Raising it hollows more rock; for Spaghetti it also deepens the tunnels."},
            {"Cave Scale", "Frequency of the cave noise in cycles per world unit, typically 0.01 to 0.05. Raising it makes caves smaller and more numerous."},
            {"Cave Octaves", "Number of noise layers of the cave noise, typically 1 to 4. More octaves add smaller irregularities to the cave walls."},
            {"Cave Threshold", "Threshold of the cheese noise, typically -0.5 to 1. Raising it leaves fewer and smaller hollows."},
            {"Tunnel Width", "Width of spaghetti tunnels in noise units, typically 0.1 to 0.5. Raising it makes the tunnels wider."},
            {"Vertical Stretch", "Vertical frequency factor of the cave noise, typically 0.5 to 2. Raising it squashes caves vertically; lowering it stretches them."},
            {"Min Depth", "Minimum depth below the surface in world units where caves start, typically -2 to 10. Raising it keeps caves farther below the surface."},
            {"Max Depth", "Maximum depth below the surface in world units where caves end. 0 means unlimited. Raising it lets caves reach deeper."},
            {"Depth Fade", "Soft fade at the depth limits in world units, typically 0 to 10. Raising it makes caves fade in and out more gradually."},
            {"Min Height Offset", "Lowest height relative to sea level in world units where caves may exist. Raising it cuts off caves higher up."},
            {"Max Height Offset", "Highest height relative to sea level in world units where caves may exist. 0 means unlimited. Lowering it cuts off caves lower down."},
            {"Entrance Strength", "How strongly caves may open through the surface, 0 to 1. 0 keeps the surface closed. Raising it creates more cave entrances."},
            {"Cave Seed Offset", "Integer added to the seed for the cave noise. Changing it gives a different cave layout without changing the terrain shape."},
            {"Mode", "Texturing mode of the terrain surface."},
            {"Material", "Material used to render the terrain."},
            {"Top (Unit 0)", "Texture for upward facing terrain surfaces."},
            {"Sides (Unit 1)", "Texture for steep terrain sides."},
            {"Bottom (Unit 2)", "Texture for downward facing terrain surfaces."},
            {"LOD Ring Radius", "Radius of each level of detail ring, in blocks. Raising it keeps higher detail farther from the viewer."},
            {"Discovery Distance", "Number of lowest-LOD blocks streamed around the observer along X, Y and Z, at least 1 per axis. Y can be small for mostly flat worlds. The cost grows with X × Y × Z."},
            {"Physics Material", "Physics material id used for terrain collision."},
            {"Collision", "Create physics colliders for the finest terrain blocks around the observer and the collision anchors."},
            {"Collision Radius", "Radius around the observer and the collision anchors in which terrain colliders exist, in finest-detail blocks of 32 voxels. Raising it covers more terrain but builds more colliders."},
        };
        return tips;
    }

    void applyTerrainTooltips(iWidgetPtr widget)
    {
        if (widget == nullptr)
        {
            return;
        }

        const auto children = widget->getChildren();
        if (children.size() >= 2 && children[0]->getWidgetType() == iWidgetType::iWidgetLabel)
        {
            const iaString label = static_cast<iWidgetLabelPtr>(children[0])->getText();
            for (const auto &tip : terrainTooltips())
            {
                if (tip.first == label)
                {
                    children[0]->setTooltip(tip.second);
                    for (size_t i = 1; i < children.size(); ++i)
                    {
                        children[i]->setTooltip(tip.second);
                    }
                    break;
                }
            }
        }

        for (const auto child : children)
        {
            applyTerrainTooltips(child);
        }
    }

VoxelTerrainEditor::VoxelTerrainEditor()
{
    s_instance = this;

    setTitle("Voxel Terrain Editor");
    setResizeable(true);
    setMoveable(true);
    setAcceptESCToClose(true);
    setMinWidth(340);
    setMinHeight(720);

    init();

    setDockable(true);

    iProject::getInstance().getProjectUnloadedEvent().add(
        iProjectUnloadedDelegate(this, &VoxelTerrainEditor::onProjectUnloaded));
    iProject::getInstance().getProjectLoadedEvent().add(
        iProjectLoadedDelegate(this, &VoxelTerrainEditor::onProjectLoaded));
}

VoxelTerrainEditor::~VoxelTerrainEditor()
{
    stopListeningToSelection();

    if (iProject::isInstantiated())
    {
        iProject::getInstance().getProjectUnloadedEvent().remove(
            iProjectUnloadedDelegate(this, &VoxelTerrainEditor::onProjectUnloaded));
        iProject::getInstance().getProjectLoadedEvent().remove(
            iProjectLoadedDelegate(this, &VoxelTerrainEditor::onProjectLoaded));
    }

    if (s_instance == this)
    {
        s_instance = nullptr;
    }
}

void VoxelTerrainEditor::openForEntity(const iEntitySceneID &sceneID, const iEntityID &entityID)
{
    if (s_instance != nullptr)
    {
        s_instance->open(sceneID, entityID);
    }
}

void VoxelTerrainEditor::open(const iEntitySceneID &sceneID, const iEntityID &entityID)
{
    _sceneID = sceneID;
    _entityID = entityID;

    if (!isOpen())
    {
        dock();
        if (!isDocked())
        {
            setHorizontalAlignment(iHorizontalAlignment::Center);
            setVerticalAlignment(iVerticalAlignment::Center);
        }
        iDialog::open(iDialogCloseDelegate(), false, false);
    }

    readFromComponent();
}

void VoxelTerrainEditor::init()
{
    TerrainPaddedContainer *dialogContainer = new TerrainPaddedContainer(this, DIALOG_PADDING);
    iWidgetBoxLayoutPtr mainLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, dialogContainer);
    mainLayout->setSpacing(8);
    mainLayout->setStretchIndex(2);
    mainLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    mainLayout->setVerticalAlignment(iVerticalAlignment::Stretch);

    auto labelGroup = std::make_shared<TerrainLabelGroup>();
    auto addRow = [labelGroup](iWidgetBoxLayoutPtr parent, const iaString &labelText) -> iWidgetBoxLayoutPtr
    {
        iWidgetBoxLayoutPtr row = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, parent);
        row->setSpacing(6);
        row->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        row->setVerticalAlignment(iVerticalAlignment::Top);
        row->setStretchIndex(1);

        new TerrainLabel(row, labelText, labelGroup);

        return row;
    };

    auto addLineEdit = [&addRow](iWidgetBoxLayoutPtr parent, const iaString &labelText) -> iWidgetLineTextEditPtr
    {
        iWidgetLineTextEditPtr edit = new iWidgetLineTextEdit(addRow(parent, labelText));
        edit->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        edit->setHorizontalTextAlignment(iHorizontalAlignment::Left);
        return edit;
    };

    auto configurePicker = [](iWidgetPtr picker)
    {
        picker->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        picker->setVerticalAlignment(iVerticalAlignment::Top);
        picker->setMinHeight(PREVIEW_SIZE);

        iWidgetBoxLayoutPtr layout = static_cast<iWidgetBoxLayoutPtr>(picker->getChildren().front());
        layout->setSpacing(6);
        layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        layout->setVerticalAlignment(iVerticalAlignment::Top);

        iWidgetPicturePtr picture = nullptr;
        iWidgetPtr labels = nullptr;
        const std::vector<iWidgetPtr> children = layout->getChildren();
        for (const auto child : children)
        {
            if (child->getWidgetType() == iWidgetType::iWidgetPicture)
            {
                picture = static_cast<iWidgetPicturePtr>(child);
            }
            else
            {
                labels = child;
            }
        }

        if (picture != nullptr && labels != nullptr)
        {
            layout->removeWidget(picture);
            layout->removeWidget(labels);
            layout->addWidget(picture);
            layout->addWidget(labels);

            picture->setKeepAspectRatio(false);
            picture->setHorizontalAlignment(iHorizontalAlignment::Left);
            picture->setVerticalAlignment(iVerticalAlignment::Top);

            labels->setHorizontalAlignment(iHorizontalAlignment::Left);
            labels->setVerticalAlignment(iVerticalAlignment::Center);
            layout->setStretchIndex(1);
        }
    };

    auto addClearButton = [](iWidgetBoxLayoutPtr row) -> iWidgetButtonPtr
    {
        iWidgetButtonPtr button = new iWidgetButton(row);
        button->setText("Clear");
        button->setMinWidth(70);
        button->setHorizontalAlignment(iHorizontalAlignment::Left);
        button->setVerticalAlignment(iVerticalAlignment::Center);
        return button;
    };

    auto addSection = [](iWidgetBoxLayoutPtr sections, const iaString &title, int32 spacing = 5) -> iWidgetBoxLayoutPtr
    {
        iWidgetGroupBoxPtr section = new iWidgetGroupBox(sections);
        section->setText(title);
        section->setHeaderOnly();
        section->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        section->setVerticalAlignment(iVerticalAlignment::Top);
        iWidgetBoxLayoutPtr page = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, section);
        page->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        page->setVerticalAlignment(iVerticalAlignment::Top);
        page->setSpacing(spacing);
        section->setCollapsible(true);
        section->setCollapsed(sections->getChildren().size() > 1);
        return page;
    };

    _preset = new iWidgetSelectBox(addRow(mainLayout, "Preset"));
    const std::vector<iVoxelTerrainPreset> presets = iVoxelTerrainGenerator::getPresets();
    for (const iVoxelTerrainPreset preset : presets)
    {
        _preset->addItem(iVoxelTerrainGenerator::getPresetName(preset), preset);
    }
    _preset->addItem("Custom");
    _preset->setSelection(static_cast<uint32>(0));
    _preset->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _preset->getChangeEvent().add(iChangeDelegate(this, &VoxelTerrainEditor::onPresetChanged));

    _previewPicture = new iWidgetPicture(mainLayout);
    _previewPicture->setKeepAspectRatio(true);
    _previewPicture->setHorizontalAlignment(iHorizontalAlignment::Center);
    _previewPicture->setVerticalAlignment(iVerticalAlignment::Top);
    _previewPicture->setMinSize(PREVIEW_PANEL_SIZE, PREVIEW_PANEL_SIZE);
    _previewPicture->setMaxSize(scaled(PREVIEW_PANEL_SIZE), scaled(PREVIEW_PANEL_SIZE));

    if (iResourceManager::isInstantiated())
    {
        std::vector<uint8> placeholder(static_cast<size_t>(PREVIEW_PANEL_SIZE) * PREVIEW_PANEL_SIZE * 4);
        for (size_t i = 0; i < placeholder.size(); i += 4)
        {
            placeholder[i + 0] = 38;
            placeholder[i + 1] = 42;
            placeholder[i + 2] = 48;
            placeholder[i + 3] = 255;
        }
        iPixmapPtr pixmap = iPixmap::createPixmap(PREVIEW_PANEL_SIZE, PREVIEW_PANEL_SIZE, iColorFormat::RGBA, placeholder.data());
        _previewPicture->setTexture(iTextureFactory::pixmapToTexture(pixmap));
    }

    iWidgetScrollPtr scroll = new iWidgetScroll(mainLayout);
    dialogContainer->_scroll = scroll;
    TerrainPaddedContainer *sectionsContainer = new TerrainPaddedContainer(scroll, 0);
    sectionsContainer->setHorizontalAlignment(iHorizontalAlignment::Left);
    sectionsContainer->setVerticalAlignment(iVerticalAlignment::Top);
    iWidgetBoxLayoutPtr sections = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, sectionsContainer);
    sections->setSpacing(5);
    sections->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    sections->setVerticalAlignment(iVerticalAlignment::Top);

    iWidgetBoxLayoutPtr reliefLayout = addSection(sections, "Relief");
    _seed = addLineEdit(reliefLayout, "Seed");

    _noiseMode = new iWidgetSelectBox(addRow(reliefLayout, "Noise Mode"));
    _noiseMode->addItem("Simple Perlin", iVoxelTerrainNoiseMode::SimplePerlin);
    _noiseMode->addItem("Multifractal", iVoxelTerrainNoiseMode::Multifractal);
    _noiseMode->setSelection(static_cast<uint32>(0));
    _noiseMode->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    _seaLevel = addLineEdit(reliefLayout, "Sea Level");
    _baseElevation = addLineEdit(reliefLayout, "Base Elevation");
    _reliefAmplitude = addLineEdit(reliefLayout, "Relief Amplitude");

    _octaves = new iWidgetNumberChooser(addRow(reliefLayout, "Octaves"));
    _octaves->setMinMaxNumber(1.0f, 16.0f);
    _octaves->setAfterPoint(0);
    _octaves->setStepping(1.0f, 1.0f);
    _octaves->setSteppingWheel(1.0f, 1.0f);
    _octaves->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    _frequency = addLineEdit(reliefLayout, "Frequency");
    _persistence = addLineEdit(reliefLayout, "Persistence");
    _lacunarity = addLineEdit(reliefLayout, "Lacunarity");
    _domainWarp = addLineEdit(reliefLayout, "Domain Warp");
    _ridgeWeight = addLineEdit(reliefLayout, "Ridge Weight");
    _ridgeSharpness = addLineEdit(reliefLayout, "Ridge Sharpness");
    _slopeWarp = addLineEdit(reliefLayout, "Slope Warp");
    _detailFalloff = addLineEdit(reliefLayout, "Detail Falloff");
    _detailMaxAmplitude = addLineEdit(reliefLayout, "Detail Max Amplitude");
    _ridgeFeedbackLimit = addLineEdit(reliefLayout, "Ridge Feedback Limit");
    _heightExponent = addLineEdit(reliefLayout, "Height Exponent");

    iWidgetBoxLayoutPtr warpLayout = addSection(sections, "Warp");
    _warpScale = addLineEdit(warpLayout, "Warp Scale");
    _warpOctaves = new iWidgetNumberChooser(addRow(warpLayout, "Warp Octaves"));
    _warpOctaves->setMinMaxNumber(1.0f, 8.0f);
    _warpOctaves->setAfterPoint(0);
    _warpOctaves->setStepping(1.0f, 1.0f);
    _warpOctaves->setSteppingWheel(1.0f, 1.0f);
    _warpOctaves->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _warpPersistence = addLineEdit(warpLayout, "Warp Persistence");
    _warpType = new iWidgetSelectBox(addRow(warpLayout, "Warp Type"));
    _warpType->addItem("Gradient", iVoxelTerrainWarpType::Gradient);
    _warpType->addItem("Ridged", iVoxelTerrainWarpType::Ridged);
    _warpType->addItem("Turbulent", iVoxelTerrainWarpType::Turbulent);
    _warpType->setSelection(static_cast<uint32>(0));
    _warpType->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _warp2Amplitude = addLineEdit(warpLayout, "Second Warp Amplitude");
    _warp2Scale = addLineEdit(warpLayout, "Second Warp Scale");
    _verticalWarp = addLineEdit(warpLayout, "Vertical Warp");
    _verticalWarpScale = addLineEdit(warpLayout, "Vertical Warp Scale");

    iWidgetBoxLayoutPtr erosionLayout = addSection(sections, "Erosion & Mask");
    _derivativeDamping = addLineEdit(erosionLayout, "Derivative Damping");
    _gullyStrength = addLineEdit(erosionLayout, "Gully Strength");
    _gullyScale = addLineEdit(erosionLayout, "Gully Scale");
    _gullyDetail = addLineEdit(erosionLayout, "Gully Detail");
    _terraceStrength = addLineEdit(erosionLayout, "Terrace Strength");
    _terraceStepHeight = addLineEdit(erosionLayout, "Terrace Step Height");
    _maskStrength = addLineEdit(erosionLayout, "Mask Strength");
    _maskScale = addLineEdit(erosionLayout, "Mask Scale");
    _maskCoverage = addLineEdit(erosionLayout, "Mask Coverage");
    _basinDepth = addLineEdit(erosionLayout, "Basin Depth");
    _shelfDepth = addLineEdit(erosionLayout, "Shelf Depth");
    _shelfWidth = addLineEdit(erosionLayout, "Shelf Width");
    _shoreApronWidth = addLineEdit(erosionLayout, "Shore Apron Width");

    iWidgetBoxLayoutPtr featuresLayout = addSection(sections, "Features");
    _cellProfile = new iWidgetSelectBox(addRow(featuresLayout, "Cell Profile"));
    _cellProfile->addItem("None", iVoxelTerrainCellProfile::None);
    _cellProfile->addItem("Steep Columns", iVoxelTerrainCellProfile::SteepColumns);
    _cellProfile->addItem("Radial Cones", iVoxelTerrainCellProfile::RadialCones);
    _cellProfile->addItem("Ring Rim", iVoxelTerrainCellProfile::RingRim);
    _cellProfile->setSelection(static_cast<uint32>(0));
    _cellProfile->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    _cellWeight = addLineEdit(featuresLayout, "Cell Weight");
    _cellSize = addLineEdit(featuresLayout, "Cell Size");
    _cellHeight = addLineEdit(featuresLayout, "Cell Height");
    _cellCoverage = addLineEdit(featuresLayout, "Cell Coverage");
    _cellWallSteepness = addLineEdit(featuresLayout, "Wall Steepness");
    _cellRadialCarve = addLineEdit(featuresLayout, "Radial Carve");
    _cellRimWidth = addLineEdit(featuresLayout, "Rim Width");
    _cellBasinDepth = addLineEdit(featuresLayout, "Cell Basin Depth");
    _channelWeight = addLineEdit(featuresLayout, "Channel Weight");
    _channelScale = addLineEdit(featuresLayout, "Channel Scale");
    _channelDepth = addLineEdit(featuresLayout, "Channel Depth");
    _channelBankHeight = addLineEdit(featuresLayout, "Channel Bank Height");

    iWidgetBoxLayoutPtr sculptLayout = addSection(sections, "3D Sculpt");
    _overhangStrength = addLineEdit(sculptLayout, "Overhang Strength");
    _overhangScale = addLineEdit(sculptLayout, "Overhang Scale");
    _notchDepth = addLineEdit(sculptLayout, "Notch Depth");
    _notchHeight = addLineEdit(sculptLayout, "Notch Height");

    _sculptOnlyCells = new iWidgetCheckBox(addRow(sculptLayout, "Sculpt Only Cells"));
    _sculptOnlyCells->setHorizontalAlignment(iHorizontalAlignment::Left);
    _sculptOnlyCells->setVerticalAlignment(iVerticalAlignment::Center);

    iWidgetBoxLayoutPtr cavesLayout = addSection(sections, "Caves");
    _caveStyle = new iWidgetSelectBox(addRow(cavesLayout, "Cave Style"));
    _caveStyle->addItem("None", iVoxelTerrainCaveStyle::None);
    _caveStyle->addItem("Cheese", iVoxelTerrainCaveStyle::Cheese);
    _caveStyle->addItem("Spaghetti", iVoxelTerrainCaveStyle::Spaghetti);
    _caveStyle->addItem("Both", iVoxelTerrainCaveStyle::Both);
    _caveStyle->setSelection(static_cast<uint32>(2));
    _caveStyle->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _caveStrength = addLineEdit(cavesLayout, "Cave Strength");
    _caveScale = addLineEdit(cavesLayout, "Cave Scale");
    _caveOctaves = new iWidgetNumberChooser(addRow(cavesLayout, "Cave Octaves"));
    _caveOctaves->setMinMaxNumber(1.0f, 8.0f);
    _caveOctaves->setAfterPoint(0);
    _caveOctaves->setStepping(1.0f, 1.0f);
    _caveOctaves->setSteppingWheel(1.0f, 1.0f);
    _caveOctaves->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _caveThreshold = addLineEdit(cavesLayout, "Cave Threshold");
    _caveWidth = addLineEdit(cavesLayout, "Tunnel Width");
    _caveVerticalStretch = addLineEdit(cavesLayout, "Vertical Stretch");
    _caveMinDepth = addLineEdit(cavesLayout, "Min Depth");
    _caveMaxDepth = addLineEdit(cavesLayout, "Max Depth");
    _caveDepthFade = addLineEdit(cavesLayout, "Depth Fade");
    _caveMinHeightOffset = addLineEdit(cavesLayout, "Min Height Offset");
    _caveMaxHeightOffset = addLineEdit(cavesLayout, "Max Height Offset");
    _caveEntranceStrength = addLineEdit(cavesLayout, "Entrance Strength");
    _caveSeedOffset = addLineEdit(cavesLayout, "Cave Seed Offset");

    iWidgetBoxLayoutPtr shapeLayout = addSection(sections, "Base Shape");
    _shapeType = new iWidgetSelectBox(addRow(shapeLayout, "Base Shape"));
    _shapeType->addItem("Height Field", iVoxelShapeType::HeightField);
    _shapeType->addItem("Planet", iVoxelShapeType::Planet);
    _shapeType->addItem("Asteroid", iVoxelShapeType::Asteroid);
    _shapeType->addItem("Floating Islands", iVoxelShapeType::FloatingIslands);
    _shapeType->setSelection(static_cast<uint32>(0));
    _shapeType->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _shapeCenterX = addLineEdit(shapeLayout, "Shape Center X");
    _shapeCenterY = addLineEdit(shapeLayout, "Shape Center Y");
    _shapeCenterZ = addLineEdit(shapeLayout, "Shape Center Z");
    _shapeRadius = addLineEdit(shapeLayout, "Shape Radius");
    _shapeRadiiX = addLineEdit(shapeLayout, "Asteroid Axis X");
    _shapeRadiiY = addLineEdit(shapeLayout, "Asteroid Axis Y");
    _shapeRadiiZ = addLineEdit(shapeLayout, "Asteroid Axis Z");
    _shapeDisplacement = addLineEdit(shapeLayout, "Shape Displacement");
    _craterStrength = addLineEdit(shapeLayout, "Crater Strength");
    _islandRadius = addLineEdit(shapeLayout, "Island Radius");
    _islandThickness = addLineEdit(shapeLayout, "Island Thickness");
    _islandCount = new iWidgetNumberChooser(addRow(shapeLayout, "Island Count"));
    _islandCount->setMinMaxNumber(1.0f, 64.0f);
    _islandCount->setAfterPoint(0);
    _islandCount->setStepping(1.0f, 1.0f);
    _islandCount->setSteppingWheel(1.0f, 1.0f);
    _islandCount->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _islandSpacing = addLineEdit(shapeLayout, "Island Spacing");
    _islandBandCenter = addLineEdit(shapeLayout, "Island Band Center");
    _islandBandHeight = addLineEdit(shapeLayout, "Island Band Height");

    iWidgetBoxLayoutPtr texturingLayout = addSection(sections, "Texturing", 8);
    _texturingMode = new iWidgetSelectBox(addRow(texturingLayout, "Mode"));
    _texturingMode->addItem("Triplanar", iVoxelTerrainTexturingMode::Triplanar);
    _texturingMode->setSelection(static_cast<uint32>(0));
    _texturingMode->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetBoxLayoutPtr materialRow = addRow(texturingLayout, "Material");
    _materialChooser = new iUserControlMaterial(materialRow);
    configurePicker(_materialChooser);
    iWidgetButtonPtr clearMatButton = addClearButton(materialRow);
    clearMatButton->getClickEvent().add(iClickDelegate(this, &VoxelTerrainEditor::onClearMaterial));

    const char *layerLabels[iVoxelTerrainComponent::LAYER_TEXTURE_COUNT] = {
        "Top (Unit 0)",
        "Sides (Unit 1)",
        "Bottom (Unit 2)"};
    void (VoxelTerrainEditor::*clearHandlers[iVoxelTerrainComponent::LAYER_TEXTURE_COUNT])(iWidgetPtr) = {
        &VoxelTerrainEditor::onClearLayer0,
        &VoxelTerrainEditor::onClearLayer1,
        &VoxelTerrainEditor::onClearLayer2};

    for (uint32 i = 0; i < iVoxelTerrainComponent::LAYER_TEXTURE_COUNT; ++i)
    {
        iWidgetBoxLayoutPtr layerRow = addRow(texturingLayout, layerLabels[i]);
        _layerTextures[i] = new iUserControlTexture(layerRow);
        configurePicker(_layerTextures[i]);

        iWidgetButtonPtr clearButton = addClearButton(layerRow);
        clearButton->getClickEvent().add(iClickDelegate(this, clearHandlers[i]));
    }

    iWidgetBoxLayoutPtr lodLayout = addSection(sections, "LOD & Physics", 6);
    _lodRingRadius = new iWidgetNumberChooser(addRow(lodLayout, "LOD Ring Radius"));
    _lodRingRadius->setMinMaxNumber(1.0f, 16.0f);
    _lodRingRadius->setAfterPoint(0);
    _lodRingRadius->setStepping(1.0f, 1.0f);
    _lodRingRadius->setSteppingWheel(1.0f, 1.0f);
    _lodRingRadius->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    _discoveryDistance = new iUserControlVector(3, addRow(lodLayout, "Discovery Distance"));
    _discoveryDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    _physicsMaterialID = addLineEdit(lodLayout, "Physics Material");

    _collisionEnabled = new iWidgetCheckBox(addRow(lodLayout, "Collision"));
    _collisionEnabled->setHorizontalAlignment(iHorizontalAlignment::Left);

    _collisionRadius = new iWidgetNumberChooser(addRow(lodLayout, "Collision Radius"));
    _collisionRadius->setMinMaxNumber(1.0f, 64.0f);
    _collisionRadius->setAfterPoint(0);
    _collisionRadius->setStepping(1.0f, 1.0f);
    _collisionRadius->setSteppingWheel(1.0f, 1.0f);
    _collisionRadius->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetBoxLayoutPtr buttonsLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, mainLayout);
    buttonsLayout->setSpacing(5);
    buttonsLayout->setHorizontalAlignment(iHorizontalAlignment::Right);
    buttonsLayout->setVerticalAlignment(iVerticalAlignment::Bottom);

    iWidgetButtonPtr revertButton = new iWidgetButton(buttonsLayout);
    revertButton->setText("Revert");
    revertButton->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    revertButton->getClickEvent().add(iClickDelegate(this, &VoxelTerrainEditor::onRevert));

    iWidgetButtonPtr cancelButton = new iWidgetButton(buttonsLayout);
    cancelButton->setText("Close");
    cancelButton->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    cancelButton->getClickEvent().add(iClickDelegate(this, &VoxelTerrainEditor::onCancel));

    iWidgetButtonPtr applyButton = new iWidgetButton(buttonsLayout);
    applyButton->setText("Apply");
    applyButton->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    applyButton->getClickEvent().add(iClickDelegate(this, &VoxelTerrainEditor::onApply));

    applyTerrainTooltips(dialogContainer);
    updateScaledSizes(dialogContainer);
}

iVoxelTerrainComponentPtr VoxelTerrainEditor::getTerrainComponent() const
{
    if (!_sceneID.isValid() || !_entityID.isValid())
    {
        return nullptr;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return nullptr;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return nullptr;
    }

    return entity->getComponent<iVoxelTerrainComponent>();
}

void VoxelTerrainEditor::populateGeneratorFields(const iVoxelTerrainGeneratorSettings &gs)
{
    _shapeType->setSelection(static_cast<uint32>(gs._shapeType));
    _shapeCenterX->setText(iaString::toString(gs._shapeCenter._x, 2));
    _shapeCenterY->setText(iaString::toString(gs._shapeCenter._y, 2));
    _shapeCenterZ->setText(iaString::toString(gs._shapeCenter._z, 2));
    _shapeRadius->setText(iaString::toString(gs._shapeRadius, 2));
    _shapeRadiiX->setText(iaString::toString(gs._shapeRadii._x, 3));
    _shapeRadiiY->setText(iaString::toString(gs._shapeRadii._y, 3));
    _shapeRadiiZ->setText(iaString::toString(gs._shapeRadii._z, 3));
    _shapeDisplacement->setText(iaString::toString(gs._shapeDisplacement, 3));
    _craterStrength->setText(iaString::toString(gs._craterStrength, 3));
    _islandRadius->setText(iaString::toString(gs._islandRadius, 2));
    _islandThickness->setText(iaString::toString(gs._islandThickness, 2));
    _islandCount->setValue(static_cast<float32>(gs._islandCount));
    _islandSpacing->setText(iaString::toString(gs._islandSpacing, 2));
    _islandBandCenter->setText(iaString::toString(gs._islandBandCenter, 2));
    _islandBandHeight->setText(iaString::toString(gs._islandBandHeight, 2));

    _seed->setText(iaString::toString(gs._seed));
    _noiseMode->setSelection(static_cast<uint32>(gs._noiseMode));
    _seaLevel->setText(iaString::toString(gs._seaLevel, 2));
    _baseElevation->setText(iaString::toString(gs._baseElevation, 2));
    _reliefAmplitude->setText(iaString::toString(gs._reliefAmplitude, 2));
    _octaves->setValue(static_cast<float32>(gs._octaves));
    _frequency->setText(iaString::toString(gs._frequency, 5));
    _persistence->setText(iaString::toString(gs._persistence, 4));
    _lacunarity->setText(iaString::toString(gs._lacunarity, 3));
    _domainWarp->setText(iaString::toString(gs._domainWarp, 2));
    _ridgeWeight->setText(iaString::toString(gs._ridgeWeight, 3));
    _ridgeSharpness->setText(iaString::toString(gs._ridgeSharpness, 3));
    _slopeWarp->setText(iaString::toString(gs._slopeWarp, 3));
    _detailFalloff->setText(iaString::toString(gs._detailFalloff, 3));
    _detailMaxAmplitude->setText(iaString::toString(gs._detailMaxAmplitude, 2));
    _ridgeFeedbackLimit->setText(iaString::toString(gs._ridgeFeedbackLimit, 3));
    _heightExponent->setText(iaString::toString(gs._heightExponent, 3));

    _derivativeDamping->setText(iaString::toString(gs._derivativeDamping, 3));
    _gullyStrength->setText(iaString::toString(gs._gullyStrength, 2));
    _gullyScale->setText(iaString::toString(gs._gullyScale, 5));
    _gullyDetail->setText(iaString::toString(gs._gullyDetail, 3));
    _terraceStrength->setText(iaString::toString(gs._terraceStrength, 3));
    _terraceStepHeight->setText(iaString::toString(gs._terraceStepHeight, 2));
    _maskStrength->setText(iaString::toString(gs._maskStrength, 3));
    _maskScale->setText(iaString::toString(gs._maskScale, 5));
    _maskCoverage->setText(iaString::toString(gs._maskCoverage, 3));
    _basinDepth->setText(iaString::toString(gs._basinDepth, 2));
    _shelfDepth->setText(iaString::toString(gs._shelfDepth, 2));
    _shelfWidth->setText(iaString::toString(gs._shelfWidth, 3));
    _shoreApronWidth->setText(iaString::toString(gs._shoreApronWidth, 3));

    _cellProfile->setSelection(static_cast<uint32>(gs._cellProfile));
    _cellWeight->setText(iaString::toString(gs._cellWeight, 3));
    _cellSize->setText(iaString::toString(gs._cellSize, 2));
    _cellHeight->setText(iaString::toString(gs._cellHeight, 2));
    _cellCoverage->setText(iaString::toString(gs._cellCoverage, 3));
    _cellWallSteepness->setText(iaString::toString(gs._cellWallSteepness, 3));
    _cellRadialCarve->setText(iaString::toString(gs._cellRadialCarve, 3));
    _cellRimWidth->setText(iaString::toString(gs._cellRimWidth, 3));
    _cellBasinDepth->setText(iaString::toString(gs._cellBasinDepth, 2));
    _channelWeight->setText(iaString::toString(gs._channelWeight, 3));
    _channelScale->setText(iaString::toString(gs._channelScale, 5));
    _channelDepth->setText(iaString::toString(gs._channelDepth, 2));
    _channelBankHeight->setText(iaString::toString(gs._channelBankHeight, 2));

    _overhangStrength->setText(iaString::toString(gs._overhangStrength, 2));
    _overhangScale->setText(iaString::toString(gs._overhangScale, 4));
    _notchDepth->setText(iaString::toString(gs._notchDepth, 2));
    _notchHeight->setText(iaString::toString(gs._notchHeight, 2));
    _caveStrength->setText(iaString::toString(gs._caveStrength, 3));
    _caveScale->setText(iaString::toString(gs._caveScale, 4));
    _sculptOnlyCells->setChecked(gs._sculptOnlyCells);

    _warpScale->setText(iaString::toString(gs._warpScale, 3));
    _warpOctaves->setValue(static_cast<float32>(gs._warpOctaves));
    _warpPersistence->setText(iaString::toString(gs._warpPersistence, 3));
    _warpType->setSelection(static_cast<uint32>(gs._warpType));
    _warp2Amplitude->setText(iaString::toString(gs._warp2Amplitude, 2));
    _warp2Scale->setText(iaString::toString(gs._warp2Scale, 3));
    _verticalWarp->setText(iaString::toString(gs._verticalWarp, 2));
    _verticalWarpScale->setText(iaString::toString(gs._verticalWarpScale, 4));

    _caveStyle->setSelection(static_cast<uint32>(gs._caveStyle));
    _caveOctaves->setValue(static_cast<float32>(gs._caveOctaves));
    _caveThreshold->setText(iaString::toString(gs._caveThreshold, 3));
    _caveWidth->setText(iaString::toString(gs._caveWidth, 3));
    _caveVerticalStretch->setText(iaString::toString(gs._caveVerticalStretch, 3));
    _caveMinDepth->setText(iaString::toString(gs._caveMinDepth, 2));
    _caveMaxDepth->setText(iaString::toString(gs._caveMaxDepth, 2));
    _caveDepthFade->setText(iaString::toString(gs._caveDepthFade, 2));
    _caveMinHeightOffset->setText(iaString::toString(gs._caveMinHeightOffset, 2));
    _caveMaxHeightOffset->setText(iaString::toString(gs._caveMaxHeightOffset, 2));
    _caveEntranceStrength->setText(iaString::toString(gs._caveEntranceStrength, 3));
    _caveSeedOffset->setText(iaString::toString(gs._caveSeedOffset));
}

iVoxelTerrainGeneratorSettings VoxelTerrainEditor::readGeneratorFields(const iVoxelTerrainGeneratorSettings &fallback) const
{
    iVoxelTerrainGeneratorSettings gs = fallback;

    const std::any shapeTypeData = _shapeType->getSelectedUserData();
    if (shapeTypeData.has_value())
    {
        gs._shapeType = std::any_cast<iVoxelShapeType>(shapeTypeData);
    }
    gs._shapeCenter._x = parseFloat64(_shapeCenterX->getText(), fallback._shapeCenter._x);
    gs._shapeCenter._y = parseFloat64(_shapeCenterY->getText(), fallback._shapeCenter._y);
    gs._shapeCenter._z = parseFloat64(_shapeCenterZ->getText(), fallback._shapeCenter._z);
    gs._shapeRadius = parseFloat64(_shapeRadius->getText(), fallback._shapeRadius);
    gs._shapeRadii._x = parseFloat64(_shapeRadiiX->getText(), fallback._shapeRadii._x);
    gs._shapeRadii._y = parseFloat64(_shapeRadiiY->getText(), fallback._shapeRadii._y);
    gs._shapeRadii._z = parseFloat64(_shapeRadiiZ->getText(), fallback._shapeRadii._z);
    gs._shapeDisplacement = parseFloat64(_shapeDisplacement->getText(), fallback._shapeDisplacement);
    gs._craterStrength = parseFloat64(_craterStrength->getText(), fallback._craterStrength);
    gs._islandRadius = parseFloat64(_islandRadius->getText(), fallback._islandRadius);
    gs._islandThickness = parseFloat64(_islandThickness->getText(), fallback._islandThickness);
    gs._islandCount = std::clamp<int64>(static_cast<int64>(std::lround(_islandCount->getValue())), 1, 64);
    gs._islandSpacing = parseFloat64(_islandSpacing->getText(), fallback._islandSpacing);
    gs._islandBandCenter = parseFloat64(_islandBandCenter->getText(), fallback._islandBandCenter);
    gs._islandBandHeight = parseFloat64(_islandBandHeight->getText(), fallback._islandBandHeight);

    gs._seed = static_cast<uint32>(parseUInt64(_seed->getText(), fallback._seed));
    const std::any noiseModeData = _noiseMode->getSelectedUserData();
    if (noiseModeData.has_value())
    {
        gs._noiseMode = std::any_cast<iVoxelTerrainNoiseMode>(noiseModeData);
    }
    gs._seaLevel = parseFloat64(_seaLevel->getText(), fallback._seaLevel);
    gs._baseElevation = parseFloat64(_baseElevation->getText(), fallback._baseElevation);
    gs._reliefAmplitude = parseFloat64(_reliefAmplitude->getText(), fallback._reliefAmplitude);
    gs._octaves = std::clamp<int64>(static_cast<int64>(std::lround(_octaves->getValue())), 1, 16);
    gs._frequency = parseFloat64(_frequency->getText(), fallback._frequency);
    gs._persistence = parseFloat64(_persistence->getText(), fallback._persistence);
    gs._lacunarity = parseFloat64(_lacunarity->getText(), fallback._lacunarity);
    gs._domainWarp = parseFloat64(_domainWarp->getText(), fallback._domainWarp);
    gs._ridgeWeight = parseFloat64(_ridgeWeight->getText(), fallback._ridgeWeight);
    gs._ridgeSharpness = parseFloat64(_ridgeSharpness->getText(), fallback._ridgeSharpness);
    gs._slopeWarp = parseFloat64(_slopeWarp->getText(), fallback._slopeWarp);
    gs._detailFalloff = parseFloat64(_detailFalloff->getText(), fallback._detailFalloff);
    gs._detailMaxAmplitude = parseFloat64(_detailMaxAmplitude->getText(), fallback._detailMaxAmplitude);
    gs._ridgeFeedbackLimit = parseFloat64(_ridgeFeedbackLimit->getText(), fallback._ridgeFeedbackLimit);
    gs._heightExponent = parseFloat64(_heightExponent->getText(), fallback._heightExponent);

    gs._derivativeDamping = parseFloat64(_derivativeDamping->getText(), fallback._derivativeDamping);
    gs._gullyStrength = parseFloat64(_gullyStrength->getText(), fallback._gullyStrength);
    gs._gullyScale = parseFloat64(_gullyScale->getText(), fallback._gullyScale);
    gs._gullyDetail = parseFloat64(_gullyDetail->getText(), fallback._gullyDetail);
    gs._terraceStrength = parseFloat64(_terraceStrength->getText(), fallback._terraceStrength);
    gs._terraceStepHeight = parseFloat64(_terraceStepHeight->getText(), fallback._terraceStepHeight);
    gs._maskStrength = parseFloat64(_maskStrength->getText(), fallback._maskStrength);
    gs._maskScale = parseFloat64(_maskScale->getText(), fallback._maskScale);
    gs._maskCoverage = parseFloat64(_maskCoverage->getText(), fallback._maskCoverage);
    gs._basinDepth = parseFloat64(_basinDepth->getText(), fallback._basinDepth);
    gs._shelfDepth = parseFloat64(_shelfDepth->getText(), fallback._shelfDepth);
    gs._shelfWidth = parseFloat64(_shelfWidth->getText(), fallback._shelfWidth);
    gs._shoreApronWidth = parseFloat64(_shoreApronWidth->getText(), fallback._shoreApronWidth);

    const std::any cellProfileData = _cellProfile->getSelectedUserData();
    if (cellProfileData.has_value())
    {
        gs._cellProfile = std::any_cast<iVoxelTerrainCellProfile>(cellProfileData);
    }
    gs._cellWeight = parseFloat64(_cellWeight->getText(), fallback._cellWeight);
    gs._cellSize = parseFloat64(_cellSize->getText(), fallback._cellSize);
    gs._cellHeight = parseFloat64(_cellHeight->getText(), fallback._cellHeight);
    gs._cellCoverage = parseFloat64(_cellCoverage->getText(), fallback._cellCoverage);
    gs._cellWallSteepness = parseFloat64(_cellWallSteepness->getText(), fallback._cellWallSteepness);
    gs._cellRadialCarve = parseFloat64(_cellRadialCarve->getText(), fallback._cellRadialCarve);
    gs._cellRimWidth = parseFloat64(_cellRimWidth->getText(), fallback._cellRimWidth);
    gs._cellBasinDepth = parseFloat64(_cellBasinDepth->getText(), fallback._cellBasinDepth);
    gs._channelWeight = parseFloat64(_channelWeight->getText(), fallback._channelWeight);
    gs._channelScale = parseFloat64(_channelScale->getText(), fallback._channelScale);
    gs._channelDepth = parseFloat64(_channelDepth->getText(), fallback._channelDepth);
    gs._channelBankHeight = parseFloat64(_channelBankHeight->getText(), fallback._channelBankHeight);

    gs._overhangStrength = parseFloat64(_overhangStrength->getText(), fallback._overhangStrength);
    gs._overhangScale = parseFloat64(_overhangScale->getText(), fallback._overhangScale);
    gs._notchDepth = parseFloat64(_notchDepth->getText(), fallback._notchDepth);
    gs._notchHeight = parseFloat64(_notchHeight->getText(), fallback._notchHeight);
    gs._caveStrength = parseFloat64(_caveStrength->getText(), fallback._caveStrength);
    gs._caveScale = parseFloat64(_caveScale->getText(), fallback._caveScale);
    gs._sculptOnlyCells = _sculptOnlyCells->isChecked();

    gs._warpScale = parseFloat64(_warpScale->getText(), fallback._warpScale);
    gs._warpOctaves = std::clamp<int64>(static_cast<int64>(std::lround(_warpOctaves->getValue())), 1, 8);
    gs._warpPersistence = parseFloat64(_warpPersistence->getText(), fallback._warpPersistence);
    const std::any warpTypeData = _warpType->getSelectedUserData();
    if (warpTypeData.has_value())
    {
        gs._warpType = std::any_cast<iVoxelTerrainWarpType>(warpTypeData);
    }
    gs._warp2Amplitude = parseFloat64(_warp2Amplitude->getText(), fallback._warp2Amplitude);
    gs._warp2Scale = parseFloat64(_warp2Scale->getText(), fallback._warp2Scale);
    gs._verticalWarp = parseFloat64(_verticalWarp->getText(), fallback._verticalWarp);
    gs._verticalWarpScale = parseFloat64(_verticalWarpScale->getText(), fallback._verticalWarpScale);

    const std::any caveStyleData = _caveStyle->getSelectedUserData();
    if (caveStyleData.has_value())
    {
        gs._caveStyle = std::any_cast<iVoxelTerrainCaveStyle>(caveStyleData);
    }
    gs._caveOctaves = std::clamp<int64>(static_cast<int64>(std::lround(_caveOctaves->getValue())), 1, 8);
    gs._caveThreshold = parseFloat64(_caveThreshold->getText(), fallback._caveThreshold);
    gs._caveWidth = parseFloat64(_caveWidth->getText(), fallback._caveWidth);
    gs._caveVerticalStretch = parseFloat64(_caveVerticalStretch->getText(), fallback._caveVerticalStretch);
    gs._caveMinDepth = parseFloat64(_caveMinDepth->getText(), fallback._caveMinDepth);
    gs._caveMaxDepth = parseFloat64(_caveMaxDepth->getText(), fallback._caveMaxDepth);
    gs._caveDepthFade = parseFloat64(_caveDepthFade->getText(), fallback._caveDepthFade);
    gs._caveMinHeightOffset = parseFloat64(_caveMinHeightOffset->getText(), fallback._caveMinHeightOffset);
    gs._caveMaxHeightOffset = parseFloat64(_caveMaxHeightOffset->getText(), fallback._caveMaxHeightOffset);
    gs._caveEntranceStrength = parseFloat64(_caveEntranceStrength->getText(), fallback._caveEntranceStrength);
    gs._caveSeedOffset = static_cast<uint32>(parseUInt64(_caveSeedOffset->getText(), fallback._caveSeedOffset));

    return gs;
}

void VoxelTerrainEditor::readFromComponent()
{
    iVoxelTerrainComponentPtr component = getTerrainComponent();
    if (component == nullptr)
    {
        return;
    }

    const iVoxelTerrainGeneratorPtr generator = component->getTerrainGenerator();
    if (generator != nullptr)
    {
        populateGeneratorFields(generator->getSettings());
        syncPresetSelection(generator->getSettings());
    }

    switch (component->getTexturingMode())
    {
    case iVoxelTerrainTexturingMode::Triplanar:
        _texturingMode->setSelection(static_cast<uint32>(0));
        break;
    }

    const iMaterialPtr material = component->getMaterial();
    if (isPersistentMaterial(material))
    {
        _materialChooser->setID(material->getID());
    }
    else
    {
        _materialChooser->setID(iResourceID::getInvalid());
    }

    for (uint32 i = 0; i < iVoxelTerrainComponent::LAYER_TEXTURE_COUNT; ++i)
    {
        _layerTextures[i]->setID(component->getLayerTexture(i));
    }

    _lodRingRadius->setValue(static_cast<float32>(component->getLODRingRadius()));
    const iaVector3I &discovery = component->getDiscoveryDistance();
    _discoveryDistance->setValue(0, static_cast<float64>(discovery._x));
    _discoveryDistance->setValue(1, static_cast<float64>(discovery._y));
    _discoveryDistance->setValue(2, static_cast<float64>(discovery._z));
    _physicsMaterialID->setText(iaString::toString(component->getPhysicsMaterialID()));
    _collisionEnabled->setChecked(component->isCollisionEnabled());
    _collisionRadius->setValue(static_cast<float32>(component->getCollisionRadius()));
}

void VoxelTerrainEditor::writeToComponent()
{
    iVoxelTerrainComponentPtr component = getTerrainComponent();
    if (component == nullptr)
    {
        return;
    }

    const iVoxelTerrainGeneratorPtr generator = component->getTerrainGenerator();
    if (generator != nullptr)
    {
        generator->setSettings(readGeneratorFields(generator->getSettings()));
    }

    const std::any selectedMode = _texturingMode->getSelectedUserData();
    if (selectedMode.has_value())
    {
        component->setTexturingMode(std::any_cast<iVoxelTerrainTexturingMode>(selectedMode));
    }

    const iResourceID materialID = _materialChooser->getID();
    if (materialID.isValid())
    {
        component->setMaterial(iResourceManager::getInstance().requestResource<iMaterial>(materialID));
    }
    else if (isPersistentMaterial(component->getMaterial()))
    {
        component->setMaterial(nullptr);
    }

    for (uint32 i = 0; i < iVoxelTerrainComponent::LAYER_TEXTURE_COUNT; ++i)
    {
        component->setLayerTexture(i, _layerTextures[i]->getID());
    }

    const uint32 lodRingRadius = static_cast<uint32>(std::clamp<int32>(
        static_cast<int32>(std::lround(_lodRingRadius->getValue())),
        1,
        16));
    const auto clampDiscovery = [](float64 v) -> int64
    {
        if (!std::isfinite(v))
        {
            return 1;
        }
        return static_cast<int64>(std::llround(std::clamp<float64>(v, 1.0, static_cast<float64>(iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY))));
    };
    const iaVector3I discovery(clampDiscovery(_discoveryDistance->getValue(0)),
                               clampDiscovery(_discoveryDistance->getValue(1)),
                               clampDiscovery(_discoveryDistance->getValue(2)));
    const iaVector3I previousDiscovery = component->getDiscoveryDistance();
    component->setLODRingRadius(lodRingRadius);
    if (discovery._x != previousDiscovery._x || discovery._y != previousDiscovery._y || discovery._z != previousDiscovery._z)
    {
        component->setDiscoveryDistance(discovery);
    }
    _discoveryDistance->setValue(0, static_cast<float64>(component->getDiscoveryDistance()._x));
    _discoveryDistance->setValue(1, static_cast<float64>(component->getDiscoveryDistance()._y));
    _discoveryDistance->setValue(2, static_cast<float64>(component->getDiscoveryDistance()._z));

    const uint64 physicsMatID = parseUInt64(_physicsMaterialID->getText(), component->getPhysicsMaterialID());
    component->setPhysicsMaterialID(physicsMatID);

    component->setCollisionEnabled(_collisionEnabled->isChecked());
    component->setCollisionRadius(static_cast<uint32>(std::clamp<int32>(static_cast<int32>(std::lround(_collisionRadius->getValue())), 1, 64)));

    component->reset();
}

void VoxelTerrainEditor::onPresetChanged(iWidgetPtr source)
{
    if (_ignorePresetEvent)
    {
        return;
    }

    const std::any selectedPreset = _preset->getSelectedUserData();
    if (!selectedPreset.has_value())
    {
        return;
    }

    if (selectedPreset.type() != typeid(iVoxelTerrainPreset))
    {
        return;
    }

    const iVoxelTerrainPreset preset = std::any_cast<iVoxelTerrainPreset>(selectedPreset);
    populateGeneratorFields(iVoxelTerrainGenerator::getPresetSettings(preset));
}

void VoxelTerrainEditor::syncPresetSelection(const iVoxelTerrainGeneratorSettings &settings)
{
    if (_preset == nullptr)
    {
        return;
    }

    _ignorePresetEvent = true;
    const std::vector<iVoxelTerrainPreset> presets = iVoxelTerrainGenerator::getPresets();
    uint32 index = static_cast<uint32>(presets.size());
    iVoxelTerrainPreset matched = iVoxelTerrainPreset::RollingHills;
    if (iVoxelTerrainGenerator::findMatchingPreset(settings, matched))
    {
        for (uint32 i = 0; i < presets.size(); ++i)
        {
            if (presets[i] == matched)
            {
                index = i;
                break;
            }
        }
    }
    if (_preset->getSelectedIndex() != index)
    {
        _preset->setSelection(index);
    }
    _ignorePresetEvent = false;
}


void VoxelTerrainEditor::onUpdate()
{

    if (_previewPicture == nullptr)
    {
        return;
    }

    const float64 now = iTimer::getInstance().getTime().getMilliseconds();

    iVoxelTerrainComponentPtr component = getTerrainComponent();
    if (component != nullptr && component->getTerrainGenerator() != nullptr)
    {
        const iVoxelTerrainGeneratorSettings current = readGeneratorFields(component->getTerrainGenerator()->getSettings());
        if (!_previewRequested || !sameSettings(current, _previewRequestedSettings))
        {
            _previewRequestedSettings = current;
            syncPresetSelection(current);
            _previewRequested = true;
            _previewChangeTime = now;
            _previewPending = true;
        }
    }

    if (_previewPending &&
        _previewResult == nullptr &&
        now - _previewChangeTime >= PREVIEW_DEBOUNCE_MS &&
        iTaskManager::isInstantiated())
    {
        _previewPending = false;
        _previewResult = std::make_shared<VoxelTerrainPreviewResult>();
        iTaskManager::getInstance().addTask(new VoxelTerrainPreviewTask(_previewRequestedSettings, _previewResult));
    }

    if (_previewResult != nullptr)
    {
        iVoxelTerrainPreviewImage image;
        bool done = false;
        {
            std::lock_guard<std::mutex> lock(_previewResult->_mutex);
            if (_previewResult->_done)
            {
                done = true;
                image = _previewResult->_image;
            }
        }

        if (done)
        {
            if (!image._rgba.empty() && iResourceManager::isInstantiated())
            {
                iPixmapPtr pixmap = iPixmap::createPixmap(image._width, image._height, iColorFormat::RGBA, image._rgba.data());
                iTexturePtr texture = iTextureFactory::pixmapToTexture(pixmap);
                _previewPicture->setTexture(texture);
            }
            _previewResult.reset();
        }
    }
}

void VoxelTerrainEditor::onApply(iWidgetPtr source)
{
    writeToComponent();
    readFromComponent();
}

void VoxelTerrainEditor::onRevert(iWidgetPtr source)
{
    readFromComponent();
}

void VoxelTerrainEditor::onCancel(iWidgetPtr source)
{
    close();
}

void VoxelTerrainEditor::onClearMaterial(iWidgetPtr source)
{
    _materialChooser->setID(iResourceID::getInvalid());
}

void VoxelTerrainEditor::onClearLayer0(iWidgetPtr source)
{
    _layerTextures[0]->setID(iResourceID::getInvalid());
}

void VoxelTerrainEditor::onClearLayer1(iWidgetPtr source)
{
    _layerTextures[1]->setID(iResourceID::getInvalid());
}

void VoxelTerrainEditor::onClearLayer2(iWidgetPtr source)
{
    _layerTextures[2]->setID(iResourceID::getInvalid());
}


void VoxelTerrainEditor::setDockAnchor(iDialogPtr anchor)
{
    _dockAnchor = anchor;
}

void VoxelTerrainEditor::dock()
{
    if (isDocked() || _dockAnchor == nullptr || !_dockAnchor->isDocked())
    {
        return;
    }

    iWidgetPtr parent = _dockAnchor->getParent();
    if (parent == nullptr || parent->getWidgetType() != iWidgetType::iWidgetSplitter)
    {
        return;
    }

    iWidgetSplitterPtr parentSplitter = static_cast<iWidgetSplitterPtr>(parent);
    const auto siblings = parentSplitter->getChildren();
    if (siblings.size() != 2)
    {
        return;
    }

    iWidgetSplitterPtr splitter = new iWidgetSplitter(true);
    parentSplitter->removeWidget(_dockAnchor);
    parentSplitter->addWidget(splitter);
    splitter->setOrientation(iSplitterOrientation::Horizontal);
    splitter->setRatio(0.5f);
    splitter->addWidget(_dockAnchor);
    splitter->addWidget(this);

    setMinHeight(120);
    setStickySize();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);
    setVerticalAlignment(iVerticalAlignment::Stretch);
}

void VoxelTerrainEditor::undock()
{
    if (!isDocked())
    {
        return;
    }

    setMinHeight(720);

    iWidgetPtr parent = getParent();
    if (parent == nullptr || parent->getWidgetType() != iWidgetType::iWidgetSplitter)
    {
        return;
    }

    iWidgetSplitterPtr splitter = static_cast<iWidgetSplitterPtr>(parent);
    splitter->removeWidget(this);

    const auto remaining = splitter->getChildren();
    iWidgetPtr grandParent = splitter->getParent();
    if (remaining.size() == 1 && grandParent != nullptr && grandParent->getWidgetType() == iWidgetType::iWidgetSplitter)
    {
        iWidgetSplitterPtr outer = static_cast<iWidgetSplitterPtr>(grandParent);
        iWidgetPtr child = remaining[0];
        splitter->removeWidget(child);
        outer->removeWidget(splitter);
        outer->addWidget(child);
        iWidgetManager::getInstance().deleteWidget(splitter);
    }
}

void VoxelTerrainEditor::close()
{
    iDialog::close();
    undock();
}

void VoxelTerrainEditor::onProjectLoaded(const iaString &projectfile)
{
    stopListeningToSelection();

    iEntityScenePtr scene = iProject::getInstance().getRootScene();
    if (scene != nullptr)
    {
        _selectionSceneID = scene->getID();
        scene->getEntitySelectionChangeEvent().add(iEntitySelectionChangeDelegate(this, &VoxelTerrainEditor::onSelectionChanged));
    }
}

void VoxelTerrainEditor::stopListeningToSelection()
{
    if (_selectionSceneID.isValid() &&
        iEntitySystemModule::isInstantiated())
    {
        iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_selectionSceneID);
        if (scene != nullptr)
        {
            scene->getEntitySelectionChangeEvent().remove(iEntitySelectionChangeDelegate(this, &VoxelTerrainEditor::onSelectionChanged));
        }
    }

    _selectionSceneID = iEntitySceneID::getInvalid();
}

void VoxelTerrainEditor::onSelectionChanged(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities)
{
    if (!isOpen() || entities.size() != 1 || !sceneID.isValid() || !entities[0].isValid())
    {
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(entities[0]);
    if (entity == nullptr || entity->getComponent<iVoxelTerrainComponent>() == nullptr)
    {
        return;
    }

    if (sceneID == _sceneID && entities[0] == _entityID)
    {
        return;
    }

    _sceneID = sceneID;
    _entityID = entities[0];
    readFromComponent();
}

void VoxelTerrainEditor::onProjectUnloaded()
{
    stopListeningToSelection();

    _sceneID = iEntitySceneID::getInvalid();
    _entityID = iEntityID::getInvalid();
    if (isOpen())
    {
        close();
    }
}
