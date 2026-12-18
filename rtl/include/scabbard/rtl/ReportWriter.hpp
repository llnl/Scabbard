/**
 * @file ReportWriter.hpp
 * @author osterhoutan (osterhoutan+scabbard@gmail.com)
 * @brief output to desired location the final report of Scabbard's verification process
 * @version alpha 0.0.1
 * @date 2026-05-11
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include <scabbard/rtl/StateMachine.hpp>

namespace scabbard {
namespace rtl {


struct ReportOptions {
  bool report_uninitialized_reads = false;
  bool report_atomic_conflicts = false;
  bool report_suppress_possible_races = false;
  bool report_suppress_unprotected_HRW = false;
  bool report_verbose = false;
};

void print_report(const StateMachine::ResultList_t& results,
                  const ReportOptions& options = ReportOptions());


} //?namespace rtl
} //?namespace scabbard
