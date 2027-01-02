/* comport extension for PHP */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#include "php_comport.h"
#include <windows.h> /* Windows API: CreateFile, DCB, COMMTIMEOUTS, ReadFile/WriteFile */
#include <initguid.h>
#include <setupapi.h>
#include <devguid.h>
#include <stdio.h>

/* PHP 7.3 has Z_PARAM_LONG_EX but not the OR_NULL convenience macro */
#ifndef Z_PARAM_LONG_OR_NULL
# define Z_PARAM_LONG_OR_NULL(dest, is_null) Z_PARAM_LONG_EX(dest, is_null, 1, 0)
#endif

#define PHP_COMPORT_MAX_READ 65536

/* Flow control modes for comport_set_flow_control() / comport_open() */
#define COMPORT_FLOW_NONE     0
#define COMPORT_FLOW_RTS_CTS  1
#define COMPORT_FLOW_DSR_DTR  2
#define COMPORT_FLOW_XON_XOFF 3

/* PHP 7 uses zend_bool for the is_null out-parameter, PHP 8 uses bool */
#if PHP_VERSION_ID >= 80000
typedef bool comport_bool_t;
#else
typedef zend_bool comport_bool_t;
#endif

/* Per-request state for comport_last_error() */
ZEND_BEGIN_MODULE_GLOBALS(comport)
    int last_error_set;
    zend_ulong last_error_code;
    const char *last_error_operation;
    const char *last_error_reason;
    char last_error_message[256];
ZEND_END_MODULE_GLOBALS(comport)

ZEND_DECLARE_MODULE_GLOBALS(comport)
#define COMPORT_G(v) ZEND_MODULE_GLOBALS_ACCESSOR(comport, v)

/* State of an opened COM port */
typedef struct {
    HANDLE handle;            /* Port handle */
    DCB dcb;                  /* Current port settings */
    COMMTIMEOUTS timeouts;    /* Current timeouts */
    int is_open;              /* Whether the handle is open */
} php_comport_t;

/* Options parsed from comport_open($port, $options) */
typedef struct {
    zend_long flow_control;   /* COMPORT_FLOW_* */
    int dtr;                  /* -1 = leave as is, 0 = disable, 1 = enable */
    int rts;                  /* -1 = leave as is, 0 = disable, 1 = enable */
    int purge;                /* 1 = PurgeComm after open */
    int read_interval_is_null;/* 1 = MAXDWORD */
    zend_long read_interval;
    zend_long read_constant;
    zend_long read_multiplier;
    zend_long write_constant;
    zend_long write_multiplier;
} php_comport_open_options;

/* Resource type for opened ports */
static int le_comport;

static void php_comport_globals_reset(zend_comport_globals *g)
{
    g->last_error_set = 0;
    g->last_error_code = 0;
    g->last_error_operation = NULL;
    g->last_error_reason = NULL;
    g->last_error_message[0] = '\0';
}

/* Map a Win32 error code to a stable short reason string */
static const char *comport_error_reason(DWORD code)
{
    switch (code) {
        case ERROR_ACCESS_DENIED:
        case ERROR_SHARING_VIOLATION:
            return "busy";
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
            return "not_found";
        case ERROR_GEN_FAILURE:
        case ERROR_DEVICE_NOT_CONNECTED:
        case ERROR_OPERATION_ABORTED:
        case ERROR_SEM_TIMEOUT:
        case ERROR_BAD_COMMAND:
        case ERROR_NOT_READY:
            return "device_error";
        default:
            return "error";
    }
}

static int comport_error_is_unsupported(DWORD code)
{
    return code == ERROR_INVALID_FUNCTION || code == ERROR_NOT_SUPPORTED;
}

static void comport_record_custom_error(const char *operation, const char *reason, const char *message)
{
    COMPORT_G(last_error_set) = 1;
    COMPORT_G(last_error_code) = 0;
    COMPORT_G(last_error_operation) = operation;
    COMPORT_G(last_error_reason) = reason;
    snprintf(COMPORT_G(last_error_message), sizeof(COMPORT_G(last_error_message)), "%s", message != NULL ? message : "");
}

static void comport_record_error(const char *operation, DWORD code)
{
    DWORD n;

    COMPORT_G(last_error_set) = 1;
    COMPORT_G(last_error_code) = (zend_ulong)code;
    COMPORT_G(last_error_operation) = operation;
    COMPORT_G(last_error_reason) = comport_error_reason(code);

    n = FormatMessageA(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        COMPORT_G(last_error_message),
        (DWORD)sizeof(COMPORT_G(last_error_message)),
        NULL
    );
    if (n == 0) {
        snprintf(COMPORT_G(last_error_message), sizeof(COMPORT_G(last_error_message)), "Win32 error %lu", (unsigned long)code);
    } else {
        while (n > 0 && (COMPORT_G(last_error_message)[n - 1] == '\r' ||
                         COMPORT_G(last_error_message)[n - 1] == '\n' ||
                         COMPORT_G(last_error_message)[n - 1] == ' ' ||
                         COMPORT_G(last_error_message)[n - 1] == '\t')) {
            COMPORT_G(last_error_message)[--n] = '\0';
        }
    }
}

