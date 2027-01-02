// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "Outliner.h"
#include "WriteProtection.h"
#include "../materials/MaterialDrop.h"

Outliner::Outliner()
{
    onInitUI();

    iEntitySystemModule::getInstance().getCreatedEntityEvent().add(iCreatedEntityDelegate(this, &Outliner::onEntityCreated));
    iEntitySystemModule::getInstance().getDestroyEntityEvent().add(iDestroyEntityDelegate(this, &Outliner::onEntityDestroyed));
    iEntitySystemModule::getInstance().getHierarchyChangedEvent().add(iHierarchyChangedDelegate(this, &Outliner::onHierarchyChanged));
    iEntitySystemModule::getInstance().getEntityNameChangedEvent().add(iEntityNameChangedDelegate(this, &Outliner::onEntityNameChanged));

    iProject::getInstance().getSceneAddedEvent().add(iSceneAddedDelegate(this, &Outliner::onSceneAdded));
    iProject::getInstance().getSceneRemovedEvent().add(iSceneRemovedDelegate(this, &Outliner::onSceneRemoved));
    iProject::getInstance().getProjectLoadedEvent().add(iProjectLoadedDelegate(this, &Outliner::onProjectLoaded));
    iProject::getInstance().getProjectUnloadedEvent().add(iProjectUnloadedDelegate(this, &Outliner::onProjectUnloaded));
    iProject::getInstance().getProjectReloadedEvent().add(iProjectReloadedDelegate(this, &Outliner::onProjectReloaded));

    iResourceManager::getInstance().getResourceProcessedEvent().add(iResourceProcessedDelegate(this, &Outliner::onResourceLoaded), false, iaExecuteType::NextFrameMainThread);
}

Outliner::~Outliner()
{
    WriteProtection::getInstance().removeListener(_writeProtectionListener);

    if (_treeView != nullptr)
    {
        _treeView->clear();
    }

    if (iEntitySystemModule::isInstantiated())
    {
        iEntitySystemModule::getInstance().getCreatedEntityEvent().remove(iCreatedEntityDelegate(this, &Outliner::onEntityCreated));
        iEntitySystemModule::getInstance().getDestroyEntityEvent().remove(iDestroyEntityDelegate(this, &Outliner::onEntityDestroyed));
        iEntitySystemModule::getInstance().getHierarchyChangedEvent().remove(iHierarchyChangedDelegate(this, &Outliner::onHierarchyChanged));
        iEntitySystemModule::getInstance().getEntityNameChangedEvent().remove(iEntityNameChangedDelegate(this, &Outliner::onEntityNameChanged));

        auto scenes = iEntitySystemModule::getInstance().getActiveScenes();
        const auto inactiveScenes = iEntitySystemModule::getInstance().getInactiveScenes();
        scenes.insert(scenes.end(), inactiveScenes.begin(), inactiveScenes.end());
        for (auto scene : scenes)
        {
            scene->getEntitySelectionChangeEvent().remove(iEntitySelectionChangeDelegate(this, &Outliner::onSelectionChanged));
        }
    }

    if (iProject::isInstantiated())
    {
        iProject::getInstance().getSceneAddedEvent().remove(iSceneAddedDelegate(this, &Outliner::onSceneAdded));
        iProject::getInstance().getSceneRemovedEvent().remove(iSceneRemovedDelegate(this, &Outliner::onSceneRemoved));
        iProject::getInstance().getProjectLoadedEvent().remove(iProjectLoadedDelegate(this, &Outliner::onProjectLoaded));
        iProject::getInstance().getProjectUnloadedEvent().remove(iProjectUnloadedDelegate(this, &Outliner::onProjectUnloaded));
        iProject::getInstance().getProjectReloadedEvent().remove(iProjectReloadedDelegate(this, &Outliner::onProjectReloaded));
    }

    if (iResourceManager::isInstantiated())
    {
        iResourceManager::getInstance().getResourceProcessedEvent().remove(iResourceProcessedDelegate(this, &Outliner::onResourceLoaded));
    }
}

