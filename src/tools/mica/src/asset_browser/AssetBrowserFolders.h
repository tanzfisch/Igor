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


#ifndef ASSET_BROWSER_FOLDERS_H
#define ASSET_BROWSER_FOLDERS_H

#include <igor/igor.h>

#include <filesystem>
#include <utility>
#include <vector>

namespace AssetBrowserFolders
{
    namespace detail
    {
        namespace fs = std::filesystem;

        inline fs::path toPath(const iaString &text)
        {
            return fs::path(text.getData());
        }

        inline iaString toString(const fs::path &path)
        {
            return iaString(path.wstring().c_str());
        }

        inline bool fail(iaString &error, const iaString &message)
        {
            error = message;
            return false;
        }

        inline bool resolve(const iaString &project, const iaString &folder, fs::path &result)
        {
            if (project.isEmpty())
            {
                return false;
            }
            const fs::path relative = toPath(folder);
            if (relative.is_absolute() || relative.has_root_name())
            {
                return false;
            }

            std::error_code ec;
            result = fs::absolute(toPath(project), ec);
            if (ec || !fs::is_directory(result, ec))
            {
                return false;
            }

            for (const auto &part : relative)
            {
                if (part.empty() || part == ".")
                {
                    continue;
                }
                if (part == "..")
                {
                    return false;
                }
                result /= part;
                const auto status = fs::symlink_status(result, ec);
                if (ec || fs::is_symlink(status) || !fs::is_directory(status))
                {
                    return false;
                }
            }

            auto &resources = iResourceManager::getInstance();
            return !resources.isInEngineDataFolder(toString(result));
        }

        inline fs::path normalize(const iaString &text)
        {
            fs::path path = toPath(text).lexically_normal();
            if (!path.empty() && path != path.root_path() && path.filename().empty())
            {
                path = path.parent_path();
            }
            return path;
        }

        inline bool match(const iaString &project, const iaString &resource, const iaString &folder, fs::path &suffix, bool &absolute)
        {
            const fs::path path = normalize(resource);
            const fs::path base = normalize(folder);
            if (path.empty() || base.empty() || base == ".")
            {
                return false;
            }

            absolute = path.is_absolute();
            fs::path relative = path;
            if (absolute)
            {
                std::error_code ec;
                const fs::path root = fs::absolute(toPath(project), ec).lexically_normal();
                relative = path.lexically_relative(root);
                if (ec || relative.empty())
                {
                    return false;
                }
            }

            auto iter = relative.begin();
            for (const auto &part : base)
            {
                if (iter == relative.end() || *iter != part)
                {
                    return false;
                }
                ++iter;
            }
            if (iter == relative.end())
            {
                return false;
            }

            suffix.clear();
            for (; iter != relative.end(); ++iter)
            {
                suffix /= *iter;
            }
            return true;
        }

        inline std::vector<std::pair<iResourceID, fs::path>> affected(const iaString &project, const iaString &folder)
        {
            std::vector<std::pair<iResourceID, fs::path>> result;
            auto &resources = iResourceManager::getInstance();
            for (const auto &id : resources.getDictionaryResourceIDs())
            {
                fs::path suffix;
                bool absolute = false;
                if (match(project, resources.getFilename(id), folder, suffix, absolute))
                {
                    result.emplace_back(id, suffix);
                }
            }
            return result;
        }
    }

    /*! checks whether a name can be used for a single folder

    \param name the folder name
    \returns true if the name is not empty and contains no path separators or control characters
    */
    inline bool isValidName(const iaString &name)
    {
        if (name.isEmpty() || name == iaString(".") || name == iaString(".."))
        {
            return false;
        }

        bool visible = false;
        for (int64 i = 0; i < name.getLength(); ++i)
        {
            const wchar_t c = name[i];
            if (c == L'/' || c == static_cast<wchar_t>(92) || c < 32 || c == 127)
            {
                return false;
            }
            if (c != L' ' && c != 0xa0 && c != 0x3000)
            {
                visible = true;
            }
        }
        return visible && detail::toPath(name).string().size() <= 255;
    }