/* Build a device path such as "\\.\COM7" (required for COM10 and higher) */
static int comport_build_device_path(const char *port_name, size_t port_name_len, char *port_full_name, size_t out_size)
{
    if (port_name_len == 0) {
        php_error_docref(NULL, E_WARNING, "Port name must not be empty");
        return FAILURE;
    }

    if (port_name_len >= 4 && memcmp(port_name, "\\\\.\\", 4) == 0) {
        /* The caller already passed a device path such as "\\.\COM7" */
        if (port_name_len >= out_size) {
            php_error_docref(NULL, E_WARNING, "Port name is too long");
            return FAILURE;
        }
        memcpy(port_full_name, port_name, port_name_len + 1);
    } else {
        /* Build a device path such as "\\.\COM7" */
        if (port_name_len >= out_size - 4) {
            php_error_docref(NULL, E_WARNING, "Port name is too long");
            return FAILURE;
        }
        snprintf(port_full_name, out_size, "\\\\.\\%.*s", (int)port_name_len, port_name);
    }

    return SUCCESS;
}

/* {{{ arginfo */
ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_open, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, options)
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

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_set_flow_control, 0, 0, 2)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, mode)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_set_lines, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, dtr)
    ZEND_ARG_INFO(0, rts)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_purge, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
    ZEND_ARG_INFO(0, input)
    ZEND_ARG_INFO(0, output)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_flush, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_status, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_probe, 0, 0, 1)
    ZEND_ARG_INFO(0, port)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_list, 0, 0, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_comport_last_error, 0, 0, 0)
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
static int comport_apply_parameters(php_comport_t *comport, const char *operation, DWORD baud_rate, BYTE byte_size, BYTE parity, BYTE stop_bits)
{
    DCB dcb = comport->dcb;

    dcb.BaudRate = baud_rate;
    dcb.ByteSize = byte_size;
    dcb.Parity = parity;
    dcb.StopBits = stop_bits;
    dcb.fBinary = TRUE;
    dcb.fParity = (parity != NOPARITY) ? TRUE : FALSE;

    if (!SetCommState(comport->handle, &dcb)) {
        DWORD err = GetLastError();
        comport_record_error(operation, err);
        php_error_docref(NULL, E_WARNING, "Failed to set port parameters. Error: %lu", err);
        return FAILURE;
    }

    comport->dcb = dcb;
    return SUCCESS;
}

/* Apply COMMTIMEOUTS. State is updated only on success. */
static int comport_apply_timeouts(php_comport_t *comport, const char *operation, DWORD read_interval, DWORD read_constant, DWORD read_multiplier, DWORD write_constant, DWORD write_multiplier)
{
    COMMTIMEOUTS timeouts;

    ZeroMemory(&timeouts, sizeof(timeouts));
    timeouts.ReadIntervalTimeout = read_interval;
    timeouts.ReadTotalTimeoutConstant = read_constant;
    timeouts.ReadTotalTimeoutMultiplier = read_multiplier;
    timeouts.WriteTotalTimeoutConstant = write_constant;
    timeouts.WriteTotalTimeoutMultiplier = write_multiplier;

    if (!SetCommTimeouts(comport->handle, &timeouts)) {
        DWORD err = GetLastError();
        comport_record_error(operation, err);
        php_error_docref(NULL, E_WARNING, "Failed to set port timeouts. Error: %lu", err);
        return FAILURE;
    }

    comport->timeouts = timeouts;
    return SUCCESS;
}