void Outliner::onInitUI()
{
    setTitle("Outliner");
    setMinWidth(350);
    setDockable(true);
    setAcceptDrop(true);

    auto layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
    layout->setVerticalAlignment(iVerticalAlignment::Stretch);
    layout->getContextMenuEvent().add(iContextMenuDelegate(this, &Outliner::onContextMenuTreeView));
    getContextMenuEvent().add(iContextMenuDelegate(this, &Outliner::onContextMenuTreeView));
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setStretchIndex(1);

    auto buttonLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, layout);
    // add menus and action buttons

    _treeView = new iUserControlTreeView(layout);
    _treeView->setMinWidth(150);
    _treeView->setVerticalAlignment(iVerticalAlignment::Stretch);
    _treeView->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _treeView->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &Outliner::onTreeViewSelectionChanged));
    _treeView->getContextMenuTreeViewEvent().add(iContextMenuTreeViewDelegate(this, &Outliner::onContextMenuTreeView));
    _treeView->setMultiSelection(true);
    _treeView->setDragProvider([this](iItemPtr item, iMimeData &mimeData)
        {
            iEntityPtr entity = getItemEntity(item);
            if (entity == nullptr ||
                entity->getScene() == nullptr)
            {
                return false;
            }

            mimeData.setEntityID(entity->getID(), entity->getScene()->getID());
            return true;
        });
    _treeView->addTrailingColumn(
        [this](iItemPtr item, const iItemPath &path)
        {
            iTreeViewColumnCell cell;
            auto entity = getItemEntity(item);
            if (entity == nullptr)
            {
                cell._visible = false;
                return cell;
            }

            const auto &protection = WriteProtection::getInstance();
            if (protection.isAutomaticallyWriteProtected(entity))
            {
                cell._icon = "igor_icon_write_protected";
                cell._tooltip = "Write protected";
                cell._enabled = false;
            }
            else if (protection.isInheritedWriteProtected(entity))
            {
                cell._icon = "igor_icon_write_protected_inherited";
                cell._tooltip = "Write protected by a parent entity";
                cell._enabled = false;
            }
            else if (protection.isDirectlyWriteProtected(entity))
            {
                cell._icon = "igor_icon_write_protected";
                cell._tooltip = "Write protected";
            }
            else
            {
                cell._icon = "igor_icon_writable";
                cell._tooltip = "Write protect this entity";
            }

            return cell;
        },
        [this](const iItemPath &path)
        {
            if (_itemData != nullptr)
            {
                WriteProtection::getInstance().toggle(getItemEntity(_itemData->getItem(path)));
            }
        });
    _writeProtectionListener = WriteProtection::getInstance().addListener([this]()
        {
            _treeView->refreshColumns();
        });
    refresh();
}

iEntityPtr Outliner::getItemEntity(iItemPtr item) const
{
    if (item == nullptr ||
        !item->hasValue(IGOR_ITEM_DATA_ENTITY_ID) ||
        !item->hasValue(IGOR_ITEM_DATA_SCENE_ID))
    {
        return nullptr;
    }

    return WriteProtection::findEntity(item->getValue<iEntitySceneID>(IGOR_ITEM_DATA_SCENE_ID),
                                       item->getValue<iEntityID>(IGOR_ITEM_DATA_ENTITY_ID));
}

void Outliner::onSelectionChanged(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities)
{
    if (_ignoreSelectionChange)
    {
        return;
    }

    _ignoreSelectionChange = true;

    auto scene = iEntitySystemModule::getInstance().getScene(sceneID);
    if (scene == nullptr)
    {
        return;
    }

    std::vector<iItemPath> itemPaths;

    for (const auto &entityID : entities)
    {
        auto entity = scene->getEntity(entityID);
        if (entity == nullptr)
        {
            continue;
        }

        itemPaths.push_back(entity->getIDPath().toString());
    }

    _treeView->setSelectedItemPaths(itemPaths);

    _ignoreSelectionChange = false;
}

