# 0.3.0

Поддержка PHP **8.2–8.6** для Windows: 20 сборок (x64/x86 × TS/NTS). PHP 7.3 поддерживается версией 0.2.0.

## Сборки

Собрано и протестировано против официальных Windows-сборок PHP (бинарный zip + devel-пак, `phpize` + `nmake`):

| PHP | Версия PHP | Компилятор официальной сборки | Архитектуры | TS/NTS | Файлы |
|---|---|---|---|---|---|
| 8.2 | 8.2.37 | VS16 (MSVC 14.29, toolset v142) | x64, x86 | TS, NTS | `php_comport-0.3.0-php8.2-{x64\|x86}-{ts\|nts}.dll` |
| 8.3 | 8.3.38 | VS16 (MSVC 14.29, toolset v142) | x64, x86 | TS, NTS | `php_comport-0.3.0-php8.3-{x64\|x86}-{ts\|nts}.dll` |
| 8.4 | 8.4.29 | VS17 (MSVC 14.37+, toolset v143) | x64, x86 | TS, NTS | `php_comport-0.3.0-php8.4-{x64\|x86}-{ts\|nts}.dll` |
| 8.5 | 8.5.14 | VS17 (MSVC 14.44, toolset v143) | x64, x86 | TS, NTS | `php_comport-0.3.0-php8.5-{x64\|x86}-{ts\|nts}.dll` |
| 8.6 | 8.6.1 | VS18 (ядро MSVC 14.52; расширение собрано v143 14.44) | x64, x86 | TS, NTS | `php_comport-0.3.0-php8.6-{x64\|x86}-{ts\|nts}.dll` |

Локальные копии: `releases/0.3.0/<php8.X-архитектура-ts|nts>/php_comport.dll` + `SHA256SUMS` и
`build-matrix-log.txt` (лог сборки/тестов всех 20 вариантов).

Расширение собрано против указанной версии PHP (API ветки); патч-релизы той же ветки совместимы.
Выбор файла: TS-сборки PHP используют `php8ts.dll`, NTS — `php8.dll`; разрядность должна совпадать с PHP.

## Установка

1. Возьмите файл для вашей PHP (`php8.X`, `x64`/`x86`, `ts`/`nts`).
2. Скопируйте его в каталог `ext` вашей сборки PHP. Имя можно оставить как есть или переименовать
   в `php_comport.dll`.
3. Добавьте в `php.ini`: `extension=<имя файла>` (например `extension=php_comport.dll`).
4. Проверьте: `php --ri comport` → `comport version => 0.3.0`.

## Изменения

- PHP 8.2–8.6: 20 сборок (x64/x86 × TS/NTS), все протестированы на официальных `php.exe`.
- Поведение ошибок для PHP 8: неверные аргументы выбрасывают `TypeError`/`ArgumentCountError`,
  закрытый ресурс — `TypeError` (`supplied resource is not a valid comport resource`).
  Ошибки выполнения (открытие порта, `SetCommState`, чтение/запись, валидация) — по-прежнему
  `E_WARNING` + `false`.
- PHP 7.3 (x86 TS) по-прежнему поддерживается сборкой 0.2.0 из релиза 0.2.0.
- Добавлен скрипт `tools/windows/build_matrix.ps1`: автоматическая сборка и тесты всей матрицы
  (официальные бинарники + devel-паки; v142 для 8.2/8.3, v143 для 8.4–8.6; `-j1` для `run-tests.php` в PHP 8.6).
- Тесты (7 `.phpt`): `004-php8-argument-errors.phpt` (PHP 8+), `003-argument-errors.phpt` (PHP 7),
  `011-close-and-options.phpt` учитывает `TypeError` на PHP 8; остальные те же.
- README: матрица версий, сборка через devel-пак/phpize, особенности PHP 8.

## Проверка

Все 20 сборок: **6 PASS + 1 SKIP + 0 FAIL** в `run-tests.php` (SKIP — тест 003 «только PHP 7»;
на PHP 8 выполняется тест 004). Стресс-тест 012 (200 циклов open/write/read/close) — рост памяти 0.
SHA256 файлов — в `SHA256SUMS` (в релизе — `php_comport-0.3.0-SHA256SUMS.txt`), лог — `build-matrix-log.txt`.
