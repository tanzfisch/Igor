#include <vector>

// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/iResourceDictionary.h>

#include <igor/resources/iResourceManager.h>
#include <igor/utils/iJsonUtil.h>

#include <iaux/system/iaFile.h>

#include <algorithm>
using namespace iaux;

namespace igor
{

    iaString iResourceDictionary::serialize()
    {
        // just ordering it to reduce the diff we potentially have to commit
        std::sort(_data.begin(), _data.end(), [](std::tuple<iResourceID, iaString, iaString> const &a, std::tuple<iResourceID, iaString, iaString> const &b)
                  { return std::get<0>(a) < std::get<0>(b); });

        json dictionaryJson = json::array();

        for (auto &tuple : _data)
        {
            const iaUUID id(std::get<0>(tuple));
            const iaString source(std::get<1>(tuple));

            json resourceJson = {
                {"id", id},
                {"source", source}
            };

            if (!std::get<2>(tuple).isEmpty())
            {
                resourceJson["alias"] = iaString(std::get<2>(tuple));
            }

            dictionaryJson.push_back(resourceJson);
        }

        return iaString(dictionaryJson.dump(4).c_str());
    }

    bool iResourceDictionary::write(const iaString &filename)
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

        const iaString text = serialize();
        std::vector<char> buffer(text.getUTF8Size() + 1);
        text.getUTF8(buffer.data(), buffer.size());
        stream << buffer.data();

