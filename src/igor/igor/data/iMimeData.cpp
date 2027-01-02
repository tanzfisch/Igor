// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/data/iMimeData.h>

namespace igor
{

    static const iaString s_mimeTypeTextPlain = "text/plain";
    static const iaString s_mimeTypeIgorWidgetID = "application/vnd.igor.widget-id";
    static const iaString s_mimeTypeIgorResourceID = "application/vnd.igor.resource-id";
    static const iaString s_mimeTypeIgorEntityID = "application/vnd.igor.entity-id";
    static const iaString s_mimeTypeIgorEntitySceneID = "application/vnd.igor.entity-scene-id";

    void iMimeData::setData(const iaString &mimeType, const uint8 *data, uint32 dataSize)
    {
        auto iter = _data.find(mimeType);
        if (iter == _data.end())
        {
            _data.emplace(std::make_pair(mimeType, iMimeDataBuffer(data, dataSize)));
        }
        else
        {
            iter->second.set(data, dataSize);
        }
    }

    void iMimeData::getData(const iaString &mimeType, uint8 **data, uint32 &dataSize) const
    {
        auto iter = _data.find(mimeType);
        if (iter == _data.end())
        {
            con_err("no data found for mime type \"" << mimeType << "\"");
            return;
        }

        *data = iter->second._data;
        dataSize = iter->second._dataSize;
    }

    bool iMimeData::hasData() const
    {
        return !_data.empty();
    }

    bool iMimeData::hasType(const iaString &mimeType) const
    {
        auto iter = _data.find(mimeType);
        return iter != _data.end();
    }

    void iMimeData::setText(const iaString &text)
    {
        const uint8 *data = reinterpret_cast<const uint8 *>(text.getData());
        setData(s_mimeTypeTextPlain, data, text.getSize());
    }

    const iaString iMimeData::getText() const
    {
        uint8 *data = nullptr;
        uint32 dataSize = 0;
        getData(s_mimeTypeTextPlain, &data, dataSize);

        if (data == nullptr)
        {
            return iaString();
        }

        return iaString(reinterpret_cast<wchar_t *>(data));
    }

    bool iMimeData::hasText() const
    {
        return _data.find(s_mimeTypeTextPlain) != _data.end();
    }

    void iMimeData::setResourceID(iResourceID resourceID)
    {
        uint64 value = resourceID;
        const uint8 *data = reinterpret_cast<const uint8 *>(&value);
        setData(s_mimeTypeIgorResourceID, data, sizeof(uint64));        
    }

    iResourceID iMimeData::getResourceID() const
    {
        uint8 *data = nullptr;
        uint32 dataSize = 0;
        getData(s_mimeTypeIgorResourceID, &data, dataSize);

        if (data == nullptr)
        {
            return iResourceID::getInvalid();
        }

        return iResourceID(*reinterpret_cast<uint64 *>(data));
    }

    bool iMimeData::hasResourceID() const
    {
        return _data.find(s_mimeTypeIgorResourceID) != _data.end();
    }

    void iMimeData::setEntityID(const iEntityID &entityID, const iaUUID &sceneID)
    {
        uint64 entityValue = entityID;
        uint64 sceneValue = sceneID;
        setData(s_mimeTypeIgorEntityID, reinterpret_cast<const uint8 *>(&entityValue), sizeof(uint64));
        setData(s_mimeTypeIgorEntitySceneID, reinterpret_cast<const uint8 *>(&sceneValue), sizeof(uint64));
    }

    iEntityID iMimeData::getEntityID() const
    {
        uint8 *data = nullptr;
        uint32 dataSize = 0;
        getData(s_mimeTypeIgorEntityID, &data, dataSize);

        if (data == nullptr ||
            dataSize != sizeof(uint64))
        {
            return iEntityID::getInvalid();
        }

        uint64 value = 0;
        std::memcpy(&value, data, sizeof(uint64));
        return iEntityID(value);
    }

    bool iMimeData::hasEntityID() const
    {
        return _data.find(s_mimeTypeIgorEntityID) != _data.end();
    }

    iaUUID iMimeData::getEntitySceneID() const
    {
        uint8 *data = nullptr;
        uint32 dataSize = 0;
        getData(s_mimeTypeIgorEntitySceneID, &data, dataSize);

        if (data == nullptr ||
            dataSize != sizeof(uint64))
        {
            return iaUUID::getInvalid();
        }

        uint64 value = 0;
        std::memcpy(&value, data, sizeof(uint64));
        return iaUUID(value);
    }

    void iMimeData::setWidgetID(iWidgetID widgetID)
    {
        const uint8 *data = reinterpret_cast<const uint8 *>(&widgetID);
        setData(s_mimeTypeIgorWidgetID, data, sizeof(iWidgetID));
    }

    iWidgetID iMimeData::getWidgetID() const
    {
        uint8 *data = nullptr;
        uint32 dataSize = 0;
        getData(s_mimeTypeIgorWidgetID, &data, dataSize);

        if (data == nullptr)
        {
            return iWidget::INVALID_WIDGET_ID;
        }

        return *reinterpret_cast<iWidgetID *>(data);
    }

    bool iMimeData::hasWidgetID() const
    {
        return _data.find(s_mimeTypeIgorWidgetID) != _data.end();
    }

    void iMimeData::clear()
    {
        _data.clear();
    }

    bool iMimeData::operator!=(const iMimeData &other) const
    {
        return !(*this == other);
    }

    bool iMimeData::operator==(const iMimeData &other) const
    {
        if (_data.size() != other._data.size())
        {
            return false;
        }

        for (auto &pair : _data)
        {
            auto iter = other._data.find(pair.first);
            if (iter == other._data.end())
            {
                return false;
            }

            if (pair.second != iter->second)
            {
                return false;
            }
        }

        return true;
    }

    const std::vector<iaString> iMimeData::getTypes() const
    {
        std::vector<iaString> result;
        for (auto &pair : _data)
        {
            result.push_back(pair.first);
        }

        return result;
    }
}
