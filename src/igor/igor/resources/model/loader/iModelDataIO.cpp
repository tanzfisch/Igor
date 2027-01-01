// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/model/loader/iModelDataIO.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{
    const iaString &iModelDataIO::getName()
    {
        return _name;
    }

    const iaString &iModelDataIO::getIdentifier()
    {
        return _identifier;
    }

    iEntitySceneID iModelDataIO::importData(const iaString &filename)
    {
        iParameters parameters({{IGOR_RESOURCE_PARAM_SOURCE, filename}});
        return importData(parameters);
    }

    iEntitySceneID iModelDataIO::importData(const iParameters &parameters)
    {
        con_err("importData not implemented for " << _name);
        return iEntitySceneID::getInvalid();
    }

    void iModelDataIO::exportData(const iaString &filename, iEntityPtr entity, iSaveMode saveMode)
    {
        iParameters parameters({{IGOR_RESOURCE_PARAM_SOURCE, filename},
                                {IGOR_RESOURCE_PARAM_ENTITY, entity},
                                {IGOR_RESOURCE_PARAM_EXPORT_MODE, saveMode}});
        exportData(parameters);
    }

    void iModelDataIO::exportData(const iParameters &parameters)
    {
        con_err("exportData not implemented for " << _name);
    }

} // namespace igor
