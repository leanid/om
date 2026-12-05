cmake_minimum_required(VERSION 4.5.1)

# Оба примера Linux-only: sigaction/siginfo/ucontext, SYS_gettid, libunwind.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(STATUS "01-4-hello-crash: examples are Linux-only, skipping")
    return()
endif()

project(01-4-hello-crash CXX)

# libunwind умеет разворачивать стек и по ucontext из обработчика сигнала,
# и по обычному контексту из terminate-обработчика.
find_path(UNWIND_INCLUDE_DIR NAMES libunwind.h REQUIRED)
find_library(UNWIND_LIBRARY NAMES unwind REQUIRED)

# На x86_64/aarch64 часть символов libunwind лежит в архитектурной
# библиотеке (libunwind-x86_64.so, libunwind-aarch64.so, ...).
find_library(UNWIND_ARCH_LIBRARY NAMES unwind-${CMAKE_SYSTEM_PROCESSOR})

set(OM_UNWIND_LIBRARIES ${UNWIND_LIBRARY})
if(UNWIND_ARCH_LIBRARY)
    list(INSERT OM_UNWIND_LIBRARIES 0 ${UNWIND_ARCH_LIBRARY})
endif()

message(STATUS "01-4-hello-crash: libunwind = ${OM_UNWIND_LIBRARIES}")

function(om_add_crash_example target source)
    add_executable(${target} ${source})
    target_compile_features(${target} PRIVATE cxx_std_23)
    target_include_directories(${target} PRIVATE ${UNWIND_INCLUDE_DIR})
    target_link_libraries(${target} PRIVATE ${OM_UNWIND_LIBRARIES}
        ${CMAKE_DL_LIBS})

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
    set_tests_properties(check_01_4_null_crash PROPERTIES
        PASS_REGULAR_EXPRESSION "SIGSEGV")

    add_test(NAME check_01_4_uncaught_exception COMMAND 01-4-crash-exception)
    set_tests_properties(check_01_4_uncaught_exception PROPERTIES
        PASS_REGULAR_EXPRESSION "ios_base::failure")
endif()
