/*
 * Azapix - Intelligence without boundaries.
 * https://www.azapix.com
 *
 * Copyright (c) 2026 Carlos F. Ferry <carlos.ferry@gmail.com>
 *
 * SPDX-License-Identifier: MIT
 * See the LICENSE file for full license terms.
 */

#pragma once

#include <memory>

#include "core/forwards.h"
#include "core/instance.h"
#include "core/logmanager.h"
#include "core/memory.h"
#include "core/mmap.h"
#include "core/modules.h"
#include "core/serverstats.h"
#include "core/vocab.h"
#include "models/models.h"
#include "runtime/daemon.h"
#include "runtime/distributedcache.h"
#include "runtime/scheduler.h"
#include "runtime/serverconfig.h"
#include "runtime/timers.h"

/* Global azapix engine instance exported. */

CoreExport extern azapix *Instance;

/*
 * Main azapix class.
 * Coordinates daemon startup, configuration, logging and model serving.
 */

class CoreExport azapix
{
   private:

     /* Open the configured logs and start the daemon */

     bool StartServer();

     /* Prepare the model directory and cache */

     void InitializeCore();

     /* Log the listener address and active log streams */

     void StartupBanner() const;

   public:

     /*
      * The constructor creates Config after Models. Startup validates it on the
      * main thread before startup. Management workers read the resulting settings.
      */

     std::unique_ptr<ServerConfig> Config;

     /*
      * StartServer opens the configured streams before starting the daemon.
      * The daemon owns the log manager and threads share its synchronized writer.
      */

     std::unique_ptr<LogManager> Logs;

     /* The daemon owns these atomic counters and sets their start time in its constructor. */

     ServerStats StatsVal;

     /*
      * Initialize creates the scheduler after Process.Start succeeds. Management
      * handlers borrow it during serving. Queue operations take its internal lock.
      */

     std::unique_ptr<InferenceScheduler> Scheduler;

     /*
      * InitializeCore opens the configured RocksDB cache before module startup.
      * Management handlers borrow it during serving and it synchronizes database access.
      * The pointer is empty when caching is disabled.
      */

     std::unique_ptr<DistributedCache> Cache;

     /* Owned by the instance for the lifetime of the PID lock. */

     std::unique_ptr<Daemon> Process;

     /* Constructor */

     azapix(int argc, char **argv);

     /* Destructor */

     ~azapix();

     /* Initialize the server subsystems */

     bool Initialize();

     /* Handle daemon commands and run the server */

     int Run();

     /* Run a model worker launched by the router */

     static int RunWorker(int argc, char **argv);

     /*
      * The constructor creates the five services below in declaration order.
      * Their ownership stays on the daemon thread.
      */

     /*
      * ModelLoader binds this view to the active context and unbinds it before release.
      * Callers must serialize access with context changes.
      */

     std::unique_ptr<::Memory> Memory;

     /*
      * This mapping owns its file resources. The caller must serialize Open and Close
      * with reads and finish using mapped bytes before closing the mapping.
      */

     std::unique_ptr<::MMap> MMap;

     /* The module manager owns instances and library handles. Each library owns its descriptor.
      * InitializeCore loads modules and runs their startup hooks on the daemon thread. */

     std::unique_ptr<ModuleManager> Modules;

     /*
      * ModelLoader binds this vocabulary view to a model. Tokenization requires
      * the model to remain alive and the binding to remain stable throughout the call.
      */

     std::unique_ptr<::Vocab> Vocab;

     /*
      * The model manager owns the loader and its parameters. Model lifecycle calls
      * must be serialized with users of the borrowed memory and vocabulary views.
      */

     std::unique_ptr<ModelManager> Models;

     /* Created after module startup and joined before module shutdown. */

     std::unique_ptr<::TimerManager> Timers;

     /* A published Instance always owns Config. GetConfig callers must hold a live
      * daemon reference. Parsing the configuration file is a separate startup step. */

     [[nodiscard]] bool HasConfig() const
     {
          return Config != nullptr;
     }

     [[nodiscard]] ServerConfig &GetConfig()
     {
          return *Config;
     }

     [[nodiscard]] const ServerConfig &GetConfig() const
     {
          return *Config;
     }

     [[nodiscard]] InferenceScheduler &GetScheduler()
     {
          return *Scheduler;
     }

     [[nodiscard]] DistributedCache *GetCache()
     {
          return Cache.get();
     }

     [[nodiscard]] bool HasLogs() const
     {
          return Logs != nullptr;
     }

     [[nodiscard]] LogManager &GetLogs()
     {
          return *Logs;
     }
};

int main(int argc, char **argv);
