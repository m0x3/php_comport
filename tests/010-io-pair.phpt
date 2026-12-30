--TEST--
comport: write/read loopback through a virtual COM port pair (COMPORT_TEST_PORT_A <-> COMPORT_TEST_PORT_B)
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

$nameA = getenv('COMPORT_TEST_PORT_A');
$nameB = getenv('COMPORT_TEST_PORT_B');

$pa = comport_open($nameA);
$pb = comport_open($nameB);
check('open A', is_resource($pa));
check('open B', is_resource($pb));
if (!is_resource($pa) || !is_resource($pb)) {
    echo "RESULT: FAIL\n";
    exit(1);
}

check('set_parameters default (9600 8N1)', comport_set_parameters($pa) === true && comport_set_parameters($pb) === true);
check('set_parameters 115200 8N1', comport_set_parameters($pa, 115200, 8, 0, 0) === true && comport_set_parameters($pb, 115200, 8, 0, 0) === true);
check('set_timeout default', comport_set_timeout($pa) === true && comport_set_timeout($pb) === true);
check('set_timeout 20/100', comport_set_timeout($pa, 20, 100, 0, 500, 0) === true && comport_set_timeout($pb, 20, 100, 0, 500, 0) === true);

$msg = "Hello, COM!\r\n";
check('write A->B returns byte count', comport_write($pa, $msg) === strlen($msg));
check('read B receives exact text', comport_read($pb, 64) === $msg);

$bin = "\x00\x01\x02\x7F\x80\xFE\xFF";
check('writeb B->A returns byte count', comport_writeb($pb, $bin) === strlen($bin));
check('readb A receives exact binary', comport_readb($pa, 64) === $bin);

check('empty write returns 0', comport_write($pa, '') === 0);

$t = microtime(true);
$r = comport_read($pa, 16);
$elapsed = microtime(true) - $t;
check('read with no data returns empty string', $r === '');
check('empty read respects timeout', $elapsed < 2.0);

$big = '';
for ($i = 0; $i < 5000; $i++) {
    $big .= chr($i % 256);
}
check('write 5000 bytes returns 5000', comport_write($pa, $big) === 5000);
$got = '';
$deadline = microtime(true) + 3.0;
while (strlen($got) < 5000 && microtime(true) < $deadline) {
    $chunk = comport_read($pb, 4096);
    if ($chunk === false) break;
    $got .= $chunk;
}
check('read 5000 bytes in chunks', $got === $big);

// Validation: E_WARNING + false, port state untouched
list($ret, $err) = capture(function () use ($pa) { return comport_set_parameters($pa, 0); });
check('baud rate 0 rejected', $ret === false && $err === 'comport_set_parameters(): Invalid baud rate 0. Expected 1..4294967295');

list($ret, $err) = capture(function () use ($pa) { return comport_set_parameters($pa, -9600); });
check('negative baud rate rejected', $ret === false && $err === 'comport_set_parameters(): Invalid baud rate -9600. Expected 1..4294967295');

list($ret, $err) = capture(function () use ($pa) { return comport_set_parameters($pa, 9600, 4); });
check('byte size 4 rejected', $ret === false && $err === 'comport_set_parameters(): Invalid byte size 4. Expected 5..8');

list($ret, $err) = capture(function () use ($pa) { return comport_set_parameters($pa, 9600, 9); });
check('byte size 9 rejected', $ret === false && $err === 'comport_set_parameters(): Invalid byte size 9. Expected 5..8');

list($ret, $err) = capture(function () use ($pa) { return comport_set_parameters($pa, 9600, 8, 5); });
check('parity 5 rejected', $ret === false && $err === 'comport_set_parameters(): Invalid parity 5. Expected NOPARITY (0), ODDPARITY (1), EVENPARITY (2), MARKPARITY (3) or SPACEPARITY (4)');

list($ret, $err) = capture(function () use ($pa) { return comport_set_parameters($pa, 9600, 8, 0, 3); });
check('stop bits 3 rejected', $ret === false && $err === 'comport_set_parameters(): Invalid stop bits 3. Expected ONESTOPBIT (0), ONE5STOPBITS (1) or TWOSTOPBITS (2)');

list($ret, $err) = capture(function () use ($pa) { return comport_set_timeout($pa, -1); });
check('negative timeout rejected', $ret === false && $err === 'comport_set_timeout(): Invalid read_interval_timeout value: expected 0..4294967295');

list($ret, $err) = capture(function () use ($pa) { return comport_set_timeout($pa, 0, 500, 0, 500, -5); });
check('negative write multiplier rejected', $ret === false && $err === 'comport_set_timeout(): Invalid write_total_timeout_multiplier value: expected 0..4294967295');

list($ret, $err) = capture(function () use ($pa) { return comport_read($pa, 0); });
check('max_bytes 0 rejected', $ret === false && $err === 'comport_read(): max_bytes must be between 1 and 65536');

list($ret, $err) = capture(function () use ($pa) { return comport_read($pa, 65537); });
check('max_bytes 65537 rejected', $ret === false && $err === 'comport_read(): max_bytes must be between 1 and 65536');

// The port still works after rejected calls
check('port A still usable after rejected calls', comport_write($pa, 'ok') === 2 && comport_read($pb, 8) === 'ok');

comport_close($pa);
comport_close($pb);
echo "RESULT: DONE\n";
?>
--EXPECT--
open A: ok
open B: ok
set_parameters default (9600 8N1): ok
set_parameters 115200 8N1: ok
set_timeout default: ok
set_timeout 20/100: ok
write A->B returns byte count: ok
read B receives exact text: ok
writeb B->A returns byte count: ok
readb A receives exact binary: ok
empty write returns 0: ok
read with no data returns empty string: ok
empty read respects timeout: ok
write 5000 bytes returns 5000: ok
read 5000 bytes in chunks: ok
baud rate 0 rejected: ok
negative baud rate rejected: ok
byte size 4 rejected: ok
byte size 9 rejected: ok
parity 5 rejected: ok
stop bits 3 rejected: ok
negative timeout rejected: ok
negative write multiplier rejected: ok
max_bytes 0 rejected: ok
max_bytes 65537 rejected: ok
port A still usable after rejected calls: ok
RESULT: DONE
