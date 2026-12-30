# php_comport — работа с COM-портом из PHP под Windows

PHP-расширение для Windows, которое позволяет открывать COM-порт, настраивать его параметры и таймауты,
читать и записывать данные. Штатные потоковые функции PHP под Windows работают с COM-портами плохо
(особенно на чтение), поэтому здесь используется Windows API напрямую: `CreateFile`, `SetCommState`,
`SetCommTimeouts`, `ReadFile`/`WriteFile`.

Текущая версия: **0.3.0**. Поддерживаются PHP **8.2–8.6** (x64 и x86, TS и NTS); для PHP **7.3** (x86 TS)
используйте версию **0.2.0**.

## Поддерживаемые версии

| Версия расширения | PHP | Проверено на | Архитектуры | TS/NTS | Компилятор официальной сборки PHP |
|---|---|---|---|---|---|
| 0.3.0 | 8.2 | 8.2.37 | x64, x86 | TS, NTS | VS16 (MSVC 14.29) |
| 0.3.0 | 8.3 | 8.3.38 | x64, x86 | TS, NTS | VS16 (MSVC 14.29) |
| 0.3.0 | 8.4 | 8.4.29 | x64, x86 | TS, NTS | VS17 (MSVC 14.37+) |
| 0.3.0 | 8.5 | 8.5.14 | x64, x86 | TS, NTS | VS17 (MSVC 14.44) |
| 0.3.0 | 8.6 | 8.6.1 | x64, x86 | TS, NTS | VS18 (ядро MSVC 14.52) |
| 0.2.0 | 7.3 | 7.3.33 | x86 | TS | VC15 (MSVC 14.16) |

Готовые файлы для PHP 8.x: `php_comport-0.3.0-php8.X-{x64|x86}-{ts|nts}.dll` — в GitHub Releases и
в [`releases/0.3.0/`](releases/0.3.0/) (там же `SHA256SUMS` и `RELEASE_NOTES.md`).

Расширение собрано против официальной сборки указанной версии PHP (её API); патч-релизы той же ветки
(например, 8.5.15) совместимы. Сборка расширения должна совпадать с PHP по разрядности и потоко-безопасности:
TS-сборки PHP используют `php8ts.dll`, NTS — `php8.dll`.

## Требования

- ОС Windows.
- PHP из таблицы выше (официальная Windows-сборка).

## Установка

1. Возьмите подходящий файл: локальные копии релизов лежат в [`releases/`](releases/)
   (0.3.0 — PHP 8.2–8.6, 0.2.0 — PHP 7.3), опубликованные — в GitHub Releases,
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

   В выводе `php --ri comport` должно быть `comport support => enabled` и `comport version => 0.3.0`
   (`0.2.0` для сборки под PHP 7.3).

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
[`tools/windows/build_matrix.ps1`](tools/windows/build_matrix.ps1).

#### PHP 7.3 (версия 0.2.0): php-sdk + php-src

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
`Release_TS` дерева исходников (для x86 TS; для x64 — в `x64\Release_TS`, для NTS — в `Release` / `x64\Release`).

## Функции

| Функция | Возвращает | Назначение |
|---|---|---|
| `comport_open(string $port)` | `resource\|false` | Открыть порт |
| `comport_close(resource $port)` | `bool` | Закрыть порт |
| `comport_set_parameters(resource $port, int $baud_rate = 9600, int $byte_size = 8, int $parity = 0, int $stop_bits = 0)` | `bool` | Скорость, биты данных, чётность, стоп-биты |
| `comport_set_timeout(resource $port, int $read_interval_timeout = 0, int $read_total_timeout_constant = 500, int $read_total_timeout_multiplier = 0, int $write_total_timeout_constant = 500, int $write_total_timeout_multiplier = 0)` | `bool` | Таймауты чтения/записи |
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
```

- Имя порта не должно быть пустым и слишком длинным (максимум 255 символов).
- Префикс `\\.\` добавляется автоматически, если его нет (обязателен для COM10 и выше, но принимается и для
  остальных портов).
- После открытия применяются параметры по умолчанию: **9600, 8 бит данных, без чётности, 1 стоп-бит**
  и таймауты по умолчанию (см. `comport_set_timeout`).
- Если порт уже открыт другим процессом или не существует — `E_WARNING` и `false`.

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
comport_set_timeout($port, 0, 500, 0, 500, 0); // значения по умолчанию
comport_set_timeout($port, 20, 100, 0, 500, 0); // быстро выходить по межсимвольному таймауту
```

Параметры соответствуют `COMMTIMEOUTS` (все — целые 0..4294967295; на x86-сборке PHP практически
доступны 0..2147483647):

| Параметр PHP | Поле `COMMTIMEOUTS` | По умолчанию |
|---|---|---|
| `$read_interval_timeout` | `ReadIntervalTimeout` | 0 → `MAXDWORD` (0xFFFFFFFF) |
| `$read_total_timeout_constant` | `ReadTotalTimeoutConstant` | 500 |
| `$read_total_timeout_multiplier` | `ReadTotalTimeoutMultiplier` | 0 |
| `$write_total_timeout_constant` | `WriteTotalTimeoutConstant` | 500 |
| `$write_total_timeout_multiplier` | `WriteTotalTimeoutMultiplier` | 0 |

- Особенность совместимости: `0` в `$read_interval_timeout` означает `MAXDWORD`, как и раньше
  (в README версии 0.1.0 это записывалось как `RIT = 0xFFFFFFFF == 0`).
- Отрицательные значения и значения больше 4294967295 → `E_WARNING` и `false`.
- Таймаут чтения: общее время = `ReadTotalTimeoutConstant + ReadTotalTimeoutMultiplier * запрошенные_байты`;
  `ReadIntervalTimeout` — максимальная пауза между байтами. Комбинация `MAXDWORD, 0, 0` возвращает
  доступные данные немедленно.
- Подробнее: [COMMTIMEOUTS (Microsoft Learn)](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-commtimeouts).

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

// Ждём первый байт до 100 мс, затем забираем всё, что успело прийти за 20 мс тишины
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

- `001-extension-loaded.phpt`, `002-open-errors.phpt` — не требуют оборудования (загрузка,
  `ReflectionExtension`, ошибки открытия).
- `003-argument-errors.phpt` — только PHP 7 (на PHP 8 пропускается); `004-php8-argument-errors.phpt` —
  только PHP 8+ (проверяет `TypeError`/`ArgumentCountError`). На любой версии PHP выполняется ровно один из них.
- `010-io-pair.phpt`, `011-close-and-options.phpt`, `012-stress-loop.phpt` — сквозные тесты через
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
а тесты 010–012 делят одну пару COM-портов. Запускайте с `-j1` (скрипт `build_matrix.ps1` делает это сам).

Проверено: все 20 сборок PHP 8.2–8.6 (x64/x86 × TS/NTS) — по 6 PASS + 1 SKIP (003) + 0 FAIL; сборка 0.2.0
для PHP 7.3.33 x86 TS — 6 PASS. Стресс-тест 012 — 200 циклов open/write/read/close без роста памяти.
Стенд: Windows 10 Enterprise LTSC 2021 x64, пара виртуальных COM-портов COM10 ↔ COM11
(HHD Free Virtual Serial Ports).

## Изменения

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
