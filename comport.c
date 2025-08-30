/* comport extension for PHP */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#include "php_comport.h"
#include <windows.h> // Для работы с Windows API

// Структура для хранения данных о COM-порте
typedef struct {
    HANDLE handle; // Дескриптор порта
    DCB dcb;       // Настройки порта
    COMMTIMEOUTS timeouts; // Таймауты
    int is_open;   // Статус открытия
} php_comport_t;

// Объявляем идентификатор ресурса
static int le_comport;

// Деструктор ресурса для автоматического закрытия порта при освобождении ресурса
static void php_comport_destructor(zend_resource *res)
{
    php_comport_t *comport = (php_comport_t *)res->ptr;
    if (comport != NULL) {
        if (comport->is_open) {
            CloseHandle(comport->handle);
        }
        efree(comport);
    }
}

// Функция для открытия порта
static PHP_FUNCTION(comport_open)
{
    char *port_name = NULL;
    size_t port_name_len;

    // Парсим строку порта
    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_STRING(port_name, port_name_len)
    ZEND_PARSE_PARAMETERS_END();

    // Создаем структуру для хранения информации о порте
    php_comport_t *comport = emalloc(sizeof(php_comport_t));
    memset(comport, 0, sizeof(php_comport_t));

    // Формируем полное имя порта (например, "\\.\COM3")
    char port_full_name[MAX_PATH] = {0};
    snprintf(port_full_name, MAX_PATH, "\\\\.\\%.*s", (int)port_name_len, port_name);

    // Открываем порт
    comport->handle = CreateFileA(
        port_full_name,
        GENERIC_READ | GENERIC_WRITE,
        0, // Нет совместного доступа
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (comport->handle == INVALID_HANDLE_VALUE) {
        efree(comport);
        php_error(E_WARNING, "Failed to open port %s. Error: %lu", port_full_name, GetLastError());
        RETURN_FALSE;
    }

    // Получаем текущие настройки
    if (!GetCommState(comport->handle, &comport->dcb)) {
        CloseHandle(comport->handle);
        efree(comport);
        php_error(E_WARNING, "Failed to get port settings. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    // Настраиваем параметры по умолчанию: 9600, 8N1
    comport->dcb.BaudRate = CBR_9600;
    comport->dcb.ByteSize = 8;
    comport->dcb.Parity = NOPARITY;
    comport->dcb.StopBits = ONESTOPBIT; 

    if (!SetCommState(comport->handle, &comport->dcb)) {
        CloseHandle(comport->handle);
        efree(comport);
        php_error(E_WARNING, "Failed to set port settings. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    // Настраиваем таймауты
    ZeroMemory(&comport->timeouts, sizeof(COMMTIMEOUTS));
    comport->timeouts.ReadIntervalTimeout = 0xFFFFFFFF;
    comport->timeouts.ReadTotalTimeoutConstant = 500;
    comport->timeouts.ReadTotalTimeoutMultiplier = 0;
    comport->timeouts.WriteTotalTimeoutConstant = 500;
    comport->timeouts.WriteTotalTimeoutMultiplier = 0;

    if (!SetCommTimeouts(comport->handle, &comport->timeouts)) {
        CloseHandle(comport->handle);
        efree(comport);
        php_error(E_WARNING, "Failed to set port timeouts. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    comport->is_open = 1;

    // Регистрация ресурса
    zend_resource *res = zend_register_resource(comport, le_comport);
    RETURN_RES(res);
}

// Функция для закрытия порта
static PHP_FUNCTION(comport_close)
{
    zval *port_res;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_RESOURCE(port_res)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL) {
        php_error(E_WARNING, "Invalid comport resource");
        RETURN_FALSE;
    }

    if (comport->is_open) {
        CloseHandle(comport->handle);
        comport->is_open = 0;
    }

    // Освобождаем ресурс
    zend_list_delete(Z_RES_P(port_res));
    RETURN_TRUE;
}

// Функция для настройки параметров порта
static PHP_FUNCTION(comport_set_parameters)
{
    zval *port_res;
    zend_long baud_rate = 9600;
    zend_long byte_size = 8;
    //EVENPARITY-2, MARKPARITY-3, NOPARITY-0, ODDPARITY-1, SPACEPARITY-4
    zend_long parity = NOPARITY;
    //ONESTOPBIT-0, ONE5STOPBITS-1, TWOSTOPBITS-2
    zend_long stop_bits = ONESTOPBIT;

    ZEND_PARSE_PARAMETERS_START(2, 5)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(baud_rate)
        Z_PARAM_LONG(byte_size)
        Z_PARAM_LONG(parity)
        Z_PARAM_LONG(stop_bits)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL || !comport->is_open) {
        php_error(E_WARNING, "Port is not open");
        RETURN_FALSE;
    }

    // Обновляем настройки
    comport->dcb.BaudRate = (DWORD)baud_rate;
    comport->dcb.ByteSize = (BYTE)byte_size;
    comport->dcb.Parity = (BYTE)parity;
    comport->dcb.StopBits = (BYTE)stop_bits;

    if (!SetCommState(comport->handle, &comport->dcb)) {
        php_error(E_WARNING, "Failed to set port parameters. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    RETURN_TRUE;
}

// Функция для настройки таймаутов
static PHP_FUNCTION(comport_set_timeout)
{
    zval *port_res;
    zend_long RIT = 0xFFFFFFFF;
    zend_long RTTC = 500;
    zend_long RTTM = 0;
    zend_long WTTC = 500;
    zend_long WTTM = 0;

    ZEND_PARSE_PARAMETERS_START(2, 6)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(RIT)
        Z_PARAM_LONG(RTTC)
        Z_PARAM_LONG(RTTM)
        Z_PARAM_LONG(WTTC)
        Z_PARAM_LONG(WTTM)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL || !comport->is_open) {
        php_error(E_WARNING, "Port is not open");
        RETURN_FALSE;
    }

    // Обновляем таймауты
    if(RIT == 0) RIT = 0xFFFFFFFF; //make it MAXDWORD
    ZeroMemory(&comport->timeouts, sizeof(COMMTIMEOUTS));
    comport->timeouts.ReadIntervalTimeout = RIT;
    comport->timeouts.ReadTotalTimeoutConstant = RTTC;
    comport->timeouts.ReadTotalTimeoutMultiplier = RTTM;
    comport->timeouts.WriteTotalTimeoutConstant = WTTC;
    comport->timeouts.WriteTotalTimeoutMultiplier = WTTM;

	if (!SetCommTimeouts(comport->handle, &comport->timeouts)) {
        php_error(E_WARNING, "Failed to set port timeouts. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    RETURN_TRUE;
}

// Функция для записи в порт
static PHP_FUNCTION(comport_write)
{
    zval *port_res;
    char *data;
    size_t data_len;

    ZEND_PARSE_PARAMETERS_START(2, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_STRING(data, data_len)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL || !comport->is_open) {
        php_error(E_WARNING, "Port is not open");
        RETURN_FALSE;
    }

    DWORD bytes_written;
    BOOL res = WriteFile(comport->handle, data, (DWORD)data_len, &bytes_written, NULL);
    if (!res) {
        php_error(E_WARNING, "Failed to write to port. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    RETURN_LONG(bytes_written);
}

/* Записать бинарные данные в порт */
static PHP_FUNCTION(comport_writeb) {
    zval *port_res;
    zend_string *data;
    size_t data_len;

    ZEND_PARSE_PARAMETERS_START(2, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_STR(data)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL || !comport->is_open) {
        php_error(E_WARNING, "Port not open");
        RETURN_FALSE;
    }

    DWORD bytes_written;
    BOOL res_write = WriteFile(
        comport->handle,
        ZSTR_VAL(data),
        (DWORD)ZSTR_LEN(data),
        &bytes_written,  // Используем переменную для получения количества записанных байт
        NULL
    );

    if (!res_write) {
        php_error(E_WARNING, "Failed to write data: %lu", GetLastError());
        RETURN_FALSE;
    }

    RETURN_LONG(bytes_written);
}

// Функция для чтения из порта
static PHP_FUNCTION(comport_read)
{
    zval *port_res;
    zend_long max_bytes = 1024;

    ZEND_PARSE_PARAMETERS_START(1, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(max_bytes)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL || !comport->is_open) {
        php_error(E_WARNING, "Port is not open");
        RETURN_FALSE;
    }

    if (max_bytes <= 0 || max_bytes > 65536) {
        max_bytes = 1024; // Ограничение по размеру
    }

    char *buffer = emalloc(max_bytes + 1);
    DWORD bytes_read;

    BOOL res = ReadFile(comport->handle, buffer, (DWORD)max_bytes, &bytes_read, NULL);
    if (!res) {
        efree(buffer);
        php_error(E_WARNING, "Failed to read from port. Error: %lu", GetLastError());
        RETURN_FALSE;
    }

    buffer[bytes_read] = '\0'; // Терминатор строки
    RETURN_STRINGL(buffer, bytes_read);
    efree(buffer);
}

/* Читать бинарные данные из порта */
static PHP_FUNCTION(comport_readb) {
    zval *port_res;
    zend_long max_bytes = 1024;

    ZEND_PARSE_PARAMETERS_START(1, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(max_bytes)
    ZEND_PARSE_PARAMETERS_END();

    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL || !comport->is_open) {
        php_error(E_WARNING, "Port not open");
        RETURN_FALSE;
    }

    if (max_bytes <= 0 || max_bytes > 65536) {
        max_bytes = 1024; // ограничение
    }

    char *buffer = emalloc(max_bytes);
    DWORD bytes_read = 0;
    BOOL res_read = ReadFile(comport->handle, buffer, (DWORD)max_bytes, &bytes_read, NULL);
    if (!res_read) {
        efree(buffer);
        php_error(E_WARNING, "Failed to read data: %lu", GetLastError());
        RETURN_FALSE;
    }

    // Возвращаем бинарные данные (zend_string)
    zend_string *bin_str = zend_string_init(buffer, bytes_read, 0);
    efree(buffer);

    RETURN_STR(bin_str);
}

// Массив функций
const zend_function_entry comport_functions[] = {
    PHP_FE(comport_open, NULL)
    PHP_FE(comport_close, NULL)
    PHP_FE(comport_set_parameters, NULL)
    PHP_FE(comport_set_timeout, NULL)
    PHP_FE(comport_write, NULL)
    PHP_FE(comport_read, NULL)
    PHP_FE(comport_writeb, NULL)
    PHP_FE(comport_readb, NULL)
    PHP_FE_END
};

// Модуль инициализации
PHP_MINIT_FUNCTION(comport)
{
    le_comport = zend_register_list_destructors_ex(php_comport_destructor, NULL, "comport", module_number);
    return SUCCESS;
}

PHP_MSHUTDOWN_FUNCTION(comport)
{
    return SUCCESS;
}

PHP_RINIT_FUNCTION(comport)
{
    return SUCCESS;
}

PHP_RSHUTDOWN_FUNCTION(comport)
{
    return SUCCESS;
}

PHP_MINFO_FUNCTION(comport)
{
    php_info_print_table_start();
    php_info_print_table_header(2, "comport support", "enabled");
    php_info_print_table_end();
}

// Структура модуля
zend_module_entry comport_module_entry = {
    STANDARD_MODULE_HEADER,
    "comport", /* extension name */
    comport_functions, /* functions */
    PHP_MINIT(comport), /* module init */
    PHP_MSHUTDOWN(comport), /* module shutdown */
    PHP_RINIT(comport), /* request init */
    PHP_RSHUTDOWN(comport), /* request shutdown */
    PHP_MINFO(comport), /* info */
    PHP_COMPORT_VERSION, /* version, убедитесь, что определена */
    STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_COMPORT
ZEND_GET_MODULE(comport)
#endif
