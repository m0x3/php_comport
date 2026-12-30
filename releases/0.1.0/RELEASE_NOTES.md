# 0.1.0

Опубликовано: 2025-08-30.

First release.

Compiled for VC15 x86 php7.3.

- Файл: `php_comport.dll`
- Размер: 15 872 байта
- SHA256: `c31dec4828ad69f40d73ad35c8eadf76d5e2b3a137ec8276a36c2039b686f463`
- Совместимость: PHP 7.3 TS x86 (VC15), `php7ts.dll`

Страница релиза: https://github.com/m0x3/php_comport/releases/tag/0.1.0

В версии 0.1.0 есть известные ошибки (утечка памяти в `comport_read()`, небезопасное закрытие ресурса
в `comport_close()`, неверное минимальное число аргументов у `comport_set_parameters()`/`comport_set_timeout()`),
исправленные в 0.2.0. Используйте 0.2.0.
