# php_comport — работа с COM-портом из PHP под Windows

PHP-расширение для Windows, которое позволяет открывать COM-порт, настраивать его параметры и таймауты,
читать и записывать данные. Штатные потоковые функции PHP под Windows работают с COM-портами плохо
(особенно на чтение), поэтому здесь используется Windows API напрямую: `CreateFile`, `SetCommState`,
`SetCommTimeouts`, `ReadFile`/`WriteFile`.

Текущая версия: **0.2.0**. Поддерживается **PHP 7.3** (VC15); другие версии PHP — позже.

## Требования

- ОС Windows.
- PHP 7.3 (VC15). Сборка расширения должна совпадать с PHP по:
  - разрядности (`x86` или `x64`);
  - потоко-безопасности (`TS` или `NTS`);
  - API (`20180731` для PHP 7.3).

## Установка

1. Возьмите подходящий `php_comport.dll`: локальные копии релизов лежат в папке [`releases/`](releases/)
   (0.1.0, 0.2.0), опубликованные — в GitHub Releases, либо соберите из исходников сами.
2. Скопируйте его в каталог `ext` вашей сборки PHP (или укажите полный путь).
3. Подключите в `php.ini`:

   ```ini
   extension=php_comport.dll
   ```

4. Проверьте, что расширение загрузилось:

   ```bat
   php -m | findstr comport
   php --ri comport
   ```

   В выводе `php --ri comport` должно быть `comport support => enabled` и `comport version => 0.2.0`.

### Сборка из исходников (Windows, PHP 7.3, VC15)

Нужны Visual Studio 2017 (toolset v141 / VC15), PHP SDK и исходники PHP 7.3:

```bat
:: из каталога php-src (например, C:\php-sdk\phpdev\vc15\x86\php-7.3.33)
:: расширение должно лежать в ext\comport (comport.c, php_comport.h, config.w32, config.m4)
buildconf.bat
configure.bat --enable-comport=shared --disable-all --enable-cli
nmake
nmake snap
```

`buildconf.bat` нужно запускать уже после того, как `ext\comport` скопирован в дерево исходников
(иначе `configure.js` не увидит расширение).

Собранный `php_comport.dll` и `php.exe` появляются в каталоге `Release_TS` дерева исходников
(для x86 TS-сборки; для x64 — в `x64\Release_TS`, для NTS — в `Release` / `x64\Release`).
Проверено на PHP 7.3.33 x86 TS (VC15, toolset v141) и Windows SDK 10.0.19041.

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

При ошибке функции возвращают `false` (или `null` при неверных аргументах, как обычно в PHP 7)
и выдают предупреждение `E_WARNING` с префиксом имени функции (например,
`Warning: comport_open(): Failed to open port \\.\COM7. Error: 2`). Исключения в PHP 7.3 не выбрасываются.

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
из исходников PHP (из каталога с исходниками расширения):

```bat
set TEST_PHP_EXECUTABLE=C:\php73\php.exe
C:\php73\php.exe C:\php-src\run-tests.php -p C:\php73\php.exe -q ^
  -d extension_dir=C:\php73\ext ^
  -d extension=php_comport.dll tests
```

- `001-extension-loaded.phpt`, `002-open-errors.phpt`, `003-argument-errors.phpt` — не требуют
  подключённого оборудования (проверяют загрузку, `ReflectionExtension`, ошибки аргументов и открытия).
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

Проверено: все 6 тестов проходят на Windows 10 Enterprise LTSC 2021 x64 с PHP 7.3.33 TS x86 (VC15, toolset v141)
и парой виртуальных COM-портов COM10 ↔ COM11 (HHD Free Virtual Serial Ports); стресс-тест 012 — 200 циклов
open/write/read/close без роста памяти.

## Изменения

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
