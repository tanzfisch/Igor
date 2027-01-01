// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/prefab/loader/iPrefabIO.h>

#include <igor/resources/iResourceManager.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/data/iAny.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iCameraComponent.h>
#include <igor/entities/components/iCircleComponent.h>
#include <igor/entities/components/iLightComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iQuadtreeComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iSpriteRenderComponent.h>
#include <igor/entities/components/iMeshReferenceComponent.h>
#include <igor/entities/components/iAnimationComponent.h>
#include <igor/entities/components/iScriptComponent.h>
#include <igor/entities/components/iUserDataComponent.h>
#include <igor/entities/components/iVelocityComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <fstream>

namespace igor
{
    static const std::unordered_map<iaString, iAnyType> s_typeMap = {
        {iAny::toString(iAnyType::Bool), iAnyType::Bool},
        {iAny::toString(iAnyType::uint8), iAnyType::uint8},
        {iAny::toString(iAnyType::int8), iAnyType::int8},
        {iAny::toString(iAnyType::uint16), iAnyType::uint16},
        {iAny::toString(iAnyType::int16), iAnyType::int16},
        {iAny::toString(iAnyType::uint32), iAnyType::uint32},
        {iAny::toString(iAnyType::int32), iAnyType::int32},
        {iAny::toString(iAnyType::uint64), iAnyType::uint64},
        {iAny::toString(iAnyType::int64), iAnyType::int64},
        {iAny::toString(iAnyType::float32), iAnyType::float32},
        {iAny::toString(iAnyType::float64), iAnyType::float64},
        {iAny::toString(iAnyType::std_string), iAnyType::std_string},
        {iAny::toString(iAnyType::iaString), iAnyType::iaString},
        {iAny::toString(iAnyType::iaVector2f), iAnyType::iaVector2f},
        {iAny::toString(iAnyType::iaVector2d), iAnyType::iaVector2d},
        {iAny::toString(iAnyType::iaVector3f), iAnyType::iaVector3f},
        {iAny::toString(iAnyType::iaVector3d), iAnyType::iaVector3d},
        {iAny::toString(iAnyType::iaVector4f), iAnyType::iaVector4f},
        {iAny::toString(iAnyType::iaVector4d), iAnyType::iaVector4d}};

    static void readAnimation(iEntityPtr entity, const json &componentJson)
    {
        iAnimationComponent *component = new iAnimationComponent();
        entity->addComponent(component);

        /*component->setPosition(componentJson["position"].get<iaVector3d>());
        component->setOrientation(iaQuaterniond::fromEuler(componentJson["orientation"].get<iaVector3d>()));
        component->setScale(componentJson["scale"].get<iaVector3d>());*/
    }

    static void writeAnimation(json &componentJson, iAnimationComponent *component)
    {
        // component->get

        /*componentJson["position"] = component->getPosition();
        componentJson["orientation"] = component->getOrientation().toEuler();
        componentJson["scale"] = component->getScale();*/
    }

    static void readTransform(iEntityPtr entity, const json &componentJson)
    {
        iTransformComponent *component = new iTransformComponent();
        entity->addComponent(component);

        component->setPosition(componentJson["position"].get<iaVector3d>());
        component->setOrientation(iaQuaterniond::fromEuler(componentJson["orientation"].get<iaVector3d>()));
        component->setScale(componentJson["scale"].get<iaVector3d>());
    }

    static void writeTransform(json &componentJson, iTransformComponent *component)
    {
        componentJson["position"] = component->getPosition();
        componentJson["orientation"] = component->getOrientation().toEuler();
        componentJson["scale"] = component->getScale();
    }

