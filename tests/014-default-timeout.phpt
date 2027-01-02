--TEST--
comport: default read interval timeout is 20 ms; null keeps MAXDWORD; explicit 0 disables interval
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

$nameA = getenv('COMPORT_TEST_PORT_A');
$nameB = getenv('COMPORT_TEST_PORT_B');
$pa = comport_open($nameA);
$pb = comport_open($nameB);
check('open with defaults', is_resource($pa) && is_resource($pb));
if (!is_resource($pa) || !is_resource($pb)) {
    echo "RESULT: FAIL\n";
    exit(1);
}

function wait_queued($port, $need) {
    $deadline = microtime(true) + 1.0;
    while (microtime(true) < $deadline) {
        $st = comport_status($port);
        if ($st['queue']['in'] >= $need) {
            return true;
        }
        usleep(2000);
    }
    return false;
}

function send_and_read($pa, $pb, $payload) {
    comport_purge($pb, true, false);
    $written = comport_write($pa, $payload);
    if ($written !== strlen($payload) || !wait_queued($pb, strlen($payload))) {
        return array(false, 0.0);
    }
    $t = microtime(true);
    $r = comport_read($pb, 1024);
    $ms = (microtime(true) - $t) * 1000.0;
    return array($r, $ms);
}

$payload = str_repeat('A', 20);
list($r, $ms) = send_and_read($pa, $pb, $payload);
check('default reads all 20 bytes at once', $r === $payload);
check('default returns after ~20 ms silence, not 500 ms', $ms < 400.0);

check('set explicit MAXDWORD interval (null)', comport_set_timeout($pb, null, 500, 0, 500, 0) === true);
$payload = str_repeat('B', 20);
list($r, $ms) = send_and_read($pa, $pb, $payload);
check('null interval reads all 20 bytes', $r === $payload);
check('null interval waits for 500 ms total timeout', $ms >= 300.0 && $ms < 1500.0);

check('set_timeout without args restores 20 ms default', comport_set_timeout($pb) === true);
$payload = str_repeat('C', 20);
list($r, $ms) = send_and_read($pa, $pb, $payload);
check('no-arg timeout reads all 20 bytes', $r === $payload);
check('no-arg timeout returns after ~20 ms silence', $ms < 400.0);

check('set explicit zero interval', comport_set_timeout($pb, 0, 200, 0, 500, 0) === true);
comport_purge($pb, true, false);
$t = microtime(true);
$r = comport_read($pb, 8);
$ms = (microtime(true) - $t) * 1000.0;
check('zero interval with no data returns empty string', $r === '');
check('zero interval respects 200 ms total timeout', $ms >= 150.0 && $ms < 1000.0);

comport_close($pa);
comport_close($pb);
echo "RESULT: DONE\n";
?>
--EXPECT--
open with defaults: ok
default reads all 20 bytes at once: ok
default returns after ~20 ms silence, not 500 ms: ok
set explicit MAXDWORD interval (null): ok
null interval reads all 20 bytes: ok
null interval waits for 500 ms total timeout: ok
set_timeout without args restores 20 ms default: ok
no-arg timeout reads all 20 bytes: ok
no-arg timeout returns after ~20 ms silence: ok
set explicit zero interval: ok
zero interval with no data returns empty string: ok
zero interval respects 200 ms total timeout: ok
RESULT: DONE
