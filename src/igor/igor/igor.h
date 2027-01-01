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

// What is Igor? -> https://wiki.lspace.org/Igor
#ifndef IGOR_H
#define IGOR_H

// igor includes
#include <igor/audio/iAudio.h>

#include <igor/data/iAABox.h>
#include <igor/data/iAACube.h>
#include <igor/data/iBone.h>
#include <igor/data/iFrustum.h>
#include <igor/data/iIntersection.h>
#include <igor/data/iJoint.h>
#include <igor/data/iItemData.h>
#include <igor/data/iPlane.h>
#include <igor/data/iRay.h>
#include <igor/data/iSkeleton.h>
#include <igor/data/iQuadtree.h>
#include <igor/data/iOctree.h>

#include <igor/generation/iContouringCubes.h>
#include <igor/generation/iLSystem.h>
#include <igor/generation/iPerlinNoise.h>
#include <igor/generation/iNoise.h>

#include <igor/renderer/iRenderer.h>
#include <igor/renderer/iView.h>

#include <igor/layers/iLayer.h>
#include <igor/layers/iLayerWidgets.h>
#include <igor/layers/iLayerProfiler.h>

#include <igor/physics/iPhysics.h>
#include <igor/physics/iPhysicsMaterialCombo.h>

#include <igor/resources/iResourceManager.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/shader/loader/iShaderIO.h>
#include <igor/resources/shader/iShaderFactory.h>
#include <igor/resources/shader/iShaderUtils.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/resources/mesh/iMeshBuilderUtils.h>
#include <igor/resources/profiler/iProfiler.h>
#include <igor/resources/sprite/iSprite.h>
#include <igor/resources/texture/iPixmap.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/resources/model/iModelFactory.h>
#include <igor/resources/project/iProject.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/script/iScriptEngine.h>
#include <igor/resources/script/iScript.h>

#include <igor/scene/iScene.h>
#include <igor/scene/iSceneFactory.h>
#include <igor/scene/nodes/iNode.h>
#include <igor/scene/nodes/iNodeAudioListener.h>
#include <igor/scene/nodes/iNodeAudioSource.h>
#include <igor/scene/nodes/iNodeCamera.h>
#include <igor/scene/nodes/iNodeEmitter.h>
#include <igor/scene/nodes/iNodeLight.h>
#include <igor/scene/nodes/iNodeLODSwitch.h>
#include <igor/scene/nodes/iNodeLODTrigger.h>
#include <igor/scene/nodes/iNodeManager.h>
#include <igor/scene/nodes/iNodeMesh.h>
#include <igor/scene/nodes/iNodeModel.h>
#include <igor/scene/nodes/iNodeParticleSystem.h>
#include <igor/scene/nodes/iNodePhysics.h>
#include <igor/scene/nodes/iNodeSkyBox.h>
#include <igor/scene/nodes/iNodeSwitch.h>
#include <igor/scene/nodes/iNodeTransform.h>
#include <igor/scene/nodes/iNodeWater.h>
#include <igor/scene/traversal/iNodeVisitorBoundings.h>
#include <igor/scene/traversal/iNodeVisitorPrintTree.h>
#include <igor/scene/traversal/iNodeVisitorRenderColorID.h>

#include <igor/system/iApplication.h>
#include <igor/system/iClipboard.h>
#include <igor/system/iKeyboard.h>
#include <igor/system/iFilesystem.h>
#include <igor/system/iMouse.h>
#include <igor/system/iTimer.h>
#include <igor/system/iTimerHandle.h>
#include <igor/system/iWindow.h>

#include <igor/events/iEventKeyboard.h>
#include <igor/events/iEventMouse.h>
#include <igor/events/iEventWindow.h>
#include <igor/events/iEventScene.h>
#include <igor/events/iEventFilesystem.h>

#include <igor/entities/iEntity.h>
#include <igor/entities/iEntitySystemModule.h>

#include <igor/entities/components/iAnimationComponent.h>
#include <igor/entities/components/iCameraComponent.h>
#include <igor/entities/components/iCircleComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iMeshReferenceComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iQuadtreeComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iSpriteRenderComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iLightComponent.h>
#include <igor/entities/components/iPrefabComponent.h>
#include <igor/entities/components/iVelocityComponent.h>
#include <igor/entities/components/iScriptComponent.h>
#include <igor/entities/components/iGlobalBoundaryComponent.h>
#include <igor/entities/components/iUserDataComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/components/iLODSwitchComponent.h>
#include <igor/entities/components/iLODTriggerComponent.h>
#include <igor/entities/components/iAudioSourceComponent.h>
#include <igor/entities/components/iAudioListenerComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iWaterComponent.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/entities/systems/iLODSystem.h>
#include <igor/entities/systems/iAudioSystem.h>
#include <igor/entities/systems/iParticleSimulationSystem.h>
#include <igor/entities/systems/iParticleRenderSystem.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/entities/systems/iWaterSystem.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>

#include <igor/entities/traversal/iEntityToItemTraverser.h>
#include <igor/entities/traversal/iEntityPrintTraverser.h>
#include <igor/entities/traversal/iEntityCopyTraverser.h>
#include <igor/entities/traversal/iEntityBoundsTraverser.h>
#include <igor/entities/traversal/iEntityTraverser.h>

