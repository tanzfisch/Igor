// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/data/iaUUID.h>

#include <iaux/math/iaRandom.h>

#include <sstream>
#include <iomanip>
#include <regex>

namespace iaux
{
    iaUUID::iaUUID()
    {
        // prevent zero
        while (_value == IGOR_INVALID_ID)
        {
            _value = iaRandom::getNext();
        }
    }

    iaUUID::iaUUID(const iaUUID &other)
        : _value(other._value)
    {
    }

    iaUUID::iaUUID(uint64 value)
    {
        _value = value;
    }

    iaUUID::iaUUID(const iaString &text)
    {
        if (isUUID(text))
        {
            iaString number;
            for (int64 i = 0; i < text.getLength(); ++i)
            {
                if (text[i] != L'-')
                {
                    number += text[i];
                }
            }
            _value = iaString::toUInt(number, 16);
        }
        else
        {
            _value = text.getHashValue();
        }
    }

    bool iaUUID::isUUID(const iaString &text)
    {
        if (text.isEmpty())
        {
            return false;
        }

        // function local static to avoid static initialization order issues
        static const std::wregex pattern(L"[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}");
        return std::regex_match(text.getData(), pattern);
    }

    iaUUID iaUUID::getInvalid()
    {
        return iaUUID(IGOR_INVALID_ID);
    }

    iaUUID iaUUID::getMarked()
    {   
        const uint64 value = (iaRandom::getNext() >> 16) | 0x1337000000000000;
        return iaUUID(value);
    }

    void iaUUID::reset()
    {
        _value = IGOR_INVALID_ID;
    }

    bool iaUUID::operator==(const iaUUID &other) const
    {
        return _value == other._value;
    }

    bool iaUUID::operator!=(const iaUUID &other) const
    {
        return _value != other._value;
    }

    iaUUID iaUUID::operator=(const iaUUID &other)
    {
        _value = other._value;
        return *this;
    }

    iaUUID iaUUID::operator=(uint64 value)
    {
        _value = value;
        return *this;
    }

    const iaString iaUUID::toString() const
    {
        std::wstringstream stream;
        stream << std::hex << std::setfill(L'0')
               << std::setw(4) << ((_value >> 48) & 0xffff) << L'-'
               << std::setw(4) << ((_value >> 32) & 0xffff) << L'-'
               << std::setw(4) << ((_value >> 16) & 0xffff) << L'-'
               << std::setw(4) << (_value & 0xffff);
        return iaString(stream.str().c_str());
    }

    iaUUID::operator uint64() const
    {
        return _value;
    }

    std::wostream &operator<<(std::wostream &stream, const iaUUID &uuid)
    {
        stream << uuid.toString();
        return stream;
    }

    std::wostream &operator<<(std::wostream &stream, const std::vector<iaUUID> &uuids)
    {
        bool first = true;
        for(const auto &uuid : uuids)
        {
            if(!first)
            {
                stream << ",";
            }
            stream << uuid.toString();

            first = false;
        }
        return stream;
    }

    bool iaUUID::isValid() const
    {
        return _value != IGOR_INVALID_ID;
    }
}