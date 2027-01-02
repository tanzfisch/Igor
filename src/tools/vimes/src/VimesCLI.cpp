// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "VimesCLI.h"

#include <igor/entities/iEntitySystemModule.h>
#include <igor/renderer/iRenderer.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/model/iModel.h>
#include <igor/system/iTimer.h>

#include <iaux/iaux.h>
#include <iaux/system/iaConsole.h>
#include <iaux/system/iaPath.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace igor
{
    namespace
    {
        struct HeadlessModelGuard
        {
            std::wstreambuf *_savedWcout = nullptr;

            HeadlessModelGuard()
            {
                _savedWcout = std::wcout.rdbuf(nullptr);
                iaux::startup();
                iaConsole::getInstance().setLogLevel(iaLogLevel::Fatal);
                iTimer::createInstance();
                iConfig::createInstance();
                iRenderer::createInstance();
                iResourceManager::createInstance();
                iEntitySystemModule::createInstance();
            }

            ~HeadlessModelGuard()
            {
                iEntitySystemModule::destroyInstance();
                iResourceManager::destroyInstance();
                iRenderer::destroyInstance();
                iConfig::destroyInstance();
                iTimer::destroyInstance();
                iaux::shutdown();
                std::wcout.rdbuf(_savedWcout);
            }
        };
    }

    void VimesCLI::printUsage()
    {
        std::cout
            << "Usage: vimes <model> [options]\n"
            << "Options:\n"
            << "  --json                    Output report as JSON\n"
            << "  --config <file>           Load JSON configuration file\n"
            << "  --sidecar <file>          Load explicit sidecar exceptions JSON file\n"
            << "  --no-sidecar              Disable auto-detection of <model>.vimes.json\n"
            << "  --threshold-gap-mm <N>    Override floating-parts gap threshold in mm\n"
            << "  --fail-on-warnings        Exit non-zero on warnings as well as errors\n"
            << "  -h, --help                Show this help message\n";
    }

    bool VimesCLI::parseArgs(int argc, char *argv[], int &outExitCode)
    {
        if (argc < 2)
        {
            printUsage();
            outExitCode = 2;
            return false;
        }

        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i];
            if (arg == "-h" || arg == "--help")
            {
                printUsage();
                outExitCode = 0;
                return false;
            }
            if (arg == "--json")
            {
                _jsonOutput = true;
            }
            else if (arg == "--no-sidecar")
            {
                _noSidecar = true;
            }
            else if (arg == "--fail-on-warnings")
            {
                _failOnWarningsOverride = true;
            }
            else if (arg == "--config")
            {
                if (i + 1 >= argc)
                {
                    std::cerr << "error: --config requires a file path\n";
                    outExitCode = 2;
                    return false;
                }
                _configPath = iaString(argv[++i]);
            }
            else if (arg == "--sidecar")
            {
                if (i + 1 >= argc)
                {
                    std::cerr << "error: --sidecar requires a file path\n";
                    outExitCode = 2;
                    return false;
                }
                _sidecarPath = iaString(argv[++i]);
            }
            else if (arg == "--threshold-gap-mm")
            {
                if (i + 1 >= argc)
                {
                    std::cerr << "error: --threshold-gap-mm requires a numeric value\n";
                    outExitCode = 2;
                    return false;
                }
                char *endPtr = nullptr;
                const char *valStr = argv[++i];
                const double val = std::strtod(valStr, &endPtr);
                if (endPtr == valStr || *endPtr != '\0' || val < 0.0)
                {
                    std::cerr << "error: invalid --threshold-gap-mm value: " << valStr << "\n";
                    outExitCode = 2;
                    return false;
                }
                _hasGapThresholdOverride = true;
                _gapThresholdMm = val;
            }
            else if (!arg.empty() && arg[0] == '-')
            {
                std::cerr << "error: unknown option: " << arg << "\n";
                outExitCode = 2;
                return false;
            }
            else if (_modelPath.isEmpty())
            {
                _modelPath = iaString(arg.c_str());
            }
            else
            {
                std::cerr << "error: unexpected argument: " << arg << "\n";
                outExitCode = 2;
                return false;
            }
        }

        if (_modelPath.isEmpty())
        {
            std::cerr << "error: missing model path\n";
            outExitCode = 2;
            return false;
        }

        return true;
    }

    int VimesCLI::run(int argc, char *argv[])
    {
        int earlyExit = 0;
        if (!parseArgs(argc, argv, earlyExit))
        {
            return earlyExit;
        }

        iVimesConfig config;
        if (!_configPath.isEmpty())
        {
            iaString errMsg;
            if (!config.loadFromFile(_configPath, &errMsg))
            {
                std::cerr << "error: failed to load config: " << vimesToUtf8(errMsg) << "\n";
                return 2;
            }
        }

        if (_hasGapThresholdOverride)
        {
            config._floatingPartGapThresholdMm = _gapThresholdMm;
        }
        if (_failOnWarningsOverride)
        {
            config._failOnWarnings = true;
        }

        iVimesSidecar sidecar;
        iaString sidecarFile = _sidecarPath;
        if (sidecarFile.isEmpty() && !_noSidecar)
        {
            sidecarFile = iVimesSidecar::findSidecarPath(_modelPath);
        }
        if (!sidecarFile.isEmpty())
        {
            iaString errMsg;
            if (!sidecar.loadFromFile(sidecarFile, &errMsg))
            {
                std::cerr << "error: failed to load sidecar: " << vimesToUtf8(errMsg) << "\n";
                return 2;
            }
        }

        HeadlessModelGuard guard;

        iParameters parameters({{IGOR_RESOURCE_PARAM_SOURCE, _modelPath},
                                {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                                {IGOR_RESOURCE_PARAM_JOIN_VERTICES, false},
                                {IGOR_RESOURCE_PARAM_GENERATE, true},
                                {IGOR_RESOURCE_PARAM_KEEP_MESH, true},
                                {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});

        iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(parameters);
        if (model == nullptr || !model->isValid())
        {
            std::cerr << "error: failed to load model: " << vimesToUtf8(_modelPath) << "\n";
            return 2;
        }

        iVimesReport report = iVimes::inspect(model, config, sidecar);
        report._assetName = _modelPath;

        if (_jsonOutput)
        {
            std::cout << report.toJson(config._failOnWarnings) << "\n";
        }
        else
        {
            std::cout << report.formatText();
        }

        model.reset();
        return report.isClean(config._failOnWarnings) ? 0 : 1;
    }
}
