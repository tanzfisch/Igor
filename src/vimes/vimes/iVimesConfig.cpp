// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <vimes/iVimesConfig.h>

#include <iaux/system/iaPath.h>
#include <json.hpp>

#include <fstream>
#include <sstream>

using json = nlohmann::json;

namespace igor
{
    std::string vimesToUtf8(const iaString &text)
    {
        if (text.isEmpty())
        {
            return std::string();
        }
        const int64 bufSize = static_cast<int64>(text.getLength()) * 4 + 8;
        std::vector<char> buf(static_cast<size_t>(bufSize), '\0');
        text.getData(buf.data(), bufSize);
        return std::string(buf.data());
    }

    const char *vimesCheckIDToString(iVimesCheckID checkID)
    {
        switch (checkID)
        {
        case iVimesCheckID::InwardFaces:
            return "inward_faces";
        case iVimesCheckID::NormalWindingMismatch:
            return "normal_winding_mismatch";
        case iVimesCheckID::OpenEdges:
            return "open_edges";
        case iVimesCheckID::NonManifoldEdges:
            return "non_manifold_edges";
        case iVimesCheckID::DegenerateTriangles:
            return "degenerate_triangles";
        case iVimesCheckID::FloatingParts:
            return "floating_parts";
        case iVimesCheckID::MirroredUVs:
            return "mirrored_uvs";
        }
        return "unknown";
    }

    bool vimesCheckIDFromString(const iaString &name, iVimesCheckID &outCheckID)
    {
        if (name == "inward_faces")
        {
            outCheckID = iVimesCheckID::InwardFaces;
            return true;
        }
        if (name == "normal_winding_mismatch")
        {
            outCheckID = iVimesCheckID::NormalWindingMismatch;
            return true;
        }
        if (name == "open_edges")
        {
            outCheckID = iVimesCheckID::OpenEdges;
            return true;
        }
        if (name == "non_manifold_edges")
        {
            outCheckID = iVimesCheckID::NonManifoldEdges;
            return true;
        }
        if (name == "degenerate_triangles")
        {
            outCheckID = iVimesCheckID::DegenerateTriangles;
            return true;
        }
        if (name == "floating_parts")
        {
            outCheckID = iVimesCheckID::FloatingParts;
            return true;
        }
        if (name == "mirrored_uvs")
        {
            outCheckID = iVimesCheckID::MirroredUVs;
            return true;
        }
        return false;
    }

    const char *vimesSeverityToString(iVimesSeverity severity)
    {
        switch (severity)
        {
        case iVimesSeverity::Info:
            return "info";
        case iVimesSeverity::Warning:
            return "warning";
        case iVimesSeverity::Error:
            return "error";
        }
        return "error";
    }

    bool vimesSeverityFromString(const iaString &name, iVimesSeverity &outSeverity)
    {
        if (name == "info")
        {
            outSeverity = iVimesSeverity::Info;
            return true;
        }
        if (name == "warning")
        {
            outSeverity = iVimesSeverity::Warning;
            return true;
        }
        if (name == "error")
        {
            outSeverity = iVimesSeverity::Error;
            return true;
        }
        return false;
    }

    const char *vimesUVMirrorModeToString(iVimesUVMirrorMode mode)
    {
        switch (mode)
        {
        case iVimesUVMirrorMode::ExpectedNegative:
            return "expected_negative";
        case iVimesUVMirrorMode::ExpectedPositive:
            return "expected_positive";
        case iVimesUVMirrorMode::MixedOnly:
            return "mixed_only";
        }
        return "expected_negative";
    }

    bool vimesUVMirrorModeFromString(const iaString &name, iVimesUVMirrorMode &outMode)
    {
        if (name == "expected_negative")
        {
            outMode = iVimesUVMirrorMode::ExpectedNegative;
            return true;
        }
        if (name == "expected_positive")
        {
            outMode = iVimesUVMirrorMode::ExpectedPositive;
            return true;
        }
        if (name == "mixed_only")
        {
            outMode = iVimesUVMirrorMode::MixedOnly;
            return true;
        }
        return false;
    }

    iVimesConfig::iVimesConfig()
    {
        _enabledChecks[iVimesCheckID::InwardFaces] = true;
        _enabledChecks[iVimesCheckID::NormalWindingMismatch] = true;
        _enabledChecks[iVimesCheckID::OpenEdges] = true;
        _enabledChecks[iVimesCheckID::NonManifoldEdges] = true;
        _enabledChecks[iVimesCheckID::DegenerateTriangles] = true;
        _enabledChecks[iVimesCheckID::FloatingParts] = true;
        _enabledChecks[iVimesCheckID::MirroredUVs] = true;

        _severities[iVimesCheckID::InwardFaces] = iVimesSeverity::Error;
        _severities[iVimesCheckID::NormalWindingMismatch] = iVimesSeverity::Error;
        _severities[iVimesCheckID::OpenEdges] = iVimesSeverity::Warning;
        _severities[iVimesCheckID::NonManifoldEdges] = iVimesSeverity::Error;
        _severities[iVimesCheckID::DegenerateTriangles] = iVimesSeverity::Warning;
        _severities[iVimesCheckID::FloatingParts] = iVimesSeverity::Error;
        _severities[iVimesCheckID::MirroredUVs] = iVimesSeverity::Error;
    }

