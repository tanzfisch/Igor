// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header stream

#include <iaux/data/iaString.h>

#ifdef IGOR_WINDOWS
#include <windows.h>
#endif

#ifdef IGOR_LINUX
#include <iconv.h>
#include <errno.h>
#endif

#include <stdio.h>
#include <math.h>
#include <string>
#include <cstring>
#include <memory>
#include <regex>
#include <iomanip>
#include <limits>
#include <sstream>

namespace iaux
{

    /*! specifies what are numbers
     */
    const static iaString s_numbers = "0123456789abcdef";

// this was already very helpful let's keep this!
#ifdef IGOR_DEBUG
#define CHECK_CONSISTENCY()                                               \
    {                                                                     \
        if (_data != nullptr)                                             \
        {                                                                 \
            con_assert(wcslen(_data) == _charCount, "inconsistant data"); \
        }                                                                 \
        else                                                              \
        {                                                                 \
            con_assert(0 == _charCount, "inconsistant data");             \
        }                                                                 \
    }
#else
#define CHECK_CONSISTENCY()
#endif

    iaString::~iaString()
    {
        clear();
        CHECK_CONSISTENCY();
    }

    bool iaString::matchRegex(const iaString &text, const iaString &regex)
    {
        std::wstring searchString(text.getData());
        std::wregex exp(regex.getData());

        return std::regex_match(searchString, exp);
    }

    void iaString::replaceRegex(const iaString &src, const iaString &regex, const iaString &replaceWith, iaString &dst)
    {
        dst = "";

        std::basic_string<wchar_t> searchString(src.getData());
        std::basic_regex<wchar_t> exp;

        try
        {
            exp = std::basic_regex<wchar_t>(regex.getData(), std::regex::extended);
        }
        catch (...)
        {
            con_err("invalid regular expression \"" << regex << "\"");
            return;
        }

        std::basic_string<wchar_t> r(replaceWith.getData());
        dst = iaString(std::regex_replace(searchString, exp, r).data());
    }

    bool iaString::searchRegex(const iaString &src, const iaString &regex, std::vector<iaString> &matches)
    {
        matches.clear();

        std::basic_string<wchar_t> searchString(src.getData());
        std::basic_regex<wchar_t> exp;

        try
        {
            exp = std::basic_regex<wchar_t>(regex.getData(), std::regex::extended);
        }
        catch (...)
        {
            con_err("invalid regular expression \"" << regex << "\"");
            return false;
        }

        std::wsmatch sm;

        while (std::regex_search(searchString, sm, exp))
        {
            matches.push_back(sm.str().data());
            searchString = sm.suffix();
        }

        return !matches.empty();
    }

    int64 iaString::getHashValue() const
    {
        if (_data == nullptr)
        {
            con_err("invalid data");
            return 0;
        }

        std::hash<std::wstring> hashFunc;
        return static_cast<int64>(hashFunc(_data));
    }

    iaString::iaString(const char *text, const int64 length)
    {
        if (length != INVALID_POSITION)
        {
            con_assert(strlen(text) >= length, "inconsistent data");
        }
        setData(text, length);
    }

    iaString::iaString(const wchar_t *text, const int64 length)
    {
        if (length != INVALID_POSITION)
        {
            con_assert(wcslen(text) >= length, "inconsistent data");
        }
        setData(text, length);
    }

    iaString::iaString(const wchar_t character, int count)
    {
        _charCount = count;
        _data = new wchar_t[_charCount + 1];
        wmemset(_data, character, _charCount);
        _data[_charCount] = 0;
    }

    iaString::iaString(const char character, int count)
    {
        _charCount = count;
        _data = new wchar_t[_charCount + 1];
        wmemset(_data, (wchar_t)character, _charCount);
        _data[_charCount] = 0;
    }

    iaString::iaString(const iaString &data)
    {
        setData(data.getData());
    }

    iaString iaString::toLower(const iaString &text)
    {
        iaString result(text);
        for (int64 i = 0; i < result.getLength(); i++)
        {
            result[i] = static_cast<wchar_t>(std::towlower(result[i]));
        }
        return result;
    }

    iaString iaString::toUpper(const iaString &text)
    {
        iaString result(text);
        for (int64 i = 0; i < result.getLength(); i++)
        {
            result[i] = static_cast<wchar_t>(std::towupper(result[i]));
        }
        return result;
    }