    static void writeUserData(json &componentJson, iUserDataComponent *component)
    {
        const auto &userData = component->getData();

        json dataJson = json::array();

        for (const auto &pair : userData.getData())
        {
            const iAnyType type = pair.second.getType();
            json valueJson;

            switch (type)
            {
            case iAnyType::Bool:
                valueJson = pair.second.getValue<bool>();
                break;
            case iAnyType::uint8:
                valueJson = pair.second.getValue<uint8>();
                break;
            case iAnyType::int8:
                valueJson = pair.second.getValue<int8>();
                break;
            case iAnyType::uint16:
                valueJson = pair.second.getValue<uint16>();
                break;
            case iAnyType::int16:
                valueJson = pair.second.getValue<int16>();
                break;
            case iAnyType::uint32:
                valueJson = pair.second.getValue<uint32>();
                break;
            case iAnyType::int32:
                valueJson = pair.second.getValue<int32>();
                break;
            case iAnyType::uint64:
                valueJson = pair.second.getValue<uint64>();
                break;
            case iAnyType::int64:
                valueJson = pair.second.getValue<int64>();
                break;
            case iAnyType::float32:
                valueJson = pair.second.getValue<float32>();
                break;
            case iAnyType::float64:
                valueJson = pair.second.getValue<float64>();
                break;
            case iAnyType::std_string:
                valueJson = pair.second.getValue<std::string>();
                break;
            case iAnyType::iaString:
                valueJson = pair.second.getValue<iaString>();
                break;
            case iAnyType::iaVector2f:
                valueJson = pair.second.getValue<iaVector2f>();
                break;
            case iAnyType::iaVector2d:
                valueJson = pair.second.getValue<iaVector2d>();
                break;
            case iAnyType::iaVector3f:
                valueJson = pair.second.getValue<iaVector3f>();
                break;
            case iAnyType::iaVector3d:
                valueJson = pair.second.getValue<iaVector3d>();
                break;
            case iAnyType::iaVector4f:
                valueJson = pair.second.getValue<iaVector4f>();
                break;
            case iAnyType::iaVector4d:
                valueJson = pair.second.getValue<iaVector4d>();
                break;
            default:
                con_err("unsupported user data type " << iAny::toString(type));
                continue;
            }

            dataJson.push_back({
                {"key", pair.first},
                {"type", iAny::toString(type)},
                {"value", valueJson}
            });
        }

        componentJson["data"] = dataJson;
    }

    static void readUserData(iEntityPtr entity, const json &componentJson)
    {
        iUserDataComponent *component = new iUserDataComponent();
        entity->addComponent(component);

        if (!componentJson.contains("data"))
        {
            return;
        }

        auto &userData = component->getData();

        const auto &dataJson = componentJson["data"];
        for (const auto &entryJson : dataJson)
        {
            const iaString key = entryJson["key"].get<iaString>();
            const iaString typeName = entryJson["type"].get<iaString>();
            const auto &valueJson = entryJson["value"];

            auto iter = s_typeMap.find(typeName);
            if (iter == s_typeMap.end())
            {
                con_err("unsupported user data type "" << typeName << """);
                continue;
            }

            switch (iter->second)
            {
            case iAnyType::Bool:
                userData.setParameter(key, valueJson.get<bool>());
                break;
            case iAnyType::uint8:
                userData.setParameter(key, valueJson.get<uint8>());
                break;
            case iAnyType::int8:
                userData.setParameter(key, valueJson.get<int8>());
                break;
            case iAnyType::uint16:
                userData.setParameter(key, valueJson.get<uint16>());
                break;
            case iAnyType::int16:
                userData.setParameter(key, valueJson.get<int16>());
                break;
            case iAnyType::uint32:
                userData.setParameter(key, valueJson.get<uint32>());
                break;
            case iAnyType::int32:
                userData.setParameter(key, valueJson.get<int32>());
                break;
            case iAnyType::uint64:
                userData.setParameter(key, valueJson.get<uint64>());
                break;
            case iAnyType::int64:
                userData.setParameter(key, valueJson.get<int64>());
                break;
            case iAnyType::float32:
                userData.setParameter(key, valueJson.get<float32>());
                break;
            case iAnyType::float64:
                userData.setParameter(key, valueJson.get<float64>());
                break;
            case iAnyType::std_string:
                userData.setParameter(key, valueJson.get<std::string>());
                break;
            case iAnyType::iaString:
                userData.setParameter(key, valueJson.get<iaString>());
                break;
            case iAnyType::iaVector2f:
                userData.setParameter(key, valueJson.get<iaVector2f>());
                break;
            case iAnyType::iaVector2d:
                userData.setParameter(key, valueJson.get<iaVector2d>());
                break;
            case iAnyType::iaVector3f:
                userData.setParameter(key, valueJson.get<iaVector3f>());
                break;
            case iAnyType::iaVector3d:
                userData.setParameter(key, valueJson.get<iaVector3d>());
                break;
            case iAnyType::iaVector4f:
                userData.setParameter(key, valueJson.get<iaVector4f>());
                break;
            case iAnyType::iaVector4d:
                userData.setParameter(key, valueJson.get<iaVector4d>());
                break;
            default:
                con_err("unsupported user data type "" << typeName << """);
                break;
            }
        }
    }

