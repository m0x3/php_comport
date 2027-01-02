# php_comport — работа с COM-портом из PHP под Windows

PHP-расширение для Windows, которое позволяет открывать COM-порт, настраивать его параметры и таймауты,
читать и записывать данные. Штатные потоковые функции PHP под Windows работают с COM-портами плохо
(особенно на чтение), поэтому здесь используется Windows API напрямую: `CreateFile`, `SetCommState`,
`SetCommTimeouts`, `ReadFile`/`WriteFile`.

Текущая версия: **0.5.0**. Поддерживаются PHP **8.2–8.6** (x64 и x86, TS и NTS) и PHP **7.3**
(x64 и x86, TS) — всего 22 сборки.

## Поддерживаемые версии

| Версия расширения | PHP | Проверено на | Архитектуры | TS/NTS | Компилятор / toolset |
|---|---|---|---|---|---|
| 0.5.0 | 8.2 | 8.2.37 | x64, x86 | TS, NTS | VS16 (MSVC 14.29) |
| 0.5.0 | 8.3 | 8.3.38 | x64, x86 | TS, NTS | VS16 (MSVC 14.29) |
| 0.5.0 | 8.4 | 8.4.29 | x64, x86 | TS, NTS | VS17 (MSVC 14.37+) |
| 0.5.0 | 8.5 | 8.5.14 | x64, x86 | TS, NTS | VS17 (MSVC 14.44) |
| 0.5.0 | 8.6 | 8.6.1 | x64, x86 | TS, NTS | VS18 (ядро MSVC 14.52) |
| 0.5.0 | 7.3 | 7.3.33 | x64, x86 | TS | VC15 (MSVC 14.16) |
| 0.2.0 | 7.3 | 7.3.33 | x86 | TS | VC15 (MSVC 14.16) |

Готовые файлы: `php_comport-0.5.0-php8.X-{x64|x86}-{ts|nts}.dll` для PHP 8.x и
`php_comport-0.5.0-php7.3-{x64|x86}-ts.dll` для PHP 7.3 — в GitHub Releases и
в [`releases/0.5.0/`](releases/0.5.0/) (там же `SHA256SUMS` и `RELEASE_NOTES.md`).

Расширение собрано против официальной сборки указанной версии PHP (её API); патч-релизы той же ветки
(например, 8.5.15) совместимы. Сборка расширения должна совпадать с PHP по разрядности и потоко-безопасности:
TS-сборки PHP используют `php8ts.dll`, NTS — `php8.dll`.

## Требования

- ОС Windows.
- PHP из таблицы выше (официальная Windows-сборка).

## Установка

1. Возьмите подходящий файл: локальные копии релизов лежат в [`releases/`](releases/)
   (0.5.0 — PHP 8.2–8.6 и PHP 7.3 x86/x64; 0.4.1 и 0.4.0 — то же самое; 0.3.0 — только PHP 8.2–8.6; 0.2.0 — только PHP 7.3 x86),
   опубликованные — в GitHub Releases,
   либо соберите из исходников сами.
2. Скопируйте DLL в каталог `ext` вашей сборки PHP (или укажите полный путь). Файл можно не переименовывать —
   главное, чтобы имя в `php.ini` совпадало с именем файла.
3. Подключите в `php.ini` (если файл переименован в `php_comport.dll`):

   ```ini
   extension=php_comport.dll
   ```

4. Проверьте, что расширение загрузилось:

   ```bat
   php -m | findstr comport
   php --ri comport
   ```

   В выводе `php --ri comport` должно быть `comport support => enabled` и `comport version => 0.5.0`.

### Сборка из исходников

#### PHP 8.2–8.6: devel-пак + phpize

Официальные Windows-сборки PHP поставляются вместе с devel-паком
(`php-devel-pack-<версия>[-nts]-Win32-<vs16|vs17|vs18>-<x64|x86>.zip`), внутри которого есть заголовки,
импорт-библиотека (`php8ts.lib` или `php8.lib`) и `phpize.bat`. Нужны Visual Studio Build Tools
(для 8.2/8.3 — toolset v142/14.29, для 8.4–8.6 — v143/14.44; Windows SDK) и php-sdk-binary-tools
для окружения Microsoft Visual Studio (`phpsdk-vs17-x64.bat` / `-x86`).

1. Скачайте с https://windows.php.net/downloads/releases/ бинарный zip PHP и devel-пак с теми же
   версией, `-nts` (если нужна NTS-сборка), `vsNN` и архитектурой, и распакуйте их.
2. Скопируйте `comport.c`, `php_comport.h`, `config.w32`, `config.m4` в отдельный каталог и запустите там
   из окружения Visual Studio (например, через `phpsdk-vs17-x64.bat -t build.bat`, для vs16 — с ключом
   `-s 14.29`):

   ```bat
   call "<путь к devel>\phpize.bat"
   call configure.bat --enable-comport=shared
   nmake
   ```

3. `php_comport.dll` появится в `x64\Release_TS` (x64 TS), `x64\Release` (x64 NTS),
   `Release_TS` (x86 TS) или `Release` (x86 NTS).

