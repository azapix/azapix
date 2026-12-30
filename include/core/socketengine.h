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

#include <cstdint>

namespace SocketEvent
{
     inline constexpr uint32_t Read = 0x001;
     inline constexpr uint32_t Priority = 0x002;
     inline constexpr uint32_t Write = 0x004;
     inline constexpr uint32_t Error = 0x008;
     inline constexpr uint32_t Hangup = 0x010;
     inline constexpr uint32_t ReadHangup = 0x2000;
}

/* Small event-handler contract shared by azapix socket backends. */

class EventHandler
{
   private:

     int FD = -1;

     uint32_t EventMask = SocketEvent::Read;

   public:

     virtual ~EventHandler() = default;

     virtual void OnEventHandlerRead() = 0;

     virtual void OnEventHandlerWrite()
     {

     }

     virtual void OnEventHandlerError(int ErrorNumber)
     {
          (void)ErrorNumber;
     }

     int GetFD() const
     {
          return FD;
     }

     void SetFD(int Value)
     {
          FD = Value;
     }

     bool HasFD() const
     {
          return FD >= 0;
     }

     uint32_t GetEventMask() const
     {
          return EventMask;
     }

     void SetEventMask(uint32_t Value)
     {
          EventMask = Value;
     }
};

/* Register, modify, remove and dispatch on the event-loop thread. */

class SocketEngine
{
   public:

     static constexpr int MAX_EVENTS = 1024;

     static void Init();
     static void Deinit();
     static bool AddFD(EventHandler *Handler, uint32_t Events = SocketEvent::Read);
     static bool ModifyFD(EventHandler *Handler, uint32_t Events);
     static void DelFD(EventHandler *Handler);
     /* Worker threads may signal after publishing work. Multiple signals can share one event. */

     static bool Wakeup();
     /* The return value includes the wakeup event when present. */

     static int DispatchEvents(int TimeoutMs = 0);
     static int GetEventCount();
     static bool IsInitialized();
};