    static void readCamera(iEntityPtr entity, const json &componentJson)
    {
        iCameraComponent *component = new iCameraComponent();
        entity->addComponent(component);

        component->setClearColor(componentJson["clearColor"].get<iaColor4f>());
        component->setClearColorActive(componentJson["clearColorActive"].get<bool>());
        component->setClearDepth(componentJson["clearDepth"].get<float32>());
        component->setClearDepthActive(componentJson["clearDepthActive"].get<bool>());
        component->setViewportRelative(componentJson["viewport"].get<iaRectangled>());
        component->setClipPlanes(componentJson["clipNear"].get<float32>(), componentJson["clipFar"].get<float32>());
        const bool perspective = componentJson["perspective"].get<bool>();
        if (perspective)
        {
            component->setPerspective(componentJson["fov"].get<float32>());
        }
        else
        {
            component->setOrthogonal(
                componentJson["orthoLeft"].get<float32>(),
                componentJson["orthoRight"].get<float32>(),
                componentJson["orthoBottom"].get<float32>(),
                componentJson["orthoTop"].get<float32>());
        }

        if (componentJson.contains("offsetPosition") &&
            componentJson.contains("offsetOrientation") &&
            componentJson.contains("offsetScale"))
        {
            iaTransformd offset;

            offset._position = componentJson["offsetPosition"].get<iaVector3d>();
            offset._orientation = iaQuaterniond::fromEuler(componentJson["offsetOrientation"].get<iaVector3d>());
            offset._scale = componentJson["offsetScale"].get<iaVector3d>();

            component->setOffset(offset);
        }
    }

    static void writeCamera(json &componentJson, iCameraComponent *component)
    {
        componentJson["clearColor"] = component->getClearColor();
        componentJson["clearColorActive"] = component->isClearColorActive();
        componentJson["clearDepth"] = component->getClearDepth();
        componentJson["clearDepthActive"] = component->isClearDepthActive();
        componentJson["viewport"] = component->getViewport();
        componentJson["perspective"] = component->getProjectionType() == iProjectionType::Perspective;
        componentJson["fov"] = component->getFieldOfView();
        componentJson["clipNear"] = component->getNearPlane();
        componentJson["clipFar"] = component->getFarPlane();
        componentJson["orthoLeft"] = component->getLeftOrtho();
        componentJson["orthoRight"] = component->getRightOrtho();
        componentJson["orthoTop"] = component->getTopOrtho();
        componentJson["orthoBottom"] = component->getBottomOrtho();
        if (component->getOffset().hasTranslation() ||
            component->getOffset().hasRotation() ||
            component->getOffset().hasScale())
        {
            componentJson["offsetPosition"] = component->getOffset()._position;
            componentJson["offsetOrientation"] = component->getOffset()._orientation.toEuler();
            componentJson["offsetScale"] = component->getOffset()._scale;
        }
    }

