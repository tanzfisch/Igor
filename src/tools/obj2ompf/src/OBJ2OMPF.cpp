// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "OBJ2OMPF.h"

bool OBJ2OMPF::analyzeParam(int argc, char *argv[])
{
    if (argc >= 3)
    {
        for (int i = 1; i < argc; ++i)
        {
            iaString currentParam = argv[i];

            if (currentParam == "-nj")
            {
                _joinVertexes = false;
            }
            else
            {
                if (_src.isEmpty())
                {
                    _src = currentParam;
                }
                else if (_dst.isEmpty())
                {
                    _dst = currentParam;
                }
                else
                {
                    con_err("invalid parameters");
                    return false;
                }
            }
        }
    }
    else
    {
        con_err("invalid parameters");
        return false;
    }

    return true;
}

void OBJ2OMPF::convert(int argc, char *argv[])
{
    if (!analyzeParam(argc, argv))
    {
        return;
    }

    iParameters parameters({{IGOR_RESOURCE_PARAM_SOURCE, _src},
                            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                            {IGOR_RESOURCE_PARAM_JOIN_VERTICES, _joinVertexes},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_KEEP_MESH, true},
                            {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Keep}});
    iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(parameters);
    if (model == nullptr || !model->isValid())
    {
        con_err("failed to load "" << _src << """);
        return;
    }

    iEntityPtr objRoot = model->getRootEntity();
    if (objRoot == nullptr)
    {
        con_err("no root entity in "" << _src << """);
        return;
    }

    if (objRoot->getChildren().size() == 1)
    {
        iModelFactory::exportToFile(_dst, objRoot->getChildren()[0], iSaveMode::EmbedExternals, "ompf");
    }
    else
    {
        iModelFactory::exportToFile(_dst, objRoot, iSaveMode::EmbedExternals, "ompf");
    }
}
