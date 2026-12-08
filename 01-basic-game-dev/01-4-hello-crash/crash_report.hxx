#pragma once

#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include <cxxabi.h>
#include <dlfcn.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>

// Общие утилиты для обоих примеров: имена сигналов, регистры и разворот
// стека через libunwind. Заголовок header-only, чтобы примеры оставались
// маленькими и самостоятельными.
#define UNW_LOCAL_ONLY
#include <libunwind.h>

namespace om
{

inline const char* signal_name(int signal)
{
    switch (signal)
    {
        case SIGABRT:
            return "SIGABRT";
        case SIGBUS:
            return "SIGBUS";
        case SIGFPE:
            return "SIGFPE";
        case SIGILL:
            return "SIGILL";
        case SIGSEGV:
            return "SIGSEGV";
        case SIGTRAP:
            return "SIGTRAP";
        default:
            return "unknown signal";
    }
}

inline const char* signal_code_name(int signal, int code)
{
    switch (signal)
    {
        case SIGSEGV:
            switch (code)
            {
                case SEGV_MAPERR:
                    return "SEGV_MAPERR (address is not mapped)";
                case SEGV_ACCERR:
                    return "SEGV_ACCERR (invalid permissions)";
#ifdef SEGV_BNDERR
                case SEGV_BNDERR:
                    return "SEGV_BNDERR (bounds check failed)";
#endif
#ifdef SEGV_PKUERR
                case SEGV_PKUERR:
                    return "SEGV_PKUERR (protection key)";
#endif
                default:
                    return "SEGV_???";
            }
        case SIGBUS:
            switch (code)
            {
                case BUS_ADRALN:
                    return "BUS_ADRALN (invalid address alignment)";
                case BUS_ADRERR:
                    return "BUS_ADRERR (nonexistent physical address)";
                case BUS_OBJERR:
                    return "BUS_OBJERR (object-specific hardware error)";
                default:
                    return "BUS_???";
            }
        case SIGILL:
            switch (code)
            {
                case ILL_ILLOPC:
                    return "ILL_ILLOPC (illegal opcode)";
                case ILL_ILLOPN:
                    return "ILL_ILLOPN (illegal operand)";
                case ILL_ILLADR:
                    return "ILL_ILLADR (illegal addressing mode)";
                case ILL_ILLTRP:
                    return "ILL_ILLTRP (illegal trap)";
                case ILL_PRVOPC:
                    return "ILL_PRVOPC (privileged opcode)";
                case ILL_PRVREG:
                    return "ILL_PRVREG (privileged register)";
                case ILL_COPROC:
                    return "ILL_COPROC (coprocessor error)";
                case ILL_BADSTK:
                    return "ILL_BADSTK (internal stack error)";
                default:
                    return "ILL_???";
            }
        case SIGFPE:
            switch (code)
            {
                case FPE_INTDIV:
                    return "FPE_INTDIV (integer divide by zero)";
                case FPE_INTOVF:
                    return "FPE_INTOVF (integer overflow)";
                case FPE_FLTDIV:
                    return "FPE_FLTDIV (floating-point divide by zero)";
                case FPE_FLTOVF:
                    return "FPE_FLTOVF (floating-point overflow)";
                case FPE_FLTUND:
                    return "FPE_FLTUND (floating-point underflow)";
                case FPE_FLTRES:
                    return "FPE_FLTRES (inexact result)";
                case FPE_FLTINV:
                    return "FPE_FLTINV (invalid operation)";
                case FPE_FLTSUB:
                    return "FPE_FLTSUB (subscript out of range)";
                default:
                    return "FPE_???";
            }
        case SIGTRAP:
            switch (code)
            {
                case TRAP_BRKPT:
                    return "TRAP_BRKPT (breakpoint)";
                case TRAP_TRACE:
                    return "TRAP_TRACE (single-step)";
#ifdef TRAP_BRANCH
                case TRAP_BRANCH:
                    return "TRAP_BRANCH (branch trace)";
#endif
#ifdef TRAP_HWBKPT
                case TRAP_HWBKPT:
                    return "TRAP_HWBKPT (hardware breakpoint)";
#endif
                default:
                    return "TRAP_???";
            }
        case SIGABRT:
            return "abort() or an assertion failure";
        default:
            return "?";
    }
}

inline void print_process_info(std::FILE* out, const char* program)
{
    std::fprintf(out, "binary: %s\n", program);
    std::fprintf(out,
                 "pid: %d, tid: %ld\n",
                 static_cast<int>(::getpid()),
                 static_cast<long>(::syscall(SYS_gettid)));
}

inline void print_registers(std::FILE* out, const ucontext_t* context)
{
#if defined(__x86_64__) && defined(REG_RIP)
    const auto& registers = context->uc_mcontext.gregs;

    std::fprintf(out,
                 "  RIP=%016llx  RSP=%016llx  RBP=%016llx\n",
                 static_cast<unsigned long long>(registers[REG_RIP]),
                 static_cast<unsigned long long>(registers[REG_RSP]),
                 static_cast<unsigned long long>(registers[REG_RBP]));
    std::fprintf(out,
                 "  RAX=%016llx  RBX=%016llx  RCX=%016llx  RDX=%016llx\n",
                 static_cast<unsigned long long>(registers[REG_RAX]),
                 static_cast<unsigned long long>(registers[REG_RBX]),
                 static_cast<unsigned long long>(registers[REG_RCX]),
                 static_cast<unsigned long long>(registers[REG_RDX]));
    std::fprintf(out,
                 "  RSI=%016llx  RDI=%016llx  RFLAGS=%016llx\n",
                 static_cast<unsigned long long>(registers[REG_RSI]),
                 static_cast<unsigned long long>(registers[REG_RDI]),
                 static_cast<unsigned long long>(registers[REG_EFL]));
    std::fprintf(out,
                 "  R8 =%016llx  R9 =%016llx  R10=%016llx  R11=%016llx\n",
                 static_cast<unsigned long long>(registers[REG_R8]),
                 static_cast<unsigned long long>(registers[REG_R9]),
                 static_cast<unsigned long long>(registers[REG_R10]),
                 static_cast<unsigned long long>(registers[REG_R11]));
    std::fprintf(out,
                 "  R12=%016llx  R13=%016llx  R14=%016llx  R15=%016llx\n",
                 static_cast<unsigned long long>(registers[REG_R12]),
                 static_cast<unsigned long long>(registers[REG_R13]),
                 static_cast<unsigned long long>(registers[REG_R14]),
                 static_cast<unsigned long long>(registers[REG_R15]));
#else
    (void)context;
    std::fprintf(out, "  <register dump is implemented for x86_64 only>\n");
#endif
}

// signal_context != nullptr - разворачиваем стек с точки падения, которую
// ядро положило в ucontext_t. nullptr - разворачиваем стек от текущей
// функции (так работает обработчик std::terminate).
//
// ВАЖНО: libunwind, dladdr и __cxa_demangle не являются async-signal-safe.
// Для учебного crash reporter'а это нормально, но в production обработчик
// сигнала обычно пишет минимум через write() или разбирает core dump
// отдельным процессом.
inline void print_backtrace(std::FILE*        out,
                            const ucontext_t* signal_context = nullptr,
                            int               skip_frames    = 0,
                            int               max_frames     = 64)
{
    unw_context_t  local_context{};
    unw_context_t* unwind_context = nullptr;

    if (signal_context != nullptr)
    {
        unwind_context = reinterpret_cast<unw_context_t*>(
            const_cast<ucontext_t*>(signal_context));
    }
    else
    {
        unw_getcontext(&local_context);
        unwind_context = &local_context;
    }

    unw_cursor_t cursor{};
#if defined(UNW_INIT_SIGNAL_FRAME)
    const int init_result =
        signal_context != nullptr
            ? unw_init_local2(&cursor, unwind_context, UNW_INIT_SIGNAL_FRAME)
            : unw_init_local(&cursor, unwind_context);
#else
    const int init_result = unw_init_local(&cursor, unwind_context);
#endif

    if (init_result < 0)
    {
        std::fprintf(
            out, "  <unw_init_local failed: %s>\n", unw_strerror(init_result));
        return;
    }

    // Пропускаем служебные кадры (саму функцию печати стека).
    for (int skipped = 0; skipped < skip_frames; ++skipped)
    {
        if (unw_step(&cursor) <= 0)
        {
            return;
        }
    }

    for (int frame = 0; frame < max_frames; ++frame)
    {
        unw_word_t instruction_pointer = 0;
        if (unw_get_reg(&cursor, UNW_REG_IP, &instruction_pointer) < 0)
        {
            break;
        }
        if (instruction_pointer == 0)
        {
            break;
        }

        char       symbol[256]{};
        unw_word_t symbol_offset = 0;
        const int  name_result =
            unw_get_proc_name(&cursor, symbol, sizeof(symbol), &symbol_offset);

        Dl_info    module{};
        const bool has_module =
            dladdr(reinterpret_cast<void*>(instruction_pointer), &module) != 0;
        const char* module_name =
            has_module && module.dli_fname != nullptr ? module.dli_fname : "?";
        const auto module_offset =
            has_module && module.dli_fbase != nullptr
                ? instruction_pointer -
                      reinterpret_cast<unw_word_t>(module.dli_fbase)
                : 0;

        if (name_result == 0)
        {
            int   demangle_status = 0;
            char* demangled =
                abi::__cxa_demangle(symbol, nullptr, nullptr, &demangle_status);
            const char* printable_name =
                demangle_status == 0 && demangled != nullptr ? demangled
                                                             : symbol;

            std::fprintf(out,
                         "  #%-2d %p  %s + 0x%llx  (%s + 0x%llx)\n",
                         frame,
                         reinterpret_cast<void*>(instruction_pointer),
                         printable_name,
                         static_cast<unsigned long long>(symbol_offset),
                         module_name,
                         static_cast<unsigned long long>(module_offset));
            std::free(demangled);
        }
        else
        {
            std::fprintf(out,
                         "  #%-2d %p  <no symbol: %s>  (%s + 0x%llx)\n",
                         frame,
                         reinterpret_cast<void*>(instruction_pointer),
                         unw_strerror(name_result),
                         module_name,
                         static_cast<unsigned long long>(module_offset));
        }

        if (unw_step(&cursor) <= 0)
        {
            break;
        }
    }
}

} // namespace om