Вся матрица PHP 8.2–8.6 (20 сборок) автоматически собирается и тестируется скриптом
[`tools/windows/build_matrix.ps1`](tools/windows/build_matrix.ps1). PHP 7.3 x86 TS и x64 TS собираются
из исходников `php-7.3.33` через php-sdk (toolset v141/14.16) — см. следующий раздел.

#### PHP 7.3 (версия 0.5.0): php-sdk + php-src

```bat
:: из каталога php-src (например, C:\php-sdk\phpdev\vc15\x86\php-7.3.33)
:: расширение должно лежать в ext\comport (comport.c, php_comport.h, config.w32, config.m4)
buildconf.bat
configure.bat --enable-comport=shared --disable-all --enable-cli
nmake
nmake snap
```

`buildconf.bat` нужно запускать уже после того, как `ext\comport` скопирован в дерево исходников
(иначе `configure.js` не увидит расширение). Собранный `php_comport.dll` и `php.exe` появляются в каталоге
`Release_TS` дерева исходников для x86 TS или в `x64\Release_TS` для x64 TS. Для x64 используйте
x64-стартер `phpsdk-vs17-x64.bat`, для x86 — `phpsdk-vs17-x86.bat`; для VC15 применяйте `-s 14.16`.
Официальные сборки 0.5.0 для PHP 7.3.33 собраны и протестированы для x86 TS и x64 TS.

## Функции

| Функция | Возвращает | Назначение |
|---|---|---|
| `comport_open(string $port [, array $options = []])` | `resource\|false` | Открыть порт (опции: `flow_control`, `dtr`, `rts`, `purge`) |
| `comport_close(resource $port)` | `bool` | Закрыть порт |
| `comport_set_parameters(resource $port, int $baud_rate = 9600, int $byte_size = 8, int $parity = 0, int $stop_bits = 0)` | `bool` | Скорость, биты данных, чётность, стоп-биты |
| `comport_set_timeout(resource $port, ?int $read_interval_timeout = 20, int $read_total_timeout_constant = 500, int $read_total_timeout_multiplier = 0, int $write_total_timeout_constant = 500, int $write_total_timeout_multiplier = 0)` | `bool` | Таймауты чтения/записи |
| `comport_set_flow_control(resource $port, int $mode)` | `bool` | Режим контроля потока (`COMPORT_FLOW_*`) |
| `comport_set_lines(resource $port [, ?bool $dtr = null [, ?bool $rts = null]])` | `bool` | Управление линиями DTR/RTS |
| `comport_purge(resource $port [, bool $input = true [, bool $output = true]])` | `bool` | Очистить входной/выходной буфер (`PurgeComm`) |
| `comport_flush(resource $port)` | `bool` | Дождаться отправки буфера (`FlushFileBuffers`) |
| `comport_status(resource $port)` | `array\|false` | Линии, очереди, ошибки линии и флаги DCB открытого порта |
| `comport_probe(string $port)` | `array\|false` | Активная проверка порта перед открытием (может сбросить плату!) |
| `comport_list()` | `array\|false` | Список присутствующих COM-портов с человекочитаемыми именами |
| `comport_last_error()` | `array\|null` | Подробности последней неудачной операции |
| `comport_write(resource $port, string $data)` | `int\|false` | Записать строку, вернуть число записанных байт |
| `comport_read(resource $port, int $max_bytes = 1024)` | `string\|false` | Прочитать до `max_bytes` байт |
| `comport_writeb(resource $port, string $data)` | `int\|false` | Псевдоним `comport_write` |
| `comport_readb(resource $port, int $max_bytes = 1024)` | `string\|false` | Псевдоним `comport_read` |

Все строки в PHP бинарно-безопасны, поэтому `comport_write`/`comport_read` и `comport_writeb`/`comport_readb`
сейчас работают одинаково; пары `*b` оставлены для обратной совместимости.

### Ошибки

Ошибки выполнения (порт не открывается, неверные параметры/таймауты/`max_bytes`, ошибки
`SetCommState`/`SetCommTimeouts`/`ReadFile`/`WriteFile`) на всех версиях PHP дают предупреждение
`E_WARNING` с префиксом имени функции и возврат `false`, например:
`Warning: comport_open(): Failed to open port \\.\COM7. Error: 2`.

Ошибки разбора аргументов зависят от версии PHP:

- **PHP 7.3**: предупреждение `E_WARNING` и возврат `null` (как обычно в PHP 7).
- **PHP 8.x**: исключения `TypeError` / `ArgumentCountError` с сообщением вида
  `comport_open(): Argument #1 ($port) must be of type string, array given`; использование закрытого
  ресурса (`comport_close($port)` повторно или любая функция с уже закрытым `$port`) выбрасывает
  `TypeError: ...: supplied resource is not a valid comport resource`.

### comport_open

```php
$port = comport_open('COM7');       // или comport_open('\\.\COM7')
$port = comport_open('COM7', [
    'flow_control' => COMPORT_FLOW_NONE,
    'dtr' => false,
    'rts' => false,
    'purge' => true,
]);
```