    iaString iaString::toSnakeCase() const
    {
        iaString result(getData());
        result = trim(result);

        for (int64 i = 0; i < result.getLength(); i++)
        {
            if (std::isspace(result[i]))
            {
                result[i] = '_';
            }
            else
            {
                result[i] = static_cast<wchar_t>(std::towlower(result[i]));
            }
        }
        return result;
    }

    const wchar_t *iaString::getData() const
    {
        return _data;
    }

    const wchar_t &iaString::operator[](const int64 index) const
    {
        con_assert(_data != nullptr, "no data");
        con_assert(index < _charCount, "out of bounds");
        return _data[index];
    }

    wchar_t &iaString::operator[](const int64 index)
    {
        con_assert(_data != nullptr, "no data");
        con_assert(index < _charCount, "out of bounds");
        return _data[index];
    }

    bool iaString::operator<(const iaString &text) const
    {
        return wcscmp((*this).getData(), text.getData()) < 0;
    }

    bool iaString::operator>(const iaString &text) const
    {
        return wcscmp((*this).getData(), text.getData()) > 0;
    }

    std::wostream &operator<<(std::wostream &stream, const iaString &text)
    {
        if (!text.isEmpty())
        {
            stream << text.getData();
        }

        return stream;
    }

    std::wostream &operator<<(std::wostream &stream, const std::vector<iaString> &texts)
    {
        bool found = false;
        for (const auto &text : texts)
        {
            if (!text.isEmpty())
            {
                if (found)
                {
                    stream << ", ";
                }

                stream << text.getData();
                found = true;
            }
        }

        return stream;
    }

    int64 iaString::getData(char *buffer, const int64 size) const
    {
        con_assert(buffer != nullptr, "no destination data");
        con_assert(size != 0, "no destination size");

        if (buffer != nullptr &&
            size != 0 &&
            !isEmpty())
        {
            int64 written = 0;

            for (int64 i = 0; i < _charCount; ++i)
            {
                uint32 character = static_cast<uint32>(_data[i]);
                int units = 1;

                if constexpr (sizeof(wchar_t) == 2)
                {
                    if (character >= 0xD800 && character <= 0xDBFF && i + 1 < _charCount)
                    {
                        uint32 next = static_cast<uint32>(_data[i + 1]);
                        if (next >= 0xDC00 && next <= 0xDFFF)
                        {
                            character = 0x10000 + ((character - 0xD800) << 10) + (next - 0xDC00);
                            units = 2;
                        }
                    }
                }

                char encoded[4];
                int64 count = 0;

                if (character < 0x80)
                {
                    encoded[count++] = static_cast<char>(character);
                }
                else if (character < 0x800)
                {
                    encoded[count++] = static_cast<char>(0xC0 | (character >> 6));
                    encoded[count++] = static_cast<char>(0x80 | (character & 0x3F));
                }
                else if (character < 0x10000)
                {
                    encoded[count++] = static_cast<char>(0xE0 | (character >> 12));
                    encoded[count++] = static_cast<char>(0x80 | ((character >> 6) & 0x3F));
                    encoded[count++] = static_cast<char>(0x80 | (character & 0x3F));
                }
                else
                {
                    encoded[count++] = static_cast<char>(0xF0 | (character >> 18));
                    encoded[count++] = static_cast<char>(0x80 | ((character >> 12) & 0x3F));
                    encoded[count++] = static_cast<char>(0x80 | ((character >> 6) & 0x3F));
                    encoded[count++] = static_cast<char>(0x80 | (character & 0x3F));
                }

                if (written + count >= size)
                {
                    break;
                }

                memcpy(buffer + written, encoded, count);
                written += count;
                i += units - 1;
            }

            buffer[written] = 0;
            return written + 1;
        }

        return 0;
    }

