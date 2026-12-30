/* comport extension for PHP */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#include "php_comport.h"
#include <windows.h> /* Windows API: CreateFile, DCB, COMMTIMEOUTS, ReadFile/WriteFile */

#define PHP_COMPORT_MAX_READ 65536

/* State of an opened COM port */
typedef struct {
    HANDLE handle;            /* Port handle */
    DCB dcb;                  /* Current port settings */
    COMMTIMEOUTS timeouts;    /* Current timeouts */
    int is_open;              /* Whether the handle is open */
} php_comport_t;

/* Resource type for opened ports */
static int le_comport;

/* {{{ arginfo */
ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_open, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_close, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_set_parameters, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, baud_rate)
    ZEND_ARG_INFO(0, byte_size)
    ZEND_ARG_INFO(0, parity)
    ZEND_ARG_INFO(0, stop_bits)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_set_timeout, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, read_interval_timeout)
    ZEND_ARG_INFO(0, read_total_timeout_constant)
    ZEND_ARG_INFO(0, read_total_timeout_multiplier)
    ZEND_ARG_INFO(0, write_total_timeout_constant)
    ZEND_ARG_INFO(0, write_total_timeout_multiplier)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_write, 0, 0, 2)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, data)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_writeb, 0, 0, 2)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, data)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_read, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, max_bytes)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_readb, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, max_bytes)
ZEND_END_ARG_INFO()
/* }}} */

/* Resource destructor: called when the port is closed explicitly or the resource is freed */
static void php_comport_destructor(zend_resource *res)
{
    php_comport_t *comport = (php_comport_t *)res->ptr;

    if (comport != NULL) {
        if (comport->is_open) {
            CloseHandle(comport->handle);
            comport->is_open = 0;
        }
        efree(comport);
    }
}

/* Apply baud rate / data bits / parity / stop bits. State is updated only on success. */
static int comport_apply_parameters(php_comport_t *comport, DWORD baud_rate, BYTE byte_size, BYTE parity, BYTE stop_bits)
{
    DCB dcb = comport->dcb;

    dcb.BaudRate = baud_rate;
    dcb.ByteSize = byte_size;
    dcb.Parity = parity;
    dcb.StopBits = stop_bits;
    dcb.fBinary = TRUE;
    dcb.fParity = (parity != NOPARITY) ? TRUE : FALSE;

    if (!SetCommState(comport->handle, &dcb)) {
        php_error_docref(NULL, E_WARNING, "Failed to set port parameters. Error: %lu", GetLastError());
        return FAILURE;
    }

    comport->dcb = dcb;
    return SUCCESS;
}

/* Apply COMMTIMEOUTS. State is updated only on success. */
static int comport_apply_timeouts(php_comport_t *comport, DWORD read_interval, DWORD read_constant, DWORD read_multiplier, DWORD write_constant, DWORD write_multiplier)
{
    COMMTIMEOUTS timeouts;

    ZeroMemory(&timeouts, sizeof(timeouts));
    timeouts.ReadIntervalTimeout = read_interval;
    timeouts.ReadTotalTimeoutConstant = read_constant;
    timeouts.ReadTotalTimeoutMultiplier = read_multiplier;
    timeouts.WriteTotalTimeoutConstant = write_constant;
    timeouts.WriteTotalTimeoutMultiplier = write_multiplier;

    if (!SetCommTimeouts(comport->handle, &timeouts)) {
        php_error_docref(NULL, E_WARNING, "Failed to set port timeouts. Error: %lu", GetLastError());
        return FAILURE;
    }

    comport->timeouts = timeouts;
    return SUCCESS;
}

/* Fetch and validate an opened port resource. Emits E_WARNING and returns NULL on failure. */
static php_comport_t *comport_fetch(zval *port_res)
{
    php_comport_t *comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);

    if (comport == NULL) {
        /* zend_fetch_resource() has already emitted the "not a valid comport resource" warning */
        return NULL;
    }

    if (!comport->is_open) {
        php_error_docref(NULL, E_WARNING, "Port is not open");
        return NULL;
    }

    return comport;
}

/* Validate a timeout value: 0..0xFFFFFFFF */
static int comport_check_timeout_range(const char *name, zend_long value)
{
    if (value < 0 || (zend_ulong)value > 0xFFFFFFFFUL) {
        php_error_docref(NULL, E_WARNING, "Invalid %s value: expected 0..4294967295", name);
        return FAILURE;
    }
    return SUCCESS;
}

/* {{{ proto resource comport_open(string port)
   Open a COM port and apply default settings (9600 8N1, 500 ms timeouts) */
