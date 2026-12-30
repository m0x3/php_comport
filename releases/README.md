# Локальные копии релизов

Здесь лежат файлы опубликованных релизов GitHub
(https://github.com/m0x3/php_comport/releases) — чтобы собранные DLL были под рукой.

| Версия | Файл | Размер | SHA256 | Совместимость | Примечание |
|---|---|---|---|---|---|
| 0.1.0 | `0.1.0/php_comport.dll` | 15 872 | `c31dec4828ad69f40d73ad35c8eadf76d5e2b3a137ec8276a36c2039b686f463` | PHP 7.3 TS x86 (VC15) | Первая версия; содержит известные баги (см. changelog 0.2.0). Не рекомендуется |
| 0.2.0 | `0.2.0/php_comport.dll` | 16 896 | `402b1c231762ce60cd49500a779750a1e9e3b12d3425b7cbc7fbe62d9b6b6597` | PHP 7.3 TS x86 (VC15) | Актуальная версия: исправления, валидация, тесты |

Обе DLL — PE32 x86, импортируют `php7ts.dll` (TS-сборка PHP 7.3, VC15).

## Проверка целостности

Linux:

```bash
cd releases
sha256sum -c SHA256SUMS
```

Windows (PowerShell):

```powershell
Get-FileHash .\0.2.0\php_comport.dll -Algorithm SHA256
```

## Установка

Скопировать `php_comport.dll` в каталог `ext` PHP 7.3 (x86, TS) и добавить в `php.ini`:

```ini
extension=php_comport.dll
```

Описание изменений каждой версии — в `RELEASE_NOTES.md` рядом с DLL.
