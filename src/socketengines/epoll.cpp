#include <cerrno>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <vector>

#if !defined(_WIN32)

#include <unistd.h>

#endif

#include "core/socketengine.h"

int SocketEngine::EpollFD = -1;