    /*! creates a subfolder within a project

    \param project absolute project folder
    \param parent parent folder relative to the project, empty for the project root
    \param name name of the new folder
    \param[out] error description of a failure
    \returns true if the folder was created
    */
    inline bool create(const iaString &project, const iaString &parent, const iaString &name, iaString &error)
    {
        error = "";
        if (!isValidName(name))
        {
            return detail::fail(error, "Enter a valid folder name without path separators.");
        }
        std::filesystem::path parentPath;
        if (!detail::resolve(project, parent, parentPath))
        {
            return detail::fail(error, "The parent folder is not a writable project folder.");
        }

        const auto target = parentPath / detail::toPath(name);
        std::error_code ec;
        if (std::filesystem::exists(std::filesystem::symlink_status(target, ec)))
        {
            return detail::fail(error, "A file or folder with this name already exists.");
        }
        ec.clear();
        if (!std::filesystem::create_directory(target, ec) || ec)
        {
            return detail::fail(error, iaString("Could not create the folder: ") + iaString(ec.message().c_str()));
        }
        return true;
    }

    /*! renames a project folder and updates registered resources below it in memory

    \param project absolute project folder
    \param folder folder relative to the project
    \param name new folder name
    \param[out] error description of a failure
    \returns true if the folder was renamed
    */
    inline bool rename(const iaString &project, const iaString &folder, const iaString &name, iaString &error)
    {
        error = "";
        if (!isValidName(name))
        {
            return detail::fail(error, "Enter a valid folder name without path separators.");
        }
        const auto relative = detail::normalize(folder);
        std::filesystem::path source;
        if (relative.empty() || relative == "." || !detail::resolve(project, folder, source))
        {
            return detail::fail(error, "This folder cannot be renamed.");
        }

        const auto newRelative = relative.parent_path() / detail::toPath(name);
        const auto target = source.parent_path() / detail::toPath(name);
        if (source == target)
        {
            return true;
        }

        std::error_code ec;
        if (std::filesystem::exists(std::filesystem::symlink_status(target, ec)))
        {
            return detail::fail(error, "A file or folder with this name already exists.");
        }

        auto &resources = iResourceManager::getInstance();
        const auto entries = detail::affected(project, detail::toString(relative));
        std::vector<std::pair<iResourceID, iaString>> changes;
        for (const auto &entry : entries)
        {
            const iaString oldFilename = resources.getFilename(entry.first);
            std::filesystem::path newFilename = newRelative / entry.second;
            if (detail::toPath(oldFilename).is_absolute())
            {
                newFilename = target / entry.second;
            }
            changes.emplace_back(entry.first, detail::toString(newFilename));

            const iResourceID existing = resources.getResourceID(changes.back().second);
            if (existing.isValid() && existing != entry.first)
            {
                return detail::fail(error, "Another registered asset already uses the new folder name.");
            }
        }
        if (!detail::affected(project, detail::toString(newRelative)).empty())
        {
            return detail::fail(error, "Another registered asset already uses the new folder name.");
        }

        ec.clear();
        std::filesystem::rename(source, target, ec);
        if (ec)
        {
            return detail::fail(error, iaString("Could not rename the folder: ") + iaString(ec.message().c_str()));
        }

        for (const auto &change : changes)
        {
            resources.setFilenameInDictionary(change.first, change.second);
        }
        return true;
    }

    /*! deletes a project folder and its contents and unregisters its resources in memory

    \param project absolute project folder
    \param folder folder relative to the project
    \param[out] error description of a failure
    \returns true if the folder was deleted
    */
    inline bool remove(const iaString &project, const iaString &folder, iaString &error)
    {
        error = "";
        const auto relative = detail::normalize(folder);
        std::filesystem::path target;
        if (relative.empty() || relative == "." || !detail::resolve(project, folder, target))
        {
            return detail::fail(error, "This folder cannot be deleted.");
        }

        auto &resources = iResourceManager::getInstance();
        const auto entries = detail::affected(project, detail::toString(relative));

        std::error_code ec;
        std::filesystem::remove_all(target, ec);

        for (const auto &entry : entries)
        {
            std::error_code existsError;
            if (!ec || !std::filesystem::exists(std::filesystem::symlink_status(target / entry.second, existsError)))
            {
                resources.removeFromDictionary(entry.first);
            }
        }

        if (ec)
        {
            return detail::fail(error, iaString("Could not delete the folder: ") + iaString(ec.message().c_str()));
        }
        return true;
    }
}

#endif