    int64 iaString::getUTF8Size() const
    {
        int64 result = 0;

        if (isEmpty())
        {
            return result;
        }

#ifdef IGOR_WINDOWS
        result = static_cast<int64>(WideCharToMultiByte(CP_UTF8, 0, getData(), static_cast<int>(getLength()), nullptr, 0, nullptr, nullptr));
#endif

#ifdef IGOR_LINUX

        iconv_t conv = iconv_open("UTF-8", "WCHAR_T");
        if (conv == (iconv_t)-1)
        {
            con_err("iconv_open " << strerror(errno));
        }
        else
        {
            // create tmp buffer
            size_t bufferSize = _charCount * 6;
            char buffer[bufferSize];

            size_t inLeft = (_charCount + 1) * sizeof(wchar_t);
            size_t outLeft = bufferSize;
            char *inptr = reinterpret_cast<char *>(_data);
            char *outptr = buffer;

            size_t res = iconv(conv, &inptr, &inLeft, &outptr, &outLeft);
            if (res == -1)
            {
                con_err("iconv " << strerror(errno));
            }
            else
            {
                result = bufferSize - outLeft - 1;
            }

            iconv_close(conv);
        }

#endif

        return result;
    }

    int64 iaString::getUTF8(char *buffer, const int64 size) const
    {
        con_assert(buffer != nullptr, "no destination data");
        con_assert(size != 0, "no destination size");
        int64 result = 0;

        if (buffer == nullptr ||
            size == 0 ||
            isEmpty())
        {
            return result;
        }

#ifdef IGOR_WINDOWS
        int64 measuredSize = static_cast<int64>(WideCharToMultiByte(CP_UTF8, 0, getData(), static_cast<int>(getLength()), nullptr, 0, nullptr, nullptr));

        if (size < measuredSize)
        {
            measuredSize = size;
        }

        if (measuredSize != 0)
        {
            result = static_cast<int64>(WideCharToMultiByte(CP_UTF8, 0, getData(), static_cast<int>(getLength()), buffer, static_cast<int>(measuredSize), nullptr, nullptr));

            con_assert(result != 0, "conversion failed");
            if (result == 0)
            {
                con_err("conversion failed");
            }
        }

#endif

#ifdef IGOR_LINUX

        iconv_t conv = iconv_open("UTF-8", "WCHAR_T");
        if (conv == (iconv_t)-1)
        {
            con_err("iconv_open " << strerror(errno));
        }
        else
        {
            size_t inLeft = (_charCount) * sizeof(wchar_t);
            size_t outLeft = size;
            char *inptr = reinterpret_cast<char *>(_data);
            char *outptr = buffer;
            size_t res = iconv(conv, &inptr, &inLeft, &outptr, &outLeft);

            if (res == -1)
            {
                con_err("iconv " << strerror(errno));
            }
            else
            {
                result = size - outLeft;
            }

            iconv_close(conv);
        }

#endif

        return result;
    }

    void iaString::setUTF8(const char *buffer, const int64 size)
    {
        con_assert(buffer != nullptr, "no source data");
        con_assert(size != 0, "no source size");

        clear();

#ifdef IGOR_WINDOWS
        _charCount = static_cast<int64>(MultiByteToWideChar(CP_UTF8, 0, buffer, static_cast<int>(size), nullptr, 0));
        _data = new wchar_t[_charCount + 1];

        MultiByteToWideChar(CP_UTF8, 0, buffer, static_cast<int>(size), _data, static_cast<int>(_charCount));

        _data[_charCount] = 0;
#endif

#ifdef IGOR_LINUX
        iconv_t conv = iconv_open("WCHAR_T", "UTF-8");
        if (conv == (iconv_t)-1)
        {
            con_err("iconv_open " << strerror(errno));
        }
        else
        {
            // create tmp buffer
            size_t bufferSize = size * sizeof(wchar_t);
            char tmpbuffer[bufferSize];

            size_t inLeft = size;
            size_t outLeft = bufferSize;
            char *inptr = const_cast<char *>(buffer);
            char *outptr = tmpbuffer;
            size_t res = iconv(conv, &inptr, &inLeft, &outptr, &outLeft);

            if (res == -1)
            {
                con_err("iconv " << strerror(errno));
            }
            else
            {
                _charCount = (bufferSize - outLeft) / sizeof(wchar_t);
                _data = new wchar_t[_charCount + 1];

                memcpy(_data, tmpbuffer, (_charCount) * sizeof(wchar_t));
                _data[_charCount] = 0;
            }

            iconv_close(conv);
        }

#endif
    }

    void iaString::setData(const wchar_t *text, const int64 size)
    {
        clear();

        if (text == nullptr)
        {
            return;
        }

        if (size != INVALID_POSITION)
        {
            con_assert(wcslen(text) >= size, "inconsistant data");
            _charCount = size;
        }
        else
        {
            _charCount = static_cast<int64>(wcslen(text));
        }

        _data = new wchar_t[_charCount + 1];
        wmemcpy(_data, text, _charCount);
        _data[_charCount] = 0;

        CHECK_CONSISTENCY();
    }

