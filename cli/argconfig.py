"""*
 * @file argconfig.py
 * @author osterhoutan (osterhoutan+scabbard@gmail.com)
 * @brief configures the argument parser for the scabbard python script
 * @date 2024-05-23
 * 
 *"""
 
from argparse import ArgumentParser, SUPPRESS as SUPPRESS_ARG
from typing import List
from datetime import timedelta
import re

__all__ = ['ScabbardArgParser','parseScabbardArgs','printScabbardHelp']

TIME_UNITS = {
    'us': 'microseconds',
    'µs': 'microseconds',  # Optional: supports the Greek micro symbol
    'ms': 'milliseconds',
    's': 'seconds',
    'm': 'minutes',
    'h': 'hours',
    'd': 'days',
    'w': 'weeks',
}

# Sort keys by length descending so multi-char units ('ms', 'us') match first
UNIT_PATTERN = '|'.join(sorted(TIME_UNITS.keys(), key=len, reverse=True))
TOKEN_REGEX = re.compile(rf'(\d+(?:\.\d+)?)({UNIT_PATTERN})')


def parse_duration(value: str) -> timedelta:
    cleaned = value.strip().lower()
    matches = list(TOKEN_REGEX.finditer(cleaned))

    # Verify the entire string consisted solely of valid number+unit pairs
    if not matches or ''.join(m.group(0) for m in matches) != cleaned:
        raise argparse.ArgumentTypeError(
            f"Invalid duration '{value}'. Examples: '500ms', '250us', '10s',"
            " '1h30m'."
        )

    total = timedelta()
    for match in matches:
        amount, unit = match.groups()
        total += timedelta(**{TIME_UNITS[unit]: float(amount)})
    return total

ScabbardArgParser: ArgumentParser = ArgumentParser(
        prog="scabbard",
        usage="""
        Scabbard is a tool that allows you to track down data races that occur between a GPU and CPU 
          (GPU write and CPU read) that occur because of the new heterogenous memory models gpu code
          now enjoys.  It is currently only designed to work with AMDs Hip programming language.
          
        Using scabbard is a three step process:
          (1) build your code using scabbards instrumentation tool(s).
          (2) run your instrumented code.
          (3) read and interpret the results.
          
        Use:   <>-data-type  {}-optional   []-required   ...-multiple accepted
          $ scabbard [mode] -h 
          Use -h on a subprogram/mode to learn more on how to use it.
        """,
        epilog="""
        no support information yet provided. (TODO)
        """    
    )

_SubArgParser = ScabbardArgParser.add_subparsers(
        title='mode',
        description="""
        The mode in which you wish the scabbard interface to function.
        """,
        help="Choose the mode that correlates to your current step",
    )

InstrArgParser = _SubArgParser.add_parser('instr',
        # aliases=['build','instrument','instr','compile','link'
        #          'Build','Instrument','Instr','Compile','Link'
        #          'BUILD','INSTRUMENT','INSTR','COMPILE','LINK'],
        prog='instrument single file compilation',
        help="use this to launch your build process(es) so that instrumented binaries are produced. (FOR SINGLE FILE BUILDS ONLY)",
        usage="""
            <>-data-type  {}-optional   []-required   ...-multiple accepted
        
        $ scabbard instr  [build-tool-exe] {extra-build args}...  
        
        example:
          $ scabbard instr hipcc main.cpp
        """,
        epilog="""
        no support information yet provided. (TODO)
        """   
    )
InstrArgParser.set_defaults(mode='instr')

BuildArgParser = _SubArgParser.add_parser('build',
        # aliases=['build','instrument','instr','compile','link'
        #          'Build','Instrument','Instr','Compile','Link'
        #          'BUILD','INSTRUMENT','INSTR','COMPILE','LINK'],
        prog='instrument a make or cmake recipe',
        help="use this to launch your build process(es) that have already been configured to use the scabbard instrumenter",
        usage="""
            <>-data-type  {}-optional   []-required   ...-multiple accepted
        
        $ scabbard build [build-tool-exe] {extra-build args}...  
        
        example:
          $ scabbard build make all -j 1
        """,
        epilog="""
        no support information yet provided. (TODO)
        """   
    )
BuildArgParser.set_defaults(mode='build')

RunArgParser = _SubArgParser.add_parser('run',
        aliases=['trace','run','launch','verify',
                 'Trace','Run','Launch','Verify',
                 "TRACE","RUN","LAUNCH","VERIFY"],
        prog='program-runner',
        help="use this to launch an instrumented executable to produce a trace file",
        usage="""
                <>-data-type   {}-optional   []-required   ...-multiple accepted
        
        $ scabbard run {options} [instrumented-exe] {extra-launch-args}...  
        
        example:
          $ scabbard run ./my-exe -my --extra="launch args"
        """,
        epilog="""
        no support information yet provided. (TODO)
        """  
    )
RunArgParser.set_defaults(mode='run')