- Имя порта не должно быть пустым и слишком длинным (максимум 255 символов).
- Префикс `\\.\` добавляется автоматически, если его нет (обязателен для COM10 и выше, но принимается и для
  остальных портов).
- После открытия применяются параметры по умолчанию: **9600, 8 бит данных, без чётности, 1 стоп-бит**
  и таймауты по умолчанию (см. `comport_set_timeout`).
- Наследуемые от драйвера/предыдущей программы флаги DCB **сбрасываются**: `fOutxCtsFlow`, `fOutxDsrFlow`,
  `fDsrSensitivity`, `fInX`, `fOutX`, `fErrorChar`, `fNull`, `fAbortOnError`; режимы `HANDSHAKE`/`TOGGLE`
  линий DTR/RTS переводятся в обычное `ENABLE`. По умолчанию контроль потока выключен
  (`COMPORT_FLOW_NONE`), поэтому порт не зависнет в ожидании CTS/DSR или XOFF.
- Опции второго аргумента (все необязательные; неизвестный ключ или неверный тип → `E_WARNING` и `false`
  **до** открытия порта):
  | Опция | Тип | По умолчанию | Назначение |
  |---|---|---|---|
  | `flow_control` | int | `COMPORT_FLOW_NONE` (0) | Режим контроля потока |
  | `dtr` | bool | не задано (оставить состояние драйвера) | Включить/выключить DTR сразу после открытия |
  | `rts` | bool | не задано (оставить состояние драйвера) | Включить/выключить RTS сразу после открытия |
  | `purge` | bool | `true` | Очистить входной и выходной буферы (`PurgeComm`) после настройки |
  | `read_interval_timeout` | int\|null | `20` (`null` → `MAXDWORD`) | `ReadIntervalTimeout` (явный `0` — настоящий `0`) |
  | `read_total_timeout_constant` | int | 500 | `ReadTotalTimeoutConstant` |
  | `read_total_timeout_multiplier` | int | 0 | `ReadTotalTimeoutMultiplier` |
  | `write_total_timeout_constant` | int | 500 | `WriteTotalTimeoutConstant` |
  | `write_total_timeout_multiplier` | int | 0 | `WriteTotalTimeoutMultiplier` |
- Если `purge` включён и `PurgeComm` вернул ошибку, отличную от `ERROR_INVALID_FUNCTION` (1) и
  `ERROR_NOT_SUPPORTED` (50), — `E_WARNING` и `false`. Эти два кода означают, что драйвер не поддерживает
  `PurgeComm`; открытие продолжится успешно. Явное отключение очистки — `purge => false`.
- Таймауты по умолчанию: `ReadIntervalTimeout = 20`, `ReadTotalTimeoutConstant = 500`,
  `ReadTotalTimeoutMultiplier = 0`. Общий таймаут чтения вычисляется как
  `ReadTotalTimeoutConstant + ReadTotalTimeoutMultiplier * запрошенные_байты` и отсчитывается от начала
  вызова `comport_read()`. С этими значениями `ReadFile` вернётся, когда прочитает `$max_bytes` байт,
  когда между байтами пройдёт 20 мс тишины или когда с начала вызова пройдёт 500 мс. Короткий ответ
  (например, 20 байт) при `comport_read($port, 1024)` вернётся целиком примерно через 20 мс после
  последнего байта — без ожидания 500 мс.
  Значение 20 мс выбрано с запасом на USB-UART `Latency Timer` (у FTDI по умолчанию 16 мс) и
  дискретность системных часов: слишком малый интервал (например, 2 мс) дробил бы один пакет на части из-за
  паузы между USB-пачками.
  Общий таймаут остаётся отдельным лимитом: для ответов дольше 500 мс увеличьте `read_total_timeout_constant`.
  Явный `null` сохраняет прежнее значение `MAXDWORD` (интервал фактически отключён, работает только общий
  таймаут); явный `0` — настоящий ноль. Особый режим Windows «дождаться первого байта и сразу вернуться»
  по-прежнему требует `ReadIntervalTimeout = MAXDWORD` **и** `ReadTotalTimeoutMultiplier = MAXDWORD`
  (`0 < ReadTotalTimeoutConstant < MAXDWORD`); при multiplier = 0 он не действует.
  Документация Microsoft: [COMMTIMEOUTS](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-commtimeouts),
  [Time-Outs](https://learn.microsoft.com/en-us/windows/win32/devio/time-outs).
- **Важно про DTR/RTS:** Win32 не позволяет задать DCB до `CreateFile`, поэтому первый импульс линий при
  открытии порта расширение подавить не может. Опции `dtr`/`rts` применяются сразу после открытия и
  позволяют не удерживать линии (и не получать повторный сброс при закрытии). Для полного отказа от
  автосброса Arduino/ESP нужна аппаратная доработка (конденсатор/подтяжка на RST/EN) или настройки драйвера.
- Если порт уже открыт другим процессом или не существует — `E_WARNING` и `false`;
  подробности доступны через `comport_last_error()`.

### comport_close

```php
comport_close($port);
```

Закрывает дескриптор и освобождает состояние порта. Ресурс помечается закрытым: повторный вызов
`comport_close($port)` (как и любое другое использование `$port`) выдаёт предупреждение
`supplied resource is not a valid comport resource` и возвращает `false`. Порт также закрывается
автоматически при уничтожении ресурса (конец запроса или потеря последней ссылки на переменную).

### comport_set_parameters

```php
comport_set_parameters($port, 115200, 8, 0, 0);
comport_set_parameters($port);          // сбросить на 9600 8N1
```

| Параметр | Допустимые значения | По умолчанию |
|---|---|---|
| `$baud_rate` | 1..4294967295 (бит/с) | 9600 |
| `$byte_size` | 5..8 | 8 |
| `$parity` | `NOPARITY`=0, `ODDPARITY`=1, `EVENPARITY`=2, `MARKPARITY`=3, `SPACEPARITY`=4 | 0 |
| `$stop_bits` | `ONESTOPBIT`=0, `ONE5STOPBITS`=1, `TWOSTOPBITS`=2 | 0 |

- Значения вне диапазона → `E_WARNING` и `false`; настройки порта при этом не меняются.
- Флаг `fParity` выставляется автоматически: включён при любой чётности, кроме `NOPARITY`.
- `ONE5STOPBITS` (1.5 стоп-бита) на аппаратуре обычно допустим только с 5 битами данных; если драйвер
  отвергнет комбинацию, будет `E_WARNING` (`Failed to set port parameters. Error: 87` и т.п.) и `false`.
- Состояние `DCB` обновляется только после успешного `SetCommState`.

### comport_set_timeout

```php
comport_set_timeout($port);                    // значения по умолчанию (read_interval = 20)
comport_set_timeout($port, null, 500, 0, 500, 0); // явно MAXDWORD (прежнее поведение)
comport_set_timeout($port, 0, 500, 0, 500, 0); // явный 0: межсимвольный таймаут отключён, общий 500 мс
comport_set_timeout($port, 20, 100, 0, 500, 0); // возврат по 20 мс паузе, общий лимит 100 мс на вызов
```

Параметры соответствуют `COMMTIMEOUTS` (все — целые 0..4294967295; на x86-сборке PHP практически
доступны 0..2147483647):

| Параметр PHP | Поле `COMMTIMEOUTS` | По умолчанию |
|---|---|---|
| `$read_interval_timeout` | `ReadIntervalTimeout` | не передан → `20`; `null` → `MAXDWORD` (0xFFFFFFFF); явный `0` → `0` |
| `$read_total_timeout_constant` | `ReadTotalTimeoutConstant` | 500 |
| `$read_total_timeout_multiplier` | `ReadTotalTimeoutMultiplier` | 0 |
| `$write_total_timeout_constant` | `WriteTotalTimeoutConstant` | 500 |
| `$write_total_timeout_multiplier` | `WriteTotalTimeoutMultiplier` | 0 |

- Изменение 0.5.0: значение по умолчанию для пропущенного `$read_interval_timeout` — `20` мс (было
  `MAXDWORD`). Явный `null` по-прежнему даёт `MAXDWORD` для совместимости и как способ вернуть старое
  поведение (в том числе на x86, где `4294967295` не помещается в знаковый int); явный `0` отключает
  межсимвольный таймаут (чтение идёт по общему таймауту).
- Изменение 0.4.0: раньше `0` в `$read_interval_timeout` подменялся на `MAXDWORD`. Теперь `0` передаётся в
  WinAPI как настоящий ноль (межсимвольный таймаут отключён), а `null` означает `MAXDWORD`.
- Отрицательные значения и значения больше 4294967295 → `E_WARNING` и `false`.
- Таймаут чтения: общее время = `ReadTotalTimeoutConstant + ReadTotalTimeoutMultiplier * запрошенные_байты`;
  общий таймер стартует сразу при начале операции чтения, а `ReadIntervalTimeout` — максимальная пауза между
  байтами (её отсчёт начинается с прихода первого байта и перезапускается на каждом следующем).
  Комбинация `MAXDWORD, 0, 0` (interval, total constant, multiplier) возвращает доступные данные немедленно.
- Комбинация по умолчанию `20, 500, 0` возвращает данные после 20 мс тишины между байтами (или при
  заполнении буфера / истечении 500 мс с начала вызова). С явным `null` (`MAXDWORD, 500, 0`) действует
  обычный общий таймаут 500 мс с начала вызова: `ReadFile` ждёт заполнения запрошенного буфера или
  истечения 500 мс, а не возвращается сразу после первого байта. Особый случай из документации Windows,
  когда `ReadFile` при наличии данных возвращает их немедленно, а при пустом буфере ждёт первый байт и
  сразу возвращает его, требует `ReadIntervalTimeout = MAXDWORD` **и**
  `ReadTotalTimeoutMultiplier = MAXDWORD` при `0 < ReadTotalTimeoutConstant < MAXDWORD`; при значении
  multiplier = 0 он не срабатывает.
- Подробнее: [COMMTIMEOUTS (Microsoft Learn)](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-commtimeouts),
  [Time-Outs (Microsoft Learn)](https://learn.microsoft.com/en-us/windows/win32/devio/time-outs).

### comport_write / comport_writeb

```php
$written = comport_write($port, "AT\r\n");
$written = comport_writeb($port, "\x00\x01\xFF");
```

- Возвращает число реально записанных байт (может быть меньше `strlen($data)` при таймауте записи,
  в том числе `0`, если порт не принял ни байта).
- Частичная запись обрабатывается циклом до конца данных или до таймаута без прогресса.
- При ошибке `WriteFile` — `E_WARNING` и `false` (часть данных при этом могла уйти в порт).
- Для пустой строки возвращает `0` без обращения к порту.

### comport_read / comport_readb

```php
$data = comport_read($port, 256);   // до 256 байт
$data = comport_readb($port);       // до 1024 байт (по умолчанию)
```

- `$max_bytes` — целое от 1 до 65536 (по умолчанию 1024). Выход за диапазон → `E_WARNING` и `false`
  (раньше значение молча заменялось на 1024).
- Возвращает строку длиной от 0 до `$max_bytes`. Пустая строка `""` означает, что за время таймаута
  данные не пришли (это не ошибка).
- При ошибке `ReadFile` — `E_WARNING` и `false`.
- Если в буфере порта накопилось больше `$max_bytes`, остаток останется для следующих вызовов.

### comport_set_flow_control

```php
comport_set_flow_control($port, COMPORT_FLOW_NONE);
comport_set_flow_control($port, COMPORT_FLOW_RTS_CTS);
```

| Константа | Значение | Флаги DCB |
|---|---|---|
| `COMPORT_FLOW_NONE` | 0 | без контроля потока |
| `COMPORT_FLOW_RTS_CTS` | 1 | `fOutxCtsFlow = TRUE`, `fRtsControl = RTS_CONTROL_HANDSHAKE` |
| `COMPORT_FLOW_DSR_DTR` | 2 | `fOutxDsrFlow = TRUE`, `fDtrControl = DTR_CONTROL_HANDSHAKE` |
| `COMPORT_FLOW_XON_XOFF` | 3 | `fInX = TRUE`, `fOutX = TRUE`, `XonChar = 0x11`, `XoffChar = 0x13` |

Перед применением режима все флаги контроля потока и ошибок сбрасываются (см. `comport_open`), поэтому
унаследованное состояние не влияет на результат. `comport_set_parameters()` эти флаги не меняет.

### comport_set_lines

```php
comport_set_lines($port, false, false); // DTR off, RTS off
comport_set_lines($port, true);         // DTR on, RTS не менять
```

`null` или пропущенный аргумент оставляет линию без изменений. Установка DTR сбрасывает
`fOutxDsrFlow`, установка RTS — `fOutxCtsFlow` (ручное управление линией несовместимо с handshake).
Помните: первый импульс при открытии порта уже произошёл, эта функция управляет линиями только после
открытия.

### comport_purge и comport_flush

```php
comport_purge($port);               // очистить вход и выход
comport_purge($port, true, false);  // только входной буфер
comport_flush($port);               // дождаться отправки выходного буфера
```

`comport_purge()` вызывает `PurgeComm(PURGE_RXCLEAR | PURGE_TXCLEAR)`; если драйвер не поддерживает очистку
(`ERROR_INVALID_FUNCTION` / `ERROR_NOT_SUPPORTED`), явный вызов возвращает `false` с предупреждением.
`comport_flush()` вызывает `FlushFileBuffers()`; для тех же кодов неподдерживаемой операции вызов считается
успешным. В `comport_open()` ошибки `PurgeComm` с этими двумя кодами игнорируются (порт открывается). `comport_close()`
автоматически не вызывает `FlushFileBuffers`, чтобы не блокироваться при проблемах с линиями — вызывайте
`comport_flush()` перед закрытием, если нужно гарантировать отправку хвоста пакета.

### comport_status

```php
$status = comport_status($port);
```
Возвращает массив:
- `modem`: `cts`, `dsr`, `ring`, `dcd` (bool, `GetCommModemStatus`);
- `queue`: `in`, `out` (байт в очередях), `cts_hold`, `dsr_hold`, `dcd_hold`, `xoff_hold`, `xoff_sent`,
  `eof`, `tx_full` (bool, `COMSTAT` из `ClearCommError`);
- `errors`: `mask` (сырая маска) и bool-флаги `frame`, `parity`, `overrun`, `break`, `rx_overrun`, `tx_full`;
- `dcb`: `baud_rate`, `byte_size`, `parity`, `stop_bits`, `f_binary`, `f_parity`, `f_outx_cts_flow`,
  `f_outx_dsr_flow`, `f_dtr_control`, `f_rts_control`, `f_in_x`, `f_out_x`, `f_error_char`, `f_null`,
  `f_dsr_sensitivity`, `f_abort_on_error`, `f_tx_continue_on_xoff`.

Вызов `ClearCommError` (внутри `comport_status`) **сбрасывает** флаги ошибок линии. Это удобно для
диагностики «почему запись вернула 0» (например, `queue.cts_hold` + `dcb.f_outx_cts_flow`) и подсчёта
`queue.in` без чтения данных.

### comport_probe и comport_list

```php
$ports = comport_list();
// [['port'=>'COM3', 'name'=>'USB-SERIAL CH340 (COM3)', 'hardware_id'=>'USB\\VID_1A86&PID_7523'], ...]

