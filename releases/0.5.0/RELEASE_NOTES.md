# 0.5.0

Проверка порта до открытия, управление DCB/DTR/RTS/flow control, очистка и сброс буферов, статус порта.
Поддержка PHP **8.2–8.6** (x64/x86 × TS/NTS, 20 сборок) и PHP **7.3** (x64 TS и x86 TS).

## Сборки

| PHP | Версия PHP | Компилятор / toolset | Архитектуры | TS/NTS | Файлы |
|---|---|---|---|---|---|
| 8.2 | 8.2.37 | VS16 (MSVC 14.29, toolset v142) | x64, x86 | TS, NTS | `php_comport-0.5.0-php8.2-{x64\|x86}-{ts\|nts}.dll` |
| 8.3 | 8.3.38 | VS16 (MSVC 14.29, toolset v142) | x64, x86 | TS, NTS | `php_comport-0.5.0-php8.3-{x64\|x86}-{ts\|nts}.dll` |
| 8.4 | 8.4.29 | VS17 (MSVC 14.37+, toolset v143) | x64, x86 | TS, NTS | `php_comport-0.5.0-php8.4-{x64\|x86}-{ts\|nts}.dll` |
| 8.5 | 8.5.14 | VS17 (MSVC 14.44, toolset v143) | x64, x86 | TS, NTS | `php_comport-0.5.0-php8.5-{x64\|x86}-{ts\|nts}.dll` |
| 8.6 | 8.6.1 | VS18 (ядро MSVC 14.52; расширение собрано v143 14.44) | x64, x86 | TS, NTS | `php_comport-0.5.0-php8.6-{x64\|x86}-{ts\|nts}.dll` |
| 7.3 | 7.3.33 | VC15 (MSVC 14.16, toolset v141), php-src | x64, x86 | TS | `php_comport-0.5.0-php7.3-{x64\|x86}-ts.dll` |

Локальные копии: `releases/0.5.0/<phpX.Y-архитектура-ts|nts>/php_comport.dll` + `SHA256SUMS`,
`build-matrix-log.txt` (лог сборки/тестов 20 вариантов PHP 8.2–8.6) и `build-php73-tests.txt`
(результаты тестов PHP 7.3 x86 и x64 TS); логи компиляции PHP 7.3 — `build-php73-x86.log` и `build-php73-x64.log`.

Выбор файла: TS-сборки PHP используют `php8ts.dll` / `php7ts.dll`, NTS — `php8.dll`; разрядность должна
совпадать с PHP. Расширение собрано против указанной версии PHP (API ветки); патч-релизы той же ветки
совместимы.

## Установка

1. Возьмите файл для вашей PHP (`php8.X` x64/x86 ts/nts или `php7.3` x64/x86 ts).
2. Скопируйте его в каталог `ext` вашей сборки PHP (можно переименовать в `php_comport.dll`).
3. Добавьте в `php.ini`: `extension=<имя файла>` (например `extension=php_comport.dll`).
4. Проверьте: `php --ri comport` → `comport version => 0.5.0`.

## Изменения

### 0.5.0

- Значение `read_interval_timeout` по умолчанию изменено с `MAXDWORD` на `20` мс в `comport_open()` и
  `comport_set_timeout()`: чтение завершается по 20 мс тишине между байтами, не дожидаясь 500 мс общего
  таймаута. 20 мс покрывают типичный USB-UART `Latency Timer` (16 мс у FTDI) и дискретность системных
  часов; меньшее значение (например, 2 мс) дробило бы пакеты.
- Явный `null` в `comport_open(['read_interval_timeout' => null])` и `comport_set_timeout($port, null, ...)`
  по-прежнему означает `MAXDWORD` (старое поведение и способ задать его на x86, где `4294967295` не
  помещается в int). Явный `0` означает настоящий ноль.
- README: исправлено описание таймаутов со ссылками на документацию Microsoft (`COMMTIMEOUTS`, `Time-Outs`);
  пояснено, что дефолт `MAXDWORD, 500, 0` в 0.4.x не возвращался после первого байта, а ждал заполнения
  буфера или 500 мс.
- Тесты: добавлен `014-default-timeout.phpt`; всего 10 `.phpt`; все 22 сборки — 9 PASS + 1 SKIP + 0 FAIL.

### 0.4.1

- `comport_open()`: `PurgeComm` с кодами `ERROR_INVALID_FUNCTION` (1) и `ERROR_NOT_SUPPORTED` (50) больше не
  прерывает открытие порта — это означает, что драйвер не поддерживает очистку буфера. Другие ошибки
  `PurgeComm` по-прежнему дают `E_WARNING` и `false`. Общий helper используется и в `comport_flush()`.
