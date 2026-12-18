/**
 * @file Config.cpp
 * @author osterhoutan (osterhoutan+scabbard@gmail.com)
 * @brief 
 * @version alpha 0.0.1
 * @date 2026-12-16
 * 
 * @copyright Copyright (c) 2026
 * 
 */


#include <scabbard/rtl/Config.hpp>
#include <scabbard/rtl/globals.hpp>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <optional>
#include <variant>
#include <bitset>

#include <unistd.h>

namespace scabbard {
namespace rtl {

/// @brief Interpret a string to be either `true` or `false`.
static inline bool stringToBool(std::string str);
/// @brief Get value of an environment variable as a `std::string` or `{NONE}` if it does not exist
static inline std::optional<std::string> getStringFromEnv(const char* const VarName);
/// @brief Get value of an environment variable as a `bool` or `false` if it does not exist
static inline bool getBoolFromEnv(const char* const VarName, bool DEFAULT=false);
/// @brief Get the value of an environment variable as a `std::uint64_t` or `DEFAULT` if it does not exist.
///        Also validate it's value to be in the specified range, divisible by some number, and/or a power of 2.
///        Emits an error message to `SCAB_SERR` and Returns `{NONE}` if the value fails to parse or validate.
static inline std::optional<std::uint64_t> getUInt64FromEnv(const char* const VarName,
                                                            std::uint64_t DEFAULT,
                                                            std::uint64_t MIN     = 0u,
                                                            std::uint64_t MAX     = UINT64_MAX,
                                                            std::uint32_t DIVISOR = 1u,
                                                            bool PO2              = false
                                                          );
/// @brief Get an `std::ofstream*` of filepath pointed to by an environment variable, `{nullptr}` if it does not exist,
///        or `{NONE}` and an message emitted to `SCAB_SERR` if an error occurred while reading and opening a file.
static inline std::optional<std::ofstream*> getOFileFromEnv(const char* const VarName, std::string* const filepath=nullptr);

// << ------------------------------------------------------------------------------------------ >> 

std::optional<ConfigOptions> generateConfigFromEnv()
{
  ConfigOptions CO;
  bool fail = false;
  // - Runtime Options -------------------------------
  auto EXE_NAME = getStringFromEnv("SCABBARD_INSTRUMENTED_EXE_NAME");
  if (EXE_NAME)
    CO.EXE_NAME = *EXE_NAME;
  
  auto DeviceBufferSize = getUInt64FromEnv("SCABBARD_RTL_DEVICE_BUFFER_SIZE", 
                                            CO.DeviceBufferSize, 4'096u, 4'294'967'296u, 2u, true);
  if (DeviceBufferSize)
    CO.DeviceBufferSize = *DeviceBufferSize;
  else
    fail = true;

  CO.DoVerboseUpdates = getBoolFromEnv("SCABBARD_RTL_VERBOSE_UPDATES",
                                       CO.DoVerboseUpdates);

  auto CycleDelay = getUInt64FromEnv("SCABBARD_RTL_CYCLE_DELAY_us", 
                                            CO.CycleDelay.count()/1'000u, // count gives ns we need µs
                                            5u, 2'000'000u);
  if (CycleDelay)
    CO.CycleDelay = std::chrono::microseconds(*CycleDelay);
  else
    fail = true;


  // - Report Writer Options ------------------------
  CO.report_uninitialized_reads = getBoolFromEnv("SCABBARD_REPORT_UNINITIALIZED_READS", 
                                                  CO.report_uninitialized_reads);
  CO.report_atomic_conflicts = getBoolFromEnv("SCABBARD_REPORT_ATOMIC_CONFLICTS", 
                                                  CO.report_atomic_conflicts);
  CO.report_suppress_possible_races = getBoolFromEnv("SCABBARD_REPORT_SUPPRESS_POSSIBLE_RACES", 
                                                      CO.report_suppress_possible_races);
  CO.report_suppress_unprotected_HRW = getBoolFromEnv("SCABBARD_REPORT_SUPPRESS_UNPROTECTED_HRW", 
                                                      CO.report_suppress_unprotected_HRW);
  CO.report_verbose = getBoolFromEnv("SCABBARD_REPORT_VERBOSE", 
                                      CO.report_verbose);

  // - Pool Options ---------------------------------
  auto max_cached_chunks = getUInt64FromEnv("SCABBARD_RTL_MEM_CHUNK_CACHE_LEN", 
                                             CO.max_cached_chunks, 0u, UINT16_MAX);
  if (max_cached_chunks)
    CO.max_cached_chunks = *max_cached_chunks;
  else
    fail = true;
  
  auto refill_batch = getUInt64FromEnv("SCABBARD_RTL_MEM_CHUNK_REFILL_LEN", 
                                        CO.refill_batch, 0u, UINT8_MAX, 2u, true);
  if (refill_batch)
    CO.refill_batch = *refill_batch;
  else
    fail = true;

  CO.use_huge_pages = getBoolFromEnv("SCABBARD_RTL_MEM_USE_HUGE_PAGES",
                                      CO.use_huge_pages);
  CO.unmap_on_destroy = getBoolFromEnv("SCABBARD_RTL_MEM_UNMAP_ON_DESTROY",
                                       CO.unmap_on_destroy);
  CO.debug_protect_freed = getBoolFromEnv("SCABBARD_RTL_MEM_DEBUG_PROTECT_FREED_POOL_ADDRESSES",
                                          CO.debug_protect_freed);
  
  if (fail)
    return {};
  return {CO};
}

bool configureScabbardOStreamsFromEnv()
{
  std::string std_out_filepath;
  std::string std_err_filepath;
  auto std_out = getOFileFromEnv("SCABBARD_RTL_STDOUT", &std_out_filepath);
  auto std_err = getOFileFromEnv("SCABBARD_RTL_STDERR", &std_err_filepath);

  if (not std_out || not std_err)
    return false;
  
  // if both SCAB_SOUT and SCAB_SERR are redirected; ensure they don't redirect to the same place.
  if (std_out && *std_out && std_err && *std_err  
      && std::filesystem::equivalent(std::filesystem::absolute(std::filesystem::path(std_out_filepath)),
                                      std::filesystem::absolute(std::filesystem::path(std_err_filepath)))) {
    SCAB_SERR << "\n[scabbard.rtl.init:ERROR] `$SCABBARD_RTL_STDOUT` and `$SCABBARD_RTL_STDERR` can NOT redirect to the same file!"
              << endl();
    if (not std_out && (*std_out)->is_open()) {(*std_out)->close(); delete *std_out;}
    if (not std_err && (*std_err)->is_open()) {(*std_err)->close(); delete *std_err;}
    return false;
  }

  if (std_out && *std_out)
    SCAB_SOUT.replace((std::ostream*)*std_out);
  if (std_err && *std_err)
    SCAB_SERR.replace((std::ostream*)*std_err);

  return true;
}



// << ------------------------------------------------------------------------------------------ >> 


static inline bool stringToBool(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return (str == "true" || str == "1" || str == "yes");
}


static inline std::optional<std::string> getStringFromEnv(const char* const VarName)
{
  const char* data = std::getenv(VarName);
  if (data)
    return {std::string(data)};
  return {};
}

static inline bool getBoolFromEnv(const char* const VarName, bool DEFAULT)
{
  auto data = getStringFromEnv(VarName);
  if (data)
    return stringToBool(*data);
  return DEFAULT;
}

static inline std::optional<std::uint64_t> getUInt64FromEnv(const char* const VarName,
                                                            std::uint64_t DEFAULT,
                                                            std::uint64_t MIN, std::uint64_t MAX,
                                                            std::uint32_t DIVISOR, bool PO2)
{
  auto data = getStringFromEnv(VarName);
  if (not data)
    return {DEFAULT};
  std::uint64_t value = 0u;
  try {
    value = std::stoull(*data);
  } catch (std::invalid_argument& ia) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] `" << VarName << "` was not a positive integer!"
                  "\n[scabbard.rtl.init:ERROR]     $" << VarName << ": \""<< *data << '"'
              << endl();
    return {};
  } catch (std::out_of_range& oor) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] `" << VarName << "` was too large (or small)!"
                  "\n[scabbard.rtl.init:ERROR]     $" << VarName << ": \""<< *data << '"'
              << endl();
    return {};
  } catch (std::exception& ex) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] Exception occurred while parsing the value of `" << VarName << "`!"
                  "\n[scabbard.rtl.init:ERROR]   $" << VarName << ": \""<< *data << "\""
                  "\n[scabbard.rtl.init:ERROR]   Error Message: \"" << ex.what() << '\"' 
              << endl();
    return{};
  } catch (...) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] Unknown Error parsing the value of `" << VarName << "`!"
                  "\n[scabbard.rtl.init:ERROR]     $" << VarName << ": \""<< *data << '"'
              << endl();
    return{};
  }
  if (value < MIN || value > MAX) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] `" << VarName << "`'s value not in range (min:"<<MIN<<", max:"<<MAX<<")"
                  "\n[scabbard.rtl.init:ERROR]     $" << VarName << ": \""<< *data << "\""
                  "\n[scabbard.rtl.init:ERROR]     Evaluated To: " << value 
              << endl();
    return {};
  }
  if (value % DIVISOR != 0) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] `" << VarName << "`'s value not divisible by " << DIVISOR <<
                  "\n[scabbard.rtl.init:ERROR]     $" << VarName << ": \""<< *data << "\""
                  "\n[scabbard.rtl.init:ERROR]     Evaluated To: " << value 
              << endl();
    return {};
  }
  if (PO2 and ((value & (value-1u)) != 0u)) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] `" << VarName << "`'s value must be a power of 2!"
                  "\n[scabbard.rtl.init:ERROR]     $" << VarName << ": \""<< *data << "\" (0b" << std::bitset<64>(value) << ")" 
                  "\n[scabbard.rtl.init:ERROR]     Evaluated To: " << value 
              << endl();
    return {};
  }
  return {value};
}

static inline std::optional<std::ofstream*> getOFileFromEnv(const char* const VarName, std::string* const filepath)
{
  auto data = getStringFromEnv(VarName);
  if (not data)
    return {nullptr};
  if (filepath)
    *filepath = std::string(*data);
  std::ofstream* file = nullptr;
  try {
      file = new std::ofstream(*data);
  } catch (std::exception ex) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] Error opening file for `" << VarName << "`!"
                  "\n[scabbard.rtl.init:ERROR]   $" << VarName << ": \""<< *data << "\""
                  "\n[scabbard.rtl.init:ERROR]   Error Message: \"" << ex.what() << '\"' 
              << endl();
    if (file) { delete file; file = nullptr; }
    return {};
  } catch (...) {
    SCAB_SERR <<  "\n[scabbard.rtl.init:ERROR] UNKOWN Error opening file for `" << VarName << "`!"
                  "\n[scabbard.rtl.init:ERROR]   $" << VarName << ": \""<< *data << "\""
              << endl();
    if (file) { delete file; file = nullptr; }
    return {};
  }
  return {file};
}


} //?namespace rtl
} //?namespace scabbard
