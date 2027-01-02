//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef MICA_VOXEL_TERRAIN_EDITOR_H
#define MICA_VOXEL_TERRAIN_EDITOR_H

#include <igor/igor.h>

#include <memory>
using namespace igor;

/*! result of a height map preview render shared with the render task
 */
struct VoxelTerrainPreviewResult;

/*! dockable editor for voxel terrain component settings
 */
class VoxelTerrainEditor : public iDialog
{
    friend class iWidgetManager;

public:
    /*! init UI
     */
    VoxelTerrainEditor();

    /*! clean up
     */
    ~VoxelTerrainEditor();

    /*! opens the editor for the given terrain entity

    param sceneID the scene containing the entity
    param entityID the entity with an iVoxelTerrainComponent
    */
    void open(const iEntitySceneID &sceneID, const iEntityID &entityID);

    /*! opens the shared editor instance for the given terrain entity

    param sceneID the scene containing the entity
    param entityID the entity with an iVoxelTerrainComponent
    */
    static void openForEntity(const iEntitySceneID &sceneID, const iEntityID &entityID);

    /*! sets the docked panel this editor is docked below

    The editor is docked into the splitter that holds the anchor panel, underneath it.

    \param anchor the docked panel, usually the properties editor
    */
    void setDockAnchor(iDialogPtr anchor);

    /*! closes the editor and removes it from its dock
     */
    void close() override;

private:
    /*! shared editor instance owned by UILayer
     */
    static VoxelTerrainEditor *s_instance;


    /*! docked panel the editor is docked below
     */
    iDialogPtr _dockAnchor = nullptr;

    /*! id of the scene whose selection change event the editor listens to

    The scene is owned by the entity system and may be destroyed before the project unloaded event.
    */
    iEntitySceneID _selectionSceneID = iEntitySceneID::getInvalid();

    /*! target scene id
     */
    iEntitySceneID _sceneID = iEntitySceneID::getInvalid();

    /*! target entity id
     */
    iEntityID _entityID = iEntityID::getInvalid();

    /*! guard against re-entrant preset selection events
     */
    bool _ignorePresetEvent = false;

    /*! preset selector above the preview and sections
     */
    iWidgetSelectBoxPtr _preset = nullptr;

    /*! base shape selector and shape parameters
     */
    iWidgetSelectBoxPtr _shapeType = nullptr;
    iWidgetLineTextEditPtr _shapeCenterX = nullptr;
    iWidgetLineTextEditPtr _shapeCenterY = nullptr;
    iWidgetLineTextEditPtr _shapeCenterZ = nullptr;
    iWidgetLineTextEditPtr _shapeRadius = nullptr;
    iWidgetLineTextEditPtr _shapeRadiiX = nullptr;
    iWidgetLineTextEditPtr _shapeRadiiY = nullptr;
    iWidgetLineTextEditPtr _shapeRadiiZ = nullptr;
    iWidgetLineTextEditPtr _shapeDisplacement = nullptr;
    iWidgetLineTextEditPtr _craterStrength = nullptr;
    iWidgetLineTextEditPtr _islandRadius = nullptr;
    iWidgetLineTextEditPtr _islandThickness = nullptr;
    iWidgetNumberChooserPtr _islandCount = nullptr;
    iWidgetLineTextEditPtr _islandSpacing = nullptr;
    iWidgetLineTextEditPtr _islandBandCenter = nullptr;
    iWidgetLineTextEditPtr _islandBandHeight = nullptr;

    iWidgetLineTextEditPtr _seed = nullptr;
    iWidgetSelectBoxPtr _noiseMode = nullptr;
    iWidgetLineTextEditPtr _seaLevel = nullptr;
    iWidgetLineTextEditPtr _baseElevation = nullptr;
    iWidgetLineTextEditPtr _reliefAmplitude = nullptr;
    iWidgetNumberChooserPtr _octaves = nullptr;
    iWidgetLineTextEditPtr _frequency = nullptr;
    iWidgetLineTextEditPtr _persistence = nullptr;
    iWidgetLineTextEditPtr _lacunarity = nullptr;
    iWidgetLineTextEditPtr _domainWarp = nullptr;
    iWidgetLineTextEditPtr _ridgeWeight = nullptr;
    iWidgetLineTextEditPtr _ridgeSharpness = nullptr;
    iWidgetLineTextEditPtr _slopeWarp = nullptr;
    iWidgetLineTextEditPtr _detailFalloff = nullptr;
    iWidgetLineTextEditPtr _detailMaxAmplitude = nullptr;
    iWidgetLineTextEditPtr _ridgeFeedbackLimit = nullptr;
    iWidgetLineTextEditPtr _heightExponent = nullptr;