void Outliner::onTreeViewSelectionChanged(const iWidgetPtr source)
{
    auto projectScene = iProject::getInstance().getRootScene();
    if (projectScene == nullptr)
    {
        return;
    }

    if (_ignoreSelectionChange)
    {
        return;
    }

    _ignoreSelectionChange = true;

    if (_treeView != source)
    {
        return;
    }

    // collect selection changes for each scene
    std::vector<iEntityID> selection;

    for (const auto &itemPath : _treeView->getSelectedItemPaths())
    {
        iItemPtr item = _itemData->getItem(itemPath);
        if (item == nullptr)
        {
            continue;
        }

        if (!item->hasValue(IGOR_ITEM_DATA_ENTITY_ID))
        {
            continue;
        }

        selection.push_back(item->getValue<iEntityID>(IGOR_ITEM_DATA_ENTITY_ID));
    }

    projectScene->setSelection(selection);

    _ignoreSelectionChange = false;
}

void Outliner::onContextMenuTreeView(const iWidgetPtr source)
{
    if (source == nullptr)
    {
        return;
    }

    auto projectScene = iProject::getInstance().getRootScene();
    if (projectScene == nullptr)
    {
        return;
    }

    std::vector<iEntityID> entities;
    bool isRoot = false;
    bool isScene = false;

    std::vector<iItemPath> selectedItemPaths = _treeView->getSelectedItemPaths();
    if (!source->getUserData().hasValue() ||
        source->getUserData().getType() != iAnyType::iItemPath)
    {
        isRoot = true;
        entities.push_back(projectScene->getRootEntity()->getID());
        selectedItemPaths.clear();
    }
    else
    {
        const iItemPath itemPath = source->getUserData().getValue<iItemPath>();
        selectedItemPaths.erase(std::remove(selectedItemPaths.begin(), selectedItemPaths.end(), itemPath), selectedItemPaths.end());
        selectedItemPaths.insert(selectedItemPaths.begin(), itemPath);
    }

    for (const auto &selectedItemPath : selectedItemPaths)
    {
        iItemPtr item = _itemData->getItem(selectedItemPath);
        if (item == nullptr)
        {
            continue;
        }

        if (item->hasValue(IGOR_ITEM_DATA_ENTITY_ID))
        {
            iEntityID entityID = item->getValue<iEntityID>(IGOR_ITEM_DATA_ENTITY_ID);
            isRoot = projectScene->getRootEntity()->getID() == entityID;

            if (isRoot)
            {
                entities.clear();
                entities.push_back(entityID);
                break;
            }

            entities.push_back(entityID);
        }

        if (item->hasValue(IGOR_ITEM_DATA_UUID))
        {
            auto prefabID = item->getValue<iResourceID>(IGOR_ITEM_DATA_UUID);
            const auto &subScenes = iProject::getInstance().getScenes();
            isScene = std::find(subScenes.begin(), subScenes.end(), prefabID) != subScenes.end();
        }
    }

    bool active = true;
    bool inactive = true;

    for (const auto &entityID : entities)
    {
        iEntityPtr entity = projectScene->getEntity(entityID);
        if (entity->isLocallyActive())
        {
            active = false;
        }
        else
        {
            inactive = false;
        }
    }

    const auto &protection = WriteProtection::getInstance();
    const bool editable = !protection.isAnyWriteProtected(projectScene->getID(), entities);
    const bool removable = !protection.isAnyWriteProtected(projectScene->getID(), entities, true);
    const bool pastable = !entities.empty() && !protection.isPasteWriteProtected(projectScene->getID(), entities[0]);

    iActionContextPtr actionContext = std::make_shared<iEntityActionContext>(projectScene->getID(), entities);

    _contextMenu.clear();
    _contextMenu.setPos(iMouse::getInstance().getPosition());

    if (!entities.empty())
    {
        _contextMenu.addAction("igor:create_new_entity", actionContext, editable);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateSkyBoxEntity), "Create Sky Box", "Creates an entity with a Sky Box component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateWaterEntity), "Create Water", "Creates an entity with an FFT Ocean Water component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateParticleSystemEntity), "Create Particle System", "Creates an entity with a 3D Particle System component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateParticleEmitterEntity), "Create Particle Emitter", "Creates an entity with a Particle Emitter component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreatePhysicsBodyEntity), "Create Physics Body", "Creates an entity with a Physics Body component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateAudioSourceEntity), "Create Audio Source", "Creates an entity with a Positional Audio Source component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateAudioListenerEntity), "Create Audio Listener", "Creates an entity with an Audio Listener component.", "", editable, actionContext);
        _contextMenu.addCallback(iClickDelegate(this, &Outliner::onCreateLODSwitchEntity), "Create LOD Switch", "Creates an entity with a Distance LOD Switch component.", "", editable, actionContext);
        if (!isRoot)
        {
            _contextMenu.addAction("igor:delete_entity", actionContext, removable);
            _contextMenu.addSeparator();

            _contextMenu.addAction("igor:cut_entity", actionContext, removable);
            _contextMenu.addAction("igor:copy_entity", actionContext);

            if (iClipboard::getInstance().has(iClipboardDataFormat::EntityID))
            {
                _contextMenu.addAction("igor:paste_entity", actionContext, pastable);
            }

            _contextMenu.addAction("igor:duplicate_entity", actionContext, editable);

            _contextMenu.addSeparator();
            if (inactive)
            {
                _contextMenu.addAction("igor:set_entity_inactive", actionContext, editable);
            }
            if (active)
            {
                _contextMenu.addAction("igor:set_entity_active", actionContext, editable);
            }

            if (isScene && entities.size() == 1)
            {
                _contextMenu.addCallback(iClickDelegate(this, &Outliner::onSavePrefab), "save prefab", "Save the prefab scene.", "", true, actionContext);
            }
        }
    }

    if (_contextMenu.hasEntries())
    {
        _contextMenu.open();
    }
}

