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

#ifndef ASSET_BROWSER_TEXT_H
#define ASSET_BROWSER_TEXT_H

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace AssetBrowserText
{
    /*! measures the width of a UTF-8 string
     */
    typedef std::function<float(const std::string &)> Measure;

    /*! splits a UTF-8 string into characters, keeping combining marks and joined sequences with the preceding character

    \param text the UTF-8 string
    \returns the characters
    */
    inline std::vector<std::string> splitCharacters(const std::string &text)
    {
        std::vector<std::string> characters;
        bool joinNext = false;
        size_t i = 0;
        while (i < text.size())
        {
            const unsigned char c = static_cast<unsigned char>(text[i]);
            size_t length = 1;
            unsigned int code = c;
            if ((c & 0xe0) == 0xc0)
            {
                length = 2;
                code = c & 0x1f;
            }
            else if ((c & 0xf0) == 0xe0)
            {
                length = 3;
                code = c & 0x0f;
            }
            else if ((c & 0xf8) == 0xf0)
            {
                length = 4;
                code = c & 0x07;
            }

            bool valid = i + length <= text.size();
            for (size_t j = 1; valid && j < length; ++j)
            {
                const unsigned char next = static_cast<unsigned char>(text[i + j]);
                valid = (next & 0xc0) == 0x80;
                code = (code << 6) | (next & 0x3f);
            }
            if (!valid)
            {
                length = 1;
                code = c;
            }

            const bool combining = (code >= 0x0300 && code <= 0x036f) ||
                                   (code >= 0x1ab0 && code <= 0x1aff) ||
                                   (code >= 0x1dc0 && code <= 0x1dff) ||
                                   (code >= 0x20d0 && code <= 0x20ff) ||
                                   (code >= 0xfe00 && code <= 0xfe0f) ||
                                   (code >= 0xfe20 && code <= 0xfe2f) ||
                                   code == 0x200d;
            const std::string character = text.substr(i, length);
            if (!characters.empty() && (combining || joinNext))
            {
                characters.back() += character;
            }
            else
            {
                characters.push_back(character);
            }
            joinNext = code == 0x200d;
            i += length;
        }
        return characters;
    }

    /*! joins a range of characters

    \param characters the characters
    \param begin first character
    \param end character after the last one
    \returns the joined string
    */
    inline std::string join(const std::vector<std::string> &characters, size_t begin, size_t end)
    {
        std::string result;
        for (size_t i = begin; i < end; ++i)
        {
            result += characters[i];
        }
        return result;
    }

    /*! shortens text in the middle, keeping the end and the file extension

    \param text the UTF-8 text to shorten
    \param filename the complete filename that defines the extension
    \param maxWidth maximum width
    \param measure measures text width
    \returns text that fits into maxWidth
    */
    inline std::string ellipsizeMiddle(const std::string &text, const std::string &filename, float maxWidth, const Measure &measure)
    {
        if (measure(text) <= maxWidth)
        {
            return text;
        }
        if (measure("...") > maxWidth)
        {
            return "";
        }

        const auto characters = splitCharacters(text);
        const size_t count = characters.size();
        size_t minimumSuffix = 0;
        const size_t dot = filename.find_last_of('.');
        if (dot != std::string::npos && dot > 0 && dot + 1 < filename.size())
        {
            const std::string extension = filename.substr(dot);
            if (text.size() >= extension.size() &&
                text.compare(text.size() - extension.size(), extension.size(), extension) == 0)
            {
                minimumSuffix = splitCharacters(extension).size();
            }
        }
        if (minimumSuffix > count || measure("..." + join(characters, count - minimumSuffix, count)) > maxWidth)
        {
            minimumSuffix = 0;
        }

        size_t prefix = 0;
        size_t suffix = minimumSuffix;
        bool addPrefix = true;
        bool prefixDone = false;
        bool suffixDone = false;
        while (prefix + suffix < count && !(prefixDone && suffixDone))
        {
            if (addPrefix && prefixDone)
            {
                addPrefix = false;
            }
            else if (!addPrefix && suffixDone)
            {
                addPrefix = true;
            }

            if (addPrefix)
            {
                const std::string candidate = join(characters, 0, prefix + 1) + "..." + join(characters, count - suffix, count);
                if (measure(candidate) <= maxWidth)
                {
                    ++prefix;
                }
                else
                {
                    prefixDone = true;
                }
            }
            else
            {
                const std::string candidate = join(characters, 0, prefix) + "..." + join(characters, count - suffix - 1, count);
                if (measure(candidate) <= maxWidth)
                {
                    ++suffix;
                }
                else
                {
                    suffixDone = true;
                }
            }
            addPrefix = !addPrefix;
        }
        return join(characters, 0, prefix) + "..." + join(characters, count - suffix, count);
    }

    /*! wraps a filename into a limited number of lines

    Prefers line breaks after '_', '-', and spaces and before '.', and otherwise breaks between characters.
    The last line is shortened in the middle if the filename still doesn't fit.

    \param filename the UTF-8 filename
    \param maxWidth maximum width of each line
    \param maxLines maximum number of lines
    \param measure measures text width
    \returns the wrapped lines
    */
    inline std::vector<std::string> wrapFilename(const std::string &filename, float maxWidth, size_t maxLines, const Measure &measure)
    {
        std::vector<std::string> lines;
        if (filename.empty() || maxLines == 0)
        {
            return lines;
        }

        const auto characters = splitCharacters(filename);
        size_t start = 0;
        while (start < characters.size())
        {
            const std::string remaining = join(characters, start, characters.size());
            if (measure(remaining) <= maxWidth)
            {
                lines.push_back(remaining);
                break;
            }
            if (lines.size() + 1 == maxLines)
            {
                lines.push_back(ellipsizeMiddle(remaining, filename, maxWidth, measure));
                break;
            }

            size_t end = start;
            size_t preferred = start;
            while (end < characters.size() && measure(join(characters, start, end + 1)) <= maxWidth)
            {
                ++end;
            }
            for (size_t i = start + 1; i <= end && i < characters.size(); ++i)
            {
                const std::string &previous = characters[i - 1];
                if (previous == "_" || previous == "-" || previous == " " || characters[i] == ".")
                {
                    preferred = i;
                }
            }
            if (preferred > start)
            {
                end = preferred;
            }
            if (end == start)
            {
                ++end;
            }
            lines.push_back(join(characters, start, end));
            start = end;
        }
        return lines;
    }
}

#endif