- `comport_open()`: добавлены опции таймаутов `read_interval_timeout` (int|null), `read_total_timeout_constant`,
  `read_total_timeout_multiplier`, `write_total_timeout_constant`, `write_total_timeout_multiplier`.
  Значения по умолчанию не изменились (`MAXDWORD`, 500, 0, 500, 0).
- `comport_last_error()`: не-системные ошибки теперь тоже записываются: `invalid_resource` (не ресурс comport
  или закрытый ресурс) и `not_open` — с `code = 0`.
- README: пояснения про `PurgeComm` на нестандартных драйверах, таймауты по умолчанию при открытии
  (рекомендация `comport_set_timeout($port, 20, 500)` или опция `read_interval_timeout`) и новые причины
  в `comport_last_error()`.
- Пересобраны все 22 сборки (PHP 8.2–8.6 и PHP 7.3 x86/x64 TS); тесты — 8 PASS + 1 SKIP + 0 FAIL.

### 0.4.0

- Новые функции:
  - `comport_list()` — список присутствующих COM-портов через SetupAPI: `port`, человекочитаемое `name`,
    `hardware_id`; порты не открываются.
  - `comport_probe(string $port)` — активная проверка: `exists`, `busy`, `available`, `error_code`,
    `reason` (`busy` / `not_found` / `device_error` / `error`). Открывает порт на мгновение, поэтому может
    дёрнуть DTR/RTS и сбросить Arduino/ESP — не применять к порту, который сразу открывается.
  - `comport_last_error()` — `operation`, `code`, `reason`, `message` последней неудачной операции
    в рамках запроса; путь без гонки: открыть порт и при `false` посмотреть причину.
  - `comport_status(resource $port)` — `modem` (CTS/DSR/RING/DCD), `queue` (in/out, hold-флаги),
    `errors` (frame/parity/overrun/break и маска `ClearCommError`) и `dcb` (все ключевые флаги).
  - `comport_set_flow_control($port, $mode)` — `COMPORT_FLOW_NONE` (0), `COMPORT_FLOW_RTS_CTS` (1),
    `COMPORT_FLOW_DSR_DTR` (2), `COMPORT_FLOW_XON_XOFF` (3).
  - `comport_set_lines($port, ?bool $dtr, ?bool $rts)` — ручное управление DTR/RTS.
  - `comport_purge($port, bool $input = true, bool $output = true)` — `PurgeComm`.
  - `comport_flush($port)` — `FlushFileBuffers` (для драйверов без поддержки `ERROR_INVALID_FUNCTION` /
    `ERROR_NOT_SUPPORTED` считается успешным).
- `comport_open($port, array $options = [])`: опции `flow_control`, `dtr`, `rts`, `purge`. Унаследованные
  флаги DCB (`fOutxCtsFlow`, `fOutxDsrFlow`, `fDsrSensitivity`, `fInX`, `fOutX`, `fErrorChar`, `fNull`,
  `fAbortOnError`, `HANDSHAKE`/`TOGGLE`) сбрасываются; по умолчанию контроль потока выключен, буферы
  очищаются через `PurgeComm`. Это устраняет зависание записи из-за унаследованного CTS/DSR/XON-XOFF и
  старые данные в буфере. Первый импульс DTR/RTS при `CreateFile` подавить средствами Win32 нельзя —
  нужна аппаратная доработка; опции `dtr`/`rts` применяются сразу после открытия (и убирают сброс при
  закрытии/удержание линий).
- `comport_set_timeout()`: `null` или пропущенный `$read_interval_timeout` означает `MAXDWORD` (как
  раньше), явный `0` теперь передаётся как настоящий `0` (исправлена подмена 0 → `MAXDWORD`).
- PHP 7.3: добавлена сборка x64 TS; обе разрядности (x86 TS, x64 TS) собраны и протестированы.
- Исправлена совместимость исходников с PHP 7.3 (`Z_PARAM_LONG_OR_NULL` shim).
- Тесты: 9 `.phpt` (добавлены `005-port-info-no-pair.phpt` и `013-port-check-and-status.phpt`),
  обновлены тесты аргументов/версии; 22 сборки — **8 PASS + 1 SKIP + 0 FAIL** (SKIP: 003 на PHP 8 или
  004 на PHP 7.3).

## Проверка

- Все 20 сборок PHP 8.2–8.6 (x64/x86 × TS/NTS): 9 PASS + 1 SKIP (003, только PHP 7) + 0 FAIL.
- PHP 7.3.33: x86 TS и x64 TS — 9 PASS + 1 SKIP (004, только PHP 8+) + 0 FAIL.
- Стресс-тест 012 (200 циклов open/write/read/close) — рост памяти 0.
- SHA256 файлов — в `SHA256SUMS`, логи — `build-matrix-log.txt` и `build-php73-tests.txt`.
