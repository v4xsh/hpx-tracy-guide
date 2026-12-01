// Copyright (c) 2026 Vansh Dobhal
//
// SPDX-License-Identifier: BSL-1.0
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Task fibers and task names.
//
// Tracy shows HPX tasks on fiber rows that follow a task from worker thread
// to worker thread. Fiber rows and task zones are named after the task
// description. HPX reuses thread objects, so later tasks with the same name
// can share a fiber row. This example names tasks in the two usual ways.

#include <hpx/algorithm.hpp>
#include <hpx/execution.hpp>
#include <hpx/functional.hpp>
#include <hpx/future.hpp>
#include <hpx/hpx_main.hpp>

#include <cmath>
#include <cstddef>
#include <vector>

double work(std::size_t n)
{
    double sum = 0.0;
    for (std::size_t i = 0; i != n; ++i)
        sum += std::sqrt(static_cast<double>(i));
    return sum;
}

int main()
{
    for (int round = 0; round != 50; ++round)
    {
        // 1. Name a single task: it shows up as "work" in Tracy.
        std::vector<hpx::future<double>> parts;
        for (int i = 0; i != 8; ++i)
        {
            parts.push_back(
                hpx::async(hpx::annotated_function(&work, "work"), 200000));
        }
        hpx::wait_all(parts);

        // 2. Name all tasks that a parallel algorithm creates: they show up
        // as "scale".
        std::vector<double> v(1000000, 1.0);
        auto policy = hpx::execution::experimental::with_annotation(
            hpx::execution::par, "scale");
        hpx::for_each(policy, v.begin(), v.end(), [](double& x) { x *= 2.0; });
    }
    return 0;
}