    void iaString::setData(const char *text, const int64 size)
    {
        clear();

        if (text != nullptr)
        {
            int64 byteCount = 0;
            if (size != INVALID_POSITION)
            {
                con_assert(strlen(text) >= size, "inconsistant data");
                byteCount = size;
            }
            else
            {
                byteCount = static_cast<int64>(strlen(text));
            }

            _data = new wchar_t[byteCount + 1];

            for (int64 i = 0; i < byteCount;)
            {
                uint32 character = static_cast<uint8>(text[i++]);

                if (character >= 0x80)
                {
                    int extra = 0;
                    uint32 codepoint = 0;
                    uint32 minimum = 0;

                    if (character >= 0xC2 && character <= 0xDF)
                    {
                        extra = 1;
                        codepoint = character & 0x1F;
                        minimum = 0x80;
                    }
                    else if (character >= 0xE0 && character <= 0xEF)
                    {
                        extra = 2;
                        codepoint = character & 0x0F;
                        minimum = 0x800;
                    }
                    else if (character >= 0xF0 && character <= 0xF4)
                    {
                        extra = 3;
                        codepoint = character & 0x07;
                        minimum = 0x10000;
                    }

                    if (extra > 0 && i + extra <= byteCount)
                    {
                        bool valid = true;
                        for (int j = 0; j < extra; ++j)
                        {
                            uint32 next = static_cast<uint8>(text[i + j]);
                            if ((next & 0xC0) != 0x80)
                            {
                                valid = false;
                                break;
                            }
                            codepoint = (codepoint << 6) | (next & 0x3F);
                        }

                        if (valid && codepoint >= minimum && codepoint <= 0x10FFFF &&
                            (codepoint < 0xD800 || codepoint > 0xDFFF))
                        {
                            character = codepoint;
                            i += extra;
                        }
                    }
                }

                if constexpr (sizeof(wchar_t) == 2)
                {
                    if (character > 0xFFFF)
                    {
                        character -= 0x10000;
                        _data[_charCount++] = static_cast<wchar_t>(0xD800 + (character >> 10));
                        _data[_charCount++] = static_cast<wchar_t>(0xDC00 + (character & 0x3FF));
                        continue;
                    }
                }

                _data[_charCount++] = static_cast<wchar_t>(character);
            }

            _data[_charCount] = 0;

            CHECK_CONSISTENCY();
        }
    }

    void iaString::clear()
    {
        CHECK_CONSISTENCY();

        if (_data != nullptr)
        {
            delete[] _data;
        }

        _data = nullptr;
        _charCount = 0;

        CHECK_CONSISTENCY();
    }

    bool iaString::isEmpty() const
    {
        CHECK_CONSISTENCY();

        if (_data == nullptr ||
            _charCount == 0)
        {
            return true;
        }

        return false;
    }

    int64 iaString::getSize() const
    {
        return (_charCount + 1) * sizeof(wchar_t);
    }

    int64 iaString::getLength() const
    {
        return _charCount;
    }

    bool iaString::operator==(const wchar_t *text) const
    {
        CHECK_CONSISTENCY();

        const iaString temp(text);
        return temp == *this;
    }

    bool iaString::operator==(const char *text) const
    {
        CHECK_CONSISTENCY();

        const iaString temp(text);
        return temp == *this;
    }

    bool iaString::operator==(const iaString &text) const
    {
        if (getLength() != text.getLength())
        {
            return false;
        }

        if (isEmpty())
        {
            return true;
        }

        int64 i = _charCount;

        do
        {
            i--;
            if (text[i] != (*this)[i])
            {
                return false;
            }
        } while (i != 0);

        return true;
    }

    bool iaString::operator!=(const iaString &text) const
    {
        if (getLength() != text.getLength())
        {
            return true;
        }

        if (isEmpty())
        {
            return false;
        }

        int64 i = _charCount;
        do
        {
            con_assert(i > 0, "value underflow");
            i--;
            if (text[i] != (*this)[i])
            {
                return true;
            }
        } while (i != 0);

        return false;
    }

    iaString iaString::operator+(const iaString &text) const
    {
        CHECK_CONSISTENCY();

        iaString result(*this);
        result += text;
        return result;
    }