    static void readSphere(iEntityPtr entity, const json &componentJson)
    {
        iSphereComponent *component = new iSphereComponent();
        entity->addComponent(component);

        component->setRadius(componentJson["radius"].get<float64>());
        component->setOffset(componentJson["offset"].get<iaVector3d>());
    }

    static void writeSphere(json &componentJson, iSphereComponent *component)
    {
        componentJson["radius"] = component->getRadius();
        componentJson["offset"] = component->getOffset();
    }

    static void readOctree(iEntityPtr entity, const json &componentJson)
    {
        entity->addComponent(new iOctreeComponent());
    }

    static void readMeshRender(iEntityPtr entity, const json &componentJson)
    {
        entity->addComponent(new iMeshRenderComponent());
    }

    static void readMeshReference(iEntityPtr entity, const json &componentJson)
    {
        iMeshReferenceComponent *component = new iMeshReferenceComponent();
        entity->addComponent(component);

        component->setModel(iResourceManager::getInstance().requestResource<iModel>(componentJson["model"].get<iaUUID>()));

        std::vector<iaString> paths;
        if (componentJson.contains("meshPaths"))
        {
            json meshPaths = componentJson["meshPaths"];
            for (const auto &meshPath : meshPaths)
            {
                paths.emplace_back(meshPath.get<iaString>());
            }
        }

        component->setMeshPaths(paths);
    }

    static void writeMeshReference(json &componentJson, iMeshReferenceComponentPtr component)
    {
        componentJson["model"] = component->getModel()->getID();

        json pathsJson = json::array();
        for (const auto &path : component->getMeshPaths())
        {
            pathsJson.push_back(path);
        }

        if (!pathsJson.empty())
        {
            componentJson["meshPaths"] = pathsJson;
        }
    }

    static void readLight(iEntityPtr entity, const json &componentJson)
    {
        iLightComponentPtr component = new iLightComponent();
        entity->addComponent(component);

        component->setAmbient(componentJson["ambient"].get<iaColor3f>());
        component->setDiffuse(componentJson["diffuse"].get<iaColor3f>());
        component->setSpecular(componentJson["specular"].get<iaColor3f>());
        component->setType(static_cast<iLightType>(componentJson["type"].get<int>()));
    }

    static void writeLight(json &componentJson, iLightComponentPtr component)
    {
        componentJson["ambient"] = component->getAmbient();
        componentJson["diffuse"] = component->getDiffuse();
        componentJson["specular"] = component->getSpecular();
        componentJson["type"] = (int)component->getType();
    }

    static void readSpriteRender(iEntityPtr entity, const json &componentJson)
    {
        iSpriteRenderComponentPtr component = new iSpriteRenderComponent();
        entity->addComponent(component);

        if (componentJson.contains("sprite"))
        {
            component->setSprite(iResourceManager::getInstance().requestResource<iSprite>(componentJson["sprite"].get<iaUUID>()));
        }
        component->setSize(componentJson["size"].get<iaVector2d>());
        component->setColor(componentJson["color"].get<iaColor4f>());
        component->setZIndex(componentJson["zIndex"].get<int>());
        component->setRenderMode(static_cast<iSpriteRenderComponent::iRenderMode>(componentJson["mode"].get<int>()));
        component->setFrameIndex(componentJson["frame"].get<int>());
    }

    static void writeSpriteRender(json &componentJson, iSpriteRenderComponentPtr component)
    {
        if (component->getSprite() != nullptr)
        {
            componentJson["sprite"] = component->getSprite()->getID();
        }
        componentJson["size"] = component->getSize();
        componentJson["color"] = component->getColor();
        componentJson["zIndex"] = (int)component->getZIndex();
        componentJson["mode"] = (int)component->getRenderMode();
        componentJson["frame"] = (int)component->getFrameIndex();
    }

