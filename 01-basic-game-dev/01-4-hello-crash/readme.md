# 01-4-hello-crash — минимальный свой Sentry под Linux

Два маленьких примера о том, как поймать падение программы и напечатать
максимум полезной информации **до** того, как процесс умрёт.

| Файл                   | Таргет                  | Что демонстрирует                                      |
|------------------------|-------------------------|--------------------------------------------------------|
| `null_pointer.cxx`     | `01-4-crash-null`       | `SIGSEGV` от разыменования `nullptr`, обработчик сигнала |
| `uncaught_exception.cxx` | `01-4-crash-exception` | `std::terminate` от непойманного `std::ios_base::failure` |

Общий код печати регистров и разворота стека — в `crash_report.hxx`.
Стек разворачивается через **libunwind**: он умеет стартовать прямо с
`ucontext_t`, который ядро передаёт в обработчик сигнала.

Нужен системный пакет `libunwind-devel` (ALT/Fedora) или `libunwind-dev`
(Debian/Ubuntu).

## Сборка и запуск

```sh
cmake --build build/ninja-llvm --config Debug \
    --target 01-4-crash-null 01-4-crash-exception

./build/ninja-llvm/01-basic-game-dev/01-4-hello-crash/Debug/01-4-crash-null
./build/ninja-llvm/01-basic-game-dev/01-4-hello-crash/Debug/01-4-crash-exception
```

Или через CTest (обе программы падают специально, тест проверяет
диагностику в выводе):

```sh
ctest --test-dir build/ninja-llvm -C Debug -R '01_4' --output-on-failure
```

## Что смотреть в выводе

`01-4-crash-null`:

- номер и имя сигнала (`SIGSEGV`), `si_code` (`SEGV_MAPERR`) и адрес (`0x0`);
- `pid`/`tid` и путь к бинарнику;
- регистры `RIP`, `RSP`, `RBP`, ... на момент падения;
- стек: `fgets` -> `crash_with_null_file()` -> `main()`.

`01-4-crash-exception`:

- тип исключения (`std::ios_base::failure`; libc++ печатает его как
  `std::__1::ios_base::failure` — это тот же тип с inline namespace);
- `what()` — текст ошибки;
- `errno` на момент падения (`ENOENT`/`No such file or directory`);
- стек из `std::terminate`: видно `__cxa_throw`, `ios_base::clear` и место,
  где вызывался `open()`.

## Как получить номера строк

В стеке печатается `символ + смещение` и `модуль + смещение`. Для PIE
исполняемого файла смещение модуля — это тот адрес, который понимает
`addr2line` (смещение берите из строки `модуль + 0x...`):

```sh
llvm-addr2line -Cfipe build/ninja-llvm/01-basic-game-dev/01-4-hello-crash/Debug/01-4-crash-null 0x1234
```

Чтобы имена и строки были осмысленными, собирайте с `-g` (Debug/RelWithDebInfo).

## Как это устроено

1. **Обработчик сигнала.** `sigaction` с `SA_SIGINFO` даёт `siginfo_t`
   (адрес и код ошибки) и `ucontext_t` (регистры и точка падения).
   `unw_init_local2(..., UNW_INIT_SIGNAL_FRAME)` разворачивает стек
   начиная с упавшей инструкции.
2. **Исключение.** `std::set_terminate` подменяет обработчик, который
   вызывается, когда исключение нигде не поймано. Внутри всё ещё можно
   достать текущее исключение через `std::current_exception()`, а стек
   развернуть обычным `unw_getcontext`/`unw_init_local`.
3. **`_Exit`, а не `exit`.** После `SIGSEGV` нельзя доверять куче и
   глобальным объектам: деструкторы и `atexit` могут упасть ещё раз.

## Важные ограничения

- `fprintf`, `libunwind`, `dladdr` и `__cxa_demangle` не являются
  async-signal-safe. Для учебного crash reporter'а это допустимо, но в
  production обработчик сигнала пишет минимум через `write()` (или
  сохраняет core dump и разбирает его отдельным процессом).
- Обработчик не спасёт от повреждения самой кучи или стека. Для таких
  случаев нужен `sigaltstack` (переполнение стека) и/или core dump.
- Это не замена `gdb`, `AddressSanitizer` и `core_pattern`, а дополнение:
  программа сама печатает то, что успела, и завершается с ненулевым кодом.

## Идеи для самостоятельной работы

- Добавить `sigaltstack`, чтобы ловить переполнение стека.
- Печатать строку `/proc/self/maps` для адреса падения и каждого кадра.
- Научиться сохранять мини-dump (например, `ELF`-заголовки и регистры) и
  разбирать его отдельной утилитой.
- Добавить `SIGINT`/`SIGTERM` и аккуратное завершение по ним.
