# Screenshot list

Six screenshots for the README. For each: record a trace, open it, set up the
view, and save the window as `screenshots/<name>.png`.

## Before you start

Build everything with `./build.sh`. The lock screenshot needs HPX with lock
events, so either build HPX with `LOCK_EVENTS=ON ./build.sh hpx` from the
start, or take the lock screenshot last, after rebuilding HPX that way and
running `./build.sh examples` again.

Record each trace the same way. Start the capture first, then the program:

```sh
cd work
tracy-bin/tracy-capture -o <name>.tracy -a 127.0.0.1 -f &
TRACY_NO_EXIT=1 examples-build/<example> --hpx:threads=4
wait
tracy-bin/tracy-profiler <name>.tracy
```

`-f` overwrites an existing file. In the profiler:

* Zoom with the mouse wheel. Drag with the right mouse button to move.
* *Options* (gear button in the top row) has *Visible threads*, *Draw locks*
  and *Draw plots*. Hide rows you don't need, such as `io-thread#0` and the
  `Tracy ...` threads.
* Use a window of about 1600 x 900 pixels, so that zone names stay readable.

## 1. tasks-and-fibers.png

* Example: `tasks_and_fibers`
* Command: `TRACY_NO_EXIT=1 examples-build/tasks_and_fibers --hpx:threads=4`
* View: zoom into about 5 ms in the middle of the run, where zones named
  `work` and `scale` follow each other.
* Must be visible:
  * at least one `worker-thread#<n>` row with `work` and `scale` zones,
  * at least one fiber row named `work_0x...` and one named `scale_0x...`
    below the worker rows.

## 2. suspension.png

* Example: `suspension`
* Command: `TRACY_NO_EXIT=1 examples-build/suspension --hpx:threads=4`
* View: find a fiber row named `consumer_0x...`. Zoom into one round, about
  20 ms, so that one `consumer` zone fills most of the width. Hover the inner
  zone to show its tooltip.
* Must be visible:
  * a `consumer` zone on the fiber row with a `future_data_base::wait` zone
    inside it,
  * if it fits, a `producer_0x...` fiber row with a
    `this_thread::sleep_until` zone in the same time range.

## 3. futures.png

* Example: `futures_and_continuations`
* Command:
  `TRACY_NO_EXIT=1 examples-build/futures_and_continuations --hpx:threads=4`
* View: click *Messages* in the top row. In *Filter messages*, type
  `Continuation Run`, right-click one message in the middle of the list and
  copy it. Then replace the filter with the address from that message (the
  `0x...` part). Most futures in this example have no continuation, so start
  from `Continuation Run`, not from `Future Fulfilled`. The same address comes
  back in every round, so the list shows one pair per round.
* Must be visible:
  * the Messages window showing `Future Fulfilled: 0x...` and
    `Continuation Run: 0x...` with the same address,
  * if it fits, the `Active Continuations` plot in the timeline behind it.

## 4. counters.png

* Example: `counters_as_plots`
* Command:

  ```sh
  TRACY_NO_EXIT=1 examples-build/counters_as_plots --hpx:threads=4 \
      --hpx:print-counter=/threads{locality#0/total}/count/cumulative \
      --hpx:print-counter=/threads{locality#0/worker-thread#*}/count/cumulative \
      --hpx:print-counter-interval=100 \
      --hpx:print-counter-destination=none
  ```

* View: zoom out until the whole run (about 3 s) is visible. Plots are drawn
  below the zones. Hide the thread rows under *Options*, *Visible threads*,
  so that the plots move up. If they don't fit, keep
  `/threads{locality#0/total/total}/count/cumulative` and two or three
  `worker-thread` plots, using *Options*, *Draw plots*, *Plots*.
* Must be visible: at least three plots with their full counter names, rising
  over the run.

## 5. frames-and-zones.png

* Example: `custom_markers`
* Command: `TRACY_NO_EXIT=1 examples-build/custom_markers --hpx:threads=4`
* View: in the frame drop-down at the top, pick `step`. Zoom until about three
  frames fill the width (each frame takes about 7 ms). Find the fiber row of
  the task that runs `main()`. In our trace it was named `run_helper_0x...`.
* Must be visible:
  * the `step` frames above the timeline,
  * on the fiber row, `exchange_halo` and `compute` zones repeating, one pair
    per frame.

## 6. locks.png

* Example: `locks` (HPX built with `LOCK_EVENTS=ON`)
* Command: `TRACY_NO_EXIT=1 examples-build/locks --hpx:threads=4`
* View: under *Options*, *Draw locks*, *Locks*, click *Unselect all*, then
  turn on one `hpx::mutex#` lock from the middle of the list (they are under
  *Contended locks present in multiple threads*). Zoom into the time when that
  lock was used (one round, a few milliseconds).
* Must be visible: the lock drawn on several `worker-thread#<n>` rows, with
  `increment` task zones on the same rows.
