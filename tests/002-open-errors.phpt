--TEST--
comport_open(): invalid port names fail with a warning and return false
--SKIPIF--
<?php if (!extension_loaded('comport')) die('skip comport extension not loaded'); ?>
--FILE--
<?php
function open_capture($name) {
    $msg = null;
    set_error_handler(function ($errno, $errstr) use (&$msg) { $msg = $errstr; return true; });
    $ret = comport_open($name);
    restore_error_handler();
    echo 'warning: ', ($msg === null ? 'none' : $msg), "\n";
    var_dump($ret);
}

open_capture('');
open_capture(str_repeat('A', 300));
open_capture('COM255');
open_capture('\\\\.\\COM255');
?>
--EXPECTF--
warning: comport_open(): Port name must not be empty
bool(false)
warning: comport_open(): Port name is too long
bool(false)
warning: comport_open(): Failed to open port \\.\COM255. Error: %d
bool(false)
warning: comport_open(): Failed to open port \\.\COM255. Error: %d
bool(false)