    static void readScript(iEntityPtr entity, const json &componentJson)
    {
        iScriptComponentPtr component = new iScriptComponent();
        entity->addComponent(component);

        if (!componentJson.contains("scripts"))
        {
            return;
        }

        const auto scriptsJson = componentJson["scripts"];

        for (const auto &scriptJson : scriptsJson)
        {
            iScriptPtr script = iResourceManager::getInstance().loadResource<iScript>(scriptJson.get<iaUUID>());
            if (script != nullptr)
            {
                component->addScript(script);
            }
        }
    }

    static void writeScript(json &componentJson, iScriptComponentPtr component)
    {
        const auto &scripts = component->getScripts();
        json scriptsJson = json::array();

        for (const auto &script : scripts)
        {
            scriptsJson.push_back(script._script->getID());
        }

        if (!scriptsJson.empty())
        {
            componentJson["scripts"] = scriptsJson;
        }
    }

    static void readVelocity(iEntityPtr entity, const json &componentJson)
    {
        iVelocityComponentPtr component = new iVelocityComponent();
        entity->addComponent(component);

        component->setVelocity(componentJson["velocity"].get<iaVector3d>());
        component->setAngularVelocity(componentJson["angularVelocity"].get<iaVector3d>());
    }

    static void writeVelocity(json &componentJson, iVelocityComponentPtr component)
    {
        componentJson["velocity"] = component->getVelocity();
        componentJson["angularVelocity"] = component->getAngularVelocity();
    }

    static void readVoxelTerrain(iEntityPtr entity, const json &componentJson)
    {
        iVoxelTerrainComponentPtr component = new iVoxelTerrainComponent();

        if (componentJson.contains("lodCount"))
        {
            component->setLODCount(componentJson["lodCount"].get<uint32>());
        }

        if (componentJson.contains("lodRingRadius"))
        {
            component->setLODRingRadius(componentJson["lodRingRadius"].get<uint32>());
        }

        if (componentJson.contains("maxDiscoveryBoundaries") &&
            componentJson["maxDiscoveryBoundaries"].is_array() &&
            componentJson["maxDiscoveryBoundaries"].size() == 3)
        {
            const auto &b = componentJson["maxDiscoveryBoundaries"];
            component->setMaxDiscoveryBoundaries(iaVector3I(b[0].get<int64>(), b[1].get<int64>(), b[2].get<int64>()));
        }

        if (componentJson.contains("isoLevel"))
        {
            component->setIsoLevel(componentJson["isoLevel"].get<float64>());
        }

        if (componentJson.contains("voxelSizeExponent"))
        {
            component->setVoxelSizeExponent(componentJson["voxelSizeExponent"].get<int32>());
        }

        if (componentJson.contains("physicsMaterialID"))
        {
            component->setPhysicsMaterialID(componentJson["physicsMaterialID"].get<uint64>());
        }

        if (componentJson.contains("observer"))
        {
            component->setObserver(componentJson["observer"].get<iaUUID>());
        }

        if (componentJson.contains("material") && iResourceManager::isInstantiated())
        {
            component->setMaterial(iResourceManager::getInstance().requestResource<iMaterial>(componentJson["material"].get<iaUUID>()));
        }

        entity->addComponent(component);
    }

    static void writeVoxelTerrain(json &componentJson, iVoxelTerrainComponentPtr component)
    {
        componentJson["lodCount"] = component->getLODCount();
        componentJson["lodRingRadius"] = component->getLODRingRadius();

        const auto &b = component->getMaxDiscoveryBoundaries();
        componentJson["maxDiscoveryBoundaries"] = json::array({b._x, b._y, b._z});

        componentJson["isoLevel"] = component->getIsoLevel();
        componentJson["voxelSizeExponent"] = component->getVoxelSizeExponent();
        componentJson["physicsMaterialID"] = component->getPhysicsMaterialID();

        if (component->getObserver().isValid())
        {
            componentJson["observer"] = component->getObserver();
        }

        if (component->getMaterial() != nullptr && component->getMaterial()->getID().isValid())
        {
            const iMaterialPtr material = component->getMaterial();
            const bool persistent = !iResourceManager::getInstance().getFilename(material->getID()).isEmpty() ||
                                    !iResourceManager::getInstance().getAlias(material->getID()).isEmpty() ||
                                    !material->getSource().isEmpty();
            if (persistent)
            {
                componentJson["material"] = material->getID();
            }
        }
    }

