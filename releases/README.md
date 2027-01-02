# Локальные копии релизов

Здесь лежат файлы опубликованных релизов GitHub
(https://github.com/m0x3/php_comport/releases) — чтобы собранные DLL были под рукой.

## 0.5.0 — PHP 8.2–8.6 и PHP 7.3 x64/x86 TS (актуальная)

22 сборки: PHP 8.2, 8.3, 8.4, 8.5, 8.6 × x64/x86 × TS/NTS (20) и PHP 7.3.33 × x64/x86 × TS (2).
Каждая папка `0.5.0/<phpX.Y-архитектура-ts|nts>/php_comport.dll` — готовая DLL (в GitHub-релизе она же
называется `php_comport-0.5.0-<...>.dll`).
Полные контрольные суммы: [`0.5.0/SHA256SUMS`](0.5.0/SHA256SUMS), лог сборки и тестов PHP 8.x:
[`0.5.0/build-matrix-log.txt`](0.5.0/build-matrix-log.txt), результаты PHP 7.3:
[`0.5.0/build-php73-tests.txt`](0.5.0/build-php73-tests.txt), описание:
[`0.5.0/RELEASE_NOTES.md`](0.5.0/RELEASE_NOTES.md).

| PHP | Проверено на | Компилятор / toolset | x64 TS | x64 NTS | x86 TS | x86 NTS |
|---|---|---|---|---|---|---|
| 8.2 | 8.2.37 | VS16 (MSVC 14.29) | `php8.2-x64-ts` | `php8.2-x64-nts` | `php8.2-x86-ts` | `php8.2-x86-nts` |
| 8.3 | 8.3.38 | VS16 (MSVC 14.29) | `php8.3-x64-ts` | `php8.3-x64-nts` | `php8.3-x86-ts` | `php8.3-x86-nts` |
| 8.4 | 8.4.29 | VS17 (MSVC 14.37+) | `php8.4-x64-ts` | `php8.4-x64-nts` | `php8.4-x86-ts` | `php8.4-x86-nts` |
| 8.5 | 8.5.14 | VS17 (MSVC 14.44) | `php8.5-x64-ts` | `php8.5-x64-nts` | `php8.5-x86-ts` | `php8.5-x86-nts` |
| 8.6 | 8.6.1 | VS18 (ядро MSVC 14.52) | `php8.6-x64-ts` | `php8.6-x64-nts` | `php8.6-x86-ts` | `php8.6-x86-nts` |
| 7.3 | 7.3.33 | VC15 (MSVC 14.16), php-src | `php7.3-x64-ts` | — | `php7.3-x86-ts` | — |

Во всех 22 сборках тесты: 9 PASS + 1 SKIP + 0 FAIL (SKIP: 003 на PHP 8, 004 на PHP 7.3).

## 0.4.1 — PHP 8.2–8.6 и PHP 7.3 x64/x86 TS (предыдущая)

22 сборки: PHP 8.2, 8.3, 8.4, 8.5, 8.6 × x64/x86 × TS/NTS (20) и PHP 7.3.33 × x64/x86 × TS (2).
Каждая папка `0.4.1/<phpX.Y-архитектура-ts|nts>/php_comport.dll` — готовая DLL (в GitHub-релизе она же
называется `php_comport-0.4.1-<...>.dll`).
Полные контрольные суммы: [`0.4.1/SHA256SUMS`](0.4.1/SHA256SUMS), лог сборки и тестов PHP 8.x:
[`0.4.1/build-matrix-log.txt`](0.4.1/build-matrix-log.txt), результаты PHP 7.3:
[`0.4.1/build-php73-tests.txt`](0.4.1/build-php73-tests.txt), описание:
[`0.4.1/RELEASE_NOTES.md`](0.4.1/RELEASE_NOTES.md).

| PHP | Проверено на | Компилятор / toolset | x64 TS | x64 NTS | x86 TS | x86 NTS |
|---|---|---|---|---|---|---|
| 8.2 | 8.2.37 | VS16 (MSVC 14.29) | `php8.2-x64-ts` | `php8.2-x64-nts` | `php8.2-x86-ts` | `php8.2-x86-nts` |
| 8.3 | 8.3.38 | VS16 (MSVC 14.29) | `php8.3-x64-ts` | `php8.3-x64-nts` | `php8.3-x86-ts` | `php8.3-x86-nts` |
| 8.4 | 8.4.29 | VS17 (MSVC 14.37+) | `php8.4-x64-ts` | `php8.4-x64-nts` | `php8.4-x86-ts` | `php8.4-x86-nts` |
| 8.5 | 8.5.14 | VS17 (MSVC 14.44) | `php8.5-x64-ts` | `php8.5-x64-nts` | `php8.5-x86-ts` | `php8.5-x86-nts` |
| 8.6 | 8.6.1 | VS18 (ядро MSVC 14.52) | `php8.6-x64-ts` | `php8.6-x64-nts` | `php8.6-x86-ts` | `php8.6-x86-nts` |
| 7.3 | 7.3.33 | VC15 (MSVC 14.16), php-src | `php7.3-x64-ts` | — | `php7.3-x86-ts` | — |

Во всех 22 сборках тесты: 8 PASS + 1 SKIP + 0 FAIL (SKIP: 003 на PHP 8, 004 на PHP 7.3).

## 0.4.0 — PHP 8.2–8.6 и PHP 7.3 x64/x86 TS

22 сборки: PHP 8.2, 8.3, 8.4, 8.5, 8.6 × x64/x86 × TS/NTS (20) и PHP 7.3.33 × x64/x86 × TS (2).
Каждая папка `0.4.0/<phpX.Y-архитектура-ts|nts>/php_comport.dll` — готовая DLL (в GitHub-релизе она же
называется `php_comport-0.4.0-<...>.dll`).
Полные контрольные суммы: [`0.4.0/SHA256SUMS`](0.4.0/SHA256SUMS), лог сборки и тестов PHP 8.x:
[`0.4.0/build-matrix-log.txt`](0.4.0/build-matrix-log.txt), результаты PHP 7.3:
[`0.4.0/build-php73-tests.txt`](0.4.0/build-php73-tests.txt), описание:
[`0.4.0/RELEASE_NOTES.md`](0.4.0/RELEASE_NOTES.md).

| PHP | Проверено на | Компилятор / toolset | x64 TS | x64 NTS | x86 TS | x86 NTS |
|---|---|---|---|---|---|---|
| 8.2 | 8.2.37 | VS16 (MSVC 14.29) | `php8.2-x64-ts` | `php8.2-x64-nts` | `php8.2-x86-ts` | `php8.2-x86-nts` |
| 8.3 | 8.3.38 | VS16 (MSVC 14.29) | `php8.3-x64-ts` | `php8.3-x64-nts` | `php8.3-x86-ts` | `php8.3-x86-nts` |
| 8.4 | 8.4.29 | VS17 (MSVC 14.37+) | `php8.4-x64-ts` | `php8.4-x64-nts` | `php8.4-x86-ts` | `php8.4-x86-nts` |
| 8.5 | 8.5.14 | VS17 (MSVC 14.44) | `php8.5-x64-ts` | `php8.5-x64-nts` | `php8.5-x86-ts` | `php8.5-x86-nts` |
| 8.6 | 8.6.1 | VS18 (ядро MSVC 14.52) | `php8.6-x64-ts` | `php8.6-x64-nts` | `php8.6-x86-ts` | `php8.6-x86-nts` |
| 7.3 | 7.3.33 | VC15 (MSVC 14.16), php-src | `php7.3-x64-ts` | — | `php7.3-x86-ts` | — |

Во всех 22 сборках тесты: 8 PASS + 1 SKIP + 0 FAIL (SKIP: 003 на PHP 8, 004 на PHP 7.3).

## 0.3.0 — PHP 8.2–8.6

20 сборок: PHP 8.2, 8.3, 8.4, 8.5, 8.6 × x64/x86 × TS/NTS.
Каждая папка `0.3.0/php8.X-<x64|x86>-<ts|nts>/php_comport.dll` — готовая DLL (в GitHub-релизе она же
называется `php_comport-0.3.0-php8.X-<x64|x86>-<ts|nts>.dll`).
Полные контрольные суммы: [`0.3.0/SHA256SUMS`](0.3.0/SHA256SUMS), лог сборки и тестов:
[`0.3.0/build-matrix-log.txt`](0.3.0/build-matrix-log.txt), описание: [`0.3.0/RELEASE_NOTES.md`](0.3.0/RELEASE_NOTES.md).

Во всех 20 сборках тесты: 6 PASS + 1 SKIP (003 — только PHP 7) + 0 FAIL.

## 0.2.0 — PHP 7.3 x86 TS

| Версия | Файл | Размер | SHA256 | Совместимость | Примечание |
|---|---|---|---|---|---|
| 0.2.0 | `0.2.0/php_comport.dll` | 16 896 | `402b1c231762ce60cd49500a779750a1e9e3b12d3425b7cbc7fbe62d9b6b6597` | PHP 7.3 TS x86 (VC15) | Исправления, валидация, тесты; для PHP 7.3 |

## 0.1.0 — PHP 7.3 x86 TS (устаревший)

| Версия | Файл | Размер | SHA256 | Совместимость | Примечание |
|---|---|---|---|---|---|
| 0.1.0 | `0.1.0/php_comport.dll` | 15 872 | `c31dec4828ad69f40d73ad35c8eadf76d5e2b3a137ec8276a36c2039b686f463` | PHP 7.3 TS x86 (VC15) | Первая версия; содержит известные баги (см. changelog 0.2.0). Не рекомендуется |

## Установка

Скопировать DLL в каталог `ext` PHP (можно переименовать в `php_comport.dll`) и добавить в `php.ini`:

```ini
extension=php_comport.dll
```

Выбор файла: разрядность должна совпадать с PHP; TS-сборки PHP используют `php8ts.dll`, NTS — `php8.dll`.

## Проверка целостности

Linux:

```bash
cd releases
sha256sum -c SHA256SUMS
cd 0.5.0 && sha256sum -c SHA256SUMS
```

Windows (PowerShell):

```powershell
Get-FileHash .\0.5.0\php8.5-x64-ts\php_comport.dll -Algorithm SHA256
```

Описание изменений каждой версии — в `RELEASE_NOTES.md` рядом с DLL.
