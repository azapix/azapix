/*
 * Azapix - Intelligence without boundaries.
 * https://www.azapix.com
 *
 * Copyright (c) 2025 - 2027 Carlos F. Ferry <carlos.ferry@gmail.com>
 *
 * SPDX-License-Identifier: MIT
 * See the LICENSE file for full license terms.
 */

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct SchedulerConfig
{
     std::size_t MaxActiveRequests = 1;

     std::size_t MaxBatchRequests = 8;

     std::size_t TokenBudget = 0;

     bool Preemption = true;
};

enum class SchedulerRequestState
{
     Queued,
     Running,
     Paused,
     Completed,
     Cancelled,
     Expired,
};

struct SchedulerRequest
{
     std::string Id;

     std::string Tenant;

     std::string Snapshot;

     int Priority = 0;

     std::uint64_t Sequence = 0;

     std::uint32_t EstimatedTokens = 0;

     std::uint32_t GeneratedTokens = 0;

     std::chrono::steady_clock::time_point EnqueuedAt;

     std::optional<std::chrono::steady_clock::time_point> Deadline;

     SchedulerRequestState State = SchedulerRequestState::Queued;
};

struct SchedulerSnapshot
{
     std::size_t Queued = 0;

     std::size_t Running = 0;

     std::size_t Paused = 0;

     std::size_t Completed = 0;

     std::size_t Cancelled = 0;

     std::size_t Expired = 0;

     std::size_t TotalSubmitted = 0;

     std::size_t TotalDispatched = 0;

     std::uint64_t QueueWaitMilliseconds = 0;

     std::uint64_t QueueWaitP95Milliseconds = 0;

     std::uint64_t QueueWaitP99Milliseconds = 0;
};

class InferenceScheduler
{
   private:

     mutable std::mutex Mutex;

     std::vector<SchedulerRequest> Requests;

     std::size_t MaxActive = 1;

     std::size_t MaxBatch = 1;

     std::size_t DefaultTokenBudget = 0;

     bool PreemptionEnabled = true;

     std::uint64_t NextSequence = 1;

     std::size_t TotalSubmitted = 0;

     std::size_t TotalDispatched = 0;

     std::uint64_t TotalQueueWaitMilliseconds = 0;

     std::deque<std::uint64_t> QueueWaitSamples;

     std::size_t MaxHistory = 4096;

     static bool IsTerminal(SchedulerRequestState State);
     static std::int64_t Score(const SchedulerRequest &Request,
                               std::chrono::steady_clock::time_point Now);
     void ExpireRequests(std::chrono::steady_clock::time_point Now);
     void PruneTerminalRequests();
     SchedulerRequest *Find(const std::string &Id);
     const SchedulerRequest *Find(const std::string &Id) const;

   public:

     explicit InferenceScheduler(const SchedulerConfig &Settings);

     explicit InferenceScheduler(std::size_t MaxActiveRequests = 1,
                                 std::size_t MaxBatchRequests = 1, std::size_t TokenBudget = 0,

                                 bool EnablePreemption = true);

     bool Enqueue(const std::string &Id, const std::string &Tenant, int Priority,
                  std::uint32_t EstimatedTokens,

                  std::optional<std::chrono::milliseconds> DeadlineFromNow = std::nullopt);

     std::vector<std::string> AcquireBatch(std::size_t TokenBudget = 0);
     std::optional<std::string> PreemptLowestPriority();

     bool Pause(const std::string &Id, const std::string &Snapshot);

     bool Resume(const std::string &Id);

     bool Complete(const std::string &Id);

     bool Cancel(const std::string &Id);

     bool UpdateGeneratedTokens(const std::string &Id, std::uint32_t Tokens);

     std::optional<SchedulerRequest> GetRequest(const std::string &Id) const;

     SchedulerSnapshot GetSnapshot() const;
};
