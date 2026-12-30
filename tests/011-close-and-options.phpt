--TEST--
comport: open/close semantics, busy port, aliases, reopening, prefix and automatic close
--SKIPIF--
<?php
if (!extension_loaded('comport')) die('skip comport extension not loaded');
if (!getenv('COMPORT_TEST_PORT_A') || !getenv('COMPORT_TEST_PORT_B')) die('skip COMPORT_TEST_PORT_A and COMPORT_TEST_PORT_B are not set');
?>
--FILE--
<?php
function check($name, $cond) {
    echo $name, ': ', ($cond ? 'ok' : 'FAIL'), "\n";
}

function capture(callable $fn) {
    $msg = null;
    set_error_handler(function ($errno, $errstr) use (&$msg) { $msg = $errstr; return true; });
    $ret = $fn();
    restore_error_handler();
    return array($ret, $msg);
}

// Using a closed resource: PHP 7 returns false with E_WARNING, PHP 8+ throws TypeError
function expect_closed_error($label, callable $fn, $function) {
    $expected = $function . '(): supplied resource is not a valid comport resource';
    if (PHP_MAJOR_VERSION >= 8) {
        try {
            $fn();
            check($label, false);
        } catch (TypeError $e) {
            check($label, $e->getMessage() === $expected);
        } catch (Throwable $e) {
            check($label, false);
        }
        return;
    }
    list($ret, $err) = capture($fn);
    check($label, $ret === false && $err === $expected);
}

$nameA = getenv('COMPORT_TEST_PORT_A');
$nameB = getenv('COMPORT_TEST_PORT_B');

$pa = comport_open($nameA);
$pb = comport_open($nameB);
check('open A and B', is_resource($pa) && is_resource($pb));
if (!is_resource($pa) || !is_resource($pb)) {
    echo "RESULT: FAIL\n";
    exit(1);
}

// The port is opened without sharing, so a second open of the same port must fail
list($ret, $err) = capture(function () use ($nameA) { return comport_open($nameA); });
check('second open of a busy port fails', $ret === false);
check('busy port warning', $err !== null && strpos($err, 'comport_open(): Failed to open port') === 0);

check('set_timeout with 0 for read interval', comport_set_timeout($pa, 0, 200, 0, 200, 0) === true);
$t = microtime(true);
$r = comport_read($pa, 8);
check('read with 200 ms timeout returns empty string', $r === '' && (microtime(true) - $t) < 1.5);

check('close A returns true', comport_close($pa) === true);

expect_closed_error('second close', function () use ($pa) { return comport_close($pa); }, 'comport_close');
expect_closed_error('write after close', function () use ($pa) { return comport_write($pa, 'x'); }, 'comport_write');
expect_closed_error('read after close', function () use ($pa) { return comport_read($pa, 8); }, 'comport_read');
expect_closed_error('set_parameters after close', function () use ($pa) { return comport_set_parameters($pa, 9600); }, 'comport_set_parameters');
expect_closed_error('set_timeout after close', function () use ($pa) { return comport_set_timeout($pa); }, 'comport_set_timeout');

// The handle must really be released: reopening A while the closed zval still exists works
$pa2 = comport_open($nameA);
check('reopen A after close', is_resource($pa2));
if (is_resource($pa2)) {
    check('reopened A can be configured', comport_set_parameters($pa2, 115200, 8, 0, 0) === true && comport_set_timeout($pa2, 20, 100, 0, 500, 0) === true);
    check('reopened A writes to B', comport_write($pa2, 'ping') === 4 && comport_read($pb, 8) === 'ping');
    check('close reopened A', comport_close($pa2) === true);
}

// Copies (aliases) of the resource: closing through one alias invalidates the other one too
$alias = $pa3 = comport_open($nameA);
check('open A with alias', is_resource($pa3));
check('close via one alias', comport_close($pa3) === true);
expect_closed_error('other alias is invalid after close', function () use ($alias) { return comport_close($alias); }, 'comport_close');
unset($alias, $pa3);

// Resource destruction closes the handle automatically
$tmp = comport_open($nameA);
check('open A for auto-close', is_resource($tmp));
unset($tmp);
$tmp2 = comport_open($nameA);
check('port A released after unset and can be reopened', is_resource($tmp2));
if (is_resource($tmp2)) {
    comport_close($tmp2);
}

check('close B', comport_close($pb) === true);

// A port name with the device prefix is accepted as is
$prefixed = comport_open('\\\\.\\' . $nameA);
check('open with \\\\.\\ prefix', is_resource($prefixed));
if (is_resource($prefixed)) {
    comport_close($prefixed);
}

echo "RESULT: DONE\n";
?>
--EXPECT--
open A and B: ok
second open of a busy port fails: ok
busy port warning: ok
set_timeout with 0 for read interval: ok
read with 200 ms timeout returns empty string: ok
close A returns true: ok
second close: ok
write after close: ok
read after close: ok
set_parameters after close: ok
set_timeout after close: ok
reopen A after close: ok
reopened A can be configured: ok
reopened A writes to B: ok
close reopened A: ok
open A with alias: ok
close via one alias: ok
other alias is invalid after close: ok
open A for auto-close: ok
port A released after unset and can be reopened: ok
close B: ok
open with \\.\ prefix: ok
RESULT: DONE
