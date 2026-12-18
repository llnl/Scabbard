  Scabbard
============
_By: Andrew Osterhout [@osterhoutan-UofU](github.com/osterhoutan-UofU) [@osterhoutan](github.com/osterhoutan) , Ignacio Laguna [@ilagunap](github.com/laguna) , Ganesh Gopalakrishnan [@ganeshutah](github.com/ganeshutah) &nbsp;_

A GPU data race detector based upon the methods used in SWORD for AMD HIP (aka a HIP mounted sheath for a SWORD)

Scabbard is designed to detect races in the heterogenous memory system the exists between a AMD gpu and your CPU in projects utilising ROCm's hip technology.
(OpenCL, scycl, and CUDA are not supported env when running on AMD GPUs).

Scabbard cannot tell you if a data race occurred inside your GPU code, only if the CPU read from the GPU before the GPU finished it's work.


### Compatibility
- scabbard officially only supports AMD GPUs that are compatible with ROCm (no intel, nvidia, arm, or apple GPUs supported).
- scabbard officially only supports AMD's ROCm + hip build system
  - you might have some success with openmp's offload target builds that target ROCm compatible AMD GPUs
  - you might also have some success with opencl code that is built with ROCm's hipcc
- scabbard does not support thin-lto in builds
- scabbard requires the use of the gpu-rdc tool chains so if your project requires the `-fno-gpu-rdc` flag scabbard will not work for you.



