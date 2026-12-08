cmake_minimum_required(VERSION 4.5.1)

# Оба примера Linux-only: sigaction/siginfo/ucontext, SYS_gettid, libunwind.
if(NOT
   CMAKE_SYSTEM_NAME
   STREQUAL
   "Linux")
    message(STATUS "01-4-hello-crash: examples are Linux-only, skipping")
    return()
endif()

project(01-4-hello-crash CXX)

find_package(PkgConfig REQUIRED)
# libunwind-generic сам определит архитектуру (x86_64, aarch64 и др.)
pkg_check_modules(
    unwind
    REQUIRED
    IMPORTED_TARGET
    libunwind-generic)

function(om_add_crash_example target source)
    add_executable(${target} ${source})
    target_compile_features(${target} PRIVATE cxx_std_23)
    target_link_libraries(${target} PRIVATE PkgConfig::unwind)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        # Frame pointer полезен и для отладчика, и как запасной способ
        # развернуть стек. -rdynamic добавляет имена функций в .dynsym.
        target_compile_options(${target} PRIVATE -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -rdynamic)
    endif()
endfunction()

om_add_crash_example(01-4-crash-null null_pointer.cxx)
om_add_crash_example(01-4-crash-exception uncaught_exception.cxx)

include(CTest)

if(BUILD_TESTING)
    # Программы падают специально: проверяем, что обработчик напечатал
    # нужную диагностику. PASS_REGULAR_EXPRESSION важнее кода возврата.
    add_test(NAME check_01_4_null_crash COMMAND 01-4-crash-null)
    set_tests_properties(check_01_4_null_crash
                         PROPERTIES PASS_REGULAR_EXPRESSION "SIGSEGV")

    add_test(NAME check_01_4_uncaught_exception COMMAND 01-4-crash-exception)
    set_tests_properties(check_01_4_uncaught_exception
                         PROPERTIES PASS_REGULAR_EXPRESSION "ios_base::failure")
endif()