        con_info("written resource dictionary " << filename);
        return true;
    }

    bool iResourceDictionary::addResource(const iResourceID &uuid, const iaString &source, const iaString &alias, bool internal)
    {
        auto iter = _resourceDictionaryLookup.find(uuid);
        if (iter != _resourceDictionaryLookup.end())
        {
            con_err("resource id collision " << uuid);
            return false;
        }

        _resourceDictionaryLookup[uuid] = source;

        // store alias to resource lookup
        if (!alias.isEmpty())
        {
            iaUUID uuidAlias(alias);

            auto iter = _aliasLookup.find(uuidAlias);
            if (iter != _aliasLookup.end())
            {
                con_err("alias collision " << alias << " -> " << uuidAlias.toString());
                return false;
            }

            _aliasLookup[uuidAlias] = uuid;
        }

        // skip marked internal so they are excluded from export
        if (!internal)
        {
            _data.emplace_back(uuid, source, alias);
        }
        else
        {
            _internalData.emplace_back(uuid, source, alias);
        }

        return true;
    }

    void iResourceDictionary::setFilename(iResourceID resourceID, const iaString &filename)
    {
        for (auto &entry : _data)
        {
            if (std::get<0>(entry) == resourceID)
            {
                std::get<1>(entry) = filename;
                _resourceDictionaryLookup[resourceID] = filename;
                return;
            }
        }
    }

    void iResourceDictionary::removeResource(iResourceID resourceID)
    {
        if (!resourceID.isValid())
        {
            return;
        }

        auto iterSource = _resourceDictionaryLookup.find(resourceID);
        if (iterSource != _resourceDictionaryLookup.end())
        {
            _resourceDictionaryLookup.erase(iterSource);
        }

        auto iterAlias = std::find_if(_aliasLookup.begin(), _aliasLookup.end(), [&resourceID](const auto &pair)
                                      { return pair.second == resourceID; });

        if (iterAlias != _aliasLookup.end())
        {
            _aliasLookup.erase(iterAlias);
        }

        _internalData.erase(std::remove_if(_internalData.begin(), _internalData.end(), [&resourceID](const auto &tuple)
                                           { return std::get<0>(tuple) == resourceID; }),
                            _internalData.end());

        auto iterData = std::find_if(_data.begin(), _data.end(), [&resourceID](const auto &tuple)
                                     { return std::get<0>(tuple) == resourceID; });

        if (iterData != _data.end())
        {
            _data.erase(iterData);
        }
    }

    bool iResourceDictionary::read(const iaString &filename)
    {
        json data = iJsonUtil::parse(filename);

        for (auto element : data)
        {
            if(!element.contains("id"))
            {
                con_err("entry is missing resource id");
                continue;
            }
            iaUUID uuid = element["id"].get<iaUUID>();

            if(!element.contains("source"))
            {
                con_err("entry is missing resource source");
                continue;
            }
            iaString source = element["source"].get<iaString>();

            const bool internal = iJsonUtil::getValue<bool>(element, "internal", false);
            const iaString alias = iJsonUtil::getValue<iaString>(element, "alias", "");
            
            if (!addResource(uuid, source, alias, internal))
            {
                return false;
            }
        }        

        con_info("loaded resource dictionary \"" << filename << "\"");
        return true;
    }

    std::vector<iResourceID> iResourceDictionary::getResourceIDs() const
    {
        std::vector<iResourceID> result;
        for (const auto &entry : _data)
        {
            result.push_back(std::get<0>(entry));
        }
        return result;
    }

    void iResourceDictionary::clear()
    {
        _resourceDictionaryLookup.clear();
        _aliasLookup.clear();
        _data.clear();
        _internalData.clear();
    }

    void iResourceDictionary::setAlias(iResourceID id, const iaString &alias)
    {
        iResourceID resource = getResource(alias);
        if (resource.isValid())
        {
            con_err("alias \"" << alias << "\" already defined for a resource " << resource);
            return;
        }

        const iaString oldAlias = getAlias(id);
        if (oldAlias == alias)
        {
            return;
        }

        // remove old alias
        if (!oldAlias.isEmpty())
        {
            std::hash<std::wstring> hashFunc;
            std::size_t hash = hashFunc(oldAlias.getData());
            iResourceID aliasid(hash);

            _aliasLookup.erase(aliasid);
        }

        for (auto &tuple : _data)
        {
            if (std::get<0>(tuple) == id)
            {
                std::get<2>(tuple) = alias;
            }
        }

        if (alias.isEmpty())
        {
            return;
        }

        std::hash<std::wstring> hashFunc;
        std::size_t hash = hashFunc(alias.getData());
        iResourceID aliasid(hash);

        _aliasLookup[aliasid] = id;
    }

    const iaString &iResourceDictionary::getAlias(iResourceID id) const
    {
        for (const auto &tuple : _data)
        {
            if (std::get<0>(tuple) == id)
            {
                return std::get<2>(tuple);
            }
        }

        for (const auto &tuple : _internalData)
        {
            if (std::get<0>(tuple) == id)
            {
                return std::get<2>(tuple);
            }
        }

        static iaString notFound;

        return notFound;
    }

    bool iResourceDictionary::isInternal(iResourceID resourceID) const
    {
        for (const auto &tuple : _internalData)
        {
            if (std::get<0>(tuple) == resourceID)
            {
                return true;
            }
        }
        return false;
    }

    std::vector<iResourceID> iResourceDictionary::getInternalResourceIDs() const
    {
        std::vector<iResourceID> result;
        for (const auto &tuple : _internalData)
        {
            result.push_back(std::get<0>(tuple));
        }
        return result;
    }

    iResourceID iResourceDictionary::getInternalResource(const iaString &filename) const
    {
        for (const auto &tuple : _internalData)
        {
            if (std::get<1>(tuple) == filename)
            {
                return std::get<0>(tuple);
            }
        }
        return iResourceID(IGOR_INVALID_ID);
    }

    const iaString &iResourceDictionary::getFilename(iResourceID id) const
    {
        auto iter = _resourceDictionaryLookup.find(id);
        if (iter != _resourceDictionaryLookup.end())
        {
            return iter->second;
        }

        static iaString notFound;

        return notFound;
    }

    const iResourceID iResourceDictionary::addResource(const iaString &filename, const iaString &alias, bool internal)
    {
        iaUUID uuid;
        if (!addResource(uuid, filename, alias, internal))
        {
            con_crit("internal error");
        }

        return uuid;
    }

    const iResourceID iResourceDictionary::getResource(const iaString &text) const
    {
        if (text.isEmpty())
        {
            return iResourceID(IGOR_INVALID_ID);
        }

        // check if this is a known alias
        std::hash<std::wstring> hashFunc;
        std::size_t hash = hashFunc(text.getData());
        iResourceID aliasid(hash);

        auto iter = _aliasLookup.find(aliasid);
        if (iter != _aliasLookup.end())
        {
            return iter->second;
        }

        // check if this is a file path within the dictionary
        // (just take the first hit and ignore others)
        for (const auto &tuple : _data)
        {
            if (std::get<1>(tuple) == text)
            {
                return std::get<0>(tuple);
            }
        }

        return iResourceID(IGOR_INVALID_ID);
    }
}