    void iaString::operator+=(const iaString &text)
    {
        if (text.isEmpty())
        {
            return;
        }

        CHECK_CONSISTENCY();

        if (isEmpty())
        {
            setData(text.getData());

            CHECK_CONSISTENCY();
            return;
        }

        wchar_t *temp = new wchar_t[_charCount + text.getLength() + 1];
        if (_charCount > 0)
        {
            wmemcpy(temp, _data, _charCount);
        }
        wmemcpy(temp + _charCount, text.getData(), text.getLength());
        _charCount += text.getLength();
        temp[_charCount] = 0;
        delete[] _data;
        _data = temp;

        CHECK_CONSISTENCY();
    }

    iaString iaString::operator+(const wchar_t &character) const
    {
        CHECK_CONSISTENCY();

        iaString result(*this);
        result += character;
        return result;
    }

    void iaString::operator+=(const wchar_t &character)
    {
        CHECK_CONSISTENCY();

        if (isEmpty())
        {
            *this = character;

            CHECK_CONSISTENCY();
            return;
        }

        wchar_t *temp = new wchar_t[_charCount + 2];
        if (_charCount > 0)
        {
            wmemcpy(temp, _data, _charCount);
        }
        temp[_charCount++] = character;
        temp[_charCount] = 0;
        delete[] _data;
        _data = temp;

        CHECK_CONSISTENCY();
    }

    iaString iaString::operator=(const iaString &text)
    {
        CHECK_CONSISTENCY();

        // skip if this is the same exact data
        if (getData() != text.getData())
        {
            setData(text.getData());
        }
        return *this;
    }

    iaString iaString::operator=(const wchar_t *text)
    {
        setData(text);
        return *this;
    }

    iaString iaString::operator=(const char *text)
    {
        setData(text);
        return *this;
    }

    iaString iaString::operator=(const wchar_t character)
    {
        clear();

        _charCount = 1;
        _data = new wchar_t[_charCount + 1];
        _data[0] = character;
        _data[1] = 0;

        CHECK_CONSISTENCY();

        return *this;
    }

    iaString iaString::operator=(const char character)
    {
        clear();
        _charCount = 1;
        _data = new wchar_t[_charCount + 1];
        _data[0] = static_cast<wchar_t>(character);
        _data[1] = 0;

        CHECK_CONSISTENCY();

        return *this;
    }

    void iaString::split(const wchar_t delimiter, std::vector<iaString> &tokens, iaStringSplitMode splitMode) const
    {
        split(iaString(delimiter), tokens, splitMode);
    }

    void iaString::split(const char delimiter, std::vector<iaString> &tokens, iaStringSplitMode splitMode) const
    {
        split(iaString(delimiter), tokens, splitMode);
    }

    void iaString::split(const iaString &delimiters, std::vector<iaString> &tokens, iaStringSplitMode splitMode) const
    {
        CHECK_CONSISTENCY();

        int64 from = 0;
        int64 to = 0;

        if (!isEmpty())
        {
            switch (splitMode)
            {
            case iaStringSplitMode::Normal:
                do
                {
                    from = findFirstNotOf(delimiters.getData(), to);
                    if (from == iaString::INVALID_POSITION)
                    {
                        return;
                    }

                    to = findFirstOf(delimiters.getData(), from);
                    tokens.push_back(getSubString(from, to == iaString::INVALID_POSITION ? to : to - from));
                } while (from < getLength() && to != iaString::INVALID_POSITION);
                break;

            case iaStringSplitMode::RetriveAllEmpties:
                do
                {
                    to = findFirstOf(delimiters.getData(), from);
                    if (to != from)
                    {
                        tokens.push_back(getSubString(from, to == iaString::INVALID_POSITION ? to : to - from));

                        if (to == iaString::INVALID_POSITION)
                        {
                            return;
                        }

                        from = to;
                    }
                    else
                    {
                        tokens.push_back("");
                    }

                    from++;
                } while (from < getLength() && to != iaString::INVALID_POSITION);
                break;

            default:
                con_err("unknown split mode");
                break;
            }
        }
    }

