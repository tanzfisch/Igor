#include <vector>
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
#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/components/iLODSwitchComponent.h>
#include <igor/entities/components/iLODTriggerComponent.h>
#include <igor/entities/components/iAudioSourceComponent.h>
#include <igor/entities/components/iAudioListenerComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iCharacterControllerComponent.h>
#include <igor/entities/components/iWaterComponent.h>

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
        iMeshRenderComponent *component = new iMeshRenderComponent();
        if (componentJson.contains("material"))
        {
            const iResourceID materialID = componentJson["material"].get<iResourceID>();
            if (materialID.isValid())
            {
                component->setMaterial(iResourceManager::getInstance().requestResource<iMaterial>(materialID));
            }
        }
        entity->addComponent(component);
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

        if (componentJson.contains("minDiscoveryBoundaries") &&
            componentJson["minDiscoveryBoundaries"].is_array() &&
            componentJson["minDiscoveryBoundaries"].size() == 3)
        {
            const auto &b = componentJson["minDiscoveryBoundaries"];
            component->setMinDiscoveryBoundaries(iaVector3I(b[0].get<int64>(), b[1].get<int64>(), b[2].get<int64>()));
        }

        if (componentJson.contains("discoveryDistance") &&
            componentJson["discoveryDistance"].is_array() &&
            componentJson["discoveryDistance"].size() == 3)
        {
            const auto &d = componentJson["discoveryDistance"];
            component->setDiscoveryDistance(iaVector3I(d[0].get<int64>(), d[1].get<int64>(), d[2].get<int64>()));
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

        if (componentJson.contains("collisionEnabled"))
        {
            component->setCollisionEnabled(componentJson["collisionEnabled"].get<bool>());
        }

        if (componentJson.contains("collisionRadius"))
        {
            component->setCollisionRadius(componentJson["collisionRadius"].get<uint32>());
        }

        if (componentJson.contains("collisionAnchors") && componentJson["collisionAnchors"].is_array())
        {
            for (const auto &anchor : componentJson["collisionAnchors"])
            {
                component->addCollisionAnchor(anchor.get<iaUUID>());
            }
        }

        if (componentJson.contains("observer"))
        {
            component->setObserver(componentJson["observer"].get<iaUUID>());
        }

        if (componentJson.contains("material") && iResourceManager::isInstantiated())
        {
            component->setMaterial(iResourceManager::getInstance().requestResource<iMaterial>(componentJson["material"].get<iaUUID>()));
        }

        if (componentJson.contains("texturingMode") && componentJson["texturingMode"].is_string())
        {
            const std::string mode = componentJson["texturingMode"].get<std::string>();
            if (mode == "triplanar")
            {
                component->setTexturingMode(iVoxelTerrainTexturingMode::Triplanar);
            }
        }

        if (componentJson.contains("layerTextures") && componentJson["layerTextures"].is_array())
        {
            const auto &layers = componentJson["layerTextures"];
            const uint32 count = std::min<uint32>(static_cast<uint32>(layers.size()), iVoxelTerrainComponent::LAYER_TEXTURE_COUNT);
            for (uint32 i = 0; i < count; ++i)
            {
                if (layers[i].is_string())
                {
                    const std::string uuidStr = layers[i].get<std::string>();
                    if (!uuidStr.empty())
                    {
                        component->setLayerTexture(i, iaUUID(iaString(uuidStr.c_str())));
                    }
                }
            }
        }

        if (componentJson.contains("generator") && componentJson["generator"].is_object() && component->getTerrainGenerator() != nullptr)
        {
            const auto &genJson = componentJson["generator"];
            const iVoxelTerrainGeneratorPtr generator = component->getTerrainGenerator();
            iVoxelTerrainGeneratorSettings gs = generator->getSettings();

            if (genJson.contains("seed"))
            {
                gs._seed = genJson["seed"].get<uint32>();
            }
            if (genJson.contains("noiseMode") && genJson["noiseMode"].is_string())
            {
                const std::string mode = genJson["noiseMode"].get<std::string>();
                gs._noiseMode = (mode == "multifractal") ? iVoxelTerrainNoiseMode::Multifractal : iVoxelTerrainNoiseMode::SimplePerlin;
            }
            if (genJson.contains("seaLevel"))
            {
                gs._seaLevel = genJson["seaLevel"].get<float64>();
            }
            if (genJson.contains("octaves"))
            {
                gs._octaves = genJson["octaves"].get<int64>();
            }
            if (genJson.contains("frequency"))
            {
                gs._frequency = genJson["frequency"].get<float64>();
            }
            if (genJson.contains("persistence"))
            {
                gs._persistence = genJson["persistence"].get<float64>();
            }
            if (genJson.contains("lacunarity"))
            {
                gs._lacunarity = genJson["lacunarity"].get<float64>();
            }

            const float64 minHeight = genJson.contains("minHeight") ? genJson["minHeight"].get<float64>() : gs._baseElevation;
            const float64 maxHeight = genJson.contains("maxHeight") ? genJson["maxHeight"].get<float64>() : (gs._baseElevation + gs._reliefAmplitude);
            if (genJson.contains("minHeight") || genJson.contains("maxHeight"))
            {
                gs._baseElevation = minHeight;
                gs._reliefAmplitude = std::max(0.01, maxHeight - minHeight);
            }
            if (genJson.contains("baseElevation"))
            {
                gs._baseElevation = genJson["baseElevation"].get<float64>();
            }
            if (genJson.contains("reliefAmplitude"))
            {
                gs._reliefAmplitude = genJson["reliefAmplitude"].get<float64>();
            }

            if (genJson.contains("domainWarp")) gs._domainWarp = genJson["domainWarp"].get<float64>();
            if (genJson.contains("ridgeWeight")) gs._ridgeWeight = genJson["ridgeWeight"].get<float64>();
            if (genJson.contains("ridgeSharpness")) gs._ridgeSharpness = genJson["ridgeSharpness"].get<float64>();
            if (genJson.contains("slopeWarp")) gs._slopeWarp = genJson["slopeWarp"].get<float64>();
            if (genJson.contains("heightExponent")) gs._heightExponent = genJson["heightExponent"].get<float64>();
            if (genJson.contains("derivativeDamping")) gs._derivativeDamping = genJson["derivativeDamping"].get<float64>();
            if (genJson.contains("gullyStrength")) gs._gullyStrength = genJson["gullyStrength"].get<float64>();
            if (genJson.contains("gullyScale")) gs._gullyScale = genJson["gullyScale"].get<float64>();
            if (genJson.contains("gullyDetail")) gs._gullyDetail = genJson["gullyDetail"].get<float64>();
            if (genJson.contains("terraceStrength")) gs._terraceStrength = genJson["terraceStrength"].get<float64>();
            if (genJson.contains("terraceStepHeight")) gs._terraceStepHeight = genJson["terraceStepHeight"].get<float64>();
            if (genJson.contains("maskStrength")) gs._maskStrength = genJson["maskStrength"].get<float64>();
            if (genJson.contains("maskScale")) gs._maskScale = genJson["maskScale"].get<float64>();
            if (genJson.contains("maskCoverage")) gs._maskCoverage = genJson["maskCoverage"].get<float64>();
            if (genJson.contains("basinDepth")) gs._basinDepth = genJson["basinDepth"].get<float64>();
            if (genJson.contains("shelfDepth")) gs._shelfDepth = genJson["shelfDepth"].get<float64>();
            if (genJson.contains("shelfWidth")) gs._shelfWidth = genJson["shelfWidth"].get<float64>();
            if (genJson.contains("shoreApronWidth")) gs._shoreApronWidth = genJson["shoreApronWidth"].get<float64>();

            if (genJson.contains("cellProfile") && genJson["cellProfile"].is_string())
            {
                const std::string prof = genJson["cellProfile"].get<std::string>();
                if (prof == "steepColumns") gs._cellProfile = iVoxelTerrainCellProfile::SteepColumns;
                else if (prof == "radialCones") gs._cellProfile = iVoxelTerrainCellProfile::RadialCones;
                else if (prof == "ringRim") gs._cellProfile = iVoxelTerrainCellProfile::RingRim;
                else gs._cellProfile = iVoxelTerrainCellProfile::None;
            }
            if (genJson.contains("cellWeight")) gs._cellWeight = genJson["cellWeight"].get<float64>();
            if (genJson.contains("cellSize")) gs._cellSize = genJson["cellSize"].get<float64>();
            if (genJson.contains("cellHeight")) gs._cellHeight = genJson["cellHeight"].get<float64>();
            if (genJson.contains("cellCoverage")) gs._cellCoverage = genJson["cellCoverage"].get<float64>();
            if (genJson.contains("cellWallSteepness")) gs._cellWallSteepness = genJson["cellWallSteepness"].get<float64>();
            if (genJson.contains("cellRadialCarve")) gs._cellRadialCarve = genJson["cellRadialCarve"].get<float64>();
            if (genJson.contains("cellRimWidth")) gs._cellRimWidth = genJson["cellRimWidth"].get<float64>();
            if (genJson.contains("cellBasinDepth")) gs._cellBasinDepth = genJson["cellBasinDepth"].get<float64>();

            if (genJson.contains("channelWeight")) gs._channelWeight = genJson["channelWeight"].get<float64>();
            if (genJson.contains("channelScale")) gs._channelScale = genJson["channelScale"].get<float64>();
            if (genJson.contains("channelDepth")) gs._channelDepth = genJson["channelDepth"].get<float64>();
            if (genJson.contains("channelBankHeight")) gs._channelBankHeight = genJson["channelBankHeight"].get<float64>();

            if (genJson.contains("overhangStrength")) gs._overhangStrength = genJson["overhangStrength"].get<float64>();
            if (genJson.contains("overhangScale")) gs._overhangScale = genJson["overhangScale"].get<float64>();
            if (genJson.contains("notchDepth")) gs._notchDepth = genJson["notchDepth"].get<float64>();
            if (genJson.contains("notchHeight")) gs._notchHeight = genJson["notchHeight"].get<float64>();
            if (genJson.contains("caveStrength")) gs._caveStrength = genJson["caveStrength"].get<float64>();
            if (genJson.contains("caveScale")) gs._caveScale = genJson["caveScale"].get<float64>();
            if (genJson.contains("sculptOnlyCells")) gs._sculptOnlyCells = genJson["sculptOnlyCells"].get<bool>();

            if (genJson.contains("warpScale")) gs._warpScale = genJson["warpScale"].get<float64>();
            if (genJson.contains("detailFalloff")) gs._detailFalloff = genJson["detailFalloff"].get<float64>();
            if (genJson.contains("detailMaxAmplitude")) gs._detailMaxAmplitude = genJson["detailMaxAmplitude"].get<float64>();
            if (genJson.contains("ridgeFeedbackLimit")) gs._ridgeFeedbackLimit = genJson["ridgeFeedbackLimit"].get<float64>();
            if (genJson.contains("warpOctaves")) gs._warpOctaves = genJson["warpOctaves"].get<int64>();
            if (genJson.contains("warpPersistence")) gs._warpPersistence = genJson["warpPersistence"].get<float64>();
            if (genJson.contains("warpType") && genJson["warpType"].is_string())
            {
                const std::string warpType = genJson["warpType"].get<std::string>();
                if (warpType == "ridged") gs._warpType = iVoxelTerrainWarpType::Ridged;
                else if (warpType == "turbulent") gs._warpType = iVoxelTerrainWarpType::Turbulent;
                else gs._warpType = iVoxelTerrainWarpType::Gradient;
            }
            if (genJson.contains("warp2Amplitude")) gs._warp2Amplitude = genJson["warp2Amplitude"].get<float64>();
            if (genJson.contains("warp2Scale")) gs._warp2Scale = genJson["warp2Scale"].get<float64>();
            if (genJson.contains("verticalWarp")) gs._verticalWarp = genJson["verticalWarp"].get<float64>();
            if (genJson.contains("verticalWarpScale")) gs._verticalWarpScale = genJson["verticalWarpScale"].get<float64>();

            if (genJson.contains("caveStyle") && genJson["caveStyle"].is_string())
            {
                const std::string caveStyle = genJson["caveStyle"].get<std::string>();
                if (caveStyle == "none") gs._caveStyle = iVoxelTerrainCaveStyle::None;
                else if (caveStyle == "cheese") gs._caveStyle = iVoxelTerrainCaveStyle::Cheese;
                else if (caveStyle == "both") gs._caveStyle = iVoxelTerrainCaveStyle::Both;
                else gs._caveStyle = iVoxelTerrainCaveStyle::Spaghetti;
            }
            if (genJson.contains("caveOctaves")) gs._caveOctaves = genJson["caveOctaves"].get<int64>();
            if (genJson.contains("caveThreshold")) gs._caveThreshold = genJson["caveThreshold"].get<float64>();
            if (genJson.contains("caveWidth")) gs._caveWidth = genJson["caveWidth"].get<float64>();
            if (genJson.contains("caveVerticalStretch")) gs._caveVerticalStretch = genJson["caveVerticalStretch"].get<float64>();
            if (genJson.contains("caveMinDepth")) gs._caveMinDepth = genJson["caveMinDepth"].get<float64>();
            if (genJson.contains("caveMaxDepth")) gs._caveMaxDepth = genJson["caveMaxDepth"].get<float64>();
            if (genJson.contains("caveDepthFade")) gs._caveDepthFade = genJson["caveDepthFade"].get<float64>();
            if (genJson.contains("caveMinHeightOffset")) gs._caveMinHeightOffset = genJson["caveMinHeightOffset"].get<float64>();
            if (genJson.contains("caveMaxHeightOffset")) gs._caveMaxHeightOffset = genJson["caveMaxHeightOffset"].get<float64>();
            if (genJson.contains("caveEntranceStrength")) gs._caveEntranceStrength = genJson["caveEntranceStrength"].get<float64>();
            if (genJson.contains("caveSeedOffset")) gs._caveSeedOffset = genJson["caveSeedOffset"].get<uint32>();

            if (genJson.contains("shapeType"))
            {
                const std::string shapeType = genJson["shapeType"].get<std::string>();
                if (shapeType == "planet") gs._shapeType = iVoxelShapeType::Planet;
                else if (shapeType == "asteroid") gs._shapeType = iVoxelShapeType::Asteroid;
                else if (shapeType == "floatingIslands") gs._shapeType = iVoxelShapeType::FloatingIslands;
                else gs._shapeType = iVoxelShapeType::HeightField;
            }
            if (genJson.contains("shapeCenter") && genJson["shapeCenter"].is_array() && genJson["shapeCenter"].size() == 3)
            {
                gs._shapeCenter._x = genJson["shapeCenter"][0].get<float64>();
                gs._shapeCenter._y = genJson["shapeCenter"][1].get<float64>();
                gs._shapeCenter._z = genJson["shapeCenter"][2].get<float64>();
            }
            if (genJson.contains("shapeRadius")) gs._shapeRadius = genJson["shapeRadius"].get<float64>();
            if (genJson.contains("shapeRadii") && genJson["shapeRadii"].is_array() && genJson["shapeRadii"].size() == 3)
            {
                gs._shapeRadii._x = genJson["shapeRadii"][0].get<float64>();
                gs._shapeRadii._y = genJson["shapeRadii"][1].get<float64>();
                gs._shapeRadii._z = genJson["shapeRadii"][2].get<float64>();
            }
            if (genJson.contains("shapeDisplacement")) gs._shapeDisplacement = genJson["shapeDisplacement"].get<float64>();
            if (genJson.contains("craterStrength")) gs._craterStrength = genJson["craterStrength"].get<float64>();
            if (genJson.contains("islandRadius")) gs._islandRadius = genJson["islandRadius"].get<float64>();
            if (genJson.contains("islandThickness")) gs._islandThickness = genJson["islandThickness"].get<float64>();
            if (genJson.contains("islandCount")) gs._islandCount = genJson["islandCount"].get<int64>();
            if (genJson.contains("islandSpacing")) gs._islandSpacing = genJson["islandSpacing"].get<float64>();
            if (genJson.contains("islandBandCenter")) gs._islandBandCenter = genJson["islandBandCenter"].get<float64>();
            if (genJson.contains("islandBandHeight")) gs._islandBandHeight = genJson["islandBandHeight"].get<float64>();

            generator->setSettings(gs);
            component->reset();
        }

        entity->addComponent(component);
    }

    static void writeVoxelTerrain(json &componentJson, iVoxelTerrainComponentPtr component)
    {
        componentJson["lodCount"] = component->getLODCount();
        componentJson["lodRingRadius"] = component->getLODRingRadius();

        const auto &b = component->getMaxDiscoveryBoundaries();
        componentJson["maxDiscoveryBoundaries"] = json::array({b._x, b._y, b._z});

        const auto &mb = component->getMinDiscoveryBoundaries();
        componentJson["minDiscoveryBoundaries"] = json::array({mb._x, mb._y, mb._z});

        const auto &d = component->getDiscoveryDistance();
        componentJson["discoveryDistance"] = json::array({d._x, d._y, d._z});

        componentJson["isoLevel"] = component->getIsoLevel();
        componentJson["voxelSizeExponent"] = component->getVoxelSizeExponent();
        componentJson["physicsMaterialID"] = component->getPhysicsMaterialID();
        componentJson["collisionEnabled"] = component->isCollisionEnabled();
        componentJson["collisionRadius"] = component->getCollisionRadius();

        if (!component->getCollisionAnchors().empty())
        {
            json anchors = json::array();
            for (const auto &anchor : component->getCollisionAnchors())
            {
                anchors.push_back(anchor);
            }
            componentJson["collisionAnchors"] = anchors;
        }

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

        switch (component->getTexturingMode())
        {
        case iVoxelTerrainTexturingMode::Triplanar:
            componentJson["texturingMode"] = "triplanar";
            break;
        }

        bool hasLayerTextures = false;
        for (uint32 i = 0; i < iVoxelTerrainComponent::LAYER_TEXTURE_COUNT; ++i)
        {
            if (component->getLayerTexture(i).isValid())
            {
                hasLayerTextures = true;
                break;
            }
        }
        if (hasLayerTextures)
        {
            json layers = json::array();
            for (uint32 i = 0; i < iVoxelTerrainComponent::LAYER_TEXTURE_COUNT; ++i)
            {
                const iResourceID &texID = component->getLayerTexture(i);
                if (texID.isValid())
                {
                    layers.push_back(texID);
                }
                else
                {
                    layers.push_back("");
                }
            }
            componentJson["layerTextures"] = layers;
        }

        const iVoxelTerrainGeneratorPtr generator = component->getTerrainGenerator();
        if (generator != nullptr)
        {
            const iVoxelTerrainGeneratorSettings &gs = generator->getSettings();
            const char *noiseModeStr = gs._noiseMode == iVoxelTerrainNoiseMode::Multifractal ? "multifractal" : "simplePerlin";
            const char *cellProfileStr = "none";
            switch (gs._cellProfile)
            {
            case iVoxelTerrainCellProfile::SteepColumns:
                cellProfileStr = "steepColumns";
                break;
            case iVoxelTerrainCellProfile::RadialCones:
                cellProfileStr = "radialCones";
                break;
            case iVoxelTerrainCellProfile::RingRim:
                cellProfileStr = "ringRim";
                break;
            case iVoxelTerrainCellProfile::None:
            default:
                cellProfileStr = "none";
                break;
            }

            componentJson["generator"] = {
                {"seed", gs._seed},
                {"noiseMode", noiseModeStr},
                {"seaLevel", gs._seaLevel},
                {"octaves", gs._octaves},
                {"frequency", gs._frequency},
                {"persistence", gs._persistence},
                {"lacunarity", gs._lacunarity},
                {"minHeight", generator->getMinHeight()},
                {"maxHeight", generator->getMaxHeight()},
                {"domainWarp", gs._domainWarp},
                {"ridgeWeight", gs._ridgeWeight},
                {"ridgeSharpness", gs._ridgeSharpness},
                {"slopeWarp", gs._slopeWarp},
                {"heightExponent", gs._heightExponent},
                {"derivativeDamping", gs._derivativeDamping},
                {"gullyStrength", gs._gullyStrength},
                {"gullyScale", gs._gullyScale},
                {"gullyDetail", gs._gullyDetail},
                {"terraceStrength", gs._terraceStrength},
                {"terraceStepHeight", gs._terraceStepHeight},
                {"maskStrength", gs._maskStrength},
                {"maskScale", gs._maskScale},
                {"maskCoverage", gs._maskCoverage},
                {"basinDepth", gs._basinDepth},
                {"shelfDepth", gs._shelfDepth},
                {"shelfWidth", gs._shelfWidth},
                {"shoreApronWidth", gs._shoreApronWidth},
                {"cellProfile", cellProfileStr},
                {"cellWeight", gs._cellWeight},
                {"cellSize", gs._cellSize},
                {"cellHeight", gs._cellHeight},
                {"cellCoverage", gs._cellCoverage},
                {"cellWallSteepness", gs._cellWallSteepness},
                {"cellRadialCarve", gs._cellRadialCarve},
                {"cellRimWidth", gs._cellRimWidth},
                {"cellBasinDepth", gs._cellBasinDepth},
                {"channelWeight", gs._channelWeight},
                {"channelScale", gs._channelScale},
                {"channelDepth", gs._channelDepth},
                {"channelBankHeight", gs._channelBankHeight},
                {"overhangStrength", gs._overhangStrength},
                {"overhangScale", gs._overhangScale},
                {"notchDepth", gs._notchDepth},
                {"notchHeight", gs._notchHeight},
                {"caveStrength", gs._caveStrength},
                {"caveScale", gs._caveScale},
                {"sculptOnlyCells", gs._sculptOnlyCells},
                {"warpScale", gs._warpScale},
                {"detailFalloff", gs._detailFalloff},
                {"detailMaxAmplitude", gs._detailMaxAmplitude},
                {"ridgeFeedbackLimit", gs._ridgeFeedbackLimit},
                {"warpOctaves", gs._warpOctaves},
                {"warpPersistence", gs._warpPersistence},
                {"warpType", gs._warpType == iVoxelTerrainWarpType::Ridged ? "ridged" : (gs._warpType == iVoxelTerrainWarpType::Turbulent ? "turbulent" : "gradient")},
                {"warp2Amplitude", gs._warp2Amplitude},
                {"warp2Scale", gs._warp2Scale},
                {"verticalWarp", gs._verticalWarp},
                {"verticalWarpScale", gs._verticalWarpScale},
                {"caveStyle", gs._caveStyle == iVoxelTerrainCaveStyle::None ? "none" : (gs._caveStyle == iVoxelTerrainCaveStyle::Cheese ? "cheese" : (gs._caveStyle == iVoxelTerrainCaveStyle::Both ? "both" : "spaghetti"))},
                {"caveOctaves", gs._caveOctaves},
                {"caveThreshold", gs._caveThreshold},
                {"caveWidth", gs._caveWidth},
                {"caveVerticalStretch", gs._caveVerticalStretch},
                {"caveMinDepth", gs._caveMinDepth},
                {"caveMaxDepth", gs._caveMaxDepth},
                {"caveDepthFade", gs._caveDepthFade},
                {"caveMinHeightOffset", gs._caveMinHeightOffset},
                {"caveMaxHeightOffset", gs._caveMaxHeightOffset},
                {"caveEntranceStrength", gs._caveEntranceStrength},
                {"caveSeedOffset", gs._caveSeedOffset},
                {"shapeType", gs._shapeType == iVoxelShapeType::Planet ? "planet" : (gs._shapeType == iVoxelShapeType::Asteroid ? "asteroid" : (gs._shapeType == iVoxelShapeType::FloatingIslands ? "floatingIslands" : "heightField"))},
                {"shapeCenter", {gs._shapeCenter._x, gs._shapeCenter._y, gs._shapeCenter._z}},
                {"shapeRadius", gs._shapeRadius},
                {"shapeRadii", {gs._shapeRadii._x, gs._shapeRadii._y, gs._shapeRadii._z}},
                {"shapeDisplacement", gs._shapeDisplacement},
                {"craterStrength", gs._craterStrength},
                {"islandRadius", gs._islandRadius},
                {"islandThickness", gs._islandThickness},
                {"islandCount", gs._islandCount},
                {"islandSpacing", gs._islandSpacing},
                {"islandBandCenter", gs._islandBandCenter},
                {"islandBandHeight", gs._islandBandHeight}};
        }
    }

    static void readSkyBox(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iSkyBoxComponent();
        if (componentJson.contains("boxSize"))
        {
            component->setBoxSize(componentJson["boxSize"].get<float64>());
        }
        if (componentJson.contains("texture"))
        {
            const iResourceID texID = componentJson["texture"].get<iResourceID>();
            if (texID.isValid())
            {
                component->setTexture(iResourceManager::getInstance().loadResource<iTexture>(texID));
            }
        }
        entity->addComponent(component);
    }

    static void writeSkyBox(json &componentJson, iSkyBoxComponentPtr component)
    {
        componentJson["boxSize"] = component->getBoxSize();
        if (component->getTexture() != nullptr && component->getTexture()->getID().isValid())
        {
            componentJson["texture"] = component->getTexture()->getID();
        }
    }

    static void readLODSwitch(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iLODSwitchComponent();
        if (componentJson.contains("thresholds") && componentJson["thresholds"].is_array())
        {
            for (const auto &entry : componentJson["thresholds"])
            {
                const iEntityID childID = entry["entity"].get<iaUUID>();
                const float64 minDist = entry["min"].get<float64>();
                const float64 maxDist = entry["max"].get<float64>();
                component->setThresholds(childID, minDist, maxDist);
            }
        }
        if (componentJson.contains("triggers") && componentJson["triggers"].is_array())
        {
            for (const auto &trig : componentJson["triggers"])
            {
                component->addTrigger(trig.get<iaUUID>());
            }
        }
        entity->addComponent(component);
    }

    static void writeLODSwitch(json &componentJson, iLODSwitchComponentPtr component)
    {
        json thresholds = json::array();
        for (const auto &pair : component->getThresholds())
        {
            thresholds.push_back({{"entity", pair.first}, {"min", pair.second._min}, {"max", pair.second._max}});
        }
        componentJson["thresholds"] = thresholds;

        json triggers = json::array();
        for (const auto &trigID : component->getTriggers())
        {
            triggers.push_back(trigID);
        }
        componentJson["triggers"] = triggers;
    }

    static void readLODTrigger(iEntityPtr entity, const json &componentJson)
    {
        entity->addComponent(new iLODTriggerComponent());
    }

    static void readAudioSource(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iAudioSourceComponent();
        if (componentJson.contains("pitch"))
        {
            component->setPitch(componentJson["pitch"].get<float32>());
        }
        if (componentJson.contains("gain"))
        {
            component->setGain(componentJson["gain"].get<float32>());
        }
        if (componentJson.contains("loop"))
        {
            component->setLoop(componentJson["loop"].get<bool>());
        }
        if (componentJson.contains("sound"))
        {
            const iResourceID soundID = componentJson["sound"].get<iResourceID>();
            if (soundID.isValid())
            {
                component->setSound(iResourceManager::getInstance().loadResource<iSound>(soundID));
            }
        }
        entity->addComponent(component);
    }

    static void writeAudioSource(json &componentJson, iAudioSourceComponentPtr component)
    {
        componentJson["pitch"] = component->getPitch();
        componentJson["gain"] = component->getGain();
        componentJson["loop"] = component->isLooped();
        if (component->getSound() != nullptr && component->getSound()->getID().isValid())
        {
            componentJson["sound"] = component->getSound()->getID();
        }
    }

    static void readAudioListener(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iAudioListenerComponent();
        if (componentJson.contains("activeListener"))
        {
            component->setActiveListener(componentJson["activeListener"].get<bool>());
        }
        entity->addComponent(component);
    }

    static void writeAudioListener(json &componentJson, iAudioListenerComponentPtr component)
    {
        componentJson["activeListener"] = component->isActiveListener();
    }

    static void readParticleEmitter(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iParticleEmitterComponent();
        if (componentJson.contains("emitterType"))
        {
            component->setEmitterType(static_cast<iEmitterType>(componentJson["emitterType"].get<int32>()));
        }
        if (componentJson.contains("size"))
        {
            component->setSize(componentJson["size"].get<float32>());
        }
        entity->addComponent(component);
    }

    static void writeParticleEmitter(json &componentJson, iParticleEmitterComponentPtr component)
    {
        componentJson["emitterType"] = static_cast<int32>(component->getEmitterType());
        componentJson["size"] = component->getSize();
    }

    template <typename T>
    static void writeParticleGradient(json &componentJson, const char *name, const iaKeyFrameGraph<T> &gradient)
    {
        json values = json::array();
        for (const auto &value : gradient.getValues())
        {
            json entry;
            entry["time"] = value.first;
            entry["value"] = value.second;
            values.push_back(entry);
        }
        json gradientJson;
        gradientJson["interpolation"] = gradient.getInterpolationMode() == iInterpolationMode::None ? "none" : "linear";
        gradientJson["values"] = values;
        componentJson[name] = gradientJson;
    }

    template <typename T>
    static bool readParticleGradient(const json &componentJson, const char *name, iaKeyFrameGraph<T> &gradient)
    {
        if (!componentJson.contains(name))
        {
            return false;
        }
        const json &gradientJson = componentJson[name];
        iaKeyFrameGraph<T> result;
        if (gradientJson.contains("interpolation") && gradientJson["interpolation"].get<std::string>() == "none")
        {
            result.setInterpolationMode(iInterpolationMode::None);
        }
        if (gradientJson.contains("values"))
        {
            for (const auto &entry : gradientJson["values"])
            {
                result.setValue(entry["time"].get<float64>(), entry["value"].get<T>());
            }
        }
        gradient = result;
        return true;
    }

    static void readParticleSystem(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iParticleSystemComponent();
        if (componentJson.contains("emitter"))
        {
            component->setEmitter(componentJson["emitter"].get<iaUUID>());
        }
        if (componentJson.contains("maxParticleCount"))
        {
            component->setMaxParticleCount(componentJson["maxParticleCount"].get<uint16>());
        }
        if (componentJson.contains("loop"))
        {
            component->setLoop(componentJson["loop"].get<bool>());
        }
        if (componentJson.contains("material"))
        {
            const iResourceID matID = componentJson["material"].get<iResourceID>();
            if (matID.isValid())
            {
                component->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(matID));
            }
        }
        iParticleSystem &ps = component->getParticleSystem();
        if (componentJson.contains("periodTime"))
        {
            ps.setPeriodTime(componentJson["periodTime"].get<float32>());
        }
        if (componentJson.contains("airDrag"))
        {
            ps.setAirDrag(componentJson["airDrag"].get<float32>());
        }
        if (componentJson.contains("tileIncrement"))
        {
            ps.setTileIncrement(componentJson["tileIncrement"].get<float32>());
        }
        if (componentJson.contains("secondTextureRotation"))
        {
            ps.setSecondTextureRotation(componentJson["secondTextureRotation"].get<float32>());
        }
        if (componentJson.contains("thirdTextureRotation"))
        {
            ps.setThirdTextureRotation(componentJson["thirdTextureRotation"].get<float32>());
        }
        if (componentJson.contains("vortexToParticleRate"))
        {
            ps.setVortexToParticleRate(componentJson["vortexToParticleRate"].get<float32>());
        }
        if (componentJson.contains("vorticityConfinement"))
        {
            ps.setVorticityConfinement(componentJson["vorticityConfinement"].get<float32>());
        }
        if (componentJson.contains("velocityOriented"))
        {
            ps.setVelocityOriented(componentJson["velocityOriented"].get<bool>());
        }
        if (componentJson.contains("vortexCheckRange"))
        {
            ps.setVortexCheckRange(componentJson["vortexCheckRange"].get<uint8>());
        }
        if (componentJson.contains("textureColumns") || componentJson.contains("textureRows"))
        {
            const int32 columns = componentJson.contains("textureColumns") ? componentJson["textureColumns"].get<int32>() : ps.getTextureColumns();
            const int32 rows = componentJson.contains("textureRows") ? componentJson["textureRows"].get<int32>() : ps.getTextureRows();
            if (columns > 0 && columns <= 255 && rows > 0 && rows <= 255)
            {
                ps.setTextureTiling(static_cast<uint8>(columns), static_cast<uint8>(rows));
            }
        }
        if (componentJson.contains("vortexTorqueMin") || componentJson.contains("vortexTorqueMax"))
        {
            const float32 minimum = componentJson.contains("vortexTorqueMin") ? componentJson["vortexTorqueMin"].get<float32>() : ps.getVortexTorqueMin();
            const float32 maximum = componentJson.contains("vortexTorqueMax") ? componentJson["vortexTorqueMax"].get<float32>() : ps.getVortexTorqueMax();
            ps.setVortexTorque(minimum, maximum);
        }
        if (componentJson.contains("vortexRangeMin") || componentJson.contains("vortexRangeMax"))
        {
            const float32 minimum = componentJson.contains("vortexRangeMin") ? componentJson["vortexRangeMin"].get<float32>() : ps.getVortexRangeMin();
            const float32 maximum = componentJson.contains("vortexRangeMax") ? componentJson["vortexRangeMax"].get<float32>() : ps.getVortexRangeMax();
            ps.setVortexRange(minimum, maximum);
        }
        {
            iaKeyFrameGraphColor4f gradient;
            if (readParticleGradient(componentJson, "colorGradient", gradient))
            {
                ps.setColorGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphf gradient;
            if (readParticleGradient(componentJson, "emissionGradient", gradient))
            {
                ps.setEmissionGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphf gradient;
            if (readParticleGradient(componentJson, "sizeScaleGradient", gradient))
            {
                ps.setSizeScaleGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphVector2f gradient;
            if (readParticleGradient(componentJson, "startAgeGradient", gradient))
            {
                ps.setStartAgeGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphVector2f gradient;
            if (readParticleGradient(componentJson, "startSizeGradient", gradient))
            {
                ps.setStartSizeGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphVector2f gradient;
            if (readParticleGradient(componentJson, "startVelocityGradient", gradient))
            {
                ps.setStartVelocityGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphVector2f gradient;
            if (readParticleGradient(componentJson, "startLiftGradient", gradient))
            {
                ps.setStartLiftGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphVector2f gradient;
            if (readParticleGradient(componentJson, "startOrientationGradient", gradient))
            {
                ps.setStartOrientationGradient(gradient);
            }
        }
        {
            iaKeyFrameGraphVector2f gradient;
            if (readParticleGradient(componentJson, "startOrientationRateGradient", gradient))
            {
                ps.setStartOrientationRateGradient(gradient);
            }
        }
        entity->addComponent(component);
    }

    static void writeParticleSystem(json &componentJson, iParticleSystemComponentPtr component)
    {
        if (component->getEmitter().isValid())
        {
            componentJson["emitter"] = component->getEmitter();
        }
        componentJson["maxParticleCount"] = component->getMaxParticleCount();
        componentJson["loop"] = component->isLooped();
        if (component->getMaterial() != nullptr && component->getMaterial()->getID().isValid())
        {
            componentJson["material"] = component->getMaterial()->getID();
        }
        iParticleSystem &ps = component->getParticleSystem();
        componentJson["periodTime"] = ps.getPeriodTime();
        componentJson["airDrag"] = ps.getAirDrag();
        componentJson["velocityOriented"] = ps.getVelocityOriented();
        componentJson["textureColumns"] = ps.getTextureColumns();
        componentJson["textureRows"] = ps.getTextureRows();
        componentJson["tileIncrement"] = ps.getTileIncrement();
        componentJson["secondTextureRotation"] = ps.getSecondTextureRotation();
        componentJson["thirdTextureRotation"] = ps.getThirdTextureRotation();
        componentJson["vortexTorqueMin"] = ps.getVortexTorqueMin();
        componentJson["vortexTorqueMax"] = ps.getVortexTorqueMax();
        componentJson["vortexRangeMin"] = ps.getVortexRangeMin();
        componentJson["vortexRangeMax"] = ps.getVortexRangeMax();
        componentJson["vortexCheckRange"] = ps.getVortexCheckRange();
        componentJson["vortexToParticleRate"] = ps.getVortexToParticleRate();
        componentJson["vorticityConfinement"] = ps.getVorticityConfinement();
        writeParticleGradient(componentJson, "colorGradient", ps.getColorGradient());
        {
            iaKeyFrameGraphf gradient;
            ps.getEmissionGradient(gradient);
            writeParticleGradient(componentJson, "emissionGradient", gradient);
        }
        {
            iaKeyFrameGraphf gradient;
            ps.getSizeScaleGradient(gradient);
            writeParticleGradient(componentJson, "sizeScaleGradient", gradient);
        }
        {
            iaKeyFrameGraphVector2f gradient;
            ps.getStartAgeGradient(gradient);
            writeParticleGradient(componentJson, "startAgeGradient", gradient);
        }
        {
            iaKeyFrameGraphVector2f gradient;
            ps.getStartSizeGradient(gradient);
            writeParticleGradient(componentJson, "startSizeGradient", gradient);
        }
        {
            iaKeyFrameGraphVector2f gradient;
            ps.getStartVelocityGradient(gradient);
            writeParticleGradient(componentJson, "startVelocityGradient", gradient);
        }
        {
            iaKeyFrameGraphVector2f gradient;
            ps.getStartLiftGradient(gradient);
            writeParticleGradient(componentJson, "startLiftGradient", gradient);
        }
        {
            iaKeyFrameGraphVector2f gradient;
            ps.getStartOrientationGradient(gradient);
            writeParticleGradient(componentJson, "startOrientationGradient", gradient);
        }
        {
            iaKeyFrameGraphVector2f gradient;
            ps.getStartOrientationRateGradient(gradient);
            writeParticleGradient(componentJson, "startOrientationRateGradient", gradient);
        }
    }

    static void readPhysicsBody(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iPhysicsBodyComponent();
        if (componentJson.contains("mass"))
        {
            component->setMass(componentJson["mass"].get<float64>());
        }
        if (componentJson.contains("material"))
        {
            component->setMaterial(componentJson["material"].get<int64>());
        }
        if (componentJson.contains("linearDamping"))
        {
            component->setLinearDamping(componentJson["linearDamping"].get<float64>());
        }
        if (componentJson.contains("kinematic"))
        {
            component->setKinematic(componentJson["kinematic"].get<bool>());
        }
        if (componentJson.contains("angularDamping"))
        {
            component->setAngularDamping(componentJson["angularDamping"].get<iaVector3d>());
        }
        if (componentJson.contains("shapes") && componentJson["shapes"].is_array())
        {
            for (const auto &shapeJson : componentJson["shapes"])
            {
                const auto shapeType = static_cast<iPhysicsShapeType>(shapeJson["type"].get<int32>());
                const iaVector3d dims = shapeJson["dimensions"].get<iaVector3d>();
                switch (shapeType)
                {
                case iPhysicsShapeType::Box:
                    component->addBox(dims._x, dims._y, dims._z);
                    break;
                case iPhysicsShapeType::Sphere:
                    component->addSphere(dims._x);
                    break;
                case iPhysicsShapeType::Cone:
                    component->addCone(dims._x, dims._y);
                    break;
                case iPhysicsShapeType::Capsule:
                    component->addCapsule(dims._x, dims._y, dims._z);
                    break;
                case iPhysicsShapeType::Cylinder:
                    component->addCylinder(dims._x, dims._y, dims._z);
                    break;
                case iPhysicsShapeType::Mesh:
                    break;
                }
            }
        }
        entity->addComponent(component);
    }

    static void writePhysicsBody(json &componentJson, iPhysicsBodyComponentPtr component)
    {
        componentJson["mass"] = component->getMass();
        componentJson["material"] = component->getMaterial();
        componentJson["linearDamping"] = component->getLinearDamping();
        componentJson["kinematic"] = component->isKinematic();
        componentJson["angularDamping"] = component->getAngularDamping();

        json shapes = json::array();
        for (const auto &shape : component->getShapes())
        {
            if (shape._type == iPhysicsShapeType::Mesh)
            {
                continue;
            }
            shapes.push_back({{"type", static_cast<int32>(shape._type)}, {"dimensions", shape._dimensions}});
        }
        componentJson["shapes"] = shapes;
    }

    static void readCharacterController(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iCharacterControllerComponent();
        if (componentJson.contains("radius"))
        {
            component->setRadius(componentJson["radius"].get<float64>());
        }
        if (componentJson.contains("height"))
        {
            component->setHeight(componentJson["height"].get<float64>());
        }
        if (componentJson.contains("maxSlopeAngle"))
        {
            component->setMaxSlopeAngle(componentJson["maxSlopeAngle"].get<float64>());
        }
        if (componentJson.contains("stepHeight"))
        {
            component->setStepHeight(componentJson["stepHeight"].get<float64>());
        }
        if (componentJson.contains("skinWidth"))
        {
            component->setSkinWidth(componentJson["skinWidth"].get<float64>());
        }
        entity->addComponent(component);
    }

    static void writeCharacterController(json &componentJson, iCharacterControllerComponentPtr component)
    {
        componentJson["radius"] = component->getRadius();
        componentJson["height"] = component->getHeight();
        componentJson["maxSlopeAngle"] = component->getMaxSlopeAngle();
        componentJson["stepHeight"] = component->getStepHeight();
        componentJson["skinWidth"] = component->getSkinWidth();
    }

    static void readWater(iEntityPtr entity, const json &componentJson)
    {
        auto component = new iWaterComponent();
        if (componentJson.contains("windSpeed")) component->setWindSpeed(componentJson["windSpeed"].get<float64>());
        if (componentJson.contains("windDirection")) component->setWindDirection(componentJson["windDirection"].get<float64>());
        if (componentJson.contains("fetch")) component->setFetch(componentJson["fetch"].get<float64>());
        if (componentJson.contains("depth")) component->setDepth(componentJson["depth"].get<float64>());
        if (componentJson.contains("choppiness")) component->setChoppiness(componentJson["choppiness"].get<float64>());
        if (componentJson.contains("amplitudeScale")) component->setAmplitudeScale(componentJson["amplitudeScale"].get<float64>());
        if (componentJson.contains("patchSize")) component->setPatchSize(componentJson["patchSize"].get<float64>());
        if (componentJson.contains("resolution")) component->setResolution(componentJson["resolution"].get<uint32>());
        if (componentJson.contains("discRadius")) component->setDiscRadius(componentJson["discRadius"].get<float64>());
        if (componentJson.contains("radialRings")) component->setRadialRings(componentJson["radialRings"].get<uint32>());
        if (componentJson.contains("angularSegments")) component->setAngularSegments(componentJson["angularSegments"].get<uint32>());
        if (componentJson.contains("radialExponent")) component->setRadialExponent(componentJson["radialExponent"].get<float64>());
        if (componentJson.contains("deepColor")) component->setDeepColor(componentJson["deepColor"].get<iaColor3f>());
        if (componentJson.contains("shallowColor")) component->setShallowColor(componentJson["shallowColor"].get<iaColor3f>());
        if (componentJson.contains("foamColor")) component->setFoamColor(componentJson["foamColor"].get<iaColor3f>());
        if (componentJson.contains("colorAbsorptionDistance")) component->setColorAbsorptionDistance(componentJson["colorAbsorptionDistance"].get<float64>());
        if (componentJson.contains("opacityAbsorptionDistance")) component->setOpacityAbsorptionDistance(componentJson["opacityAbsorptionDistance"].get<float64>());
        if (componentJson.contains("shoreFoamWidth")) component->setShoreFoamWidth(componentJson["shoreFoamWidth"].get<float64>());
        if (componentJson.contains("refractionStrength")) component->setRefractionStrength(componentJson["refractionStrength"].get<float64>());
        if (componentJson.contains("depthVerticalBlend")) component->setDepthVerticalBlend(componentJson["depthVerticalBlend"].get<float64>());
        if (componentJson.contains("fresnelBias")) component->setFresnelBias(componentJson["fresnelBias"].get<float64>());
        if (componentJson.contains("fresnelPower")) component->setFresnelPower(componentJson["fresnelPower"].get<float64>());
        if (componentJson.contains("underwaterFogDistance")) component->setUnderwaterFogDistance(componentJson["underwaterFogDistance"].get<float64>());
        if (componentJson.contains("edgeFadeDistance")) component->setEdgeFadeDistance(componentJson["edgeFadeDistance"].get<float64>());
        if (componentJson.contains("seafloorTintDistance")) component->setSeafloorTintDistance(componentJson["seafloorTintDistance"].get<float64>());
        if (componentJson.contains("skyReflectionColor")) component->setSkyReflectionColor(componentJson["skyReflectionColor"].get<iaColor3f>());
        entity->addComponent(component);
    }

    static void writeWater(json &componentJson, iWaterComponentPtr component)
    {
        componentJson["windSpeed"] = component->getWindSpeed();
        componentJson["windDirection"] = component->getWindDirection();
        componentJson["fetch"] = component->getFetch();
        componentJson["depth"] = component->getDepth();
        componentJson["choppiness"] = component->getChoppiness();
        componentJson["amplitudeScale"] = component->getAmplitudeScale();
        componentJson["patchSize"] = component->getPatchSize();
        componentJson["resolution"] = component->getResolution();
        componentJson["discRadius"] = component->getDiscRadius();
        componentJson["radialRings"] = component->getRadialRings();
        componentJson["angularSegments"] = component->getAngularSegments();
        componentJson["radialExponent"] = component->getRadialExponent();
        componentJson["deepColor"] = component->getDeepColor();
        componentJson["shallowColor"] = component->getShallowColor();
        componentJson["foamColor"] = component->getFoamColor();
        componentJson["colorAbsorptionDistance"] = component->getColorAbsorptionDistance();
        componentJson["opacityAbsorptionDistance"] = component->getOpacityAbsorptionDistance();
        componentJson["shoreFoamWidth"] = component->getShoreFoamWidth();
        componentJson["refractionStrength"] = component->getRefractionStrength();
        componentJson["depthVerticalBlend"] = component->getDepthVerticalBlend();
        componentJson["fresnelBias"] = component->getFresnelBias();
        componentJson["fresnelPower"] = component->getFresnelPower();
        componentJson["underwaterFogDistance"] = component->getUnderwaterFogDistance();
        componentJson["edgeFadeDistance"] = component->getEdgeFadeDistance();
        componentJson["seafloorTintDistance"] = component->getSeafloorTintDistance();
        if (component->hasCustomSkyReflectionColor())
        {
            componentJson["skyReflectionColor"] = component->getSkyReflectionColor();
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
            {"voxelTerrain", readVoxelTerrain},
            {"skyBox", readSkyBox},
            {"lodSwitch", readLODSwitch},
            {"lodTrigger", readLODTrigger},
            {"audioSource", readAudioSource},
            {"audioListener", readAudioListener},
            {"particleEmitter", readParticleEmitter},
            {"particleSystem", readParticleSystem},
            {"physicsBody", readPhysicsBody},
            {"characterController", readCharacterController},
            {"water", readWater}};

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
                iMaterialPtr material = meshRender->getMaterialOverride();
                if (material != nullptr && material->getID().isValid())
                {
                    componentJson["material"] = material->getID();
                }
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

            iSkyBoxComponentPtr skyBox = dynamic_cast<iSkyBoxComponentPtr>(component);
            if (skyBox != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "skyBox";
                writeSkyBox(componentJson, skyBox);
                componentsJson.push_back(componentJson);
                continue;
            }

            iLODSwitchComponentPtr lodSwitch = dynamic_cast<iLODSwitchComponentPtr>(component);
            if (lodSwitch != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "lodSwitch";
                writeLODSwitch(componentJson, lodSwitch);
                componentsJson.push_back(componentJson);
                continue;
            }

            iLODTriggerComponentPtr lodTrigger = dynamic_cast<iLODTriggerComponentPtr>(component);
            if (lodTrigger != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "lodTrigger";
                componentsJson.push_back(componentJson);
                continue;
            }

            iAudioSourceComponentPtr audioSource = dynamic_cast<iAudioSourceComponentPtr>(component);
            if (audioSource != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "audioSource";
                writeAudioSource(componentJson, audioSource);
                componentsJson.push_back(componentJson);
                continue;
            }

            iAudioListenerComponentPtr audioListener = dynamic_cast<iAudioListenerComponentPtr>(component);
            if (audioListener != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "audioListener";
                writeAudioListener(componentJson, audioListener);
                componentsJson.push_back(componentJson);
                continue;
            }

            iParticleEmitterComponentPtr particleEmitter = dynamic_cast<iParticleEmitterComponentPtr>(component);
            if (particleEmitter != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "particleEmitter";
                writeParticleEmitter(componentJson, particleEmitter);
                componentsJson.push_back(componentJson);
                continue;
            }

            iParticleSystemComponentPtr particleSystem = dynamic_cast<iParticleSystemComponentPtr>(component);
            if (particleSystem != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "particleSystem";
                writeParticleSystem(componentJson, particleSystem);
                componentsJson.push_back(componentJson);
                continue;
            }

            iPhysicsBodyComponentPtr physicsBody = dynamic_cast<iPhysicsBodyComponentPtr>(component);
            if (physicsBody != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "physicsBody";
                writePhysicsBody(componentJson, physicsBody);
                componentsJson.push_back(componentJson);
                continue;
            }

            iCharacterControllerComponentPtr characterController = dynamic_cast<iCharacterControllerComponentPtr>(component);
            if (characterController != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "characterController";
                writeCharacterController(componentJson, characterController);
                componentsJson.push_back(componentJson);
                continue;
            }

            iWaterComponentPtr water = dynamic_cast<iWaterComponentPtr>(component);
            if (water != nullptr)
            {
                json componentJson;
                componentJson["componentType"] = "water";
                writeWater(componentJson, water);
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

    iaString iPrefabIO::serialize(const iPrefabPtr &prefab)
    {
        return serializeScene(iEntitySystemModule::getInstance().getScene(prefab->getSceneID()));
    }

    iaString iPrefabIO::serializeScene(iEntityScenePtr scene)
    {
        try // for catching json exceptions
        {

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

            return iaString(dataJson.dump(4).c_str());
        }
        catch (const std::exception &e)
        {
            con_err("Caught an exception: " << e.what());
        }
        catch (...)
        {
            con_err("Caught an unknown exception.");
        }

        return iaString();
    }

    bool iPrefabIO::write(const iaString &filename, const iPrefabPtr &prefab)
    {
        char temp[2048];
        filename.getData(temp, 2048);

        std::ofstream stream;
        stream.open(temp);

        if (!stream.is_open())
        {
            con_err("can't open to write \"" << temp << "\"");
            return false;
        }

        const iaString text = serialize(prefab);
        std::vector<char> buffer(text.getUTF8Size() + 1);
        text.getUTF8(buffer.data(), buffer.size());
        stream << buffer.data();

        return true;
    }

} // namespace igor