void Outliner::onSavePrefab(const iWidgetPtr source)
{
    iWidgetButtonPtr button = static_cast<iWidgetButtonPtr>(source);
    iEntityActionContext *context = static_cast<iEntityActionContext *>(&*button->getActionContext());
    auto scene = iEntitySystemModule::getInstance().getScene(context->getSceneID());

    auto prefabEntity = scene->getEntity(context->getEntities()[0]);

    auto prefabComp = prefabEntity->getComponent<iPrefabComponent>();
    auto prefab = prefabComp->getPrefab();
    auto prefabScene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
    prefabScene->clear();

    iEntityCopyTraverser traverser(prefabScene->getRootEntity(), true);

    for (const auto entity : prefabEntity->getChildren())
    {
        traverser.traverse(entity);
    }

    for (const auto entity : prefabEntity->getInactiveChildren())
    {
        traverser.traverse(entity);
    }

}

void Outliner::onLoadScene(const iWidgetPtr source)
{
    iResourceManager::getInstance().requestResource<iPrefab>(_contextResourceID);
}

void Outliner::onResourceLoaded(iResourceID resourceID)
{
    const iaString resourceType = iResourceManager::getInstance().getType(resourceID);
    if (resourceType == IGOR_RESOURCE_PREFAB)
    {
        const auto &scenes = iProject::getInstance().getScenes();
        if (std::find(scenes.begin(), scenes.end(), resourceID) != scenes.end())
        {
            refresh();
        }
    }
}

void Outliner::onRefresh()
{
    populateTree();
    if (_writeProtectionHierarchyChanged)
    {
        _writeProtectionHierarchyChanged = false;
        WriteProtection::getInstance().notifyChanged();
    }
}

void Outliner::onUnloadScene(const iWidgetPtr source)
{
    // TODO unload resource
}