    int64 iaString::findFirstNotOf(const wchar_t character, const int64 from) const
    {
        con_assert(from < _charCount || from == INVALID_POSITION, "out of range");
        CHECK_CONSISTENCY();

        if (!isEmpty())
        {
            int64 index = 0;
            if (from != INVALID_POSITION)
            {
                index = from;
            }

            while (index < _charCount)
            {
                if (_data[index] != character)
                {
                    return index;
                }
                index++;
            }
        }

        return INVALID_POSITION;
    }

    int64 iaString::findFirstNotOf(const wchar_t *characters, const int64 from) const
    {
        CHECK_CONSISTENCY();

        if (isEmpty() ||
            characters == nullptr)
        {
            return INVALID_POSITION;
        }

        con_assert(from < _charCount || from == INVALID_POSITION, "out of range");

        int64 index = 0;
        if (from != INVALID_POSITION)
        {
            index = from;
        }

        int64 paternLenght = static_cast<int64>(wcslen(characters));

        while (index < _charCount)
        {
            bool found = false;
            for (int64 c = 0; c < paternLenght; ++c)
            {
                if (_data[index] == characters[c])
                {
                    found = true;
                }
            }

            if (!found)
            {
                return index;
            }

            index++;
        }

        return INVALID_POSITION;
    }

    int64 iaString::findFirstOf(const iaString &characters, const int64 from) const
    {
        return findFirstOf(characters.getData(), from);
    }

    int64 iaString::findFirstOf(const wchar_t character, const int64 from) const
    {
        CHECK_CONSISTENCY();

        if (!isEmpty() &&
            character != 0)
        {
            int64 index = 0;
            if (from != INVALID_POSITION)
            {
                index = from;
            }

            while (index < _charCount)
            {
                if (_data[index] == character)
                {
                    return index;
                }
                index++;
            }
        }

        return INVALID_POSITION;
    }

    int64 iaString::findFirstOf(const wchar_t *characters, const int64 from) const
    {
        CHECK_CONSISTENCY();

        if (isEmpty() ||
            characters == nullptr)
        {
            return INVALID_POSITION;
        }

        if (from != INVALID_POSITION &&
            from >= _charCount)
        {
            return INVALID_POSITION;
        }

        int64 index = 0;
        if (from != INVALID_POSITION)
        {
            index = from;
        }

        int64 paternLenght = static_cast<int64>(wcslen(characters));

        while (index < _charCount)
        {
            for (int64 c = 0; c < paternLenght; ++c)
            {
                if (_data[index] == characters[c])
                {
                    return index;
                }
            }
            index++;
        }

        return INVALID_POSITION;
    }

    int64 iaString::find(const iaString &text) const
    {
        std::wstring temp = getData();
        return temp.find(text.getData());
    }

    int64 iaString::findLastNotOf(const wchar_t character) const
    {
        CHECK_CONSISTENCY();

        if (!isEmpty() &&
            character != 0)
        {
            int64 index = _charCount;
            do
            {
                index--;
                if (_data[index] != character)
                {
                    return index;
                }
            } while (index > 0);
        }

        return INVALID_POSITION;
    }

    int64 iaString::findLastOf(const wchar_t character) const
    {
        CHECK_CONSISTENCY();

        if (!isEmpty() &&
            character != 0)
        {
            int64 index = _charCount;
            do
            {
                index--;
                if (_data[index] == character)
                {
                    return index;
                }
            } while (index > 0);
        }

        return INVALID_POSITION;
    }

    int64 iaString::findLastNotOf(const wchar_t *characters) const
    {
        CHECK_CONSISTENCY();

        if (!isEmpty() && characters != nullptr)
        {
            int64 index = _charCount;
            int64 paternLenght = static_cast<int64>(wcslen(characters));

            do
            {
                index--;

                bool found = false;
                for (int64 c = 0; c < paternLenght; ++c)
                {
                    if (_data[index] == characters[c])
                    {
                        found = true;
                        break;
                    }
                }

                if (!found)
                {
                    return index;
                }

            } while (index > 0);
        }

        return INVALID_POSITION;
    }

    int64 iaString::findLastOf(const wchar_t *characters) const
    {
        CHECK_CONSISTENCY();

        if (!isEmpty() && characters != nullptr)
        {
            int64 index = _charCount;
            int64 paternLenght = static_cast<int64>(wcslen(characters));

            do
            {
                index--;

                for (int64 c = 0; c < paternLenght; ++c)
                {
                    if (_data[index] == characters[c])
                    {
                        return index;
                    }
                }

            } while (index > 0);
        }

        return INVALID_POSITION;
    }

