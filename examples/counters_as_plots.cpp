// Copyright (c) 2026 Vansh Dobhal
//
// SPDX-License-Identifier: BSL-1.0
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Performance counters as Tracy plots.
//
// HPX sends the performance counters that it prints to Tracy as plots, one
// plot per counter, named with the full counter name. Run, for example:
//
//   ./counters_as_plots \
//       --hpx:print-counter=/threads{locality#0/total}/count/cumulative \
//       --hpx:print-counter=/threads{locality#0/worker-thread#*}/count/cumulative \
//       --hpx:print-counter-interval=100 \
//       --hpx:print-counter-destination=none
//
// --hpx:print-counter-interval=100 adds a point every 100 ms, and
// --hpx:print-counter-destination=none keeps the values off the console.
// The program itself only creates tasks for about three seconds.

#include <hpx/functional.hpp>
#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>
#include <hpx/thread.hpp>

#include <chrono>
#include <vector>

void short_task()
{
    hpx::this_thread::sleep_for(std::chrono::microseconds(200));
}

int main()
{
    auto const end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < end)
    {
        std::vector<hpx::future<void>> tasks;
        for (int i = 0; i != 100; ++i)
        {
            tasks.push_back(
                hpx::async(hpx::annotated_function(&short_task, "short_task")));
        }
        hpx::wait_all(tasks);
    }
    return 0;
}