    bool iVimesConfig::isCheckEnabled(iVimesCheckID checkID) const
    {
        auto it = _enabledChecks.find(checkID);
        return it == _enabledChecks.end() ? true : it->second;
    }

    void iVimesConfig::setCheckEnabled(iVimesCheckID checkID, bool enabled)
    {
        _enabledChecks[checkID] = enabled;
    }

    iVimesSeverity iVimesConfig::getSeverity(iVimesCheckID checkID) const
    {
        auto it = _severities.find(checkID);
        return it == _severities.end() ? iVimesSeverity::Error : it->second;
    }

    void iVimesConfig::setSeverity(iVimesCheckID checkID, iVimesSeverity severity)
    {
        _severities[checkID] = severity;
    }

    static bool readWholeFile(const iaString &filename, std::string &outContent, iaString *errorMessage)
    {
        char pathBuf[4096];
        filename.getData(pathBuf, sizeof(pathBuf));
        std::ifstream file(pathBuf);
        if (!file.is_open())
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = iaString("failed to open file: ") + filename;
            }
            return false;
        }
        std::ostringstream ss;
        ss << file.rdbuf();
        outContent = ss.str();
        return true;
    }

    bool iVimesConfig::loadFromFile(const iaString &filename, iaString *errorMessage)
    {
        std::string content;
        if (!readWholeFile(filename, content, errorMessage))
        {
            return false;
        }
        return loadFromJsonString(iaString(content.c_str()), errorMessage);
    }

    bool iVimesConfig::loadFromJsonString(const iaString &jsonText, iaString *errorMessage)
    {
        try
        {
            std::string utf8 = vimesToUtf8(jsonText);
            json root = json::parse(utf8);
            if (!root.is_object())
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = "config root must be a JSON object";
                }
                return false;
            }

            if (root.contains("failOnWarnings") && root["failOnWarnings"].is_boolean())
            {
                _failOnWarnings = root["failOnWarnings"].get<bool>();
            }
            if (root.contains("floatingPartGapThresholdMm") && root["floatingPartGapThresholdMm"].is_number())
            {
                _floatingPartGapThresholdMm = root["floatingPartGapThresholdMm"].get<float64>();
            }
            if (root.contains("positionWeldEpsilon") && root["positionWeldEpsilon"].is_number())
            {
                _positionWeldEpsilon = root["positionWeldEpsilon"].get<float64>();
            }
            if (root.contains("degenerateAreaEpsilon") && root["degenerateAreaEpsilon"].is_number())
            {
                _degenerateAreaEpsilon = root["degenerateAreaEpsilon"].get<float64>();
            }
            if (root.contains("normalWindingMinDot") && root["normalWindingMinDot"].is_number())
            {
                _normalWindingMinDot = root["normalWindingMinDot"].get<float64>();
            }
            if (root.contains("uvAreaEpsilon") && root["uvAreaEpsilon"].is_number())
            {
                _uvAreaEpsilon = root["uvAreaEpsilon"].get<float64>();
            }
            if (root.contains("uvMirrorMode") && root["uvMirrorMode"].is_string())
            {
                iVimesUVMirrorMode mode;
                const std::string modeStr = root["uvMirrorMode"].get<std::string>();
                if (!vimesUVMirrorModeFromString(iaString(modeStr.c_str()), mode))
                {
                    if (errorMessage != nullptr)
                    {
                        *errorMessage = iaString("unknown uvMirrorMode: ") + modeStr.c_str();
                    }
                    return false;
                }
                _uvMirrorMode = mode;
            }
            if (root.contains("checks") && root["checks"].is_object())
            {
                for (auto it = root["checks"].begin(); it != root["checks"].end(); ++it)
                {
                    iVimesCheckID checkID;
                    if (!vimesCheckIDFromString(iaString(it.key().c_str()), checkID))
                    {
                        if (errorMessage != nullptr)
                        {
                            *errorMessage = iaString("unknown check id: ") + it.key().c_str();
                        }
                        return false;
                    }
                    if (it.value().is_boolean())
                    {
                        _enabledChecks[checkID] = it.value().get<bool>();
                    }
                    else if (it.value().is_object())
                    {
                        if (it.value().contains("enabled") && it.value()["enabled"].is_boolean())
                        {
                            _enabledChecks[checkID] = it.value()["enabled"].get<bool>();
                        }
                        if (it.value().contains("severity") && it.value()["severity"].is_string())
                        {
                            iVimesSeverity sev;
                            const std::string sevStr = it.value()["severity"].get<std::string>();
                            if (!vimesSeverityFromString(iaString(sevStr.c_str()), sev))
                            {
                                if (errorMessage != nullptr)
                                {
                                    *errorMessage = iaString("unknown severity: ") + sevStr.c_str();
                                }
                                return false;
                            }
                            _severities[checkID] = sev;
                        }
                    }
                }
            }
            return true;
        }
        catch (const std::exception &e)
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = iaString("JSON parse error: ") + e.what();
            }
            return false;
        }
    }

    bool iVimesException::matches(iVimesCheckID checkID, const iaString &partName) const
    {
        const iaString checkName(vimesCheckIDToString(checkID));
        if (_check != "*" && _check != checkName)
        {
            return false;
        }
        if (!_part.isEmpty() && _part != "*" && _part != partName)
        {
            return false;
        }
        return true;
    }

    const iVimesException *iVimesSidecar::findMatch(iVimesCheckID checkID, const iaString &partName) const
    {
        for (const auto &ex : _exceptions)
        {
            if (ex.matches(checkID, partName))
            {
                return &ex;
            }
        }
        return nullptr;
    }

    bool iVimesSidecar::loadFromFile(const iaString &filename, iaString *errorMessage)
    {
        std::string content;
        if (!readWholeFile(filename, content, errorMessage))
        {
            return false;
        }
        _sourcePath = filename;
        return loadFromJsonString(iaString(content.c_str()), errorMessage);
    }

    bool iVimesSidecar::loadFromJsonString(const iaString &jsonText, iaString *errorMessage)
    {
        try
        {
            std::string utf8 = vimesToUtf8(jsonText);
            json root = json::parse(utf8);
            if (!root.is_object())
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = "sidecar root must be a JSON object";
                }
                return false;
            }

            _exceptions.clear();

            if (root.contains("exceptions"))
            {
                if (!root["exceptions"].is_array())
                {
                    if (errorMessage != nullptr)
                    {
                        *errorMessage = "sidecar 'exceptions' must be an array";
                    }
                    return false;
                }

                for (const auto &entry : root["exceptions"])
                {
                    if (!entry.is_object() || !entry.contains("check") || !entry["check"].is_string())
                    {
                        if (errorMessage != nullptr)
                        {
                            *errorMessage = "each sidecar exception must be an object with a string 'check' field";
                        }
                        return false;
                    }

                    iVimesException ex;
                    const std::string checkStr = entry["check"].get<std::string>();
                    if (checkStr != "*")
                    {
                        iVimesCheckID parsedCheck;
                        if (!vimesCheckIDFromString(iaString(checkStr.c_str()), parsedCheck))
                        {
                            if (errorMessage != nullptr)
                            {
                                *errorMessage = iaString("unknown check id in sidecar: ") + checkStr.c_str();
                            }
                            return false;
                        }
                    }
                    ex._check = iaString(checkStr.c_str());

                    if (entry.contains("part") && entry["part"].is_string())
                    {
                        ex._part = iaString(entry["part"].get<std::string>().c_str());
                    }
                    if (entry.contains("reason") && entry["reason"].is_string())
                    {
                        ex._reason = iaString(entry["reason"].get<std::string>().c_str());
                    }

                    _exceptions.push_back(ex);
                }
            }

            return true;
        }
        catch (const std::exception &e)
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = iaString("JSON parse error: ") + e.what();
            }
            return false;
        }
    }

    static bool fileExistsOnDisk(const iaString &path)
    {
        char buf[4096];
        path.getData(buf, sizeof(buf));
        std::ifstream f(buf);
        return f.good();
    }

    iaString iVimesSidecar::findSidecarPath(const iaString &modelPath)
    {
        const iaString parent = iaPath::getParentPath(modelPath);
        const iaString stem = iaPath::getStem(modelPath);

        iaString stemCandidate;
        if (parent.isEmpty())
        {
            stemCandidate = stem + ".vimes.json";
        }
        else
        {
            stemCandidate = parent + "/" + stem + ".vimes.json";
        }
        if (fileExistsOnDisk(stemCandidate))
        {
            return stemCandidate;
        }

        const iaString fullCandidate = modelPath + ".vimes.json";
        if (fileExistsOnDisk(fullCandidate))
        {
            return fullCandidate;
        }

        return iaString();
    }
}