    void iaString::insert(const iaString &text, int64 pos)
    {
        con_assert(pos != INVALID_POSITION, "out of range");
        con_assert(pos <= _charCount, "out of range");

        iaString result = getSubString(0, pos);
        result += text;
        result += getSubString(pos, getLength() - pos);

        setData(result.getData());
    }

    void iaString::remove(int64 pos, int64 length)
    {
        iaString result;

        if (pos > 0)
        {
            result = getSubString(0, pos);
        }

        result += getSubString(pos + length);

        setData(result.getData());
    }

    iaString iaString::getSubString(const int64 pos, const int64 len) const
    {
        CHECK_CONSISTENCY();

        if (isEmpty())
        {
            return iaString();
        }

        con_assert(pos != INVALID_POSITION, "out of range ");

        int64 length = len;
        if (length == INVALID_POSITION ||
            length + pos >= _charCount)
        {
            length = _charCount - pos;
        }

        iaString result(getData() + pos, length);
        return result;
    }

    void iaString::reverse()
    {
        int64 i = 0;
        int64 j = _charCount - 1;
        wchar_t temp;

        while (i < j)
        {
            temp = _data[i];
            _data[i] = _data[j];
            _data[j] = temp;
            i++;
            j--;
        }
    }

    // Converts a given integer x to string str[].  d is the number
    // of digits required in output. If d is more than the number
    // of digits in x, then 0s are added at the beginning.
    iaString iaString::intToStrInternal(uint64 x, int d, int base)
    {
        con_assert(base >= 2 && base <= 16, "base out of range");

        iaString result;

        int i = 0;
        if (x == 0)
        {
            result = '0';
            i++;
        }
        else
        {
            while (x)
            {
                result += s_numbers[x % base];
                x = x / base;
                i++;
            }
        }

        while (i < d)
        {
            result += '0';
            i++;
        }

        result.reverse();
        return result;
    }

    iaString iaString::toString(int32 value, int base)
    {
        return toString(static_cast<int64>(value), base);
    }

    iaString iaString::toString(uint32 value, int base)
    {
        return toString(static_cast<uint64>(value), base);
    }

    iaString iaString::toString(uint64 value, int base)
    {
        return intToStrInternal(value, 0, base);
    }

    iaString iaString::toStringUnits(int64 value)
    {
        iaString result;
        if (value < 1000)
        {
            result += iaString::toString(value);
        }
        else if (value < 1000000)
        {
            result += iaString::toString(value / 1000);
            result += "k";
        }
        else if (value < 1000000000)
        {
            result += iaString::toString(value / 1000000);
            result += "M";
        }
        else if (value < 1000000000000)
        {
            result += iaString::toString(value / 1000000000);
            result += "G";
        }
        else
        {
            result += iaString::toString(value / 1000000000000);
            result += "T";
        }

        return result;
    }

    iaString iaString::toString(int64 value, int base)
    {
        iaString result;
        int64 n = value;

        if (value < 0)
        {
            result += "-";
            n = abs(n);
        }

        result += intToStrInternal(n, 0, base);

        return result;
    }

    iaString iaString::toString(float32 value, int afterpoint)
    {
        std::ostringstream stream;
        if (afterpoint < 0)
        {
            stream << std::setprecision(std::numeric_limits<float32>::max_digits10) << value;
        }
        else
        {
            stream << std::fixed << std::setprecision(afterpoint) << value;
        }

        return iaString(stream.str().c_str());
    }

    // Converts a floating point number to string.
    iaString iaString::toString(float64 value, int afterpoint)
    {
        std::ostringstream stream;
        if (afterpoint < 0)
        {
            stream << std::setprecision(std::numeric_limits<float64>::max_digits10) << value;
        }
        else
        {
            stream << std::fixed << std::setprecision(afterpoint) << value;
        }

        return iaString(stream.str().c_str());
    }

    bool iaString::toBool(const iaString &text)
    {
        iaString trimmed = toLower(trim(text));

        if (trimmed == "1")
        {
            return true;
        }
        if (trimmed == "0")
        {
            return false;
        }
        if (trimmed == "true")
        {
            return true;
        }
        if (trimmed == "false")
        {
            return false;
        }
        if (trimmed == "on")
        {
            return true;
        }
        if (trimmed == "off")
        {
            return false;
        }

        return false;
    }

