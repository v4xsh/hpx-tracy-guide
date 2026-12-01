// Copyright (c) 2026 Vansh Dobhal
//
// SPDX-License-Identifier: BSL-1.0
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Suspension (wait) zones.
//
// When an HPX task waits, its worker thread runs other tasks. In Tracy the
// waiting task keeps its fiber row, and a zone named after the reason of the
// wait lies inside the task zone until the task runs again, for example
// "future_data_base::wait" for future::get and "this_thread::sleep_until"
// for hpx::this_thread::sleep_for.

#include <hpx/functional.hpp>
#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>
#include <hpx/thread.hpp>

#include <chrono>
#include <functional>
#include <vector>

// waits for a value that another task produces later
int consumer(hpx::shared_future<int> input)
{
    return input.get() + 1;    // suspends until the value is there
}

// sleeps, then produces the value
void producer(hpx::promise<int>& p)
{
    hpx::this_thread::sleep_for(std::chrono::milliseconds(20));
    p.set_value(41);
}

int main()
{
    for (int round = 0; round != 50; ++round)
    {
        hpx::promise<int> p;
        hpx::shared_future<int> input = p.get_future().share();

        // start the consumers first, so that they have to wait
        std::vector<hpx::future<int>> results;
        for (int i = 0; i != 4; ++i)
        {
            results.push_back(hpx::async(
                hpx::annotated_function(&consumer, "consumer"), input));
        }

        hpx::async(hpx::annotated_function(&producer, "producer"), std::ref(p))
            .get();
        hpx::wait_all(results);
    }
    return 0;
}
