// Copyright (c) 2026 Vansh Dobhal
//
// SPDX-License-Identifier: BSL-1.0
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Lock tracing.
//
// Needs HPX built with HPX_WITH_TRACING_LOCK_EVENTS=ON (OFF by default).
// hpx::mutex, hpx::spinlock and hpx::util::spinlock are then shown in Tracy
// as locks, with the times tasks waited for them and held them. Only locks
// created while the profiler is connected are recorded, so this example
// creates a new mutex in every round.

#include <hpx/functional.hpp>
#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>
#include <hpx/mutex.hpp>

#include <mutex>
#include <vector>

int main()
{
    for (int round = 0; round != 50; ++round)
    {
        hpx::mutex m;
        long counter = 0;

        // eight tasks that all increment the same counter under the mutex
        std::vector<hpx::future<void>> tasks;
        for (int i = 0; i != 8; ++i)
        {
            tasks.push_back(hpx::async(hpx::annotated_function(
                [&m, &counter] {
                    for (int k = 0; k != 1000; ++k)
                    {
                        std::lock_guard<hpx::mutex> lock(m);
                        ++counter;
                    }
                },
                "increment")));
        }
        hpx::wait_all(tasks);
    }
    return 0;
}