/* Fetch and validate an opened port resource. Emits E_WARNING/TypeError and returns NULL on failure. */
static php_comport_t *comport_fetch(zval *port_res, const char *operation)
{
    zend_resource *res = Z_RES_P(port_res);
    php_comport_t *comport;

    if (res->type != le_comport) {
        comport_record_custom_error(operation, "invalid_resource", "Resource is not a valid comport resource");
        /* Let zend_fetch_resource() emit the standard warning/TypeError */
        return (php_comport_t *)zend_fetch_resource(res, "comport", le_comport);
    }

    comport = (php_comport_t *)res->ptr;
    if (comport == NULL) {
        comport_record_custom_error(operation, "invalid_resource", "Resource is not a valid comport resource");
        return (php_comport_t *)zend_fetch_resource(res, "comport", le_comport);
    }

    if (!comport->is_open) {
        comport_record_custom_error(operation, "not_open", "Port is not open");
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

/* Clear inherited flow control and error-handling flags from a DCB */
static void comport_dcb_clear_flow_control(DCB *dcb)
{
    dcb->fOutxCtsFlow = FALSE;
    dcb->fOutxDsrFlow = FALSE;
    dcb->fDsrSensitivity = FALSE;
    dcb->fOutX = FALSE;
    dcb->fInX = FALSE;
    dcb->fErrorChar = FALSE;
    dcb->fNull = FALSE;
    dcb->fAbortOnError = FALSE;
    if (dcb->fDtrControl == DTR_CONTROL_HANDSHAKE) {
        dcb->fDtrControl = DTR_CONTROL_ENABLE;
    }
    if (dcb->fRtsControl == RTS_CONTROL_HANDSHAKE || dcb->fRtsControl == RTS_CONTROL_TOGGLE) {
        dcb->fRtsControl = RTS_CONTROL_ENABLE;
    }
}

static void comport_dcb_apply_flow_control(DCB *dcb, zend_long mode)
{
    comport_dcb_clear_flow_control(dcb);

    switch (mode) {
        case COMPORT_FLOW_RTS_CTS:
            dcb->fOutxCtsFlow = TRUE;
            dcb->fRtsControl = RTS_CONTROL_HANDSHAKE;
            break;
        case COMPORT_FLOW_DSR_DTR:
            dcb->fOutxDsrFlow = TRUE;
            dcb->fDtrControl = DTR_CONTROL_HANDSHAKE;
            break;
        case COMPORT_FLOW_XON_XOFF:
            dcb->fInX = TRUE;
            dcb->fOutX = TRUE;
            dcb->XonChar = 0x11;
            dcb->XoffChar = 0x13;
            break;
        default:
            break;
    }
}

static void comport_dcb_set_dtr(DCB *dcb, int enabled)
{
    dcb->fDtrControl = enabled ? DTR_CONTROL_ENABLE : DTR_CONTROL_DISABLE;
    dcb->fOutxDsrFlow = FALSE;
}

static void comport_dcb_set_rts(DCB *dcb, int enabled)
{
    dcb->fRtsControl = enabled ? RTS_CONTROL_ENABLE : RTS_CONTROL_DISABLE;
    dcb->fOutxCtsFlow = FALSE;
}

static int comport_parse_open_options(zval *options, php_comport_open_options *opts)
{
    zend_string *key;
    zval *val;

    opts->flow_control = COMPORT_FLOW_NONE;
    opts->dtr = -1;
    opts->rts = -1;
    opts->purge = 1;
    opts->read_interval_is_null = 0;
    opts->read_interval = 20;
    opts->read_constant = 500;
    opts->read_multiplier = 0;
    opts->write_constant = 500;
    opts->write_multiplier = 0;

    if (options == NULL) {
        return SUCCESS;
    }

    ZEND_HASH_FOREACH_STR_KEY_VAL(Z_ARRVAL_P(options), key, val) {
        if (key == NULL) {
            php_error_docref(NULL, E_WARNING, "Options must be an associative array with string keys");
            return FAILURE;
        }

        if (strcmp(ZSTR_VAL(key), "flow_control") == 0) {
            if (Z_TYPE_P(val) != IS_LONG) {
                php_error_docref(NULL, E_WARNING, "Option 'flow_control' must be an integer");
                return FAILURE;
            }
            if (Z_LVAL_P(val) < COMPORT_FLOW_NONE || Z_LVAL_P(val) > COMPORT_FLOW_XON_XOFF) {
                php_error_docref(NULL, E_WARNING, "Invalid flow_control mode " ZEND_LONG_FMT, Z_LVAL_P(val));
                return FAILURE;
            }
            opts->flow_control = Z_LVAL_P(val);
        } else if (strcmp(ZSTR_VAL(key), "dtr") == 0) {
            if (Z_TYPE_P(val) == IS_TRUE) {
                opts->dtr = 1;
            } else if (Z_TYPE_P(val) == IS_FALSE) {
                opts->dtr = 0;
            } else {
                php_error_docref(NULL, E_WARNING, "Option 'dtr' must be a boolean");
                return FAILURE;
            }
        } else if (strcmp(ZSTR_VAL(key), "rts") == 0) {
            if (Z_TYPE_P(val) == IS_TRUE) {
                opts->rts = 1;
            } else if (Z_TYPE_P(val) == IS_FALSE) {
                opts->rts = 0;
            } else {
                php_error_docref(NULL, E_WARNING, "Option 'rts' must be a boolean");
                return FAILURE;
            }
        } else if (strcmp(ZSTR_VAL(key), "purge") == 0) {
            if (Z_TYPE_P(val) == IS_TRUE) {
                opts->purge = 1;
            } else if (Z_TYPE_P(val) == IS_FALSE) {
                opts->purge = 0;
            } else {
                php_error_docref(NULL, E_WARNING, "Option 'purge' must be a boolean");
                return FAILURE;
            }
        } else if (strcmp(ZSTR_VAL(key), "read_interval_timeout") == 0) {
            if (Z_TYPE_P(val) == IS_NULL) {
                opts->read_interval_is_null = 1;
                opts->read_interval = 0;
            } else if (Z_TYPE_P(val) == IS_LONG) {
                if (comport_check_timeout_range("read_interval_timeout", Z_LVAL_P(val)) == FAILURE) {
                    return FAILURE;
                }
                opts->read_interval_is_null = 0;
                opts->read_interval = Z_LVAL_P(val);
            } else {
                php_error_docref(NULL, E_WARNING, "Option 'read_interval_timeout' must be an integer or null");
                return FAILURE;
            }
        } else if (strcmp(ZSTR_VAL(key), "read_total_timeout_constant") == 0 ||
                   strcmp(ZSTR_VAL(key), "read_total_timeout_multiplier") == 0 ||
                   strcmp(ZSTR_VAL(key), "write_total_timeout_constant") == 0 ||
                   strcmp(ZSTR_VAL(key), "write_total_timeout_multiplier") == 0) {
            zend_long *dest;
            const char *name = ZSTR_VAL(key);
            if (strcmp(name, "read_total_timeout_constant") == 0) {
                dest = &opts->read_constant;
            } else if (strcmp(name, "read_total_timeout_multiplier") == 0) {
                dest = &opts->read_multiplier;
            } else if (strcmp(name, "write_total_timeout_constant") == 0) {
                dest = &opts->write_constant;
            } else {
                dest = &opts->write_multiplier;
            }
            if (Z_TYPE_P(val) != IS_LONG) {
                php_error_docref(NULL, E_WARNING, "Option '%s' must be an integer", name);
                return FAILURE;
            }
            if (comport_check_timeout_range(name, Z_LVAL_P(val)) == FAILURE) {
                return FAILURE;
            }
            *dest = Z_LVAL_P(val);
        } else {
            php_error_docref(NULL, E_WARNING, "Unknown option '%s'", ZSTR_VAL(key));
            return FAILURE;
        }
    } ZEND_HASH_FOREACH_END();

    return SUCCESS;
}

/* {{{ proto resource comport_open(string port [, array options])
   Open a COM port and apply default settings (9600 8N1, no flow control, 20 ms interval / 500 ms total timeouts) */
static PHP_FUNCTION(comport_open)
{
    char *port_name = NULL;
    size_t port_name_len;
    char port_full_name[MAX_PATH];
    zval *options = NULL;
    php_comport_open_options opts;
    php_comport_t *comport;
    zend_resource *res;

    ZEND_PARSE_PARAMETERS_START(1, 2)
        Z_PARAM_STRING(port_name, port_name_len)
        Z_PARAM_OPTIONAL
        Z_PARAM_ARRAY(options)
    ZEND_PARSE_PARAMETERS_END();

    if (comport_build_device_path(port_name, port_name_len, port_full_name, sizeof(port_full_name)) == FAILURE) {
        RETURN_FALSE;
    }

    if (comport_parse_open_options(options, &opts) == FAILURE) {
        RETURN_FALSE;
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
        comport_record_error("comport_open", err);
        php_error_docref(NULL, E_WARNING, "Failed to open port %s. Error: %lu", port_full_name, err);
        RETURN_FALSE;
    }

    if (!GetCommState(comport->handle, &comport->dcb)) {
        DWORD err = GetLastError();
        CloseHandle(comport->handle);
        efree(comport);
        comport_record_error("comport_open", err);
        php_error_docref(NULL, E_WARNING, "Failed to get port settings. Error: %lu", err);
        RETURN_FALSE;
    }

    /* Do not inherit flow control/error handling flags from the driver or a previous program */
    comport_dcb_clear_flow_control(&comport->dcb);
    if (opts.flow_control != COMPORT_FLOW_NONE) {
        comport_dcb_apply_flow_control(&comport->dcb, opts.flow_control);
    }
    if (opts.dtr >= 0) {
        comport_dcb_set_dtr(&comport->dcb, opts.dtr);
    }
    if (opts.rts >= 0) {
        comport_dcb_set_rts(&comport->dcb, opts.rts);
    }

    /* Default parameters: 9600 baud, 8 data bits, no parity, 1 stop bit */
    if (comport_apply_parameters(comport, "comport_open", CBR_9600, 8, NOPARITY, ONESTOPBIT) == FAILURE) {
        CloseHandle(comport->handle);
        efree(comport);
        RETURN_FALSE;
    }

    /* Default timeouts: 20 ms inter-character gap, 500 ms total for read/write */
    if (comport_apply_timeouts(
            comport,
            "comport_open",
            opts.read_interval_is_null ? MAXDWORD : (DWORD)opts.read_interval,
            (DWORD)opts.read_constant,
            (DWORD)opts.read_multiplier,
            (DWORD)opts.write_constant,
            (DWORD)opts.write_multiplier) == FAILURE) {
        CloseHandle(comport->handle);
        efree(comport);
        RETURN_FALSE;
    }

    if (opts.purge) {
        if (!PurgeComm(comport->handle, PURGE_RXCLEAR | PURGE_TXCLEAR)) {
            DWORD err = GetLastError();
            if (!comport_error_is_unsupported(err)) {
                CloseHandle(comport->handle);
                efree(comport);
                comport_record_error("comport_open", err);
                php_error_docref(NULL, E_WARNING, "Failed to purge port %s. Error: %lu", port_full_name, err);
                RETURN_FALSE;
            }
            /* Some virtual/third-party drivers do not implement PurgeComm */
        }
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

    comport = comport_fetch(port_res, "comport_set_parameters");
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

    if (comport_apply_parameters(comport, "comport_set_parameters", (DWORD)baud_rate, (BYTE)byte_size, (BYTE)parity, (BYTE)stop_bits) == FAILURE) {
        RETURN_FALSE;
    }

    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_set_timeout(resource port [, ?int read_interval_timeout [, int read_total_timeout_constant [, int read_total_timeout_multiplier [, int write_total_timeout_constant [, int write_total_timeout_multiplier]]]]])
   Set COMMTIMEOUTS. Omitted read_interval_timeout means 20, null means MAXDWORD, explicit 0 means 0 */
static PHP_FUNCTION(comport_set_timeout)
{
    zval *port_res;
    zend_long read_interval = 20;
    comport_bool_t read_interval_is_null = 0;
    zend_long read_constant = 500;
    zend_long read_multiplier = 0;
    zend_long write_constant = 500;
    zend_long write_multiplier = 0;
    php_comport_t *comport;

    ZEND_PARSE_PARAMETERS_START(1, 6)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_LONG_OR_NULL(read_interval, read_interval_is_null)
        Z_PARAM_LONG(read_constant)
        Z_PARAM_LONG(read_multiplier)
        Z_PARAM_LONG(write_constant)
        Z_PARAM_LONG(write_multiplier)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res, "comport_set_timeout");
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if ((!read_interval_is_null && comport_check_timeout_range("read_interval_timeout", read_interval) == FAILURE) ||
        comport_check_timeout_range("read_total_timeout_constant", read_constant) == FAILURE ||
        comport_check_timeout_range("read_total_timeout_multiplier", read_multiplier) == FAILURE ||
        comport_check_timeout_range("write_total_timeout_constant", write_constant) == FAILURE ||
        comport_check_timeout_range("write_total_timeout_multiplier", write_multiplier) == FAILURE) {
        RETURN_FALSE;
    }

    if (comport_apply_timeouts(
            comport,
            "comport_set_timeout",
            read_interval_is_null ? MAXDWORD : (DWORD)read_interval,
            (DWORD)read_constant,
            (DWORD)read_multiplier,
            (DWORD)write_constant,
            (DWORD)write_multiplier) == FAILURE) {
        RETURN_FALSE;
    }

    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_set_flow_control(resource port, int mode)
   Set flow control mode (COMPORT_FLOW_*), clearing inherited flags first */
static PHP_FUNCTION(comport_set_flow_control)
{
    zval *port_res;
    zend_long mode;
    php_comport_t *comport;
    DCB dcb;

    ZEND_PARSE_PARAMETERS_START(2, 2)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_LONG(mode)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res, "comport_set_flow_control");
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (mode < COMPORT_FLOW_NONE || mode > COMPORT_FLOW_XON_XOFF) {
        php_error_docref(NULL, E_WARNING, "Invalid flow control mode " ZEND_LONG_FMT ". Expected COMPORT_FLOW_NONE (0), COMPORT_FLOW_RTS_CTS (1), COMPORT_FLOW_DSR_DTR (2) or COMPORT_FLOW_XON_XOFF (3)", mode);
        RETURN_FALSE;
    }

    dcb = comport->dcb;
    comport_dcb_apply_flow_control(&dcb, mode);

    if (!SetCommState(comport->handle, &dcb)) {
        DWORD err = GetLastError();
        comport_record_error("comport_set_flow_control", err);
        php_error_docref(NULL, E_WARNING, "Failed to set flow control. Error: %lu", err);
        RETURN_FALSE;
    }

    comport->dcb = dcb;
    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_set_lines(resource port [, ?bool dtr [, ?bool rts]])
   Set DTR and/or RTS output lines (null leaves the line unchanged) */
static PHP_FUNCTION(comport_set_lines)
{
    zval *port_res;
    zval *dtr_zv = NULL;
    zval *rts_zv = NULL;
    php_comport_t *comport;
    DCB dcb;
    int dtr_null = 1, dtr_val = 0;
    int rts_null = 1, rts_val = 0;

    ZEND_PARSE_PARAMETERS_START(1, 3)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_ZVAL(dtr_zv)
        Z_PARAM_ZVAL(rts_zv)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res, "comport_set_lines");
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (dtr_zv != NULL && Z_TYPE_P(dtr_zv) != IS_NULL) {
        if (Z_TYPE_P(dtr_zv) == IS_TRUE) {
            dtr_null = 0;
            dtr_val = 1;
        } else if (Z_TYPE_P(dtr_zv) == IS_FALSE) {
            dtr_null = 0;
            dtr_val = 0;
        } else {
            php_error_docref(NULL, E_WARNING, "dtr must be bool or null");
            RETURN_FALSE;
        }
    }
    if (rts_zv != NULL && Z_TYPE_P(rts_zv) != IS_NULL) {
        if (Z_TYPE_P(rts_zv) == IS_TRUE) {
            rts_null = 0;
            rts_val = 1;
        } else if (Z_TYPE_P(rts_zv) == IS_FALSE) {
            rts_null = 0;
            rts_val = 0;
        } else {
            php_error_docref(NULL, E_WARNING, "rts must be bool or null");
            RETURN_FALSE;
        }
    }

    if (dtr_null && rts_null) {
        RETURN_TRUE;
    }

    dcb = comport->dcb;
    if (!dtr_null) {
        comport_dcb_set_dtr(&dcb, dtr_val);
    }
    if (!rts_null) {
        comport_dcb_set_rts(&dcb, rts_val);
    }

    if (!SetCommState(comport->handle, &dcb)) {
        DWORD err = GetLastError();
        comport_record_error("comport_set_lines", err);
        php_error_docref(NULL, E_WARNING, "Failed to set port lines. Error: %lu", err);
        RETURN_FALSE;
    }

    comport->dcb = dcb;
    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_purge(resource port [, bool input [, bool output]])
   Discard input and/or output buffers */
static PHP_FUNCTION(comport_purge)
{
    zval *port_res;
    zend_bool input = 1;
    zend_bool output = 1;
    php_comport_t *comport;
    DWORD flags = 0;

    ZEND_PARSE_PARAMETERS_START(1, 3)
        Z_PARAM_RESOURCE(port_res)
        Z_PARAM_OPTIONAL
        Z_PARAM_BOOL(input)
        Z_PARAM_BOOL(output)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res, "comport_purge");
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (input) {
        flags |= PURGE_RXCLEAR;
    }
    if (output) {
        flags |= PURGE_TXCLEAR;
    }
    if (flags == 0) {
        php_error_docref(NULL, E_WARNING, "At least one of input or output must be true");
        RETURN_FALSE;
    }

    if (!PurgeComm(comport->handle, flags)) {
        DWORD err = GetLastError();
        comport_record_error("comport_purge", err);
        php_error_docref(NULL, E_WARNING, "Failed to purge port. Error: %lu", err);
        RETURN_FALSE;
    }

    RETURN_TRUE;
}
/* }}} */

/* {{{ proto bool comport_flush(resource port)
   Wait until all buffered output bytes are transmitted (FlushFileBuffers) */
static PHP_FUNCTION(comport_flush)
{
    zval *port_res;
    php_comport_t *comport;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_RESOURCE(port_res)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res, "comport_flush");
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (!FlushFileBuffers(comport->handle)) {
        DWORD err = GetLastError();
        /* Some virtual/third-party drivers do not implement FlushFileBuffers */
        if (comport_error_is_unsupported(err)) {
            RETURN_TRUE;
        }
        comport_record_error("comport_flush", err);
        php_error_docref(NULL, E_WARNING, "Failed to flush port. Error: %lu", err);
        RETURN_FALSE;
    }

    RETURN_TRUE;
}
/* }}} */

/* {{{ proto array|false comport_status(resource port)
   Return modem lines, queue state, line errors and DCB flags of an opened port */
static PHP_FUNCTION(comport_status)
{
    zval *port_res;
    php_comport_t *comport;
    DCB dcb;
    DWORD modem = 0;
    COMSTAT stat;
    DWORD errors = 0;
    zval modem_arr, queue_arr, errors_arr, dcb_arr;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_RESOURCE(port_res)
    ZEND_PARSE_PARAMETERS_END();

    comport = comport_fetch(port_res, "comport_status");
    if (comport == NULL) {
        RETURN_FALSE;
    }

    if (!GetCommState(comport->handle, &dcb)) {
        DWORD err = GetLastError();
        comport_record_error("comport_status", err);
        php_error_docref(NULL, E_WARNING, "Failed to get port status. Error: %lu", err);
        RETURN_FALSE;
    }
    if (!GetCommModemStatus(comport->handle, &modem)) {
        DWORD err = GetLastError();
        comport_record_error("comport_status", err);
        php_error_docref(NULL, E_WARNING, "Failed to get modem status. Error: %lu", err);
        RETURN_FALSE;
    }
    ZeroMemory(&stat, sizeof(stat));
    if (!ClearCommError(comport->handle, &errors, &stat)) {
        DWORD err = GetLastError();
        comport_record_error("comport_status", err);
        php_error_docref(NULL, E_WARNING, "Failed to get port queue state. Error: %lu", err);
        RETURN_FALSE;
    }

    comport->dcb = dcb;

    array_init(return_value);

    array_init(&modem_arr);
    add_assoc_bool(&modem_arr, "cts", (modem & MS_CTS_ON) != 0);
    add_assoc_bool(&modem_arr, "dsr", (modem & MS_DSR_ON) != 0);
    add_assoc_bool(&modem_arr, "ring", (modem & MS_RING_ON) != 0);
    add_assoc_bool(&modem_arr, "dcd", (modem & MS_RLSD_ON) != 0);
    add_assoc_zval(return_value, "modem", &modem_arr);

    array_init(&queue_arr);
    add_assoc_long(&queue_arr, "in", (zend_long)stat.cbInQue);
    add_assoc_long(&queue_arr, "out", (zend_long)stat.cbOutQue);
    add_assoc_bool(&queue_arr, "cts_hold", stat.fCtsHold != 0);
    add_assoc_bool(&queue_arr, "dsr_hold", stat.fDsrHold != 0);
    add_assoc_bool(&queue_arr, "dcd_hold", stat.fRlsdHold != 0);
    add_assoc_bool(&queue_arr, "xoff_hold", stat.fXoffHold != 0);
    add_assoc_bool(&queue_arr, "xoff_sent", stat.fXoffSent != 0);
    add_assoc_bool(&queue_arr, "eof", stat.fEof != 0);
    add_assoc_bool(&queue_arr, "tx_full", stat.fTxim != 0);
    add_assoc_zval(return_value, "queue", &queue_arr);

    array_init(&errors_arr);
    add_assoc_long(&errors_arr, "mask", (zend_long)errors);
    add_assoc_bool(&errors_arr, "frame", (errors & CE_FRAME) != 0);
    add_assoc_bool(&errors_arr, "parity", (errors & CE_RXPARITY) != 0);
    add_assoc_bool(&errors_arr, "overrun", (errors & CE_OVERRUN) != 0);
    add_assoc_bool(&errors_arr, "break", (errors & CE_BREAK) != 0);
    add_assoc_bool(&errors_arr, "rx_overrun", (errors & CE_RXOVER) != 0);
    add_assoc_bool(&errors_arr, "tx_full", (errors & CE_TXFULL) != 0);
    add_assoc_zval(return_value, "errors", &errors_arr);

    array_init(&dcb_arr);
    add_assoc_long(&dcb_arr, "baud_rate", (zend_long)dcb.BaudRate);
    add_assoc_long(&dcb_arr, "byte_size", (zend_long)dcb.ByteSize);
    add_assoc_long(&dcb_arr, "parity", (zend_long)dcb.Parity);
    add_assoc_long(&dcb_arr, "stop_bits", (zend_long)dcb.StopBits);
    add_assoc_bool(&dcb_arr, "f_binary", dcb.fBinary != 0);
    add_assoc_bool(&dcb_arr, "f_parity", dcb.fParity != 0);
    add_assoc_bool(&dcb_arr, "f_outx_cts_flow", dcb.fOutxCtsFlow != 0);
    add_assoc_bool(&dcb_arr, "f_outx_dsr_flow", dcb.fOutxDsrFlow != 0);
    add_assoc_long(&dcb_arr, "f_dtr_control", (zend_long)dcb.fDtrControl);
    add_assoc_long(&dcb_arr, "f_rts_control", (zend_long)dcb.fRtsControl);
    add_assoc_bool(&dcb_arr, "f_in_x", dcb.fInX != 0);
    add_assoc_bool(&dcb_arr, "f_out_x", dcb.fOutX != 0);
    add_assoc_bool(&dcb_arr, "f_error_char", dcb.fErrorChar != 0);
    add_assoc_bool(&dcb_arr, "f_null", dcb.fNull != 0);
    add_assoc_bool(&dcb_arr, "f_dsr_sensitivity", dcb.fDsrSensitivity != 0);
    add_assoc_bool(&dcb_arr, "f_abort_on_error", dcb.fAbortOnError != 0);
    add_assoc_bool(&dcb_arr, "f_tx_continue_on_xoff", dcb.fTXContinueOnXoff != 0);
    add_assoc_zval(return_value, "dcb", &dcb_arr);
}
/* }}} */

/* {{{ proto array|false comport_probe(string port)
   Actively check whether a port is currently available. NOTE: this briefly opens
   the port, which may toggle DTR/RTS and reset attached boards. */
static PHP_FUNCTION(comport_probe)
{
    char *port_name = NULL;
    size_t port_name_len;
    char port_full_name[MAX_PATH];
    HANDLE handle;
    DCB dcb;
    DWORD err = 0;
    const char *reason = NULL;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_STRING(port_name, port_name_len)
    ZEND_PARSE_PARAMETERS_END();

    if (comport_build_device_path(port_name, port_name_len, port_full_name, sizeof(port_full_name)) == FAILURE) {
        RETURN_FALSE;
    }

    array_init(return_value);
    add_assoc_string(return_value, "port", port_name);

    handle = CreateFileA(
        port_full_name,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (handle == INVALID_HANDLE_VALUE) {
        err = GetLastError();
        reason = comport_error_reason(err);
        add_assoc_bool(return_value, "exists", strcmp(reason, "not_found") != 0);
        add_assoc_bool(return_value, "busy", strcmp(reason, "busy") == 0);
        add_assoc_bool(return_value, "available", 0);
        add_assoc_long(return_value, "error_code", (zend_long)err);
        add_assoc_string(return_value, "reason", reason);
        return;
    }

    if (!GetCommState(handle, &dcb)) {
        err = GetLastError();
        CloseHandle(handle);
        add_assoc_bool(return_value, "exists", 1);
        add_assoc_bool(return_value, "busy", 0);
        add_assoc_bool(return_value, "available", 0);
        add_assoc_long(return_value, "error_code", (zend_long)err);
        add_assoc_string(return_value, "reason", "device_error");
        return;
    }

    CloseHandle(handle);

    add_assoc_bool(return_value, "exists", 1);
    add_assoc_bool(return_value, "busy", 0);
    add_assoc_bool(return_value, "available", 1);
    add_assoc_long(return_value, "error_code", 0);
    add_assoc_null(return_value, "reason");
}
/* }}} */

/* {{{ proto array|false comport_list()
   List present serial ports with human-readable names (SetupAPI, does not open ports) */
static PHP_FUNCTION(comport_list)
{
    HDEVINFO hdev;
    SP_DEVINFO_DATA dev_info;
    DWORD index;

    ZEND_PARSE_PARAMETERS_NONE();

    hdev = SetupDiGetClassDevsA(&GUID_DEVCLASS_PORTS, NULL, NULL, DIGCF_PRESENT);
    if (hdev == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        comport_record_error("comport_list", err);
        php_error_docref(NULL, E_WARNING, "Failed to enumerate ports. Error: %lu", err);
        RETURN_FALSE;
    }

    array_init(return_value);

    dev_info.cbSize = sizeof(dev_info);
    for (index = 0; SetupDiEnumDeviceInfo(hdev, index, &dev_info); index++) {
        HKEY hkey;
        char port_name[256];
        DWORD port_size = (DWORD)sizeof(port_name);
        DWORD port_type = 0;
        LONG reg_result;
        char friendly[512];
        DWORD friendly_size = (DWORD)sizeof(friendly);
        DWORD friendly_type = 0;
        char hwid[512];
        DWORD hwid_size = (DWORD)sizeof(hwid);
        DWORD hwid_type = 0;
        int have_friendly = 0;
        int have_hwid = 0;
        zval entry;

        hkey = SetupDiOpenDevRegKey(hdev, &dev_info, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
        if (hkey == INVALID_HANDLE_VALUE) {
            continue;
        }

        ZeroMemory(port_name, sizeof(port_name));
        reg_result = RegQueryValueExA(hkey, "PortName", NULL, &port_type, (LPBYTE)port_name, &port_size);
        RegCloseKey(hkey);
        if (reg_result != ERROR_SUCCESS || (port_type != REG_SZ && port_type != REG_EXPAND_SZ) || port_size == 0) {
            continue;
        }
        port_name[sizeof(port_name) - 1] = '\0';
        if (_strnicmp(port_name, "COM", 3) != 0 || port_name[3] == '\0') {
            continue;
        }

        ZeroMemory(friendly, sizeof(friendly));
        if (SetupDiGetDeviceRegistryPropertyA(
                hdev, &dev_info, SPDRP_FRIENDLYNAME, &friendly_type,
                (PBYTE)friendly, (DWORD)sizeof(friendly), &friendly_size) &&
            friendly_type == REG_SZ && friendly_size > 0) {
            friendly[sizeof(friendly) - 1] = '\0';
            have_friendly = 1;
        }

        ZeroMemory(hwid, sizeof(hwid));
        if (SetupDiGetDeviceRegistryPropertyA(
                hdev, &dev_info, SPDRP_HARDWAREID, &hwid_type,
                (PBYTE)hwid, (DWORD)sizeof(hwid), &hwid_size) &&
            hwid_type == REG_MULTI_SZ && hwid_size > 0) {
            hwid[sizeof(hwid) - 1] = '\0';
            have_hwid = 1;
        }

        array_init(&entry);
        add_assoc_string(&entry, "port", port_name);
        add_assoc_string(&entry, "name", have_friendly ? friendly : port_name);
        add_assoc_string(&entry, "hardware_id", have_hwid ? hwid : "");
        add_next_index_zval(return_value, &entry);
    }

    SetupDiDestroyDeviceInfoList(hdev);
}
/* }}} */

/* {{{ proto array|null comport_last_error()
   Return details of the last failed operation in this request */
static PHP_FUNCTION(comport_last_error)
{
    ZEND_PARSE_PARAMETERS_NONE();

    if (!COMPORT_G(last_error_set)) {
        RETURN_NULL();
    }

    array_init(return_value);
    add_assoc_string(return_value, "operation", COMPORT_G(last_error_operation) != NULL ? COMPORT_G(last_error_operation) : "");
    add_assoc_long(return_value, "code", (zend_long)COMPORT_G(last_error_code));
    add_assoc_string(return_value, "reason", COMPORT_G(last_error_reason) != NULL ? COMPORT_G(last_error_reason) : "error");
    add_assoc_string(return_value, "message", COMPORT_G(last_error_message));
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
            comport_record_error("comport_write", err);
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

    comport = comport_fetch(port_res, "comport_write");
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

    comport = comport_fetch(port_res, "comport_read");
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
        comport_record_error("comport_read", err);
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
    PHP_FE(comport_set_flow_control, arginfo_comport_set_flow_control)
    PHP_FE(comport_set_lines, arginfo_comport_set_lines)
    PHP_FE(comport_purge, arginfo_comport_purge)
    PHP_FE(comport_flush, arginfo_comport_flush)
    PHP_FE(comport_status, arginfo_comport_status)
    PHP_FE(comport_probe, arginfo_comport_probe)
    PHP_FE(comport_list, arginfo_comport_list)
    PHP_FE(comport_last_error, arginfo_comport_last_error)
    PHP_FE(comport_write, arginfo_comport_write)
    PHP_FE(comport_writeb, arginfo_comport_writeb)
    PHP_FE(comport_read, arginfo_comport_read)
    PHP_FE(comport_readb, arginfo_comport_readb)
    PHP_FE_END
};
/* }}} */

/* {{{ PHP_GINIT_FUNCTION */
PHP_GINIT_FUNCTION(comport)
{
    php_comport_globals_reset(comport_globals);
}
/* }}} */

/* {{{ PHP_MINIT_FUNCTION */
PHP_MINIT_FUNCTION(comport)
{
    le_comport = zend_register_list_destructors_ex(php_comport_destructor, NULL, "comport", module_number);

    REGISTER_LONG_CONSTANT("COMPORT_FLOW_NONE", COMPORT_FLOW_NONE, CONST_CS | CONST_PERSISTENT);
    REGISTER_LONG_CONSTANT("COMPORT_FLOW_RTS_CTS", COMPORT_FLOW_RTS_CTS, CONST_CS | CONST_PERSISTENT);
    REGISTER_LONG_CONSTANT("COMPORT_FLOW_DSR_DTR", COMPORT_FLOW_DSR_DTR, CONST_CS | CONST_PERSISTENT);
    REGISTER_LONG_CONSTANT("COMPORT_FLOW_XON_XOFF", COMPORT_FLOW_XON_XOFF, CONST_CS | CONST_PERSISTENT);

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
    COMPORT_G(last_error_set) = 0;
    COMPORT_G(last_error_code) = 0;
    COMPORT_G(last_error_operation) = NULL;
    COMPORT_G(last_error_reason) = NULL;
    COMPORT_G(last_error_message)[0] = '\0';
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
    PHP_MODULE_GLOBALS(comport),
    PHP_GINIT(comport),
    NULL,
    NULL,
    STANDARD_MODULE_PROPERTIES_EX
};
/* }}} */

#ifdef COMPILE_DL_COMPORT
#ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(comport)
#endif