void Outliner::populateTree(iItemPtr item, iEntityPtr entity)
{
    iEntityToItemTraverser traverser(item);

    for (auto child : entity->getChildren())
    {
        traverser.traverse(child);
    }

    for (auto child : entity->getInactiveChildren())
    {
        traverser.traverse(child);
    }
}

void Outliner::populateSubScenes(const std::vector<iEntityPtr> &children, bool active)
{
    for (const auto &child : children)
    {
        if (child->getName().find("mica_") != iaString::INVALID_POSITION)
        {
            continue;
        }

        auto scene = child->getScene();
        iItemPtr item = _itemData->addItem(child->getID().toString());

        item->setValue<iaString>(IGOR_ITEM_DATA_NAME, child->getName());
        item->setValue<iResourceID>(IGOR_ITEM_DATA_ENABLED, active);
        item->setValue<iEntitySceneID>(IGOR_ITEM_DATA_SCENE_ID, scene->getID());
        item->setValue<iEntityID>(IGOR_ITEM_DATA_ENTITY_ID, child->getID());

        auto prefabComponent = child->getComponent<iPrefabComponent>();
        if (prefabComponent != nullptr &&
            prefabComponent->getPrefab() != nullptr &&
            prefabComponent->getPrefab()->isValid())
        {
            auto prefab = prefabComponent->getPrefab();
            item->setValue<iResourceID>(IGOR_ITEM_DATA_UUID, prefab->getID());
            item->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_scene");
        }

        populateTree(item, child);
    }
}

void Outliner::populateTree()
{
    _treeView->clear();
    _itemData = nullptr;

    auto &project = iProject::getInstance();
    if (!project.isLoaded())
    {
        _treeView->clearExpandedState();
        return;
    }

    auto projectScene = project.getRootScene();

    _itemData = std::unique_ptr<iItemData>(new iItemData());

    auto rootItem = _itemData->getItem(iItemPath(""));
    rootItem->setValue<iEntitySceneID>(IGOR_ITEM_DATA_SCENE_ID, projectScene->getID());
    rootItem->setValue<iaString>(IGOR_ITEM_DATA_NAME, iaString("root"));
    rootItem->setValue<iResourceID>(IGOR_ITEM_DATA_ENABLED, false);
    rootItem->setValue<iEntityID>(IGOR_ITEM_DATA_ENTITY_ID, projectScene->getRootEntity()->getID());

    populateSubScenes(projectScene->getRootEntity()->getChildren(), true);
    populateSubScenes(projectScene->getRootEntity()->getInactiveChildren(), false);

    _treeView->setItems(_itemData.get());
}

void Outliner::onDragMove(iDrag &drag, const iaVector2f &mousePos)
{
    const iMimeData &mimeData = drag.getMimeData();
    if (!mimeData.hasResourceID())
    {
        drag.reject();
        return;
    }

    iResourceID id = mimeData.getResourceID();

    const iaString resourceType = iResourceManager::getInstance().getType(id);
    if (resourceType == IGOR_RESOURCE_PREFAB)
    {
        drag.accept();
        return;
    }

    if (resourceType == IGOR_RESOURCE_MATERIAL &&
        MaterialDrop::canDrop(getItemEntity(_treeView->getItemAt(mousePos)), id))
    {
        drag.accept();
        return;
    }

    drag.reject();
}

void Outliner::onDrop(const iDrag &drag, const iaVector2f &mousePos)
{
    const iMimeData &mimeData = drag.getMimeData();
    if (!mimeData.hasResourceID())
    {
        return;
    }

    iResourceID id = mimeData.getResourceID();

    const iaString resourceType = iResourceManager::getInstance().getType(id);
    if (resourceType == IGOR_RESOURCE_PREFAB)
    {
        iaString name = mimeData.hasText() ? mimeData.getText() : "scene";

        iProject::getInstance().addScene(id, name);
        refresh();
        return;
    }

    if (resourceType == IGOR_RESOURCE_MATERIAL)
    {
        MaterialDrop::drop(getItemEntity(_treeView->getItemAt(mousePos)), id);
    }
}

