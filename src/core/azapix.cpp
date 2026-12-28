
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "core/azapix.h"

azapix::azapix(int argc, char **argv)
{
     /* 
      * Publish the process instance before constructing subsystems.  
      * mirrors hlquery and lets constructors or callbacks reach the o
      */

     Instance = this;
     StatsVal.Start();
     Model = std::make_unique<ModelLoader>();
     Config = std::make_unique<ServerConfig>(argc, argv);
}

azapix::~azapix()
{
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

