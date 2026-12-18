/**
 * @file calls.hpp
 * @author osterhoutan (osterhoutan+scabbard@gmail.com)
 * @brief Where the instrumentation calls progenitors are defined
 * @version alpha 0.0.1
 * @date 2023-05-30
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#pragma once

#include <scabbard/Enums.hpp>
#include <scabbard/instr-names.def>
#include <scabbard/rtl/DeviceTracker.hpp>

#include <hip/hip_runtime.h>
#include <hip/hip_runtime_api.h>


namespace scabbard {
  namespace rtl {

    typedef SCABBARD_DEVICE_TRACKER_CPP_TY DT_t;
    typedef SCABBARD_DEVICE_TRACKER_PTR_CPP_TY DT_ptr_t;
    typedef SCABBARD_DEVICE_TRACKER_PTR_CONST_CPP_TY DT_ptrc_t;
    typedef SrcMetadata SrcId_t;
  
    /**
     * @brief setup the scabbard system.
     *        Should be called from main at the start of the program.
     *        Scabbard instrumentation should do this automatically.
     */
    __host__ 
    void scabbard_init() asm (SCABBARD_CALLBACK_INIT_NAME);

    /**
     * @brief finalize and finish up all scabbard operations for program ending.
     *        Should be called from somewhere at the end of the program. \n
     *        ( \em NOTE: this description of where it goes is purposefully unhelpful,
     *          because I don't currently use this feature.)
     */
    __host__ 
    void scabbard_close() asm (SCABBARD_CALLBACK_CLOSE_NAME);


    namespace device {
      
      __device__
      void trace_append(DT_ptrc_t deviceTracker, const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID) 
        asm (SCABBARD_DEVICE_CALLBACK_APPEND_NAME);
      __device__ 
      void trace_append$ext(DT_ptrc_t deviceTracker, const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID, const std::size_t SIZE) 
        asm (SCABBARD_DEVICE_CALLBACK_APPEND_EXT_NAME);

      __device__
      void dbg_print(std::uint64_t value) 
        asm (SCABBARD_DEVICE_DEBUG_PRINT_ULL_NAME);


    } //?namespace device

    namespace host {

      __host__ 
      void trace_append(const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID) 
        asm (SCABBARD_HOST_CALLBACK_APPEND_NAME);
      __host__ 
      void trace_append$cond(InstrData data, const void*const PTR, const SrcId_t*const SRC_ID) 
        asm (SCABBARD_HOST_CALLBACK_APPEND_COND_NAME);
      __host__ 
      void trace_append$ext(const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID, const std::size_t SIZE) 
        asm (SCABBARD_HOST_CALLBACK_APPEND_EXT_NAME);
      __host__ 
      void trace_append$ext$cond(const InstrData data, const void*const PTR, const SrcId_t*const SRC_ID, const std::size_t SIZE) 
        asm (SCABBARD_HOST_CALLBACK_APPEND_EXT_COND_NAME);
      __host__
      void dbg_print(std::uint64_t value) 
        asm (SCABBARD_HOST_DEBUG_PRINT_ULL_NAME);
      
    } // namespace host



    namespace reg {
    
    /**
     * @brief during runtime this call gets instrumented befor a kernel launch function
     *        it returns a pointer to a scabbard::rtl::DeviceTracker object in device memory.
     *        That will be passed into the kernel and through all user defined kernel functions.
     */
    __host__
    DT_ptrc_t job(hipStream_t STREAM, const SrcId_t*const SRC_ID)
      asm (SCABBARD_CALLBACK_REGISTER_JOB_NAME);

    /**
     * @brief during runtime this call gets instrumented befor a kernel launch function
     *        it returns a pointer to a scabbard::rtl::DeviceTracker object in device memory.
     *        That will be passed into the kernel and through all user defined kernel functions.
     */
    __host__
    DT_ptrc_t job_stub(hipStream_t STREAM, DT_ptr_t*const dt, const SrcId_t*const SRC_ID)
      asm (SCABBARD_CALLBACK_REGISTER_JOB_IN_STUB_NAME);
    
    
    /**
     * @brief Register a callback with the stream for the specific job just entered into queue
     *        it will mark the device tracker as finished so that it can be cleaned up,
     *        and rebalance the logical vector clock.
     */
    __host__
    void job_callback(DT_ptrc_t dt, hipStream_t stream, const SrcId_t*const SRC_ID)
      asm (SCABBARD_CALLBACK_REGISTER_JOB_CALLBACK_NAME);

    /**
     * @brief Register a user defined job stream callback with the rtl
     *        it will replace the call to `hipStreamAddCallback()`.
     */
    __host__
    hipError_t user_callback(hipStream_t stream, const hipStreamCallback_t usrCallbackFn, void*const usrData,  
                                      unsigned int flags, const SrcId_t*const SRC_ID)
      asm (SCABBARD_CALLBACK_REGISTER_USER_CALLBACK_NAME);
    
      /**
     * @brief Register a user defined job stream callback with the rtl
     *        it will replace the call to `hipStreamAddCallback()`.
     */
    __host__
    hipError_t user_hostFn_launch(hipStream_t stream, const hipHostFn_t usrCallbackFn, 
                                        void*const usrData, const SrcId_t*const SRC_ID)
      asm (SCABBARD_CALLBACK_REGISTER_USER_HOST_FN_LAUNCH_NAME);

    } //?namespace reg


    /**
     * @brief register a source file at the requested hash key 
     *        to store the metadata in a runtime friendly way
     */
    // __host__
    // std::uint64_t metadata_register$src(const char* src_file)
    //     asm (SCABBARD_CALLBACK_REGISTER_SRC_NAME);
    
    /**
     * @brief unregister a source file at the requested hash key 
     *        to store the metadata in a runtime friendly way
     */
    // __host__
    // void metadata_unregister$src(std::size_t src_key) 
    //       asm (SCABBARD_CALLBACK_UNREGISTER_SRC_NAME);

    // /**
    //  * @brief register a location in a source file at the requested hash key 
    //  *        to store the metadata in a runtime friendly way
    //  */
    // __host__
    // void metadata_register$loc(std::size_t src_key, std::size_t loc_key, std::size_t line, std::size_t col) 
    //       asm (SCABBARD_CALLBACK_REGISTER_LOC_NAME);

    // /**
    //  * @brief unregister a location in a source file at the requested hash key 
    //  *        to store the metadata in a runtime friendly way
    //  */
    // __host__
    // void metadata_unregister$loc(std::size_t src_key, std::size_t loc_key) 
    //       asm (SCABBARD_CALLBACK_UNREGISTER_LOC_NAME);
    

    /**
     * @brief get what the final compilation's default hipStream behavior is:
     *         0u - error could not determine
     *         1u - legacy (blocking shared across host threads)
     *         2u - per-thread (blocking only for current thread)
     */
    __host__ 
    extern "C" uintptr_t DEFAULT_STREAM_BEHAVIOR() asm ("scabbard.rtl.DEFAULT_STREAM_BEHAVIOR");

  } //?namespace rtl
} //?namespace scabbard
