/**
 * @file main.cpp
 * @author Andrew Osterhout
 * @brief 
 * @version 0.1
 * @date 2023-04-05
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include <scabbard/TraceData.hpp>
#include <scabbard/Metadata.hpp>
#include <scabbard/rtl/osteam.hpp>
#include <scabbard/rtl/ReportWriter.hpp>
#include <scabbard/rtl/globals.hpp>
#include <scabbard/rtl/calls.hpp>


#include <sstream>
#include <bitset>

namespace scabbard{
namespace rtl {


inline ostream& operator << (ostream&, const StateMachine::DataPtr_t&);
inline ostream& operator << (ostream& out, const StateMachine::Result::Status& status);

void printResult(const StateMachine::Result& res);


void print_report(const StateMachine::ResultList_t& results, const ReportOptions& options) {
  SCAB_SOUT.setLogType("REPORT").setLabel("scab.rtl");
  SCAB_SOUT << nl() << "DEFAULT STREAM BEHAVIOR: " << ((DEFAULT_STREAM_BEHAVIOR() == 1u) 
                                            ? "legacy (default)"
                                            : "per-thread");
  if (results.size() == 0u) {
    SCAB_SOUT << nl() << "NO ISSUES FOUND" << endl();
    return;
  }
  auto print_report = [&](const StateMachine::Result& res, std::size_t count) -> void {
    SCAB_SOUT << nl()
              << "- {" << indent(4u) << nl()
              << "RESULT: " << res.status << nl()
              << "INFO: \"" << res.msg << '"' << nl()
              << "OCCURRENCE COUNT: " << count << nl();
    if (not res.second_td) 
      SCAB_SOUT << "EVENT 1: " << indent(4u) << res.first_td << dedent(4u) << nl()
                << "EVENT 2: null" << dedent(2u) << nl();
    else if (res.first_td->time_stamp < res.second_td->time_stamp)
      SCAB_SOUT << "EVENT 1: " << indent(4u) << res.first_td  << dedent(4u) << nl()
                << "EVENT 2: " << indent(4u) << res.second_td << dedent(6u) << nl();
    else
      SCAB_SOUT << "EVENT 1: " << indent(4u) << res.second_td << dedent(4u) << nl()
                << "EVENT 2: " << indent(4u) << res.first_td  << dedent(6u) << nl();
    SCAB_SOUT << '}' << dedent(2u);
  };

  size_t i = 0u;
  for (auto [res, count] : results) { 
    switch (res.status)
    {
      case StateMachine::Result::Status::READ_UNINIT_D:
      case StateMachine::Result::Status::READ_UNINIT_H:
        if (options.report_uninitialized_reads) 
          print_report(res, count);
        continue;
      case StateMachine::Result::Status::POS_RACE_DR_HW:
      case StateMachine::Result::Status::POS_RACE_HR_DW:
        if (not options.report_suppress_possible_races)
          print_report(res, count);
        continue;
      case StateMachine::Result::Status::UNPROTECTED_HR:
      case StateMachine::Result::Status::UNPROTECTED_HW:
        if (not options.report_suppress_unprotected_HRW)
          print_report(res, count);
        continue;
      case StateMachine::Result::Status::RACE_DR_HW:
      case StateMachine::Result::Status::RACE_HR_DW:
        print_report(res, count);
        continue;

      case StateMachine::Result::Status::GOOD:
        SCAB_SOUT << nl() << "- NO data races were found :)" << endl();
        SCAB_SOUT.reset();
        SCAB_SOUT << '\n';
        return;

      case StateMachine::Result::Status::INTERNAL_ERROR:
        SCAB_SOUT.setLogType("ERROR");
        SCAB_SOUT << nl() << "- {" << indent(4u)
                  << nl() << "RESULT: " << res.status
                  << nl() << "ERROR MSG: \"" << res.msg << '"'
                  << nl() << "OCCURRENCE COUNT: " << count;
        if (res.first_td) {
          SCAB_SOUT << nl();
          if (not res.second_td) 
            SCAB_SOUT << "EVENT: " << indent(4u) << res.first_td << dedent(6u) << nl();
          else if (res.first_td->time_stamp < res.second_td->time_stamp)
            SCAB_SOUT << "EVENT 1: " << indent(4u) << res.first_td  << dedent(4u) << nl()
                      << "EVENT 2: " << indent(4u) << res.second_td << dedent(6u) << nl();
          else
            SCAB_SOUT << "EVENT 1: " << indent(4u) << res.second_td << dedent(4u) << nl()
                      << "EVENT 2: " << indent(4u) << res.first_td  << dedent(6u) << nl();
        }
          // SCAB_SOUT << nl()
          //           << "EVENT 1: " << *res.first.first_td->metadata << nl()
          //           << "TIME: " << res.first.first_td->time_stamp;
        SCAB_SOUT << dedent(2u) << nl() << '}' << dedent(2u);
        SCAB_SOUT.setLogType("REPORT");
        //exit(EXIT_FAILURE);
        break;

      default:
        SCAB_SERR << SetLabel("scabbard.rtl.report") << SetLogType("ERROR") << nl() 
                  << "!unknown result code!" << endl();
        // exit(EXIT_FAILURE);
        return;   
    }
  }
  SCAB_SOUT.reset();
  SCAB_SOUT << '\n';
  return;
}

inline ostream& operator << (ostream& out, const SrcMetadata& data) {
  out << "[`" << data.fnName << "()`:"<<data.line<<','<<data.col<<"](\""<< data.srcFile << "\":" 
              << data.line << ',' << data.col << ')';
  return out;
}
// inline ostream& operator << (ostream& out, const HostThreadId& threadId) {
//   out << "0x" << std::hex << (std::uintptr_t)threadId << std::dec;
//   return out;
// }
inline ostream& operator << (ostream& out, const jobId_t& jobId) {
  (*out) << "{stream: 0x" << std::hex << jobId.STREAM << std::dec 
         << ", job: " << jobId.JOB << '}'; 
  return out;
}
inline ostream& operator << (ostream& out, const blockId_t& id) {
  (*out) << "{x: " << id.x << ", y: " << id.y << ", z: " << id.z << '}';
  return out;
}
inline ostream& operator << (ostream& out, const threadId_t& id) {
  (*out) << "{x: " << id.x << ", y: " << id.y << ", z: " << id.z << '}';
  return out;
}
inline ostream& operator << (ostream& out, const DeviceThreadId& threadId) {
  out << '{' << indent(2u) << nl()
      << "job: " << threadId.job << nl()
      << "block: " << threadId.block << nl()
      << "thread: " << threadId.thread << dedent(2u) << nl()
      << '}';
  return out;
}
ostream& operator << (ostream& out, const InstrData& data) {
  std::bitset<16u> bs(data);
  return (out 
    << std::string((data & InstrData::ON_DEVICE) ? "ON_DEVICE, " : "")
    << std::string((data & InstrData::ON_HOST) ? "ON_HOST, " : "")
    << std::string((data & InstrData::ATOMIC) ? "ATOMIC, " : "")
    << std::string((data & InstrData::READ) ? "READ, " : "")
    << std::string((data & InstrData::WRITE) ? "WRITE, " : "")
    << std::string((data & InstrData::ASYNC) ? "ASYNC_OP, " : "")
    << std::string((data & InstrData::ALLOCATE) ? "ALLOCATE, " : "")
    << std::string((data & InstrData::FREE) ? "FREE, " : "")
    << std::string((data & InstrData::LAUNCH_EVENT) ? "KERNEL_LAUNCH, " : "")
    << std::string((data & InstrData::SYNC_EVENT) ? "SYNC_EVENT, " : "")
    << std::string((data & InstrData::UNKNOWN_HEAP) ? "UNKNOWN_HEAP, " : "")
    << std::string((data & InstrData::DEVICE_HEAP) ? "DEVICE_HEAP, " : "")
    << std::string((data & InstrData::HOST_HEAP) ? "HOST_HEAP, " : "")
    << std::string((data & InstrData::MANAGED_MEM) ? "MANAGED_MEM, " : "")
    << std::string((data & InstrData::_OPT_USED) ? "OPT_DATA, " : "")
    << std::string((data & InstrData::_RUNTIME_CONDITIONAL) ? "RT_COND, " : "")
    << "0b" << bs);
}

inline ostream& operator << (ostream& out, const TraceData& td) {
  const InstrData FILTER = ON_CPU | ON_GPU | _OPT_DATA_USED;
  switch (td.data & FILTER) {
    case ON_CPU:
      out << '{' << indent(2u) << nl()
          << "time: " << td.time_stamp << nl()
          << "device: HOST / CPU" << nl()
          << "address: 0x" << std::hex << td.ptr << std::dec << nl() 
          << "srcLoc: " << *td.metadata << nl()
          << "metadata: [" << td.data << ']' << nl()
          << "threadID: 0x" << std::hex << td.threadId.host << std::dec
          << dedent(2u) << nl() << '}';
      break;
    case ON_CPU | _OPT_DATA_USED:
      out << '{' << indent(2u) << nl()
          << "time: " << td.time_stamp << nl()
          << "device: HOST / CPU" << nl()
          << "address: [0x" << std::hex << td.ptr << ", " 
                       "0x" << td.ptr + td._OPT_DATA << std::dec << ')' << nl()
          << "size: " << td._OPT_DATA << nl()
          << "srcLoc: " << *td.metadata << nl()
          << "metadata: [" << td.data << ']' << nl()
          << "threadID: 0x" << std::hex << td.threadId.host << std::dec
          << dedent(2u) << nl() << '}';
      break;
    case ON_GPU:
      out << '{' << indent(2u) << nl()
          << "time: " << td.time_stamp << nl()
          << "device: DEVICE / GPU" << nl()
          << "address: 0x" << std::hex << td.ptr << std::dec << nl() 
          << "srcLoc: " << *td.metadata << nl() //might cause issues with memory accessibility
          << "metadata: [" << td.data << ']' << nl()
          << "threadID: " << td.threadId.device
          << dedent(2u) << nl() << '}';
      break;
    case ON_GPU | _OPT_DATA_USED:
      out << '{' << indent(2u) << nl()
          << "time: " << td.time_stamp << nl()
          << "device: DEVICE / GPU" << nl()
          << "address: [0x" << std::hex << td.ptr << ", " 
                       "0x" << td.ptr + td._OPT_DATA << std::dec << ')' << nl()
          << "size: " << td._OPT_DATA << nl()
          << "srcLoc: " << *td.metadata << nl() //might cause issues with memory accessibility
          << "metadata: [" << td.data << ']' << nl()
          << "threadID: " << td.threadId.device
          << dedent(2u) << nl() << '}';
      break;
    default:
      SCAB_SERR << SetLabel("scabbard.rtl.report") << SetLogType("ERROR") << nl() 
                << "scabbard::TraceData::Print could does not support this kind of Trace Data (`"  << td.data << "`)" << endl();
      break;
  }
  return out;
}

inline ostream& operator << (ostream& out, const StateMachine::DataPtr_t& _td) {
  if (_td)
    return (out << *_td);
  return (out << "null");
}
inline ostream& operator << (ostream& out, const StateMachine::Result::Status& status)
{
  switch (status)
  {
    case StateMachine::Result::Status::READ_UNINIT_D: 
    case StateMachine::Result::Status::READ_UNINIT_H:
      return (out << "READ FROM UNINITIALIZED MEMORY");
    case StateMachine::Result::Status::RACE_DR_HW:
    case StateMachine::Result::Status::RACE_HR_DW:
      return (out << "DATA RACE FOUND");
    case StateMachine::Result::Status::POS_RACE_DR_HW:
    case StateMachine::Result::Status::POS_RACE_HR_DW:
      return (out << "POSSIBLE Data Race Found");
    case StateMachine::Result::Status::UNPROTECTED_HR:
      return (out << "Unprotected Host Read detected");
      case StateMachine::Result::Status::UNPROTECTED_HW:
      return (out << "Unprotected Host Write detected");
    case StateMachine::Result::Status::GOOD:
      return (out << "NO issues detected :)");
    case StateMachine::Result::Status::INTERNAL_ERROR:
      return (out << "Internal ERROR occurred in Scabbard RTL");
    default:
      return (out << "<UNKNOWN_STATUS>");
  }
}


} //?namespace rtl 
} //?namespace scabbard