#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/terrain/iVoxelTerrainGenerator.h>
#include <igor/terrain/iVoxelTerrainPreview.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>
#include <igor/terrain/tasks/iTaskGenerateVoxelMesh.h>
#include <igor/terrain/tasks/iTaskPropsOnVoxels.h>

#include <igor/threading/iTaskManager.h>
#include <igor/threading/tasks/iTask.h>
#include <igor/threading/tasks/iTaskGenerateThumbnails.h>
#include <igor/threading/tasks/iTaskWatchFilesystem.h>

#include <igor/simulation/iParticleSystem2D.h>

#include <igor/ui/iDrag.h>
#include <igor/ui/iWidgetManager.h>

#include <igor/ui/actions/iAction.h>
#include <igor/ui/actions/iActionManager.h>

#include <igor/ui/actions/context/iEntityActionContext.h>
#include <igor/ui/actions/context/iFilesystemActionContext.h>

#include <igor/ui/dialogs/iDialogColorChooser.h>
#include <igor/ui/dialogs/iDialogColorGradient.h>
#include <igor/ui/dialogs/iDialogDecisionBox.h>
#include <igor/ui/dialogs/iDialogFileSelect.h>
#include <igor/ui/dialogs/iDialogGraph.h>
#include <igor/ui/dialogs/iDialogDropDownMenu.h>
#include <igor/ui/dialogs/iDialogMessageBox.h>
#include <igor/ui/dialogs/iDialogMenu.h>

#include <igor/ui/theme/iWidgetDefaultTheme.h>

#include <igor/ui/widgets/iWidgetButton.h>
#include <igor/ui/widgets/iWidgetCheckBox.h>
#include <igor/ui/widgets/iWidgetColor.h>
#include <igor/ui/widgets/iWidgetColorGradient.h>
#include <igor/ui/widgets/iWidgetGraph.h>
#include <igor/ui/widgets/iWidgetGroupBox.h>
#include <igor/ui/widgets/iWidgetLabel.h>
#include <igor/ui/widgets/iWidgetMenu.h>
#include <igor/ui/widgets/iWidgetMenuBar.h>
#include <igor/ui/widgets/iWidgetNumberChooser.h>
#include <igor/ui/widgets/iWidgetPicture.h>
#include <igor/ui/widgets/iWidgetScroll.h>
#include <igor/ui/widgets/iWidgetSelectBox.h>
#include <igor/ui/widgets/iWidgetSlider.h>
#include <igor/ui/widgets/iWidgetSpacer.h>
#include <igor/ui/widgets/iWidgetTabs.h>
#include <igor/ui/widgets/iWidgetLineTextEdit.h>
#include <igor/ui/widgets/iWidgetTextEdit.h>
#include <igor/ui/widgets/iWidgetSplitter.h>
#include <igor/ui/widgets/iWidgetViewport.h>

#include <igor/ui/user_controls/iUserControlColor.h>
#include <igor/ui/user_controls/iUserControlFile.h>
#include <igor/ui/user_controls/iUserControlParameter.h>
#include <igor/ui/user_controls/iUserControlTreeView.h>
#include <igor/ui/user_controls/iUserControlTexture.h>
#include <igor/ui/user_controls/iUserControlSprite.h>
#include <igor/ui/user_controls/iUserControlScript.h>
#include <igor/ui/user_controls/iUserControlMaterial.h>
#include <igor/ui/user_controls/iUserControlShader.h>
#include <igor/ui/user_controls/iUserControlVector.h>
#include <igor/ui/user_controls/iUserControlMeshReference.h>

#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/ui/layouts/iWidgetDockingLayout.h>
#include <igor/ui/layouts/iWidgetGridLayout.h>
#include <igor/ui/layouts/iWidgetFixedGridLayout.h>

#include <igor/resources/texture/iThumbnailCache.h>

// version
#include <igor/iVersion.h>

// iaux includes
#include <iaux/data/iaColor3.h>
#include <iaux/data/iaColor4.h>
#include <iaux/data/iaConvert.h>
#include <iaux/data/iaKeyFrameGraph.h>
#include <iaux/data/iaString.h>
#include <iaux/data/iaSphere.h>
#include <iaux/data/iaRectangle.h>

#include <iaux/math/iaBSpline.h>
#include <iaux/math/iaMatrix.h>
#include <iaux/math/iaRandomNumberGenerator.h>
#include <iaux/math/iaRandom.h>
#include <iaux/math/iaVector2.h>
#include <iaux/math/iaVector3.h>
#include <iaux/math/iaMath.h>

#include <iaux/system/iaFile.h>
#include <iaux/system/iaConsole.h>

/*! Igor namespace that contains all high level functionality of Igor
*/
namespace igor
{
    /*! starting up Igor.
    
    Must be called before any other interface of Igor is used

    \param configname name of config file
    
    config file will be searched for in this order

    Windows: 
        config\igor.json
        ..\config\igor.json
        ..\..\config\igor.json
    Linux:
        ~/.igor/igor.json
        /etc/igor/igor.json
        config/igor.json
        ../config/igor.json
        ../../config/igor.json

    in that order
	*/
    void IGOR_API startup();

    /*! should be called last in your application. do not use any Igor interface after that
	
	Shuts down all the modules.
	Not thread save. make shure only one thread is left when calling this.
	*/
    void IGOR_API shutdown();

} // namespace igor

#endif // IGOR_H