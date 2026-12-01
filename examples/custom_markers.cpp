// Copyright (c) 2026 Vansh Dobhal
//
// SPDX-License-Identifier: BSL-1.0
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Frames and your own zones.
//
// hpx::tracing::frame_mark(name) splits the timeline into frames, shown
// above the timeline in Tracy. HPX_TRACING_MARK_EVENT(name) opens a zone
// that lasts until the end of the current scope. Use string literals for
// the names. Both compile with every HPX tracing backend, and do nothing
// with APEX or when HPX is built without one.

#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>
#include <hpx/modules/tracing.hpp>
#include <hpx/thread.hpp>

#include <chrono>

void exchange_halo()
{
    hpx::this_thread::sleep_for(std::chrono::milliseconds(2));
}

void compute()
{
    hpx::this_thread::sleep_for(std::chrono::milliseconds(5));
}

int main()
{
    for (int step = 0; step != 200; ++step)
    {
        // every step is one frame named "step"
        hpx::tracing::frame_mark("step");

        {
            // a zone named "exchange_halo" until the end of this scope
            HPX_TRACING_MARK_EVENT("exchange_halo");
            exchange_halo();
        }

        {
            HPX_TRACING_MARK_EVENT("compute");
            compute();
        }
    }
    return 0;
}
