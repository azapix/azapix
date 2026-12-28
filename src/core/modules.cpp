
#include <algorithm>
#include <stdexcept>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "core/azapix.h"
#include "core/modules.h"


/* Unload every module before the manager is destroyed. */

ModuleManager::~ModuleManager()
{
     Stop();
     UnloadAll();
}


/* Return the last manager diagnostic. */

const std::string &ModuleManager::GetError() const
{
     return ErrorMessage;
}

/* Copy module names without exposing native handles to callers. */

std::vector<std::string> ModuleManager::GetNames() const
{
     std::vector<std::string> Names;
     for (const LoadedModule &ModuleValue : Loaded)
     {
          Names.emplace_back(ModuleValue.Instance->GetName());
     }

     return Names;
}