$probe = comport_probe('COM7');
// ['port'=>'COM7', 'exists'=>true, 'busy'=>false, 'available'=>true,
//  'error_code'=>0, 'reason'=>null]
```

`comport_list()` перечисляет присутствующие порты через SetupAPI (`GUID_DEVCLASS_PORTS`), не открывая их:
`port` — имя COM-порта, `name` — человекочитаемое имя устройства (`SPDRP_FRIENDLYNAME`, при отсутствии —
имя порта), `hardware_id` — первый `SPDRP_HARDWAREID` или пустая строка. Занятость порта список не показывает.

`comport_probe()` — **активная** проверка: пытается эксклюзивно открыть порт теми же флагами, что
`comport_open()`, читает `GetCommState` и сразу закрывает. `available` означает «открылся бы сейчас»;
между проверкой и реальным открытием порт может занять другой процесс. `reason`:
- `null` — доступен (`error_code` = 0);
- `busy` — `ERROR_ACCESS_DENIED` / `ERROR_SHARING_VIOLATION` (занят другим процессом или нет прав);
- `not_found` — `ERROR_FILE_NOT_FOUND` / `ERROR_PATH_NOT_FOUND`;
- `device_error` — устройство отвалилось/не готово (`ERROR_GEN_FAILURE`, `ERROR_DEVICE_NOT_CONNECTED`,
  `ERROR_OPERATION_ABORTED`, `ERROR_SEM_TIMEOUT` и т.п.);
- `error` — прочие ошибки.

**Внимание:** `comport_probe()` открывает порт, поэтому может дёрнуть DTR/RTS и **перезагрузить Arduino/ESP**.
Не используйте его для порта, который сразу откроете (лучше просто вызвать `comport_open()` и при `false`
посмотреть `comport_last_error()`), и не сканируйте так порты с подключёнными платами в цикле.

### comport_last_error

```php
$port = comport_open('COM7');
if ($port === false) {
    $e = comport_last_error();
    // ['operation'=>'comport_open', 'code'=>5, 'reason'=>'busy', 'message'=>'Access is denied.']
}
```

Хранит последнюю неудачную операцию в рамках текущего запроса (`comport_open`, `comport_read`,
`comport_write`, `comport_set_parameters`, `comport_set_timeout`, `comport_set_flow_control`,
`comport_set_lines`, `comport_purge`, `comport_flush`, `comport_status`, `comport_list`). Поля: `operation`,
`code` (Win32 `GetLastError` или `0` для не-системных ошибок), `reason` (классификация Win32-ошибок как у
`comport_probe`, включая `busy` и `not_found`, плюс `invalid_resource` — передан не ресурс comport или он уже
закрыт, и `not_open` — порт не открыт), `message` (системное описание или текст ошибки). Для
`invalid_resource`/`not_open` `code` равен `0`. Успешные вызовы ошибку не сбрасывают; `comport_probe` не
изменяет last error. Ошибки валидации аргументов (`E_WARNING` + `false`) туда не записываются.

## Пример

```php
<?php
$port = comport_open('COM7');
if ($port === false) {
    exit("Не удалось открыть COM7\n");
}

