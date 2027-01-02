--TEST--
comport: wrong argument types and counts throw TypeError/ArgumentCountError on PHP 8+
--SKIPIF--
<?php
if (!extension_loaded('comport')) die('skip comport extension not loaded');
if (PHP_MAJOR_VERSION < 8) die('skip PHP 8+ only (see 003 for PHP 7)');
?>
--FILE--
<?php
function call_capture($fn) {
    try {
        $ret = $fn();
        echo 'return: ', strtolower(gettype($ret)), "\n";
    } catch (Throwable $e) {
        echo get_class($e), ': ', $e->getMessage(), "\n";
    }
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
ArgumentCountError: comport_open() expects at least 1 argument, 0 given
TypeError: comport_open(): Argument #1 ($port) must be of type string, array given
TypeError: comport_open(): Argument #2 ($options) must be of type array, string given
TypeError: comport_close(): Argument #1 ($port) must be of type resource, string given
TypeError: comport_read(): Argument #1 ($port) must be of type resource, string given
TypeError: comport_write(): Argument #1 ($port) must be of type resource, string given
TypeError: comport_set_parameters(): Argument #1 ($port) must be of type resource, string given
TypeError: comport_set_timeout(): Argument #1 ($port) must be of type resource, string given
