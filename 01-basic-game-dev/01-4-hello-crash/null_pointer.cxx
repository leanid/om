#include "crash_report.hxx"

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <print>

#include <ucontext.h>

namespace om
{

constexpr const char* g_missing_path =
    "/definitely/not/exists/01-4-hello-crash.txt";

const char* g_program = "<unknown>";

// Обработчик сигнала - не обычная функция: здесь нельзя пользоваться
// исключениями и желательно не трогать malloc/stdio. Мы используем
// fprintf/libunwind/__cxa_demangle ради наглядности; для учебного
// crash reporter'а этого достаточно (подробности - в crash_report.hxx).
void crash_handler(int signal, siginfo_t* info, void* raw_context)
{
    auto* context = static_cast<ucontext_t*>(raw_context);

    std::fprintf(stdout, "\n=== fatal signal ===\n");
    std::fprintf(stdout, "signal: %d (%s)\n", signal, om::signal_name(signal));
    if (info != nullptr)
    {
        std::fprintf(stdout,
                     "code:   %d (%s)\n",
                     info->si_code,
                     om::signal_code_name(signal, info->si_code));
        if (signal == SIGSEGV || signal == SIGBUS || signal == SIGILL ||
            signal == SIGFPE || signal == SIGTRAP)
        {
            std::fprintf(stdout, "address: %p\n", info->si_addr);
        }
        if (info->si_errno != 0)
        {
            std::fprintf(stdout,
                         "errno:   %d (%s)\n",
                         info->si_errno,
                         std::strerror(info->si_errno));
        }
    }
    om::print_process_info(stdout, g_program);

    std::println(stdout, "{}", "\nregisters:");
    om::print_registers(stdout, context);

    std::println(stdout, "{}", "\nbacktrace:");
    om::print_backtrace(stdout, context);

    // _Exit, а не exit: после SIGSEGV нельзя доверять ни куче, ни stdio.
    // Деструкторы и atexit-обработчики могут упасть ещё раз.
    std::fflush(stdout);
    std::_Exit(128 + signal);
}

void install_crash_handler(const char* program)
{
    g_program = program;

    struct sigaction action{};
    action.sa_sigaction = &crash_handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_SIGINFO | SA_RESTART;

    for (const int signal :
         { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP })
    {
        if (sigaction(signal, &action, nullptr) != 0)
        {
            std::perror("sigaction");
        }
    }
}

void crash_with_null_file()
{
    // Файла нет, поэтому fopen вернёт nullptr. Проверки результата нет:
    // следующий же fgets разыменует нулевой указатель.
    std::FILE* file = std::fopen(g_missing_path, "rb");

    std::array<char, 128> buffer{};
    std::fgets(buffer.data(), buffer.size(), file);
    std::print(file, "%s", buffer);
    std::fclose(file);
}

} // namespace om

int main(int argc, char** argv)
{
    om::install_crash_handler(argc > 0 ? argv[0] : "<unknown>");

    std::println("{}", "01-4-hello-crash: null pointer example");
    std::println("path: {}\n", om::g_missing_path);
    std::println("{}", "opening a missing file without checking the result...");
    std::fflush(stdout);

    om::crash_with_null_file();

    std::println("unreachable");
    return EXIT_SUCCESS;
}
