# Profiling HPX with Tracy

This repository shows how to look at an [HPX](https://github.com/TheHPXProject/hpx)
program with the [Tracy](https://github.com/wolfpld/tracy) profiler. It has a
build script and one small example program per feature.

When HPX is built with Tracy, the profiler shows:

* one row per HPX worker thread, with a zone for every task that runs on it,
  named after the task,
* fiber rows for the tasks, which follow a task from worker to worker,
* a zone on the fiber row while a task waits, named after the reason,
* messages for task events, futures and continuations,
* performance counters as plots,
* frames and zones that you add to your own code,
* locks, if you turn them on.

The trace contents described in the feature sections were checked by
recording each example with `tracy-capture` and reading the trace files. HPX
was `master` at commit
[`921a8b4180`](https://github.com/TheHPXProject/hpx/commit/921a8b4180), built
in Release mode with lock events on, with GCC 16.2.1 on Linux and Tracy
v0.14.1. To build that exact commit, run `HPX_REF=921a8b4180 ./build.sh hpx`.

## Contents

* [Requirements](#requirements)
* [Build](#build)
* [Run and connect](#run-and-connect)
* [Features](#features)
  * [Task fibers and names](#task-fibers-and-names)
  * [Suspension zones](#suspension-zones)
  * [Futures and continuations](#futures-and-continuations)
  * [Performance counters as plots](#performance-counters-as-plots)
  * [Frames and your own zones](#frames-and-your-own-zones)
  * [Locks](#locks)
  * [Also in the trace](#also-in-the-trace)
* [Options](#options)
* [Overhead](#overhead)
* [Links](#links)

## Requirements

* A C++20 compiler, CMake, Ninja, make and git.
* The dependencies of HPX: Boost and hwloc. See the
  [HPX prerequisites](https://hpx-docs.stellar-group.org/latest/html/quickstart.html).
  `build.sh` downloads Asio and uses the system allocator, so you need
  neither Asio nor tcmalloc.
* Network access during the configure steps: CMake downloads the Tracy client
  for HPX, and the Tracy tools download their own libraries.
* For `tracy-profiler`, the libraries listed in the Tracy manual (`tracy.pdf`
  on the [release page](https://github.com/wolfpld/tracy/releases)). On Linux
  the profiler uses Wayland. For X11, build it with
  `PROFILER_CMAKE_ARGS=-DLEGACY=ON ./build.sh tracy`.

## Build

`build.sh` does three steps. Run them all, or one at a time:

```sh
./build.sh            # all three steps
./build.sh hpx        # clone, build and install HPX with Tracy
./build.sh tracy      # clone Tracy v0.14.1, build its tools
./build.sh examples   # build the examples against the installed HPX
```

Everything goes into `work/`. Settings come from environment variables, for
example `JOBS=4 ./build.sh hpx`, or `HPX_SRC=~/hpx ./build.sh hpx` to use an
existing HPX checkout. The top of `build.sh` lists all of them. By default the
builds use all cores. On a laptop, set `JOBS` lower, as compiling HPX needs a
lot of memory per job.

The HPX step configures HPX like this:

```sh
cmake -S hpx -B hpx-build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DHPX_WITH_TRACY=ON \
    -DHPX_WITH_TRACY_TAG=v0.14.1 \
    -DHPX_WITH_TRACING_LOCK_EVENTS=OFF \
    -DHPX_WITH_TRACING_MESSAGE_CALLSTACKS=OFF \
    -DHPX_WITH_MALLOC=system \
    -DHPX_WITH_FETCH_ASIO=ON \
    -DHPX_WITH_EXAMPLES=OFF \
    -DHPX_WITH_TESTS=OFF
```

`HPX_WITH_TRACY=ON` is the only option that Tracy needs. You do not need to
install Tracy first: HPX downloads the Tracy client sources at configure time
and builds them into the HPX core library. `HPX_WITH_TRACY_TAG` picks the
Tracy version (the default is `v0.14.1`). Build the Tracy tools from the same
version. If the versions differ, the profiler may report an incompatible
protocol and refuse to connect.

HPX builds the Tracy client in on-demand mode: the program records events only
while a profiler is connected.

## Run and connect

You can watch a program live in `tracy-profiler`, or record a trace file with
`tracy-capture` and open it later. Recording a file is easier for short
programs like the examples.

```sh
# 1. start the capture first; it waits for the program
#    (-f overwrites an existing file)
work/tracy-bin/tracy-capture -o tasks.tracy -a 127.0.0.1 -f &

# 2. start the program, then wait until the capture has saved the file
TRACY_NO_EXIT=1 work/examples-build/tasks_and_fibers --hpx:threads=4
wait

# 3. open the trace
work/tracy-bin/tracy-profiler tasks.tracy
```

* `TRACY_NO_EXIT=1` keeps the program from exiting before a profiler has
  connected and received all data.
* Events from before the connection are not recorded. Expect the first few
  milliseconds of a run to be missing.
* To watch a short program live, start `tracy-profiler`, type `127.0.0.1`
  and click *Connect* before you start the program. The profiler keeps trying
  until the program is running. For a long-running program you can also click
  it in the list of discovered clients after it has started.
* The Tracy client listens on TCP port 8086. `TRACY_PORT` changes it. For a
  remote machine, forward the port, for example
  `ssh -L 8086:localhost:8086 <host>`.

## Features

### Task fibers and names

Example: [`examples/tasks_and_fibers.cpp`](examples/tasks_and_fibers.cpp)

![Worker rows and fiber rows](screenshots/tasks-and-fibers.png)
*Worker thread rows with `work` and `scale` task zones, and the fiber rows of
the tasks below them.*

* Each HPX worker thread is a row named `worker-thread#<n>`. Each time a task
  runs on it, HPX opens a zone named after the task.
* Each task also runs on a fiber row named `<name>_<address>`. The fiber row
  follows the task when it moves to another worker.
* HPX reuses its thread objects. A later task with the same name can appear
  on the same fiber row.
* Name a single task with `hpx::annotated_function(f, "name")`. Name all tasks
  that a parallel algorithm creates with
  `hpx::execution::experimental::with_annotation(hpx::execution::par, "name")`.
* Tracy builds always store task names. You do not need
  `HPX_WITH_THREAD_DEBUG_INFO`.
* Tasks that run as stackless threads (`thread_stacksize::nostack`) get no
  task zone and no fiber row. Zones that such a task opens itself, for example
  with `HPX_TRACING_MARK_EVENT`, appear on the worker thread row.

### Suspension zones

Example: [`examples/suspension.cpp`](examples/suspension.cpp)

![A consumer task waiting on a future](screenshots/suspension.png)
*The fiber row of a `consumer` task: the `future_data_base::wait` zone lasts
until the task runs again.*

* When a task waits, its worker runs other tasks. On the fiber row of the
  waiting task, a zone named after the reason lies inside the task zone, from
  the wait until the task runs again.
* In the example, `future::get` shows `future_data_base::wait` and
  `hpx::this_thread::sleep_for` shows `this_thread::sleep_until`.
* The messages `Task Suspended: ... (Reason: ...)` and
  `Task Resumed: ... (Wake: ...)` mark the same points in the *Messages*
  window.

### Futures and continuations

Example:
[`examples/futures_and_continuations.cpp`](examples/futures_and_continuations.cpp)

![Future messages](screenshots/futures.png)
*The Messages window filtered for one address: a future gets its value, then
its continuation runs.*

HPX sends these messages:

| Message | When |
|---|---|
| `Future Fulfilled: <address>` | a future got a value |
| `Future Exception Set: <address>` | a future got an exception |
| `Handle On Completed Fired` | the continuations of a ready future are started |
| `Continuation Run: <address>` | a continuation, for example from `future::then`, starts |

* The address is the shared state of the future. Search for it in the
  *Messages* window to match a producer with its consumers. HPX reuses the
  memory of shared states, so the same address comes back later for other
  futures. Match the messages that are close together in time.
* The plot `Active Continuations` shows how many continuations are running.
* If a task is running when one of these messages is sent, the message is
  also added to the text of its zone on the fiber row. This does not happen
  while an `HPX_TRACING_MARK_EVENT` zone, including one that HPX opens itself,
  is open inside the task zone.

### Performance counters as plots

Example: [`examples/counters_as_plots.cpp`](examples/counters_as_plots.cpp)

![Counter plots](screenshots/counters.png)
*One plot per counter, named with the full counter name.*

HPX sends the performance counters that it prints to Tracy as plots. Run:

```sh
TRACY_NO_EXIT=1 work/examples-build/counters_as_plots --hpx:threads=4 \
    --hpx:print-counter=/threads{locality#0/total}/count/cumulative \
    --hpx:print-counter=/threads{locality#0/worker-thread#*}/count/cumulative \
    --hpx:print-counter-interval=100 \
    --hpx:print-counter-destination=none
```

* Each counter gets its own plot, named with the full counter name. A name
  with a wildcard can match several counters. In this run the second option
  matched eight counters, so the trace has nine counter plots.
* `--hpx:print-counter-interval=100` adds a point every 100 ms. Without it,
  HPX queries the counters once, at shutdown.
* `--hpx:print-counter-destination=none` keeps the values off the console.
  The plots still get them.
* Counters with several values, such as histograms, are not sent.

### Frames and your own zones

Example: [`examples/custom_markers.cpp`](examples/custom_markers.cpp)

![Frames and zones](screenshots/frames-and-zones.png)
*`step` frames above the timeline, and the `exchange_halo` and `compute`
zones on the fiber row of the task.*

```cpp
#include <hpx/modules/tracing.hpp>

hpx::tracing::frame_mark("step");        // starts a new frame named "step"
{
    HPX_TRACING_MARK_EVENT("compute");   // a zone until the end of the scope
    compute();
}
```

* `hpx::tracing::frame_mark(name)` splits the timeline into frames. Pick the
  frame set `step` in the frame drop-down at the top of the profiler.
* `HPX_TRACING_MARK_EVENT(name)` opens a zone that ends at the end of the
  scope. Inside an HPX task, the zone appears on the fiber row of the task, or
  on the worker thread row if the task is stackless.
* Use string literals for the names.
* Both compile with every HPX tracing backend. They do nothing with APEX or
  in an HPX build without a tracing backend.

### Locks

Example: [`examples/locks.cpp`](examples/locks.cpp)

![Lock rows](screenshots/locks.png)
*An `hpx::mutex` shared by eight tasks, drawn on the worker rows that used
it.*

* Build HPX with `HPX_WITH_TRACING_LOCK_EVENTS=ON`, then build the examples
  again, as they must be compiled with the same setting:
  `LOCK_EVENTS=ON ./build.sh hpx && ./build.sh examples`. The option is `OFF`
  by default because it costs time even when no profiler is connected (see
  [Overhead](#overhead)).
* `hpx::mutex`, `hpx::spinlock` and `hpx::util::spinlock` then appear as locks.
  In the trace, the mutex of the example is called `hpx::mutex#`. Every future
  holds a spinlock, so expect many `hpx::spinlock#future_data_base` entries
  too.
* Tracy records lock events per worker thread, so a lock is drawn on the
  worker rows, not on the fiber rows of the tasks.
* A task that waits for an `hpx::mutex` is suspended, and its worker runs
  other tasks meanwhile. On the fiber row of the task, the wait shows up as a
  `condition_variable::wait` zone.
* Only locks that were created while a profiler was connected record lock
  events. The example creates a new mutex in every round for this reason.
* Every lock and unlock adds events: 24,000 per mutex and round in this
  example. Hide the locks you do not need under *Options*, *Draw locks*.

### Also in the trace

The example traces also contain:

* **Task lifecycle messages**: `Task Staged`, `Task Created`,
  `Task Executing (W<n>)`, `Task Yielded`, `Task Suspended`, `Task Resumed`,
  `Task Completed`, `Task Deleted`.
* **Work stealing**: `Work Stolen: Thief W#<n> <- Victim W#<m> | Task: ...`.
* **Background work**: `hpx::background_work` zones on the worker rows, and
  `OS Worker #<n> entering sleep on CV` messages when a worker finds no work.
* **Application information**: the HPX version, git commit and build type,
  under *Info* in the profiler.

HPX also records parcels in distributed runs: `send_parcel`, `recv_parcel`
and `parcel_scheduled` zones, and with `HPX_WITH_PARCEL_PROFILING=ON` the
messages `Parcel Send`, `Parcel Recv` and `Parcel Scheduled` with the id of
the parcel. The examples here run on one locality, so this guide does
not show it. See the
[HPX documentation](https://hpx-docs.stellar-group.org/branches/master/html/manual/profiling_and_tracing.html).

## Options

CMake options of HPX:

| Option | Default | Effect |
|---|---|---|
| `HPX_WITH_TRACY` | `OFF` | Build HPX with the Tracy client. |
| `HPX_WITH_TRACY_TAG` | `v0.14.1` | Tracy version that HPX downloads. |
| `HPX_WITH_TRACING_LOCK_EVENTS` | `OFF` | Report `hpx::mutex`, `hpx::spinlock` and `hpx::util::spinlock` as locks. |
| `HPX_WITH_TRACING_MESSAGE_CALLSTACKS` | `OFF` | Record a call stack of up to 10 frames with every message. |
| `HPX_WITH_TRACING_LIFECYCLE_EVENTS` | `ON` | The `Task ...` messages. |
| `HPX_WITH_TRACING_WORK_STEALING_EVENTS` | `ON` | The `Work Stolen` messages. |
| `HPX_WITH_TRACING_CAUSAL_EVENTS` | `ON` | The future and continuation messages and the `Active Continuations` plot. |
| `HPX_WITH_TRACING_SAMPLE_RATE` | `1` | Send lifecycle and work stealing messages for one task in N. |
| `HPX_WITH_PARCEL_PROFILING` | `OFF` | Give every parcel an id and send a message per parcel. |

An option set to `OFF` removes its events from the build. The examples were
checked with lock events on and all other options at their defaults. The call
stack and sample rate options were not checked for this guide.

Settings when you run a program:

| Setting | Effect |
|---|---|
| `TRACY_NO_EXIT=1` | The program waits at exit until a profiler has connected and received the data. |
| `TRACY_PORT=<port>` | The port the Tracy client listens on (default 8086). |
| `--hpx:ini=hpx.tracing.sample_rate=<N>` | Overrides `HPX_WITH_TRACING_SAMPLE_RATE` for this run. |

## Overhead

These numbers come from the HPX pull requests that changed the cost. Each was
measured on one machine with 4 worker threads, with HPX's `future_overhead`
benchmark unless another benchmark is named. HPX has changed since, so treat
them as a rough guide. This guide did not measure overhead.

* **No profiler connected**: most hooks only check whether a profiler is
  connected. The cost was about 43 ns per task compared to a build without
  tracing ([#7497](https://github.com/TheHPXProject/hpx/pull/7497)). This was
  measured before Tracy builds stored task names, which adds some cost that
  was not measured ([#8080](https://github.com/TheHPXProject/hpx/pull/8080)).
* **Lock events**: with them on and no profiler connected, the benchmark's
  work took about 60% longer than without tracing. With them off, it took
  about as long as without tracing
  ([#8001](https://github.com/TheHPXProject/hpx/pull/8001)).
* **Message call stacks**: with `tracy-capture` connected, turning them off
  (the default) cut the benchmark's work time by 29% and its wall time by 21%
  ([#8005](https://github.com/TheHPXProject/hpx/pull/8005)).
* **Profiler connected**: on the `benchmark_stealing` benchmark, an estimate
  from event counts put the lifecycle messages at 57% of the run time, causal
  events at 22% and work stealing messages at 13%
  ([#7529](https://github.com/TheHPXProject/hpx/pull/7529)). This was before
  message call stacks became optional, when every message recorded one. Turn
  a class off with its option, or send the lifecycle messages for only some
  tasks with the sample rate
  ([#7544](https://github.com/TheHPXProject/hpx/pull/7544)).

## Links

* HPX documentation:
  [Profiling and tracing HPX applications](https://hpx-docs.stellar-group.org/branches/master/html/manual/profiling_and_tracing.html)
* The HPX examples
  [`work_stealing_smoke`, `causal_chain_smoke`, `causal_exception_smoke` and `background_work_smoke`](https://github.com/TheHPXProject/hpx/tree/master/examples/quickstart)
  describe in their comments what to look for in Tracy.
* [Tracy](https://github.com/wolfpld/tracy) and its manual (`tracy.pdf` on the
  [release page](https://github.com/wolfpld/tracy/releases/tag/v0.14.1)).

Pull requests that built the Tracy integration in HPX, all merged:

| Feature | Pull requests |
|---|---|
| Tracy support: task zones, counters as plots, locks | [#6858](https://github.com/TheHPXProject/hpx/pull/6858) |
| Task fibers | [#7017](https://github.com/TheHPXProject/hpx/pull/7017) |
| Common tracing API for Tracy, ITT and APEX | [#7058](https://github.com/TheHPXProject/hpx/pull/7058), [#7250](https://github.com/TheHPXProject/hpx/pull/7250), [#7293](https://github.com/TheHPXProject/hpx/pull/7293) |
| Task lifecycle messages | [#7347](https://github.com/TheHPXProject/hpx/pull/7347), [#7357](https://github.com/TheHPXProject/hpx/pull/7357) |
| Suspension zones and messages | [#7145](https://github.com/TheHPXProject/hpx/pull/7145), [#7372](https://github.com/TheHPXProject/hpx/pull/7372), [#7620](https://github.com/TheHPXProject/hpx/pull/7620), [#8207](https://github.com/TheHPXProject/hpx/pull/8207) |
| Zones in data parallel executors | [#7392](https://github.com/TheHPXProject/hpx/pull/7392) |
| Futures and continuations | [#7403](https://github.com/TheHPXProject/hpx/pull/7403), [#7423](https://github.com/TheHPXProject/hpx/pull/7423) |
| Work stealing | [#7450](https://github.com/TheHPXProject/hpx/pull/7450) |
| Background work and worker sleep | [#7484](https://github.com/TheHPXProject/hpx/pull/7484) |
| No work without a connected profiler | [#7497](https://github.com/TheHPXProject/hpx/pull/7497) |
| Parcels | [#7511](https://github.com/TheHPXProject/hpx/pull/7511) |
| Tracy v0.14.1 | [#7528](https://github.com/TheHPXProject/hpx/pull/7528) |
| Per-subsystem options, sampling | [#7529](https://github.com/TheHPXProject/hpx/pull/7529), [#7544](https://github.com/TheHPXProject/hpx/pull/7544) |
| Application information | [#7620](https://github.com/TheHPXProject/hpx/pull/7620) |
| Locks | [#6858](https://github.com/TheHPXProject/hpx/pull/6858), [#7264](https://github.com/TheHPXProject/hpx/pull/7264), [#8001](https://github.com/TheHPXProject/hpx/pull/8001) |
| Optional message call stacks | [#8005](https://github.com/TheHPXProject/hpx/pull/8005) |
| Plot fixes | [#8044](https://github.com/TheHPXProject/hpx/pull/8044), [#8149](https://github.com/TheHPXProject/hpx/pull/8149) |
| Task names in Tracy builds | [#8080](https://github.com/TheHPXProject/hpx/pull/8080), [#8158](https://github.com/TheHPXProject/hpx/pull/8158), [#8177](https://github.com/TheHPXProject/hpx/pull/8177) |
| Documentation | [#7514](https://github.com/TheHPXProject/hpx/pull/7514), [#7953](https://github.com/TheHPXProject/hpx/pull/7953) |

## License

Copyright (c) 2026 Vansh Dobhal

Distributed under the Boost Software License, Version 1.0. See
[LICENSE_1_0.txt](LICENSE_1_0.txt).