static PHP_FUNCTION(comport_open)
{
    char *port_name = NULL;
    size_t port_name_len;
    char port_full_name[MAX_PATH];
    php_comport_t *comport;
    zend_resource *res;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_STRING(port_name, port_name_len)
    ZEND_PARSE_PARAMETERS_END();

    if (port_name_len == 0) {
        php_error_docref(NULL, E_WARNING, "Port name must not be empty");
        RETURN_FALSE;
    }

    if (port_name_len >= 4 && memcmp(port_name, "\\\\.\\", 4) == 0) {
        /* The caller already passed a device path such as "\\.\COM7" */
        if (port_name_len >= MAX_PATH) {
            php_error_docref(NULL, E_WARNING, "Port name is too long");
            RETURN_FALSE;
        }
        memcpy(port_full_name, port_name, port_name_len + 1);
    } else {
        /* Build a device path such as "\\.\COM7" (required for COM10 and higher) */
        if (port_name_len >= MAX_PATH - 4) {
            php_error_docref(NULL, E_WARNING, "Port name is too long");
            RETURN_FALSE;
        }
        snprintf(port_full_name, sizeof(port_full_name), "\\\\.\\%.*s", (int)port_name_len, port_name);
    }

    comport = emalloc(sizeof(php_comport_t));
    memset(comport, 0, sizeof(php_comport_t));

    comport->handle = CreateFileA(
        port_full_name,
        GENERIC_READ | GENERIC_WRITE,
        0, /* no sharing */
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (comport->handle == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        efree(comport);
        php_error_docref(NULL, E_WARNING, "Failed to open port %s. Error: %lu", port_full_name, err);
        RETURN_FALSE;
    }

    if (!GetCommState(comport->handle, &comport->dcb)) {
        DWORD err = GetLastError();
        CloseHandle(comport->handle);
        efree(comport);
        php_error_docref(NULL, E_WARNING, "Failed to get port settings. Error: %lu", err);
        RETURN_FALSE;
    }

    /* Default parameters: 9600 baud, 8 data bits, no parity, 1 stop bit */
    if (comport_apply_parameters(comport, CBR_9600, 8, NOPARITY, ONESTOPBIT) == FAILURE) {
        CloseHandle(comport->handle);
        efree(comport);
        RETURN_FALSE;
    }

    /* Default timeouts: return immediately if no bytes are available, 500 ms total for read/write */
    if (comport_apply_timeouts(comport, MAXDWORD, 500, 0, 500, 0) == FAILURE) {
        CloseHandle(comport->handle);
        efree(comport);
        RETURN_FALSE;
    }

    comport->is_open = 1;

    res = zend_register_resource(comport, le_comport);
    RETURN_RES(res);
}
/* }}} */

/* {{{ proto bool comport_close(resource port)
   Close the port. The resource entry stays valid but marked as closed, so closing twice is safe */
static PHP_FUNCTION(comport_close)
{
    zval *port_res;
    php_comport_t *comport;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_RESOURCE(port_res)
    ZEND_PARSE_PARAMETERS_END();

    comport = (php_comport_t *)zend_fetch_resource(Z_RES_P(port_res), "comport", le_comport);
    if (comport == NULL) {
        RETURN_FALSE;
    }

    /* zend_list_close() invokes php_comport_destructor() (closes the handle, frees state) and
       marks the resource type as -1, so later use of this zval reports an invalid resource
       instead of touching freed memory. The resource entry itself is freed when the zval dies. */
    zend_list_close(Z_RES_P(port_res));
    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_set_parameters(resource port [, int baud_rate [, int byte_size [, int parity [, int stop_bits]]]])
   Set port parameters: baud rate, data bits (5-8), parity (0-4), stop bits (0-2) */
static PHP_FUNCTION(comport_set_parameters)
{
    zval *port_res;
    zend_long baud_rate = 9600;
    zend_long byte_size = 8;
    /* NOPARITY-0, ODDPARITY-1, EVENPARITY-2, MARKPARITY-3, SPACEPARITY-4 */
    zend_long parity = NOPARITY;
    /* ONESTOPBIT-0, ONE5STOPBITS-1, TWOSTOPBITS-2 */
    zend_long stop_bits = ONESTOPBIT;
    php_comport_t *comport;

    ZEND_PARSE_PARAMETERS_START(1, 5)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(baud_rate)
        Z_PARAM_LONG(byte_size)
        Z_PARAM_LONG(parity)
        Z_PARAM_LONG(stop_bits)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res);
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (baud_rate <= 0 || (zend_ulong)baud_rate > 0xFFFFFFFFUL) {
        php_error_docref(NULL, E_WARNING, "Invalid baud rate " ZEND_LONG_FMT ". Expected 1..4294967295", baud_rate);
        RETURN_FALSE;
    }
    if (byte_size < 5 || byte_size > 8) {
        php_error_docref(NULL, E_WARNING, "Invalid byte size " ZEND_LONG_FMT ". Expected 5..8", byte_size);
        RETURN_FALSE;
    }
    if (parity < NOPARITY || parity > SPACEPARITY) {
        php_error_docref(NULL, E_WARNING, "Invalid parity " ZEND_LONG_FMT ". Expected NOPARITY (0), ODDPARITY (1), EVENPARITY (2), MARKPARITY (3) or SPACEPARITY (4)", parity);
        RETURN_FALSE;
    }
    if (stop_bits < ONESTOPBIT || stop_bits > TWOSTOPBITS) {
        php_error_docref(NULL, E_WARNING, "Invalid stop bits " ZEND_LONG_FMT ". Expected ONESTOPBIT (0), ONE5STOPBITS (1) or TWOSTOPBITS (2)", stop_bits);
        RETURN_FALSE;
    }

    if (comport_apply_parameters(comport, (DWORD)baud_rate, (BYTE)byte_size, (BYTE)parity, (BYTE)stop_bits) == FAILURE) {
        RETURN_FALSE;
    }

    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_set_timeout(resource port [, int read_interval_timeout [, int read_total_timeout_constant [, int read_total_timeout_multiplier [, int write_total_timeout_constant [, int write_total_timeout_multiplier]]]]])
   Set COMMTIMEOUTS. For read_interval_timeout 0 means MAXDWORD (0xFFFFFFFF), as before */
static PHP_FUNCTION(comport_set_timeout)
{
    zval *port_res;
    zend_long read_interval = 0; /* 0 is converted to MAXDWORD */
    zend_long read_constant = 500;
    zend_long read_multiplier = 0;
    zend_long write_constant = 500;
    zend_long write_multiplier = 0;
    php_comport_t *comport;

    ZEND_PARSE_PARAMETERS_START(1, 6)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(read_interval)
        Z_PARAM_LONG(read_constant)
        Z_PARAM_LONG(read_multiplier)
        Z_PARAM_LONG(write_constant)
        Z_PARAM_LONG(write_multiplier)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res);
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (comport_check_timeout_range("read_interval_timeout", read_interval) == FAILURE ||
        comport_check_timeout_range("read_total_timeout_constant", read_constant) == FAILURE ||
        comport_check_timeout_range("read_total_timeout_multiplier", read_multiplier) == FAILURE ||
        comport_check_timeout_range("write_total_timeout_constant", write_constant) == FAILURE ||
        comport_check_timeout_range("write_total_timeout_multiplier", write_multiplier) == FAILURE) {
        RETURN_FALSE;
    }

    if (comport_apply_timeouts(
            comport,
            (read_interval == 0) ? MAXDWORD : (DWORD)read_interval,
            (DWORD)read_constant,
            (DWORD)read_multiplier,
            (DWORD)write_constant,
            (DWORD)write_multiplier) == FAILURE) {
        RETURN_FALSE;
    }

    RETURN_TRUE;
}
/* }}} */

/* Write all bytes, retrying on partial writes (a timeout may return fewer bytes). */
static int comport_write_all(php_comport_t *comport, const char *data, size_t data_len, size_t *total_written)
{
    size_t total = 0;

    while (total < data_len) {
        size_t remaining = data_len - total;
        DWORD chunk = (remaining > 0x7FFFFFFFUL) ? 0x7FFFFFFFUL : (DWORD)remaining;
        DWORD written = 0;

        if (!WriteFile(comport->handle, data + total, chunk, &written, NULL)) {
            DWORD err = GetLastError();
            *total_written = total;
            php_error_docref(NULL, E_WARNING, "Failed to write to port. Error: %lu", err);
            return FAILURE;
        }

        total += written;
        if (written == 0) {
            /* Write timeout expired and the port accepted nothing more */
            break;
        }
    }

    *total_written = total;
    return SUCCESS;
}

static void comport_write_impl(INTERNAL_FUNCTION_PARAMETERS)
{
    zval *port_res;
    char *data;
    size_t data_len;
    size_t written = 0;
    php_comport_t *comport;

    ZEND_PARSE_PARAMETERS_START(2, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_STRING(data, data_len)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res);
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (data_len == 0) {
        RETURN_LONG(0);
    }

    if (comport_write_all(comport, data, data_len, &written) == FAILURE) {
        RETURN_FALSE;
    }

    RETURN_LONG((zend_long)written);
}

/* {{{ proto int|false comport_write(resource port, string data)
   Write data to the port. Returns the number of bytes written (may be less than strlen(data) on write timeout) */
static PHP_FUNCTION(comport_write)
{
    comport_write_impl(INTERNAL_FUNCTION_PARAM_PASSTHRU);
}
/* }}} */

/* {{{ proto int|false comport_writeb(resource port, string data)
   Alias of comport_write() (binary-safe) */
static PHP_FUNCTION(comport_writeb)
{
    comport_write_impl(INTERNAL_FUNCTION_PARAM_PASSTHRU);
}
/* }}} */

static void comport_read_impl(INTERNAL_FUNCTION_PARAMETERS)
{
    zval *port_res;
    zend_long max_bytes = 1024;
    php_comport_t *comport;
    char *buffer;
    DWORD bytes_read = 0;
    zend_string *result;

    ZEND_PARSE_PARAMETERS_START(1, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG(max_bytes)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res);
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (max_bytes < 1 || max_bytes > PHP_COMPORT_MAX_READ) {
        php_error_docref(NULL, E_WARNING, "max_bytes must be between 1 and %d", PHP_COMPORT_MAX_READ);
        RETURN_FALSE;
    }

    buffer = emalloc((size_t)max_bytes);

    if (!ReadFile(comport->handle, buffer, (DWORD)max_bytes, &bytes_read, NULL)) {
        DWORD err = GetLastError();
        efree(buffer);
        php_error_docref(NULL, E_WARNING, "Failed to read from port. Error: %lu", err);
        RETURN_FALSE;
    }

    /* zend_string_init() copies the data, so the buffer can be released before returning */
    result = zend_string_init(buffer, (size_t)bytes_read, 0);
    efree(buffer);

    RETURN_STR(result);
}

/* {{{ proto string|false comport_read(resource port [, int max_bytes])
   Read up to max_bytes (1..65536, default 1024) from the port. Returns "" when nothing arrived before timeout */
static PHP_FUNCTION(comport_read)
{
    comport_read_impl(INTERNAL_FUNCTION_PARAM_PASSTHRU);
}
/* }}} */

/* {{{ proto string|false comport_readb(resource port [, int max_bytes])
   Alias of comport_read() (binary-safe) */
static PHP_FUNCTION(comport_readb)
{
    comport_read_impl(INTERNAL_FUNCTION_PARAM_PASSTHRU);
}
/* }}} */

/* {{{ comport_functions */
const zend_function_entry comport_functions[] = {
    PHP_FE(comport_open, arginfo_comport_open)
    PHP_FE(comport_close, arginfo_comport_close)
    PHP_FE(comport_set_parameters, arginfo_comport_set_parameters)
    PHP_FE(comport_set_timeout, arginfo_comport_set_timeout)
    PHP_FE(comport_write, arginfo_comport_write)
    PHP_FE(comport_writeb, arginfo_comport_writeb)
    PHP_FE(comport_read, arginfo_comport_read)
    PHP_FE(comport_readb, arginfo_comport_readb)
    PHP_FE_END
};
/* }}} */

/* {{{ PHP_MINIT_FUNCTION */
PHP_MINIT_FUNCTION(comport)
{
    le_comport = zend_register_list_destructors_ex(php_comport_destructor, NULL, "comport", module_number);
    return SUCCESS;
}
/* }}} */

/* {{{ PHP_MSHUTDOWN_FUNCTION */
PHP_MSHUTDOWN_FUNCTION(comport)
{
    return SUCCESS;
}
/* }}} */

/* {{{ PHP_RINIT_FUNCTION */
PHP_RINIT_FUNCTION(comport)
{
#if defined(ZTS) && defined(COMPILE_DL_COMPORT)
    ZEND_TSRMLS_CACHE_UPDATE();
#endif
    return SUCCESS;
}
/* }}} */

/* {{{ PHP_RSHUTDOWN_FUNCTION */
PHP_RSHUTDOWN_FUNCTION(comport)
{
    return SUCCESS;
}
/* }}} */

/* {{{ PHP_MINFO_FUNCTION */
PHP_MINFO_FUNCTION(comport)
{
    php_info_print_table_start();
    php_info_print_table_header(2, "comport support", "enabled");
    php_info_print_table_row(2, "comport version", PHP_COMPORT_VERSION);
    php_info_print_table_end();
}
/* }}} */

/* {{{ comport_module_entry */
zend_module_entry comport_module_entry = {
    STANDARD_MODULE_HEADER,
    "comport",                /* extension name */
    comport_functions,        /* functions */
    PHP_MINIT(comport),       /* module init */
    PHP_MSHUTDOWN(comport),   /* module shutdown */
    PHP_RINIT(comport),       /* request init */
    PHP_RSHUTDOWN(comport),   /* request shutdown */
    PHP_MINFO(comport),       /* info */
    PHP_COMPORT_VERSION,      /* version */
    STANDARD_MODULE_PROPERTIES
};
/* }}} */

#ifdef COMPILE_DL_COMPORT
#ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(comport)
#endif