if (!comport_set_parameters($port, 115200, 8, 0, 0)) {
    exit("Неверные параметры порта\n");
}

// Возврат по 20 мс тишине между байтами; общий лимит на один вызов чтения — 100 мс
comport_set_timeout($port, 20, 100, 0, 500, 0);

if (comport_write($port, "AT\r\n") === false) {
    exit("Ошибка записи\n");
}

$response = '';
$deadline = microtime(true) + 1.0;
while (microtime(true) < $deadline) {
    $chunk = comport_read($port, 1024);
    if ($chunk === false) {
        break;
    }
    if ($chunk === '') {
        if ($response !== '') {
            break;
        }
        continue;
    }
    $response .= $chunk;
}

comport_close($port);
echo bin2hex($response), "\n";
```

## Тестирование

В каталоге `tests/` лежат тесты в формате `.phpt`, которые запускаются стандартным `run-tests.php`
из исходников PHP (или из `devel\script\run-tests.php` devel-пака) из каталога с исходниками расширения:

```bat
set TEST_PHP_EXECUTABLE=C:\php\php.exe
C:\php\php.exe C:\php-src\run-tests.php -p C:\php\php.exe -q ^
  -d extension_dir=C:\php\ext ^
  -d extension=php_comport.dll tests
```

- `001-extension-loaded.phpt`, `002-open-errors.phpt`, `005-port-info-no-pair.phpt` — не требуют
  оборудования (загрузка, `ReflectionExtension`, ошибки открытия, `comport_list`, `comport_probe`
  несуществующего порта, `comport_last_error`).
- `003-argument-errors.phpt` — только PHP 7 (на PHP 8 пропускается); `004-php8-argument-errors.phpt` —
  только PHP 8+ (проверяет `TypeError`/`ArgumentCountError`). На любой версии PHP выполняется ровно один из них.
- `010-io-pair.phpt`, `011-close-and-options.phpt`, `012-stress-loop.phpt`,
  `013-port-check-and-status.phpt`, `014-default-timeout.phpt` — сквозные тесты через
  **пару виртуальных COM-портов** (например, com0com или HHD Free Virtual Serial Ports):

  ```bat
  set COMPORT_TEST_PORT_A=COM10
  set COMPORT_TEST_PORT_B=COM11
  ```

  Порт A задаётся переменной окружения `COMPORT_TEST_PORT_A`, порт B — `COMPORT_TEST_PORT_B`
  (например, `COM10` и `COM11`); без этих переменных тесты помечаются `skip`.
  Пара должна быть соединена «крест-накрест» (com0com по умолчанию так и делает: запись в A читается из B).
  Тесты работают только с этой парой портов и не трогают другие COM-порты.

**Важно для PHP 8.6:** `run-tests.php` в PHP 8.6 по умолчанию запускает тесты параллельно по числу ядер,
а тесты 010–014 делят одну пару COM-портов. Запускайте с `-j1` (скрипт `build_matrix.ps1` делает это сам).

Проверено для 0.5.0: все 20 сборок PHP 8.2–8.6 (x64/x86 × TS/NTS) и обе сборки PHP 7.3.33 (x86 TS,
x64 TS) — по **9 PASS + 1 SKIP + 0 FAIL** (SKIP: 003 на PHP 8, 004 на PHP 7.3). Стресс-тест 012 — 200 циклов
open/write/read/close без роста памяти. Стенд: Windows 10 Enterprise LTSC 2021 x64, пара виртуальных
COM-портов COM10 ↔ COM11 (HHD Free Virtual Serial Ports).

## Изменения

### 0.5.0

- Значение `read_interval_timeout` по умолчанию изменено с `MAXDWORD` на `20` мс в `comport_open()` и
  `comport_set_timeout()`: чтение завершается по 20 мс тишине между байтами, а не ждёт 500 мс общего
  таймаута. 20 мс покрывают типичный USB-UART `Latency Timer` (16 мс у FTDI) и дискретность системных
  часов; меньшее значение дробило бы пакеты.
- Явный `null` в `comport_open(['read_interval_timeout' => null])` и
  `comport_set_timeout($port, null, ...)` по-прежнему означает `MAXDWORD` (старое поведение и способ
  задать его на x86, где `4294967295` не помещается в int). Явный `0` означает настоящий ноль.
- README: исправлено описание таймаутов со ссылками на документацию Microsoft (`COMMTIMEOUTS`, `Time-Outs`),
  добавлено пояснение про 20 мс и про то, что дефолт больше не возвращается после первого байта.
- Тесты: добавлен `014-default-timeout.phpt` (10 `.phpt`); все 22 сборки — 9 PASS + 1 SKIP + 0 FAIL.

### 0.4.1

- `comport_open()`: `PurgeComm`, вернувший `ERROR_INVALID_FUNCTION` (1) или `ERROR_NOT_SUPPORTED` (50),
  больше не прерывает открытие порта — драйвер просто не поддерживает очистку буфера. Другие ошибки
  `PurgeComm` по-прежнему дают `E_WARNING` и `false`; общий helper используется также в `comport_flush()`.
- `comport_open()`: добавлены опции таймаутов `read_interval_timeout` (int|null), `read_total_timeout_constant`,
  `read_total_timeout_multiplier`, `write_total_timeout_constant`, `write_total_timeout_multiplier`.
  Значения по умолчанию не изменились (`MAXDWORD`, 500, 0, 500, 0); явный `0` для
  `read_interval_timeout` — настоящий `0`.
- `comport_last_error()`: ошибки, не связанные с Win32, теперь тоже попадают в last error:
  `invalid_resource` (передан не ресурс comport или закрытый ресурс) и `not_open` — с `code = 0`.
- README: пояснения про `PurgeComm` на нестандартных драйверах, уточнённое поведение таймаутов по умолчанию
  со ссылками на документацию Microsoft (`COMMTIMEOUTS`, `Time-Outs`): дефолт `MAXDWORD, 500, 0` ждёт
  заполнения буфера или 500 мс, а не возвращается после первого байта; рекомендация
  `comport_set_timeout($port, 20, 500)` или опция `read_interval_timeout`; новые причины в
  `comport_last_error()`.
- Пересобраны все 22 сборки (PHP 8.2–8.6 и PHP 7.3 x86/x64 TS), тесты — 8 PASS + 1 SKIP + 0 FAIL.

### 0.4.0

- Добавлены `comport_list()` (SetupAPI: `port`, человекочитаемое `name`, `hardware_id`),
  `comport_probe()` (активная проверка `exists`/`busy`/`available`/`error_code`/`reason`),
  `comport_last_error()` (operation/code/reason/message) и `comport_status()` (modem/queue/errors/dcb).
- Добавлены управление потоком и линиями: `comport_set_flow_control()` с константами
  `COMPORT_FLOW_NONE`/`RTS_CTS`/`DSR_DTR`/`XON_XOFF`, `comport_set_lines()` (DTR/RTS), а также
  `comport_purge()` и `comport_flush()`.
- `comport_open()` получил необязательный массив опций (`flow_control`, `dtr`, `rts`, `purge`) и теперь
  сбрасывает унаследованные флаги DCB (контроль потока/ошибок) вместо наследования их от драйвера;
  по умолчанию очищает буферы через `PurgeComm`. Это устраняет зависание записи из-за унаследованных
  CTS/DSR/XON-XOFF и старые данные в буфере при открытии. Первый импульс DTR/RTS при `CreateFile`
  подавить средствами Win32 по-прежнему нельзя (нужна аппаратная доработка); опции `dtr`/`rts`
  применяются сразу после открытия.
- `comport_set_timeout()`: `null`/пропущенный `$read_interval_timeout` означает `MAXDWORD` (как раньше),
  явный `0` теперь передаётся как настоящий `0` (исправлена подмена 0 → `MAXDWORD`).
- `comport_flush()` считает успехом `ERROR_INVALID_FUNCTION`/`ERROR_NOT_SUPPORTED` (драйверы без
  поддержки `FlushFileBuffers`, например виртуальные порты).
- PHP 7.3: добавлена поддержка x64 TS (в дополнение к x86 TS); версия 0.4.0 собрана и протестирована
  на обеих разрядностях.
- Тесты: 9 `.phpt` (добавлены `005-port-info-no-pair.phpt` и `013-port-check-and-status.phpt`),
  обновлены проверки аргументов и версии; 22 сборки — 8 PASS + 1 SKIP + 0 FAIL.
- README: документация новых функций, опций открытия, предупреждение о побочных эффектах `comport_probe`,
  обновлены матрица и инструкция сборки PHP 7.3 x64.

### 0.3.0

- Добавлена поддержка PHP **8.2–8.6** (официальные Windows-сборки): 20 сборок — x64/x86 × TS/NTS
  для 8.2.37, 8.3.38, 8.4.29, 8.5.14, 8.6.1.
- Поведение ошибок приведено к PHP 8: неверные аргументы — `TypeError`/`ArgumentCountError`, закрытый
  ресурс — `TypeError`; ошибки выполнения по-прежнему `E_WARNING` + `false`.
- Совместимость с PHP 7.3 (x86 TS) сохранена; для неё выпущена версия 0.2.0.
- Добавлен скрипт [`tools/windows/build_matrix.ps1`](tools/windows/build_matrix.ps1): сборка и тестирование
  всей матрицы (20 вариантов) на официальных бинарниках + devel-паках; учитывает требования PHP к версии
  MSVC (v142 для 8.2/8.3, v143 для 8.4–8.6) и `-j1` для `run-tests.php` в PHP 8.6.
- Тесты: добавлен `004-php8-argument-errors.phpt` (только PHP 8+), `003-argument-errors.phpt` ограничен PHP 7,
  `011-close-and-options.phpt` учитывает `TypeError` на PHP 8; всего 7 `.phpt`.
- README дополнен матрицей поддерживаемых версий, инструкцией сборки через devel-пак/phpize и особенностями PHP 8.

### 0.2.0

- Исправлена утечка памяти в `comport_read()`: буфер освобождается до возврата строки.
- Исправлено закрытие ресурса в `comport_close()`: используется `zend_list_close()`, повторное закрытие
  и любое использование закрытого ресурса больше не приводят к обращению к освобождённой памяти;
  повторный `comport_close()` честно возвращает `false` с предупреждением.
- Исправлено минимальное число аргументов `comport_set_parameters()` и `comport_set_timeout()`:
  теперь можно вызывать с одним `$port` и получать значения по умолчанию.
- Добавлены arginfo для всех функций (корректная рефлексия и сигнатуры).
- Добавлена валидация: скорость, биты данных, чётность, стоп-биты, таймауты, `$max_bytes`,
  имя порта; при неверных значениях — `E_WARNING` и `false` без изменения состояния порта.
- `DCB` и `COMMTIMEOUTS` обновляются только после успешного применения; `fBinary` и `fParity`
  выставляются корректно (чётность включается автоматически).
- `comport_open()` принимает имя с префиксом `\\.\` и проверяет переполнение буфера имени.
- Запись дожидается частичных записей (цикл до таймаута без прогресса); `writeb`/`readb` используют
  общую реализацию с `write`/`read`.
- Для ZTS-сборок добавлено обновление TSRMLS-кэша в `RINIT` и его определение для `COMPILE_DL_COMPORT`.
- В `phpinfo()`/`php --ri comport` выводится версия расширения.
- `config.m4` явно сообщает, что расширение поддерживается только на Windows.
- Добавлены тесты `.phpt` и переработана документация.

### 0.1.0

- Первая версия.

## Лицензия

Проект распространяется по лицензии [MIT](LICENSE).