    iWidgetLineTextEditPtr _warpScale = nullptr;
    iWidgetNumberChooserPtr _warpOctaves = nullptr;
    iWidgetLineTextEditPtr _warpPersistence = nullptr;
    iWidgetSelectBoxPtr _warpType = nullptr;
    iWidgetLineTextEditPtr _warp2Amplitude = nullptr;
    iWidgetLineTextEditPtr _warp2Scale = nullptr;
    iWidgetLineTextEditPtr _verticalWarp = nullptr;
    iWidgetLineTextEditPtr _verticalWarpScale = nullptr;

    iWidgetLineTextEditPtr _derivativeDamping = nullptr;
    iWidgetLineTextEditPtr _gullyStrength = nullptr;
    iWidgetLineTextEditPtr _gullyScale = nullptr;
    iWidgetLineTextEditPtr _gullyDetail = nullptr;
    iWidgetLineTextEditPtr _terraceStrength = nullptr;
    iWidgetLineTextEditPtr _terraceStepHeight = nullptr;
    iWidgetLineTextEditPtr _maskStrength = nullptr;
    iWidgetLineTextEditPtr _maskScale = nullptr;
    iWidgetLineTextEditPtr _maskCoverage = nullptr;
    iWidgetLineTextEditPtr _basinDepth = nullptr;
    iWidgetLineTextEditPtr _shelfDepth = nullptr;
    iWidgetLineTextEditPtr _shelfWidth = nullptr;
    iWidgetLineTextEditPtr _shoreApronWidth = nullptr;

    iWidgetSelectBoxPtr _cellProfile = nullptr;
    iWidgetLineTextEditPtr _cellWeight = nullptr;
    iWidgetLineTextEditPtr _cellSize = nullptr;
    iWidgetLineTextEditPtr _cellHeight = nullptr;
    iWidgetLineTextEditPtr _cellCoverage = nullptr;
    iWidgetLineTextEditPtr _cellWallSteepness = nullptr;
    iWidgetLineTextEditPtr _cellRadialCarve = nullptr;
    iWidgetLineTextEditPtr _cellRimWidth = nullptr;
    iWidgetLineTextEditPtr _cellBasinDepth = nullptr;
    iWidgetLineTextEditPtr _channelWeight = nullptr;
    iWidgetLineTextEditPtr _channelScale = nullptr;
    iWidgetLineTextEditPtr _channelDepth = nullptr;
    iWidgetLineTextEditPtr _channelBankHeight = nullptr;

    iWidgetLineTextEditPtr _overhangStrength = nullptr;
    iWidgetLineTextEditPtr _overhangScale = nullptr;
    iWidgetLineTextEditPtr _notchDepth = nullptr;
    iWidgetLineTextEditPtr _notchHeight = nullptr;
    iWidgetCheckBoxPtr _sculptOnlyCells = nullptr;

    iWidgetSelectBoxPtr _caveStyle = nullptr;
    iWidgetLineTextEditPtr _caveStrength = nullptr;
    iWidgetLineTextEditPtr _caveScale = nullptr;
    iWidgetNumberChooserPtr _caveOctaves = nullptr;
    iWidgetLineTextEditPtr _caveThreshold = nullptr;
    iWidgetLineTextEditPtr _caveWidth = nullptr;
    iWidgetLineTextEditPtr _caveVerticalStretch = nullptr;
    iWidgetLineTextEditPtr _caveMinDepth = nullptr;
    iWidgetLineTextEditPtr _caveMaxDepth = nullptr;
    iWidgetLineTextEditPtr _caveDepthFade = nullptr;
    iWidgetLineTextEditPtr _caveMinHeightOffset = nullptr;
    iWidgetLineTextEditPtr _caveMaxHeightOffset = nullptr;
    iWidgetLineTextEditPtr _caveEntranceStrength = nullptr;
    iWidgetLineTextEditPtr _caveSeedOffset = nullptr;

