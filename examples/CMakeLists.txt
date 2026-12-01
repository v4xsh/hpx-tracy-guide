# Copyright (c) 2026 Vansh Dobhal
#
# SPDX-License-Identifier: BSL-1.0
# Distributed under the Boost Software License, Version 1.0. (See accompanying
# file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

cmake_minimum_required(VERSION 3.18)
project(hpx_tracy_guide_examples CXX)

# Point CMake at HPX with -DCMAKE_PREFIX_PATH=<HPX install prefix>, or with
# -DHPX_DIR=<HPX build dir>/lib/cmake/HPX for a build tree.
find_package(HPX REQUIRED)

set(examples tasks_and_fibers suspension futures_and_continuations
             counters_as_plots custom_markers locks
)

foreach(example ${examples})
  add_executable(${example} ${example}.cpp)
  # HPX::wrap_main runs main() as the first HPX task (see hpx/hpx_main.hpp)
  target_link_libraries(${example} PRIVATE HPX::hpx HPX::wrap_main)
endforeach()
