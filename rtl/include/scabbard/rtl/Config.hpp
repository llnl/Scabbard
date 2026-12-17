/**
 * @file Config.hpp
 * @author osterhoutan (osterhoutan+scabbard@gmail.com)
 * @brief 
 * @version alpha 0.0.1
 * @date 2026-12-16
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include <scabbard/rtl/ReportWriter.hpp>
#include <scabbard/rtl/Pool.hpp>

#include <chrono>


namespace scabbard {
namespace rtl {

struct ConfigOptions : public ReportOptions, PoolOptions {

  /// @brief The number of `TraceData` event's that can be stored in the per-kernel device buffer.
  std::size_t DeviceBufferSize = 1u<<16u;

  /// @brief if true, the runtime will report on the number of data points read from the device every time,
  ///        not just when there is a loss of data points. 
  /// @note This is useful for debugging and understanding the behavior of the runtime.
  bool DoVerboseUpdates = false;

  /// @brief delay between processes of the various buffers
  std::chrono::high_resolution_clock::duration CycleDelay = std::chrono::milliseconds(2u);

  /// @brief The name of the instrumented exe being run at this time.
  std::string EXE_NAME = "<unknown>";
};

/// @brief Use environment variables to collect the configuration data for the scabbard runtime and 
///        it's componenets.
/// @return the options generated, or `{NONE}` if a error worth ending the program occurred.
std::optional<ConfigOptions> generateConfigFromEnv();

/// @brief Use environment variables to collect and implement the output configurations for 
///        `SCAB_SOUT` and `SCAB_SERR`.
/// @note this should be run after `generateConfigFromEnv()` to ensure that error messages are
///       printed to locations immediately visible to the user.
/// @return `false` if an error worth terminating the program occurred while reading from the environment variables.
bool configureScabbardOStreamsFromEnv();

} //?namespace rtl
} //?namespace scabbard