void Outliner::onSceneAdded(const iResourceID &sceneID)
{
    refresh();
}

void Outliner::onSceneRemoved(const iResourceID &sceneID)
{
    refresh();
}

void Outliner::onProjectLoaded(const iaString &projectfile)
{
    WriteProtection::getInstance().clear();

    auto projectScene = iProject::getInstance().getRootScene();
    if (projectScene == nullptr)
    {
        refresh();
    }

    projectScene->getEntitySelectionChangeEvent().add(iEntitySelectionChangeDelegate(this, &Outliner::onSelectionChanged));

    refresh();

    auto recent = iConfig::getInstance().getValueAsArray("mica.recentProjects");
    const auto &projectPath = iProject::getInstance().getProjectFilepath();

    auto iter = recent.begin();
    while (iter != recent.end())
    {
        if (*iter == projectPath)
        {
            iter = recent.erase(iter);
        }
        else
        {
            iter++;
        }
    }

    recent.insert(recent.begin(), projectPath);
    iConfig::getInstance().setValue("mica.recentProjects", recent);
    iConfig::getInstance().write();
}

void Outliner::onProjectUnloaded()
{
    WriteProtection::getInstance().clear();

    refresh();
}

void Outliner::onProjectReloaded()
{
    refresh();
}

void Outliner::onEntityNameChanged(iEntityPtr entity)
{
    refresh();
}

void Outliner::onEntityCreated(iEntityPtr entity)
{
    refresh();
}

void Outliner::onEntityDestroyed(iEntityPtr entity)
{
    WriteProtection::getInstance().forget(entity);

    refresh();
}

void Outliner::onHierarchyChanged(iEntityScenePtr scene)
{
    _writeProtectionHierarchyChanged = true;

    refresh();
}

static iEntityPtr createChildEntityFromContext(const iWidgetPtr source, const iaString &name)
{
    auto projectScene = iProject::getInstance().getRootScene();
    if (projectScene == nullptr)
    {
        return nullptr;
    }

    iEntityPtr parent = nullptr;
    if (source != nullptr && source->getUserData().hasValue())
    {
        auto ctx = std::dynamic_pointer_cast<iEntityActionContext>(source->getUserData().getValue<iActionContextPtr>());
        if (ctx != nullptr && !ctx->getEntities().empty())
        {
            parent = projectScene->getEntity(ctx->getEntities()[0]);
        }
    }

    iEntityPtr entity = projectScene->createEntity(name);
    if (parent != nullptr)
    {
        entity->setParent(parent);
    }
    entity->addComponent(new iTransformComponent());
    projectScene->setSelection({entity->getID()});
    return entity;
}

void Outliner::onCreateSkyBoxEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Sky Box"))
    {
        entity->addComponent(new iSkyBoxComponent());
    }
}

void Outliner::onCreateWaterEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Water"))
    {
        entity->addComponent(new iWaterComponent());
    }
}

void Outliner::onCreateParticleSystemEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Particle System"))
    {
        entity->addComponent(new iParticleSystemComponent());
    }
}

void Outliner::onCreateParticleEmitterEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Particle Emitter"))
    {
        entity->addComponent(new iParticleEmitterComponent());
    }
}

void Outliner::onCreatePhysicsBodyEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Physics Body"))
    {
        entity->addComponent(new iPhysicsBodyComponent());
    }
}

void Outliner::onCreateAudioSourceEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Audio Source"))
    {
        entity->addComponent(new iAudioSourceComponent());
    }
}

void Outliner::onCreateAudioListenerEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "Audio Listener"))
    {
        entity->addComponent(new iAudioListenerComponent());
    }
}

void Outliner::onCreateLODSwitchEntity(const iWidgetPtr source)
{
    if (auto entity = createChildEntityFromContext(source, "LOD Switch"))
    {
        entity->addComponent(new iLODSwitchComponent());
    }
}