## Table of Contents
- [scabbard](#scabbard)
    - [Compatibility](#compatibility)
  - [Table of Contents](#table-of-contents)
  - [Building Scabbard:](#building-scabbard)
    - [Dependencies](#dependencies)
  - [Using scabbard:](#using-scabbard)
    - [Step 1: Instrument your build](#step-1-instrument-your-build)
      - [Instrumenting with CMake](#instrumenting-with-cmake)
      - [Manually Adding Instrumentation to your Build System](#manually-adding-instrumentation-to-your-build-system)
      - [Instrumenting Simple Programs](#instrumenting-simple-programs)
    - [Step 2: Run your Instrumented Executable](#step-2-run-your-instrumented-executable)
    - [Step 3: Interpret the Results](#step-3-interpret-the-results)
      - [Validity Notes:](#validity-notes)
  - [Getting Involved](#getting-involved)
  - [Contributing](#contributing)
  - [LLNL Software](#llnl-software)
  - [License](#license)


## Building Scabbard:

### Dependencies
- ROCm >= v6.1.2 (>=6.4.2 preferred)
- llvm (the llvm-dev build included with the ROCm version you use)
- python >= 3.10
- cmake >= 3.20

First set your `ROCM_PATH` environment variable to point to your desired install of ROCm.
```sh
export ROCM_PATH=/opt/rocm
```
If you only have one installed version or the `/opt/rocm` sym-link exists you might be able to skip this step. 
```sh
mkdir build && cd build
cmake ../
make instr
```

## Using scabbard:

Follow these 3 steps:
  - [Step 1:](#step-1-instrument-your-build) Instrument your build
    - [Instrumenting Simple Programs](#instrumenting-simple-programs)
    - [Instrumenting with CMake](#instrumenting-with-cmake)
    - [Manually Adding Instrumentation to your Build System](#manually-adding-instrumentation-to-your-build-system)
  - [Step 2:](#step-2-run-your-instrumented-executable) Run your instrumented executable.
  - [Step 3:](#step-3-interpret-the-results) Interpret the Results

> #### For Best results
>  1. Define the `SCABBARD_PATH` environment variable for your situation
>     | situation:          | `SCABBARD_PATH` value:                   |
>     |:-------------------:|:----------------------------------------:|
>     | local build only    | `<path-to-scabbard-repo>/build/scabbard` |
>     | installed _(alpha)_ | `$ROCM_PATH/scababrd`                    |
>     ```sh
>     export SCABBARD_PATH=<scabbard-path-value-from-table-above>
>     ```
>  2. Add an alias for the scabbard cli interface. _i.e._
>     ```sh
>     alias scabbard=$SCABBARD_PATH/scabbard.py
>     ```
>     **NOTE:**
>     using `scabbard --help` will provide basic instructions on how to use the scabbard interface
>     > **What is the Scabbard CLI?**
>     > Scabbard's instrumenter and runtime tools are always inside of other tools that have their
>     > own CLI interfaces that we can't interact with to get config info into Scabbard's parts.
>     > To get around this we have scabbard read info from the Environment variables,
>     > and provide a python script that allows you to use a familiar CLI interface and help menu
>     > to set them.  (see [Environment Variables](#environment-variables))

<br/>

### Step 1: Instrument your build

Use one of the following methods to configure and build your project with scabbards instrumentation:
- Option 1: [Instrumenting Simple Programs](#instrumenting-simple-programs)
- Option 2: [Instrumenting with CMake](#instrumenting-with-cmake)
- Option 3: [Manually Adding Instrumentation to your Build System](#manually-adding-instrumentation-to-your-build-system)

#### Instrumenting with CMake

 1. Build scabbard as [directed above](#building-scabbard).
 2. Set the `SCABBARD_PATH` environment variable as [directed above](#for-best-results).
   ```sh
   export SCABBARD_PATH=<scabbard-path-value-from-table-above>
   ```
 3. Include the scabbard CMake module by adding _**ONE**_ the following options to your top level `CMakeLists.txt` somewhere after the `project()` call but before you define any targets.
   ```cmake
   include($ENV{SCABBARD_PATH}/scabbard.cmake)
   ```
 4. Use one of the following CMake Helper Functions
    - To instrument your entire project add the following to the end of your top level `CMakeLists.txt` file (recommended, if you don't know what your doing and have a straight forward build structure)
      ```cmake
      scabbard_instrument_all() # instrument all targets (skips custom targets)
      ```
    - To instrument a single target (can be used multiple times, and you will still need to instrument all relevant targets used by the final executable)
      ```cmake
      scabbard_instrument_target(<target>) # instruments a single target (ignores custom targets)
      ```
    - To instrument only specific targets with one call add the following to the end of your top level `CMakeLists.txt` file.
      ```cmake
      scabbard_instrument_targets(<target1> <target2> ...) # instrument all specified targets (ignores custom targets)
      ```
 5. Use CMake to configure your project normally
    ```sh
    # example
    mkdir build && cd build
    cmake ../
    ```
    - _**NOTE:** you can add a `-DENABLE_SCABBARD=<On/Off>` to enable or disable scabbard instrumentation at config time without having to go back to update your `CMakeLists.txt` files._
 6. Use the scabbard interface tool in `build` mode to start your build and define the options scabbard needs at compile time to instrument your code.  (assumes you set the alias as described in [For Best Results](#for-best-results) section above)
    ```sh
    # example only (replace the meta-file path with whatever works for you)
    scabbard build <build-cmd>
    ```
 7. Let your build compile as normal (done with this step, continue to [step 2](#step-2-run-your-instrumented-executable)).
   


#### Manually Adding Instrumentation to your Build System

If you are using a different build system and have multiple build steps follow these instructions
 1. Build scabbard as [directed above](#building-scabbard).
 2. Set the `SCABBARD_PATH` environment variable as [directed above](#for-best-results).
    ```sh
    export SCABBARD_PATH=<scabbard-path-value-from-table-above>
    ```
 3. Add the following clang/hipcc/mpcc flags to your compile steps (_i.e._ `CXX_FLAGS` in make):
    ```
    -g -fgpu-rdc -flto
    ```
    And ensure you don't need the `-fno-lto` or `-fthin-lto` flags as scabbard is not compatible. 
 4. Add the following clang/hipcc/mpcc flags to your compile steps.
    ```
    -g -fgpu-rdc -foffload-lto=full -fpass-plugin=${SCABBARD_PATH}/libinstr.so
    ```
    <!-- If you are using the `--fgpu-default-stream=per-thread` option you will need to also include this
    ```
    -D__SCABBARD_HIP_DEFAULT_STREAM__=2u
    ```
    else you will need to include the following:
    ```
    -D__SCABBARD_HIP_DEFAULT_STREAM__=1u
    ``` -->
 5. Add the following flags to your link step.
    ```
    -fgpu-rdc -foffload-lto=full -Xoffload-linker "--load-pass-plugin=${SCABBARD_PATH}/libinstr.so" -L${SCABBARD_PATH} -lrtl -lrtl.device -lpthread
    ```
    If you are using the `--fgpu-default-stream=per-thread` option you will need to also include this
    ```
    -ldefaultStream.pt
    ```
    else you will need to include the following:
    ```
    -ldefaultStream.leg
    ```
 6. Build your project using the `scabbard build` tool
    ```sh
    scabbard build [opts] <build-cmd>
    ```
 
 
 (done with this step, continue to [step 2](#step-2-run-your-instrumented-executable)).




#### Instrumenting Simple Programs

> **NOTE:**
> using `scabbard instr --help` will provide basic instructions on how to use the scabbard cli interface to instrument single file builds

When building simple programs (i.e. ones with a single `.cpp` file) use can use the scabbard interface tool to build and instrument your project auto-magically.

To do this just use the `scabbard instr` tool to launch whatever your build/compile command as follows:
 1. Build scabbard as [directed above](#building-scabbard).
 2. Set the `SCABBARD_PATH` environment variable as [directed above](#for-best-results).
    ```sh
    export SCABBARD_PATH=<scabbard-path-value-from-table-above>
    ```
 3. Set the Alias for the scabbard interface tool as [directed above](#for-best-results)
 4. Use the scabbard interface tool in `instr` mode to instrument your build command by providing your build command where it says `<build-cmd>` (and set the meta-file path to whatever pleases you.)
  ```sh
  # <build-cmd> should be a complete call to hipcc or whatever compatible compiler you're using 
  # that would build your program without scabbard.
  scabbard instr <build-cmd>
  ```
 5. Let your build compile as normal (done with this step, continue to [step 2](#step-2-run-your-instrumented-executable)).




### Step 2: Run Your Instrumented Executable

Use the scabbard interface tool in `trace` mode to configure the launch your instrumented program.

```sh
# <run-cmd> should be whatever command you would normally use to run your program.
# [options] are the optional arguments you would like to pass to the scabbard runtime
scabbard run [options] <run-cmd>
```

> **NOTE:**
> using `scabbard run --help` will provide basic instructions on how to use the scabbard interface
> and tell you what options are available to you.

The `<run-cmd>` place holder can be replaced with whatever command and its arguments you would normally use to launch your program.

After your program finishes running Scabbard will print a comprehensive report.
Go to [step 3](#step-3-interpret-the-results) to learn how to interpret the results.



### Step 3: Interpret the Results

Scabbard produces one of 4 kinds of results:
- `<NONE>`: best result to get, nothing was found
- `Warning: Read From Uninitialized Memory`: there was a read to a unified memory location that was never written to 
  (disabled by default, use `--report-uninitalized-reads`/`-u` with `scabbard run` to see these results).
- `Warning: Possible-Race/Missing-Sync`: There was a read after a write but no sync event in between,
   so order cannot be confirmed to always be valid _(see [validity notes](#validity-notes))_.
<!-- - `Warning: Possible-Atomic-Conflict`: If atomic reads and writes occur in places that might be a race or possible race
  (disabled by default, use `--report-atomic-conflicts`/`-a` with `scabbard run` to see these results). -->
- `Error: Data Race`: There was a read before a write and no sync event, order is bad, data race is known to have occurred.

Scabbard reduces the output by categorizing all reported events that happen between the same read and write points in the source code as the same race and will report how many time a race occurred between these two points but only provide the specific runtime information about the first instance to occur at that point in the output feed.



#### Validity Notes

Scabbard supports many coding patterns, but not all.
To ensure that Scabbard never-gives a false positive we inform the user if the race is "real" or just "possible."
Nearly all of the coding patterns Scabbard does not support will result in these "possible" races being reported.
Which can give you an idea of where to check for where your bugs are coming from if you didn't implement them appropriately,
but can also just be one of the following patterns.

 1. **Worker `hipHostFunc` CPU thread curtailment:** when in a application consumes data operated on by a device via a stream operated HostFunc.
    Scabbard has no context for the sync on all the other streams that occurred on this thread and the thread that `hipLaunchHostFunc` will eventually use to consume the data, so it will just see the host operating without syncing.
    Therefore we report these, but do not throw the full weight of a validity claim behind it, as we also don't know
    if the thread that called `hipLaunchHostFunc()` on a different stream was properly synced before the launch call.
    We might be able to resolve this issue in the future with some additional engineering, 
    as unlike with host threads there are limited known interfaces used to launch the `hipHostFunc`s.
    ```cpp
    //... example snippet from test/instr/nbody/nbody.hip
    for (int step = 0; step < steps; ++step) {
      // ---- phase A: forces (reads every body's pos, writes own slice's acc) ----
      for (int c = 0; c < NCHUNK; ++c) {
        const int cb = begin + (int)((long long)(end - begin) * c / NCHUNK);
        const int ce = begin + (int)((long long)(end - begin) * (c + 1) / NCHUNK);
        if (ce <= cb) continue;
        force_kernel<T, Soft><<<(ce - cb + TILE - 1) / TILE, TILE, 0, chunk[c]>>>(bodies, N, cb, ce, Soft{});
        HIP_CHECK(hipGetLastError());
      }
      for (auto& s : chunk) HIP_CHECK(hipStreamSynchronize(s));  // <<<<<<<<<<<<<
      //         ^ sync all streams used to launch kernels
      bar.arrive_and_wait();  // nobody may move positions until all forces are done

      // ---- phase B: integrate on the default stream ----
      if (end > begin) {
        integrate_kernel<T><<<(end - begin + 127) / 128, 128, 0, nullptr>>>(bodies, begin, end, dt, diag + step);
        HIP_CHECK(hipGetLastError());
      }
      HIP_CHECK(hipStreamSynchronize(nullptr));  // this thread's default stream
      bar.arrive_and_wait();  // positions final, diag[step] complete

      if (w == 0) HIP_CHECK(hipLaunchHostFunc(cb_stream, on_step, &ctxs[step])); // <<<<<<<<<<<<
      //                                      ^ different stream from kernel launches
    }
    if (w == 0) {
      HIP_CHECK(hipStreamSynchronize(cb_stream));
      HIP_CHECK(hipStreamDestroy(cb_stream));
    }
    //...
    ```
    We recommend always using the stream used by the kernel to consume the results from the device when using `hipHostFunc`s and `hipStreamCallback`s as Scabbard is fully aware of the orderings that result from the internal stream graph. 
 2. **Worker CPU thread curtailment:** similar to the above if the worker host/CPU threads dispatched after were instead launched with `std::thread` or some other third party library we would have the same issues with knowing that these threads,
    are launched in an order that precludes them from ever existing before the relevant sync operations.
    Unlike the above there are too many CPU host thread launch interfaces to reasonably support,
    especially across languages, and operating systems.
    So we have no plans to ever fully support this coding pattern.
 3. **Device Synchronization:** we do not keep track of calls to `hipDeviceSynchronize()` calls,
    as Scabbard does not have a notion of multiple devices just streams.
    So if you design for multi gpu systems assign a device to a stream and sync on the streams,
    instead of the devices, and stop treating `hipDeviceSynchronize()` like it is the same as
    `hipStreamSynchronize(0)` because it never has been and it is bad practice to do so even if you
    don't intend to run your code on a machine with multiple GPUs.


 Environment Variables
-----------------------------------------------
The Scabbard project uses environment variables at many levels to pass data in to it's many components
that are part of larger codebases like hipcc/clang/llvm, cmake, and your project whatever it may be.
To help you out here is a list of all of the Environment variables.

### General
| Name | Values | Description |
|------|--------|------------------|
| `ROCM_PATH` | `<dirpath>` | path to the ROCm install that you want to build Scabbard **and** your code with (Scabbard breaks if it isn't built with the same hipcc/clang it will be used with) |
| `SCABBARD_PATH` | `<dirpath>` | path to the components that Scabbard uses, required to define to use Scabbard at all |

### Instrumenter Tool
| Name | Values | Description |
|------|--------|------------------|
| none | n/a | n/a |

### Scabbard Runtime
Define these before you use the instrumented executable of your code, or use the scabbard cli tool to do it for you (`scabbard run --help` for more info)
| Name | Values | Description |
|------|--------|------------------|
| `SCABBARD_RTL_STDOUT` | `<filepath>` | path to a file that you would like Scabbard to output it's report to instead of stdout |
| `SCABBARD_RTL_STDERR` | `<filepath>` | path to a file that you would like Scabbard to output it's updates and error messages to rather than stderr |
| `SCABBARD_INSTRUMENTED_EXE_NAME` | `<string>` | a string to identify the report with usually the exe that is running, just a nicety to include in the report in case you batch run many applications with scabbard |
| `SCABBARD_RTL_DEVICE_BUFFER_SIZE` | 4096<=`<u64>`<=2^64; default:2^16 | a number that is a power of 2, that will determine how many events can be stored in the per-kernel cycle buffer for the gpu.  If you get an error message saying data was lost restart and set to a higher value. |
| `SCABBARD_RTL_VERBOSE_UPDATES` | `<bool>` | enable or disable getting progress reports from Scabbard rtl as your instrumented code runs. |
| `SCABBARD_RTL_CYCLE_DELAY_us` | 5<=`<u64>`<=2e6; default:2e3 | the sleep time between cycles of Scabbard event processing cycle in microseconds. Decreasing might improve runtime for you. |
| `SCABBARD_REPORT_UNINITIALIZED_READS` | `<bool>` | include in the report any reads from memory that Scabbard has not seen a write to (experimental) |
| `SCABBARD_REPORT_ATOMIC_CONFLICTS` | `<bool>` | ***[Not yet implemented]*** Report races with atomic reads and writes. _(will be)_ useful for debugging issues that arise from poor use of atomic operations and variables |
| `SCABBARD_REPORT_SUPPRESS_POSSIBLE_RACES` | `<bool>` | exclude from the report the possible races. useful for when you use unsupported coding patterns, and want to clean up the report. |
| `SCABBARD_REPORT_SUPPRESS_UNPROTECTED_HRW` | `<bool>` | exclude from the report the detected instances of the host/CPU reading and writing to memory that Scabbard considers unprotected by a sync event.  useful when you are using unsupported coding patterns and want to clean up the report. |
| `SCABBARD_REPORT_VERBOSE` | `<bool>` | ***[Not yet implemented]*** include all of the technical data that Scabbard has on each report item _(currently we don't support a reduced data output yet)_ |
| `SCABBARD_RTL_MEM_CHUNK_CACHE_LEN` | 0<=`<u64>`<2^17; default:64 | The number of chunks the pool allocator will keep cached for reuse rather before deallocating extras. Increasing this can improve runtime if Scabbard is really slowing your program down, at the cost of increased memory usage. |
| `SCABBARD_RTL_MEM_CHUNK_REFILL_LEN` | 0<=`<u64>`<2^9; default:4 | _**[advanced users only]** (must be a power of 2)_ the number of chunks the pool allocator will `mmap`/allocate when it needs more memory for the event/trace data.  Increasing this can reduce runtimes, but some values may conflict with the values of `SCABBARD_RTL_MEM_CHUNK_CACHE_LEN` and break the pool allocator |
| `SCABBARD_RTL_MEM_USE_HUGE_PAGES` | `<bool>` | ***[advanced users only]*** enable/disable the use of huge pages with `mmap` |
| `SCABBARD_RTL_MEM_UNMAP_ON_DESTROY` | `<bool>` | ***[advanced users only]*** skip using `munmap` and let the OS reclaim the pool allocators mem at process end. Can speed up runtimes on programs with fewer or more spread out memory events. |



 Getting Involved
-----------------------------------------------
If you have questions or concerns please reach out via email to:
 - [andrew.osterhout@utah.edu](mailto://andrew.osterhout@utah.edu)
 - [ganesh@cs.utah.edu](mailto://ganesh@cs.utah.edu)

 Contributing
------------------------------------------------
This project is intended to be modified until it in suitable for upstream into the LLVM project.
Therefore we are limiting direct contributions to those we can handle via direct communication.
After this project is upstream-ed into the LLVM Project all contributions should be handled in the ways required by that project.

 LLNL Software
------------------------------------------------
This software was funded by and created for Lawrence Livermore National Laboratory (LLNL) in collaboration with the Kalhart School of Computing at the University of Utah (UofU).

## License

Scabbard is distributed under the terms of the Apache License (Version 2.0 with LLVM Exceptions).

See LICENSE and NOTICE for details.

LLNL-CODE-2015024

