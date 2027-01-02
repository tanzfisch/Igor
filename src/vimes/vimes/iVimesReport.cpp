// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <vimes/iVimesReport.h>

#include <json.hpp>

#include <iomanip>
#include <sstream>

using json = nlohmann::json;

namespace igor
{
    uint32 iVimesPartReport::getErrorCount() const
    {
        uint32 count = 0;
        for (const auto &f : _findings)
        {
            if (!f._suppressed && f._severity == iVimesSeverity::Error)
            {
                ++count;
            }
        }
        return count;
    }

    uint32 iVimesPartReport::getWarningCount() const
    {
        uint32 count = 0;
        for (const auto &f : _findings)
        {
            if (!f._suppressed && f._severity == iVimesSeverity::Warning)
            {
                ++count;
            }
        }
        return count;
    }

    uint32 iVimesPartReport::getSuppressedCount() const
    {
        uint32 count = 0;
        for (const auto &f : _findings)
        {
            if (f._suppressed)
            {
                ++count;
            }
        }
        return count;
    }

    bool iVimesPartReport::hasFinding(iVimesCheckID checkID) const
    {
        for (const auto &f : _findings)
        {
            if (!f._suppressed && f._checkID == checkID)
            {
                return true;
            }
        }
        return false;
    }

    uint32 iVimesReport::getErrorCount() const
    {
        uint32 count = 0;
        for (const auto &part : _parts)
        {
            count += part.getErrorCount();
        }
        return count;
    }

    uint32 iVimesReport::getWarningCount() const
    {
        uint32 count = 0;
        for (const auto &part : _parts)
        {
            count += part.getWarningCount();
        }
        return count;
    }

    uint32 iVimesReport::getSuppressedCount() const
    {
        uint32 count = 0;
        for (const auto &part : _parts)
        {
            count += part.getSuppressedCount();
        }
        return count;
    }

    bool iVimesReport::isClean(bool failOnWarnings) const
    {
        if (getErrorCount() > 0)
        {
            return false;
        }
        if (failOnWarnings && getWarningCount() > 0)
        {
            return false;
        }
        return true;
    }

    bool iVimesReport::hasFinding(iVimesCheckID checkID) const
    {
        for (const auto &part : _parts)
        {
            if (part.hasFinding(checkID))
            {
                return true;
            }
        }
        return false;
    }

    std::string iVimesReport::formatText() const
    {
        std::ostringstream out;
        out << "Vimes report: " << (_assetName.isEmpty() ? "<unnamed>" : vimesToUtf8(_assetName)) << "\n";
        if (!_sidecarPath.isEmpty())
        {
            out << "Sidecar: " << vimesToUtf8(_sidecarPath) << "\n";
        }
        out << "Parts: " << _parts.size()
            << " | Errors: " << getErrorCount()
            << " | Warnings: " << getWarningCount()
            << " | Suppressed: " << getSuppressedCount() << "\n";

        for (const auto &part : _parts)
        {
            out << "  Part '" << vimesToUtf8(part._partName) << "'"
                << " (" << part._vertexCount << " verts, "
                << part._triangleCount << " tris, "
                << part._componentCount << " components)\n";

            if (part._findings.empty())
            {
                out << "    OK\n";
                continue;
            }

            for (const auto &f : part._findings)
            {
                out << "    [";
                if (f._suppressed)
                {
                    out << "SUPPRESSED ";
                }
                out << vimesSeverityToString(f._severity) << "] "
                    << vimesCheckIDToString(f._checkID) << ": "
                    << vimesToUtf8(f._message);

                if (!f._elementIndices.empty())
                {
                    out << " (elements: ";
                    const size_t showCount = std::min<size_t>(f._elementIndices.size(), 8);
                    for (size_t i = 0; i < showCount; ++i)
                    {
                        if (i > 0)
                        {
                            out << ", ";
                        }
                        out << f._elementIndices[i];
                    }
                    if (f._elementIndices.size() > showCount)
                    {
                        out << ", ... +" << (f._elementIndices.size() - showCount) << " more";
                    }
                    out << ")";
                }

                if (f._suppressed && !f._suppressionReason.isEmpty())
                {
                    out << " [reason: " << vimesToUtf8(f._suppressionReason) << "]";
                }

                out << "\n";
            }
        }

        return out.str();
    }

    std::string iVimesReport::toJson(bool failOnWarnings) const
    {
        json root;
        root["asset"] = vimesToUtf8(_assetName);
        if (!_sidecarPath.isEmpty())
        {
            root["sidecar"] = vimesToUtf8(_sidecarPath);
        }
        root["clean"] = isClean(failOnWarnings);
        root["summary"] = {
            {"parts", _parts.size()},
            {"errors", getErrorCount()},
            {"warnings", getWarningCount()},
            {"suppressed", getSuppressedCount()}};

        json partsJson = json::array();
        for (const auto &part : _parts)
        {
            json partJson;
            partJson["name"] = vimesToUtf8(part._partName);
            partJson["vertices"] = part._vertexCount;
            partJson["triangles"] = part._triangleCount;
            partJson["components"] = part._componentCount;

            json findingsJson = json::array();
            for (const auto &f : part._findings)
            {
                json fj;
                fj["check"] = vimesCheckIDToString(f._checkID);
                fj["severity"] = vimesSeverityToString(f._severity);
                fj["message"] = vimesToUtf8(f._message);
                fj["suppressed"] = f._suppressed;
                if (f._suppressed && !f._suppressionReason.isEmpty())
                {
                    fj["suppressionReason"] = vimesToUtf8(f._suppressionReason);
                }

                const size_t maxElements = 64;
                json elems = json::array();
                for (size_t i = 0; i < std::min(f._elementIndices.size(), maxElements); ++i)
                {
                    elems.push_back(f._elementIndices[i]);
                }
                fj["elements"] = elems;
                fj["elementCount"] = f._elementIndices.size();

                json positions = json::array();
                for (size_t i = 0; i < std::min(f._positions.size(), maxElements); ++i)
                {
                    positions.push_back({f._positions[i]._x, f._positions[i]._y, f._positions[i]._z});
                }
                fj["positions"] = positions;

                findingsJson.push_back(fj);
            }

            partJson["findings"] = findingsJson;
            partsJson.push_back(partJson);
        }

        root["parts"] = partsJson;
        return root.dump(2);
    }
}