    void iPrefabIO::connectEntity(iEntityScenePtr scene, const json &entityJson)
    {
        if (!entityJson.contains("parent"))
        {
            return;
        }

        const iEntityID entityID = entityJson["id"].get<iaUUID>();
        iEntityPtr entity = scene->getEntity(entityID);

        auto parentID = entityJson["parent"].get<iaUUID>();
        entity->setParent(parentID);
    }

    void iPrefabIO::readEntity(iEntityScenePtr scene, const json &entityJson)
    {        
        using ReadComponentFunc = std::function<void(iEntityPtr, const json &)>;
        const std::unordered_map<iaString, ReadComponentFunc> func = {
            {"transform", readTransform},
            {"camera", readCamera},
            {"sphere", readSphere},
            {"octree", readOctree},
            {"meshRender", readMeshRender},
            {"light", readLight},
            {"spriteRender", readSpriteRender},
            {"script", readScript},
            {"velocity", readVelocity},
            {"userData", readUserData},
            {"meshReference", readMeshReference},
            {"voxelTerrain", readVoxelTerrain}};

        const iaString entityName = entityJson["name"].get<iaString>();
        const iEntityID entityID = entityJson["id"].get<iaUUID>();
        const bool active = entityJson["active"].get<bool>();

        iEntityPtr entity = scene->createEntity(entityName, entityID);
        entity->setActive(active);

        if (!entityJson.contains("components"))
        {
            return;
        }

        json componentsJson = entityJson["components"];
        for (const auto &componentJson : componentsJson)
        {
            const iaString type = componentJson["componentType"].get<iaString>();
            auto iter = func.find(type);
            if (iter == func.end())
            {
                con_err("unsupported component type \"" << type << "\"");
                continue;
            }

            iter->second(entity, componentJson);
        }
    }

    bool iPrefabIO::read(const iaString &filename, const iPrefabPtr &prefab)
    {
        json data = iJsonUtil::parse(filename);

        if (!data.contains("entityScene"))
        {
            con_err("unexpected data format");
            return false;
        }

        json entityScene = data["entityScene"];
        const iaString sceneName = entityScene["name"].get<iaString>();
        const iEntitySceneID sceneID = entityScene["id"].get<iaUUID>();
        auto scene = iEntitySystemModule::getInstance().getScene(sceneID);
        if (scene == nullptr)
        {
            scene = iEntitySystemModule::getInstance().createScene(sceneName, sceneID, true);
        }

        prefab->_sceneID = scene->getID();

        json entitiesJson = entityScene["entities"];
        for (const auto &entityJson : entitiesJson)
        {
            readEntity(scene, entityJson);
        }

        for (const auto &entityJson : entitiesJson)
        {
            connectEntity(scene, entityJson);
        }

        return true;
    }