    iWidgetSelectBoxPtr _texturingMode = nullptr;
    iUserControlMaterialPtr _materialChooser = nullptr;
    iUserControlTexturePtr _layerTextures[iVoxelTerrainComponent::LAYER_TEXTURE_COUNT] = {nullptr, nullptr, nullptr};

    /*! height map preview picture
     */
    iWidgetPicturePtr _previewPicture = nullptr;

    /*! generator settings the preview was last requested for
     */
    iVoxelTerrainGeneratorSettings _previewRequestedSettings;

    /*! true once the preview has been requested at least once
     */
    bool _previewRequested = false;

    /*! time of the last detected generator parameter change in milliseconds
     */
    float64 _previewChangeTime = 0.0;

    /*! true if a preview render is waiting for the debounce delay
     */
    bool _previewPending = false;

    /*! shared state of the running preview render task
     */
    std::shared_ptr<VoxelTerrainPreviewResult> _previewResult;

    iWidgetNumberChooserPtr _lodRingRadius = nullptr;
    iUserControlVectorPtr _discoveryDistance = nullptr;
    iWidgetLineTextEditPtr _physicsMaterialID = nullptr;

    /*! if true physics colliders are created for the terrain blocks
    */
    iWidgetCheckBoxPtr _collisionEnabled = nullptr;

    /*! radius around the observer and the collision anchors in finest-detail blocks
    */
    iWidgetNumberChooserPtr _collisionRadius = nullptr;

    /*! init UI layout and widgets
     */
    void init();

    /*! 
eturns the target voxel terrain component or nullptr if unavailable
     */
    iVoxelTerrainComponentPtr getTerrainComponent() const;

    /*! populates generator UI controls from a settings struct

    param settings the generator settings to display
    */
    void populateGeneratorFields(const iVoxelTerrainGeneratorSettings &settings);

    /*! reads generator UI controls into a settings struct

    param fallback fallback values for unparseable fields
    
eturns parsed generator settings
    */
    iVoxelTerrainGeneratorSettings readGeneratorFields(const iVoxelTerrainGeneratorSettings &fallback) const;

    /*! loads current component settings into the UI
     */
    void readFromComponent();

    /*! writes UI settings back to the component and triggers regeneration
     */
    void writeToComponent();

    /*! handles preset combo selection change
     */
    void onPresetChanged(iWidgetPtr source);

    /*! shows the built-in preset that exactly matches the given settings, or Custom if none does

    \param settings generator settings currently shown in the fields
    */
    void syncPresetSelection(const iVoxelTerrainGeneratorSettings &settings);

    /*! handles Apply button click
     */
    void onApply(iWidgetPtr source);

    /*! handles Revert button click
     */
    void onRevert(iWidgetPtr source);

    /*! handles Cancel button click
     */
    void onCancel(iWidgetPtr source);

    /*! clears the selected material
     */
    void onClearMaterial(iWidgetPtr source);

    /*! clears layer texture 0
     */
    void onClearLayer0(iWidgetPtr source);

    /*! clears layer texture 1
     */
    void onClearLayer1(iWidgetPtr source);

    /*! clears layer texture 2
     */
    void onClearLayer2(iWidgetPtr source);

    /*! closes the editor when the active project unloads
     */
    void onProjectUnloaded();


    /*! removes the selection listener if the scene still exists and forgets the scene
     */
    void stopListeningToSelection();

    /*! called when a project was loaded, to follow the entity selection
     */
    void onProjectLoaded(const iaString &projectfile);

    /*! called when the entity selection changed

    If the new selection is a voxel terrain entity, the editor switches to it.
    Otherwise the editor keeps showing the terrain it was opened for.
    */
    void onSelectionChanged(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities);

    /*! docks the editor below the dock anchor
     */
    void dock();

    /*! removes the editor from its splitter and collapses the splitter if it is left with one child
     */
    void undock();

    /*! called once per frame, updates the height map preview
     */
    void onUpdate() override;
};

#endif // MICA_VOXEL_TERRAIN_EDITOR_H
