#include "crash_report.hxx"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fstream>
#include <typeinfo>

#include <cxxabi.h>

namespace
{

constexpr const char* g_missing_path =
    "/definitely/not/exists/01-4-hello-crash.txt";

const char* g_program = "<unknown>";

void print_exception_type(std::FILE* out)
{
    const std::type_info* type = abi::__cxa_current_exception_type();
    if (type == nullptr)
    {
        std::fprintf(out, "type: <unknown>\n");
        return;
    }

    int   demangle_status = 0;
    char* demangled =
        abi::__cxa_demangle(type->name(), nullptr, nullptr, &demangle_status);
    std::fprintf(out,
                 "type: %s\n",
                 demangle_status == 0 && demangled != nullptr ? demangled
                                                              : type->name());
    std::free(demangled);
}

void print_exception_message(std::FILE* out)
{
    // В terminate-обработчике текущее исключение ещё доступно. Rethrow
    // нужен только для того, чтобы поймать его и вызвать what().
    std::exception_ptr current = std::current_exception();
    if (!current)
    {
        std::fprintf(out, "what(): <exception object is not available>\n");
        return;
    }

    try
    {
        std::rethrow_exception(current);
    }
    catch (const std::exception& error)
    {
        std::fprintf(out, "what(): %s\n", error.what());
    }
    catch (...)
    {
        std::fprintf(out, "what(): <not derived from std::exception>\n");
    }
}

void terminate_handler()
{
    // Сохраняем errno до fprintf/demangle: они могут его изменить.
    const int saved_errno = errno;

    std::fprintf(stdout, "\n=== std::terminate: uncaught exception ===\n");
    om::print_process_info(stdout, g_program);
    print_exception_type(stdout);
    print_exception_message(stdout);
    if (saved_errno != 0)
    {
        std::fprintf(stdout,
                     "errno: %d (%s)\n",
                     saved_errno,
                     std::strerror(saved_errno));
    }

    std::fprintf(stdout,
                 "\nbacktrace (from the terminate handler, includes the "
                 "throw site):\n");
    // Пропускаем первый служебный кадр (print_backtrace/terminate_handler).
    om::print_backtrace(stdout, nullptr, 1);

    std::fflush(stdout);
    std::_Exit(EXIT_FAILURE);
}

void open_missing_file()
{
    std::ifstream file;
    // Теперь любая ошибка потока (failbit/badbit) будет исключением.
    file.exceptions(std::ios::failbit | std::ios::badbit);

    // Файла нет: open() выставит failbit и бросит std::ios_base::failure.
    // Никто это исключение не ловит, поэтому вызовется std::terminate().
    file.open(g_missing_path);

    std::printf("unreachable: file is_open=%d\n", file.is_open());
}

} // namespace

int main(int argc, char** argv)
{
    g_program = argc > 0 ? argv[0] : "<unknown>";
    std::set_terminate(&terminate_handler);

    std::printf("01-4-hello-crash: uncaught exception example\n");
    std::printf("path: %s\n", g_missing_path);
    std::printf("opening a missing file with ifstream exceptions enabled...\n");
    std::fflush(stdout);

    open_missing_file();

    std::printf("unreachable\n");
    return EXIT_SUCCESS;
}
