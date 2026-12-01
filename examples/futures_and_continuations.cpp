// Copyright (c) 2026 Vansh Dobhal
//
// SPDX-License-Identifier: BSL-1.0
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Futures and continuations.
//
// HPX sends a message to Tracy when a future gets a value ("Future
// Fulfilled") or an exception ("Future Exception Set"), when the
// continuations of a ready future are started ("Handle On Completed Fired")
// and when a continuation runs ("Continuation Run"). The address in these
// messages is the shared state of the future, so you can search for it to
// match a producer with its consumer. The plot "Active Continuations"
// shows how many continuations are running.

#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>
#include <hpx/thread.hpp>

#include <chrono>
#include <exception>
#include <stdexcept>

int main()
{
    for (int round = 0; round != 50; ++round)
    {
        // Attach the continuation before the value is set, so that setting
        // the value is what starts it.
        hpx::promise<int> p;
        hpx::future<int> doubled =
            p.get_future().then([](hpx::future<int> f) { return f.get() * 2; });
        p.set_value(21);    // "Future Fulfilled", then "Continuation Run"
        doubled.get();

        // An exception travels through a future in the same way.
        hpx::promise<int> q;
        hpx::future<int> failed =
            q.get_future().then([](hpx::future<int> f) { return f.get(); });
        q.set_exception(std::make_exception_ptr(std::runtime_error("failed")));
        try
        {
            failed.get();
        }
        catch (std::runtime_error const&)
        {
        }

        // a short pause, so that the rounds are easy to tell apart
        hpx::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return 0;
}
