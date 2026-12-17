/**
 * @file calls.cpp
 * @author osterhoutan (osterhoutan+scabbard@gmail.com)
 * @brief implementation of the scabbard/rtl/calls.hpp 
 *        and the scabbard/rtl/globals.hpp include files
 * @version alpha 0.0.1
 * @date 2023-05-30
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include <scabbard/rtl/calls.hpp>
#include <scabbard/rtl/globals.hpp>
#include <scabbard/rtl/Runtime.hpp>
#include <scabbard/rtl/StateMachine.hpp>
#include <scabbard/rtl/ReportWriter.hpp>
#include <scabbard/rtl/Config.hpp>
#include <scabbard/Metadata.hpp>

#include <hip/hip_ext.h>
#include <hip/hip_runtime_api.h>

#include <cstdlib>
#include <string>



namespace scabbard {

  std::size_t SrcMetadata::next_id = 1ul;
  SrcMetadata::SeenList_t SrcMetadata::seen_ids;
  SrcMetadata::IDList_t SrcMetadata::ids;

  namespace rtl {


    // << ========================================================================================== >> 
    // <<                                          GLOBALS                                           >> 
    // << ========================================================================================== >> 

    Runtime SCAB_RUNTIME; // initialized in scabbard init
    scabbard::rtl::ostream SCAB_SOUT(std::cout);
    scabbard::rtl::ostream SCAB_SERR(std::cerr);



    // << ========================================================================================== >> 
    // <<                                           CALLS                                            >> 
    // << ========================================================================================== >> 

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    void scabbard_init()
    {
      std::optional<ConfigOptions> CO = generateConfigFromEnv();

      if (not configureScabbardOStreamsFromEnv())
        std::exit(EXIT_FAILURE);

      if (not CO)
        std::exit(EXIT_FAILURE);
      
      SCAB_RUNTIME.initialize(*CO);

      SCAB_SOUT << "\n[scabbard.rtl.init:INFO] Device Buffer size set to: " << device::DeviceTracker::BUFFER_SIZE
                << "\n[scabbard.rtl.init:INFO] Memory Pool Max Unused Cache Size: " << CO->max_cached_chunks << endl();

      SCAB_RUNTIME.start();
    }

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    void scabbard_close()
    {
      SCAB_RUNTIME.stop();
      SCAB_RUNTIME.report();
      SCAB_RUNTIME.finalize();
    }

#   ifndef hipStreamLegacy
#   define hipStreamLegacy ((hipStream_t)1u)
#   endif
#   ifndef hipStreamPerThread
#   define hipStreamPerThread ((hipStream_t)2u)
#   endif

  namespace reg {

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    DT_ptrc_t job(hipStream_t STREAM, const SrcId_t*const SRC_ID)
    {
      DT_ptr_t dt = nullptr;
      // I think state machine now handles all concerns of this
      STREAM = ((STREAM == nullptr) ? (hipStream_t) DEFAULT_STREAM_BEHAVIOR() : STREAM);
      if (STREAM == hipStreamLegacy) //TODO: double check this still works later
        dt = ((DT_ptr_t) SCAB_RUNTIME.add_job(nullptr));
      else if (STREAM == hipStreamPerThread)
        dt = ((DT_ptr_t) SCAB_RUNTIME.add_job((hipStream_t)std::hash<std::thread::id>{}(std::this_thread::get_id())));
      else
        dt = ((DT_ptr_t) SCAB_RUNTIME.add_job(STREAM));
      // struct DataWrapper_t {
      //   const hipStream_t sid;
      //   HostThreadId tid;
      //   const SrcId_t*const SRC_ID;
      //   DT_ptr_t dt;
      // };
      // hipHostFn_t register_launch_fn = [](void* _data) -> void {
      //   DataWrapper_t* data = (DataWrapper_t*)_data;
      //   LTime_t launch_time = SCAB_RUNTIME.vClk++;
      //   SCAB_RUNTIME.append(
      //       TraceData(
      //           launch_time,
      //           (InstrData)(LAUNCH_EVENT | ON_HOST | _OPT_USED),
      //           data->tid,
      //           (std::uintptr_t)data->sid,
      //           (SrcMetadata*)data->SRC_ID,
      //           data->dt->JOB_ID.JOB
      //         )
      //     );
      //     data->dt->vClk = launch_time+1u;
      //   delete data;
      // };
      // DataWrapper_t* data = new DataWrapper_t{STREAM, std::hash<std::thread::id>{}(std::this_thread::get_id()), 
      //                                         SRC_ID, dt};
      // auto hipRes = hipLaunchHostFunc(STREAM, register_launch_fn, data);
      // if (hipRes != hipSuccess) {
      //   SCAB_SERR << "\n[scabbard.rtl:ERROR] failed to register callback on "
      //                "{stream: "<< jobId_t::hash_stream_ptr(STREAM) << ", "
      //                 "job: " << dt->JOB_ID.JOB  << "}\n" << endl();
      // }
      return dt;
    }

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    DT_ptrc_t job_stub(hipStream_t STREAM, DT_ptr_t*const dt, const SrcId_t*const SRC_ID)
    {
      if (not *dt)
        return *dt = job(STREAM, SRC_ID);
      return *dt;
    }

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    void scabbard_stream_callback(hipStream_t stream, hipError_t status, void* dt_)
    {
      // mark the device tracker as finished for the SCAB_RUNTIME to take care of during next device upkeep cycle
      device::DeviceTracker* dt = (device::DeviceTracker*) dt_;
      dt->finished = true;
      // rebalance logical vClk
      const size_t dvClk = dt->vClk;
      if (dvClk > SCAB_RUNTIME.vClk)
        SCAB_RUNTIME.vClk = dvClk;
    }
    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    void scabbard_stream_callbackFn(void* dt_)
    {
      // mark the device tracker as finished for the SCAB_RUNTIME to take care of during next device upkeep cycle
      device::DeviceTracker* dt = (device::DeviceTracker*) dt_;
      dt->finished = true;
      // rebalance logical vClk
      const size_t dvClk = dt->vClk;
      if (dvClk > SCAB_RUNTIME.vClk)
        SCAB_RUNTIME.vClk = dvClk;
    }

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    void job_callback(DT_ptrc_t dt, hipStream_t stream, const SrcId_t*const SRC_ID)
    {
      auto hipRes = hipLaunchHostFunc(stream, scabbard_stream_callbackFn, dt);
      if (hipRes != hipSuccess) {
        SCAB_SERR << "\n[scabbard.rtl:ERROR] failed to register callback on "
                     "{stream: "<< jobId_t::hash_stream_ptr(stream) << ", "
                      "job: " << dt->JOB_ID.JOB  << "}\n" << endl();
      }
      host::trace_append$ext(
          (InstrData)(LAUNCH_EVENT | ON_HOST | _OPT_USED),
          stream,
          SRC_ID,
          dt->JOB_ID.JOB
        );
    }

    // void _DBG_print_thread(const std::string& message) {  //DEBUG
    //   SCAB_SERR << "\n[scabbard.rtl.register:DBG] thread: 0x"   //DEBUG
    //             << std::hex << std::hash<std::thread::id>{}(std::this_thread::get_id()) << std::dec //DEBUG
    //             << " msg: \"" << message << "\"\n"; //DEBUG
    // }

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    hipError_t user_callback(hipStream_t stream, const hipStreamCallback_t usrCallbackFn, 
                              void*const usrData, unsigned int flags, const SrcId_t*const SRC_ID)
    {
      struct DataWrapper_t {
        const hipStreamCallback_t usrCallbackFn;
        void* const usrData;
        const SrcId_t*const SRC_ID;
      };
      hipStreamCallback_t wrapper = [](hipStream_t _stream, hipError_t _err, void* data) -> void {
        DataWrapper_t* dataWrapper = (DataWrapper_t*)data;
        host::trace_append((InstrData)(InstrData::ON_HOST | InstrData::SYNC_EVENT),
                                _stream,
                                dataWrapper->SRC_ID);
        dataWrapper->usrCallbackFn(_stream, _err, dataWrapper->usrData);
        delete dataWrapper;
      };

      DataWrapper_t* dataWrapper = new DataWrapper_t{usrCallbackFn, usrData, SRC_ID};

      return hipStreamAddCallback(stream, wrapper, dataWrapper, flags);
    }

    [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
    __host__
    hipError_t user_hostFn_launch(hipStream_t stream, const hipHostFn_t usrCallbackFn, 
                                void*const usrData, const SrcId_t*const SRC_ID)
    {
      struct DataWrapper_t {
        const hipStream_t stream;
        const hipHostFn_t usrCallbackFn;
        void* const usrData;
        const SrcId_t*const SRC_ID;
      };
      hipHostFn_t wrapper = [](void* data) -> void {
        DataWrapper_t* dataWrapper = (DataWrapper_t*)data;
        host::trace_append((InstrData)(InstrData::ON_HOST | InstrData::SYNC_EVENT),
                                dataWrapper->stream,
                                dataWrapper->SRC_ID);
        dataWrapper->usrCallbackFn(dataWrapper->usrData);
        delete dataWrapper;
      };

      DataWrapper_t* dataWrapper = new DataWrapper_t{stream, usrCallbackFn, usrData, SRC_ID};

      return hipLaunchHostFunc(stream, wrapper, dataWrapper);
    }

    } //?namespace reg

    
    
    // << ======================================== Device ========================================== >> 

    namespace device {
      //NOTE: moved to device-defs.cpp for crosswise compilation
    } //?namespace device


    // << ========================================= Host =========================================== >> 
    namespace host {

      [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]]
      __host__
      void trace_append(const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID)
      {
        SCAB_RUNTIME.append(
            TraceData(
                SCAB_RUNTIME.vClk++,
                data,
                ThreadId(), 
                (std::uintptr_t)PTR,
                (SrcMetadata*)SRC_ID,
                0ull
              )
          );
      }

      [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]] 
      __host__
      void trace_append$cond(InstrData data, const void*const PTR, const SrcId_t*const SRC_ID)
      {
        hipPointerAttribute_t attrs;
        const auto status = hipPointerGetAttributes(&attrs,PTR);
        if (status == hipSuccess) {
          switch (attrs.type) {
            case hipMemoryTypeArray:
              SCAB_SERR << "\n[scabbard.rtl.cond:WARNING] Scabbard does not support array memory results may be invalid!"
                           "\n[scabbard.rtl.cond:WARNING]   location: " << *((SrcMetadata*) SRC_ID) << endl();
            case hipMemoryTypeUnregistered:
            return;
            case hipMemoryTypeHost:
            case hipMemoryTypeDevice:
            case hipMemoryTypeManaged:
            case hipMemoryTypeUnified:
              trace_append(data, PTR, SRC_ID);
              return;
            }
        } else {
          SCAB_SERR << "\n[scabbard.rtl.cond:ERROR] Could not get the properties of a pointer with `hipPointerGetAttributes()`!"
                       "\n[scabbard.rtl.cond:ERROR]   location: " << *((SrcMetadata*) SRC_ID) << endl();
#         ifdef DEBUG
            exit(EXIT_FAILURE);
#         endif
        }
      }

      [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]]
      __host__
      void trace_append$ext(const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID, const std::size_t SIZE)
      {
        SCAB_RUNTIME.append(
            TraceData(
                SCAB_RUNTIME.vClk++,
                (data | InstrData::_OPT_USED),
                ThreadId(),
                (std::uintptr_t)PTR,
                (SrcMetadata*)SRC_ID,
                SIZE
              )
          );
      }

      [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]]
      __host__
      void trace_append$ext$cond(const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID, const std::size_t SIZE)
      {
        hipPointerAttribute_t attrs;
        const auto status = hipPointerGetAttributes(&attrs,PTR);
        if (status == hipSuccess) {
          switch (attrs.type) {
            case hipMemoryTypeArray:
              SCAB_SERR << "\n[scabbard.rtl.cond:WARNING] Scabbard does not support array memory results may be invalid!"
                           "\n[scabbard.rtl.cond:WARNING]   location: " << *((SrcMetadata*) SRC_ID) << endl();
            case hipMemoryTypeUnregistered:
              return;
            case hipMemoryTypeHost:
            case hipMemoryTypeDevice:
            case hipMemoryTypeManaged:
            case hipMemoryTypeUnified:
              trace_append$ext(data, PTR, SRC_ID, SIZE);
              return;
            }
        } else {
          SCAB_SERR << "\n[scabbard.rtl.cond:ERROR] Could not get the properties of a pointer with `hipPointerGetAttributes()`!"
                       "\n[scabbard.rtl.cond:ERROR]   location: " << *((SrcMetadata*) SRC_ID) << endl();
#         ifdef DEBUG
            exit(EXIT_FAILURE);
#         endif
        }
      }

      [[clang::disable_sanitizer_instrumentation, gnu::used, gnu::retain, gnu::noinline]]
      __host__
      void dbg_print(std::uint64_t value)
      {
        SCAB_SERR << "\n[scabbard.rtl.host:DBG] " << value << "\n";
      }
      
    } // namespace host


  } //?namespace rtl
} //?namespace scabbard
