/*
 * Azapix - Intelligence without boundaries.
 * https://www.azapix.com
 *
 * Copyright (c) 2026 Carlos F. Ferry <carlos.ferry@gmail.com>
 *
 * SPDX-License-Identifier: MIT
 * See the LICENSE file for full license terms.
 */

#include <cstdlib>
#include <exception>
#include <fmt/format.h>
#include <stdexcept>

#include "core/azapix.h"
#include "core/helpers.h"
#include "core/modelcatalog.h"
#include "core/socketengine.h"
#include "runtime/daemon.h"
#include "runtime/exitmanager.h"
#include "runtime/inferencelistener.h"
#include "runtime/management.h"
#include "utils/consolewriter.h"

azapix *Instance = nullptr;

/* Keep the core instance available for the lifetime of the server. */

azapix::azapix(int argc, char **argv)
{
     if (Instance != nullptr)
     {
          throw std::logic_error("An azapix instance is already active");
     }

     StatsVal.Start();
     Memory = std::make_unique<::Memory>();
     MMap = std::make_unique<::MMap>();
     Modules = std::make_unique<ModuleManager>();
     Vocab = std::make_unique<::Vocab>();

     Models = std::make_unique<ModelManager>();
     Config = std::make_unique<ServerConfig>(argc, argv);

     Process = std::make_unique<Daemon>(*Config);

     /* Publish only after every constructor that can throw has succeeded. */

     Instance = this;
}

azapix::~azapix()
{
     if (Timers)
     {
          Timers->Stop();
          Timers.reset();
     }

     Modules->Stop();
     Modules->UnloadAll();
     SocketEngine::Deinit();
     Cache.reset();
     Scheduler.reset();
     Models.reset();

     if (Instance == this)
     {
          Instance = nullptr;
     }
}

/* Control and validation commands never open logs or bind a listener. */

int azapix::Run()
{
     switch (Config->GetAction())
     {
          case DaemonAction::Help:
               ServerConfig::PrintHelp();
               return 0;

          case DaemonAction::Version:
               ServerConfig::PrintVersion();
               return 0;

          case DaemonAction::ListModels:
               return ModelCatalog::List(Config->GetModelDirectory());

          case DaemonAction::Control:
               return Process->Control();

          case DaemonAction::CheckModel:
               return ModelManager::CheckModel(Config->GetCheckModel());

          case DaemonAction::InferenceUrl:
          case DaemonAction::ValidateConfig:
               if (!Config->LoadConfig())
               {
                    throw std::runtime_error(Config->GetError());
               }

               /* tools/test.pl consumes this line before issuing its HTTP checks.
                * Return here so discovery also works while the daemon is stopped.
                */

               if (Config->GetAction() == DaemonAction::InferenceUrl)
               {
                    fmt::print("{}\n", Config->InferenceUrl());
                    return 0;
               }

               ConsoleWriter::WriteStatus("OK", "Configuration is valid " + Config->GetConfigFile().string());
               return 0;

          case DaemonAction::Serve:
               break;
     }

     try
     {
          if (CoreHelpers::ShouldExitLoop())
          {
               return ExitManager::GetExitStatus();
          }

          if (!Initialize())
          {
               /* The child reported that its listener is ready. */

               return 0;
          }

          /* Serve inference requests until the listener shuts down. */

          int Result;

          {
               /* The runtime inserts this argument when it launches a model worker. */

#if defined(_WIN32)
               if (_putenv_s("LLAMA_SERVER_ROUTER_PORT", "") || _putenv_s("LLAMA_APP_CMD", "--internal-model-worker"))
#else
               if (unsetenv("LLAMA_SERVER_ROUTER_PORT") || setenv("LLAMA_APP_CMD", "--internal-model-worker", 1))
#endif
               {
                    throw std::runtime_error("Cannot configure the model worker launch command");
               }

               auto ManagementThread = StartManagementServer(*Config, &Instance->GetScheduler(), Instance->GetCache(), *Modules);

               auto Options = Config->ServerArgs();

               std::vector<char *> Args;

               for (auto &Option : Options)
               {
                    Args.push_back(Option.data());
               }

               Args.push_back(nullptr);

               auto Capture = Logs->CaptureRuntimeLogs();

               Result = RunInferenceListener(static_cast<int>(Options.size()), Args.data(), false, [this]
                                             {
                                                  Process->NotifyReady();
                                             });
          }

          if (CoreHelpers::ShouldExitLoop())
          {
               return ExitManager::GetExitStatus();
          }

          if (Result == 0)
          {
               Instance->Logs->Normal("azapix", "Server stopped.");
          }
          else
          {
               Instance->Logs->Critical("azapix", fmt::format("Server exited with status {}.", Result));
          }

          return Result;
     }
     catch (const std::exception &Error)
     {
          if (HasLogs())
          {
               Instance->Logs->Critical("azapix", std::string(Error.what()) + ".");
          }

          throw;
     }
}