VerifArgParser = _SubArgParser.add_parser('verif',
        # aliases=['verify','verif','analyse','analyze',
        #          'Verify','Verif','Analyze','Analyse',
        #          'VERIFY','VERIF','ANALYZE','ANALYSE'],
        prog='verifier',
        help="[LEGACY] This mode is no longer used as Scabbard is now an online data race detector."
             "(i.e. Verification occurs along side your application during the run step)"
             "[/LEGACY]",
        usage="""
            [LEGACY] 
              This mode is no longer used as Scabbard is now an online data race detector. (YEA!)
              (i.e. Verification occurs along side your application during the run step)
            [/LEGACY]
        """,
        epilog="""
        [LEGACY/]
        """
    )
VerifArgParser.set_defaults(mode='verif')

BuildArgParser.add_argument('--lmod-load','-lml',
        nargs=1,
        default=None,
        dest="lmod_load",
        metavar='<str:LModModule>',
        required=False,
        help="LMod module(s) to load before running the commands."
             "Can be an \" enclosed string of multiple space separated"
             "LMod modules.  Using '/' with specific version numbers is recommended."
    )
InstrArgParser.add_argument('--lmod-load','-lml',
        nargs=1,
        default=None,
        dest="lmod_load",
        metavar='<str:LModModule>',
        required=False,
        help="LMod module(s) to load before running the commands."
             "Can be an \" enclosed string of multiple space separated"
             "LMod modules.  Using '/' with specific version numbers is recommended."
    )


RunArgParser.add_argument('--device-buffer-size','-b',
        nargs=1,
        dest='device_buffer_size',
        type=int,
        default=None,
        metavar='<uint64>',
        required=False,
        help= "Size of the device cycle buffer--in number of event entires--"
              "generated for every kernel launch "
              "(default: 65536; min: 4096; max: 4294967296). "
              "[decrease if memory balloons; increase if data loss occurs]"
    )
RunArgParser.add_argument('--pool-cache-len','-l',
        nargs=1,
        dest='pool_cache_len',
        type=int,
        default=None,
        metavar='<uint64>',
        required=False,
        help= "Max number of unused allocation chunks to cache for re-use "
              "(default: 64; min: 8; max: 4096). "
              "Increasing this MIGHT improve runtime, and decreasing MIGHT improve memory usage. "
              "[decrease if memory usage balloons; "
              "increase if runtime is more than 8x-10x slower than w/out Scabbard]"
    )
RunArgParser.add_argument('--cycle-delay','-d',
        nargs=1,
        dest='cycle_delay',
        type=parse_duration,
        default=None,
        metavar='<timedelta>',
        required=False,
        help= "The delay in specified unit that scabbard's work cycle will sleep between runs "
              "(default: 2ms; min: 5µs; max: 2s). "
              "Decreasing this MIGHT improve runtime. "
              "[supported units: s-seconds, ms-milliseconds, us/µs-microseconds]"
    )
RunArgParser.add_argument('--stdout','-o',
        nargs=1,
        default=None,
        metavar='<filepath>',
        required=False,
        help= "File to write scabbard output to (default: stdout). "
              "Scabbard RTL writes it's final results to this pipe."
    )
RunArgParser.add_argument('--stderr','-e',
        nargs=1,
        default=None,
        metavar='<filepath>',
        required=False,
        help= "File to write scabbard error messages (default: stderr). "
              "Scabbard RTL writes status updates and error messages to this pipe."
    )
RunArgParser.add_argument('--report-uninitialized-reads','-u',
        action='store_true',
        dest="report_uninitialized_reads",
        required=False,
        help= "Report reads from uninitialized memory. "
              "(NOTE: This is a new feature and may not be fully supported yet.  Use at your own risk.)"
    )
RunArgParser.add_argument('--report-suppress-possible-races','-P',
        action='store_true',
        dest="report_suppress_possible_races",
        required=False,
        help= "Suppress the Report of the instances of DW->HR/HW->DR that occur without launch/syncs in between. "
              "(NOTE: Useful when you use unsupported coding patterns to clear up the report.)"
    )
RunArgParser.add_argument('--report-suppress-unprotected-host-rw','-U',
        action='store_true',
        dest="report_suppress_unprotected_host_rw",
        required=False,
        help= "Suppress the Report of the instances of the host reading and writing to memory currently not in it's control. "
              "(NOTE: Useful when you use unsupported coding patterns to clear up the report.)"
    )
RunArgParser.add_argument('--report-atomic-conflicts','-a',
        action='store_true',
        dest="report_atomic_conflicts",
        required=False,
        help= SUPPRESS_ARG
            #   "Report possible data races that occur in conjunction with atomic operations. "
            #   "(NOTE: atomics are always order valid but can be used incorrectly causing data race like bugs)"
    )
RunArgParser.add_argument('--verbose-updates','-v',"--verbose",
        action='store_true',
        dest="verbose_updates",
        required=False,
        help="Enable verbose reporting of the number of data points read from the device every time, "
             "not just when there is a loss of data points."
    )

def parseScabbardArgs(argv:List[str]) -> tuple:
    return ScabbardArgParser.parse_known_args(argv)


def printScabbardHelp() -> None:
    ScabbardArgParser.print_help()
 
 