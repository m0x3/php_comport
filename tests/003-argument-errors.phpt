--TEST--
comport: wrong argument types and counts produce standard PHP warnings
--SKIPIF--
<?php
if (!extension_loaded('comport')) die('skip comport extension not loaded');
if (PHP_MAJOR_VERSION >= 8) die('skip PHP 7 only: PHP 8 throws TypeError/ArgumentCountError (see 004)');
?>
--FILE--
<?php
function call_capture($fn) {
    $msg = null;
    set_error_handler(function ($errno, $errstr) use (&$msg) { $msg = $errstr; return true; });
    $ret = $fn();
    restore_error_handler();
    echo 'warning: ', ($msg === null ? 'none' : $msg), "\n";
    echo 'return: ', strtolower(gettype($ret)), "\n";
}

call_capture(function () { return comport_open(); });
call_capture(function () { return comport_open(array('COM1')); });
call_capture(function () { return comport_open('COM1', 'extra'); });
call_capture(function () { return comport_close('not a resource'); });
call_capture(function () { return comport_read('not a resource'); });
call_capture(function () { return comport_write('not a resource', 'x'); });
call_capture(function () { return comport_set_parameters('not a resource'); });
call_capture(function () { return comport_set_timeout('not a resource'); });
?>
--EXPECT--
warning: comport_open() expects at least 1 parameter, 0 given
return: null
warning: comport_open() expects parameter 1 to be string, array given
return: null
warning: comport_open() expects parameter 2 to be array, string given
return: null
warning: comport_close() expects parameter 1 to be resource, string given
return: null
warning: comport_read() expects parameter 1 to be resource, string given
return: null
warning: comport_write() expects parameter 1 to be resource, string given
return: null
warning: comport_set_parameters() expects parameter 1 to be resource, string given
return: null
warning: comport_set_timeout() expects parameter 1 to be resource, string given
return: null