    int64 iaString::toInt(const iaString &text)
    {
        int64 integer = 0;
        int64 sign = 1;

        wchar_t character;

        for (int i = 0; i < text.getLength(); ++i)
        {
            character = text[i];
            if (character >= '0' &&
                character <= '9')
            {
                int64 value = static_cast<int64>(character - '0');
                integer *= 10;
                integer += value;
            }
            else if (character == '-' && i == 0)
            {
                sign = -1;
            }
            else
            {
                con_err("invalid integer format " << text);
                return 0;
            }
        }

        return integer * sign;
    }

    uint64 iaString::toUInt(const iaString &text, int base)
    {
        uint64 result = 0;
        wchar_t character;
        uint64 characterValue = 0;

        for (int i = 0; i < text.getLength(); ++i)
        {
            character = text[i];

            if (character >= '0' && character <= '9')
            {
                characterValue = character - '0';
            }
            else if (character >= 'a' && character <= 'f')
            {
                characterValue = character - 'a' + 10;
            }
            else if (character >= 'A' && character <= 'F')
            {
                characterValue = character - 'A' + 10;
            }

            if (characterValue < base)
            {
                result *= base;
                result += characterValue;
            }
            else
            {
                con_err("invalid integer format " << text << " for base " << base);
                return 0;
            }
        }

        return result;
    }

    float64 iaString::toFloat(const iaString &text)
    {
        float64 integer = 0.0;
        float64 part = 0.0;
        float64 sign = 1.0;
        float64 decimals = 1.0;

        bool beforeDecimal = true;
        wchar_t character;

        for (int i = 0; i < text.getLength(); ++i)
        {
            character = text[i];
            if (character >= '0' &&
                character <= '9')
            {
                float64 value = static_cast<float64>(character - '0');

                if (beforeDecimal)
                {
                    integer *= 10.0;
                    integer += value;
                }
                else
                {
                    part *= 10.0;
                    part += value;
                    decimals /= 10.0;
                }
            }
            else if (character == '-' && i == 0)
            {
                sign = -1.0;
            }
            else if (character == '.' && beforeDecimal)
            {
                beforeDecimal = false;
            }
            else
            {
                con_err("invalid floating number format " << text);
                return 0.0;
            }
        }

        return (integer + (part * decimals)) * sign;
    }

    iaString iaString::trimLeft(const iaString &text, const iaString &chars)
    {
        if (text.isEmpty())
        {
            return text;
        }

        int64 start = text.findFirstNotOf(chars.getData());
        return (start == iaString::INVALID_POSITION) ? "" : text.getSubString(start);
    }

    iaString iaString::trimRight(const iaString &text, const iaString &chars)
    {
        if (text.isEmpty())
        {
            return text;
        }

        int64 stop = text.findLastNotOf(chars.getData());
        return (stop == iaString::INVALID_POSITION) ? "" : text.getSubString(0, stop + 1);
    }

    iaString iaString::trim(const iaString &text)
    {
        return trimLeft(trimRight(text));
    }

    iaString iaString::align(const iaString &text, int width, Alignment alignment, wchar_t character)
    {
        if (text.getLength() >= width)
        {
            return text;
        }

        iaString result(character, width);
        int offset = 0;

        switch (alignment)
        {
        case Alignment::Left:
            offset = 0;
            break;

        case Alignment::Right:
            offset = width - text.getLength();
            break;

        case Alignment::Center:
            offset = (width - text.getLength()) / 2;
            break;
        }

        for (int i = 0; i < text.getLength(); ++i)
        {
            result[offset + i] = text[i];
        }

        return result;
    }

    iaString iaString::wildcardToRegex(const iaString &pattern)
    {
        std::wstring regexStr = pattern.getData();

        std::wregex star_replace(L"\\*");
        std::wregex questionmark_replace(L"\\?");
        return iaString(std::regex_replace(std::regex_replace(regexStr, star_replace, L".*"), questionmark_replace, L".").c_str());
    }

    std::string iaString::toStdString(const iaString &text)
    {
        const wchar_t *wideData = text.getData();
        int64 charCount = text.getLength();

        std::string result;
        result.reserve(charCount);

        for (int64 i = 0; i < charCount; ++i)
        {
            result += static_cast<char>(wideData[i]);
        }

        return result;
    }

} // namespace iaux