    void iPrefabIO::writeEntity(json &entityJson, iEntityPtr entity)
    {
        entityJson["name"] = entity->getName();
        entityJson["id"] = entity->getID();
        entityJson["active"] = entity->isLocallyActive();
        if (entity->hasParent())
        {
            entityJson["parent"] = entity->getParent()->getID();
        }

        json componentsJson = json::array();
        auto componentTypes = entity->getComponentTypes();
        std::sort(componentTypes.begin(), componentTypes.end(), [](const std::type_index &a, const std::type_index &b)
                  { return a.name() < b.name(); });

        for (const auto &typeIndex : componentTypes)
        {
            const auto component = entity->getComponent(typeIndex);

            iTransformComponentPtr transform = dynamic_cast<iTransformComponentPtr>(component);
            if (transform != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "transform";
                writeTransform(componentJson, transform);
                componentsJson.push_back(componentJson);
                continue;
            }

            iUserDataComponentPtr userData = dynamic_cast<iUserDataComponentPtr>(component);
            if (userData != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "userData";
                writeUserData(componentJson, userData);
                componentsJson.push_back(componentJson);
                continue;
            }

            iCameraComponent *camera = dynamic_cast<iCameraComponent *>(component);
            if (camera != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "camera";
                writeCamera(componentJson, camera);
                componentsJson.push_back(componentJson);
                continue;
            }

            iSphereComponent *sphereCollision = dynamic_cast<iSphereComponent *>(component);
            if (sphereCollision != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "sphere";
                writeSphere(componentJson, sphereCollision);
                componentsJson.push_back(componentJson);
                continue;
            }

            iOctreeComponent *octree = dynamic_cast<iOctreeComponent *>(component);
            if (octree != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "octree";
                // nothing else to write here
                componentsJson.push_back(componentJson);
                continue;
            }

            iMeshRenderComponent *meshRender = dynamic_cast<iMeshRenderComponent *>(component);
            if (meshRender != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "meshRender";
                // nothing else to write here
                componentsJson.push_back(componentJson);
                continue;
            }

            iMeshReferenceComponent *meshReference = dynamic_cast<iMeshReferenceComponent *>(component);
            if (meshReference != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "meshReference";
                writeMeshReference(componentJson, meshReference);
                componentsJson.push_back(componentJson);
                continue;
            }

            iLightComponent *light = dynamic_cast<iLightComponent *>(component);
            if (light != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "light";
                writeLight(componentJson, light);
                componentsJson.push_back(componentJson);
                continue;
            }

            iSpriteRenderComponentPtr spriteRender = dynamic_cast<iSpriteRenderComponentPtr>(component);
            if (spriteRender != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "spriteRender";
                writeSpriteRender(componentJson, spriteRender);
                componentsJson.push_back(componentJson);
                continue;
            }

            iScriptComponentPtr script = dynamic_cast<iScriptComponentPtr>(component);
            if (script != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "script";
                writeScript(componentJson, script);
                componentsJson.push_back(componentJson);
                continue;
            }

            iVelocityComponentPtr velocity = dynamic_cast<iVelocityComponentPtr>(component);
            if (velocity != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "velocity";
                writeVelocity(componentJson, velocity);
                componentsJson.push_back(componentJson);
                continue;
            }

            iVoxelTerrainComponentPtr voxelTerrain = dynamic_cast<iVoxelTerrainComponentPtr>(component);
            if (voxelTerrain != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "voxelTerrain";
                writeVoxelTerrain(componentJson, voxelTerrain);
                componentsJson.push_back(componentJson);
                continue;
            }

            con_err("unknown component type for id: " << component->getID());
        }

        if (!componentsJson.empty())
        {
            entityJson["components"] = componentsJson;
        }
    }

    bool iPrefabIO::write(const iaString &filename, const iPrefabPtr &prefab)
    {
        try // for catching json exceptions
        {
            char temp[2048];
            filename.getData(temp, 2048);

            std::ofstream stream;
            stream.open(temp);

            auto scene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());

            json entitiesJson = json::array();
            for (const auto entity : scene->getEntities())
            {
                if (entity->hasParent())
                {
                    auto parentTerrain = entity->getParent()->getComponent<iVoxelTerrainComponent>();
                    if (parentTerrain != nullptr && parentTerrain->isBlockEntity(entity->getID()))
                    {
                        continue;
                    }
                }

                json entityJson;
                writeEntity(entityJson, entity);
                entitiesJson.push_back(entityJson);
            }

            json sceneJson = {
                {"name", scene->getName()},
                {"id", scene->getID()},
                {"entities", entitiesJson}};

            json dataJson;
            dataJson["entityScene"] = sceneJson;

            stream << dataJson.dump(4);
        }
        catch (const std::exception &e)
        {
            con_err("Caught an exception: " << e.what());
        }
        catch (...)
        {
            con_err("Caught an unknown exception.");
        }

        return true;
    }

} // namespace igor
