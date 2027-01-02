--TEST--
comport: probe, list, last_error, status, purge, flush and open options on a COM pair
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

$list = comport_list();
$ports = array();
foreach ($list as $entry) {
    $ports[$entry['port']] = $entry;
}
check('list contains A', isset($ports[$nameA]));
check('list contains B', isset($ports[$nameB]));
check('list entry has human name', isset($ports[$nameA]) && $ports[$nameA]['name'] !== '');
check('list entry has hardware id key', isset($ports[$nameA]) && array_key_exists('hardware_id', $ports[$nameA]));

$probeB = comport_probe($nameB);
check('probe free B available', $probeB['exists'] === true && $probeB['busy'] === false && $probeB['available'] === true && $probeB['error_code'] === 0 && $probeB['reason'] === null);

// Invalid/inherited options must be rejected before the port is opened
list($ret, $err) = capture(function () use ($nameB) { return comport_open($nameB, array('bogus' => 1)); });
check('unknown option rejected', $ret === false && strpos($err, "Unknown option 'bogus'") !== false);
list($ret, $err) = capture(function () use ($nameB) { return comport_open($nameB, array('flow_control' => 99)); });
check('invalid flow option rejected', $ret === false && strpos($err, 'Invalid flow_control mode') !== false);
list($ret, $err) = capture(function () use ($nameB) { return comport_open($nameB, array('read_interval_timeout' => -1)); });
check('invalid timeout option rejected', $ret === false && strpos($err, 'Invalid read_interval_timeout value') !== false);

$pa = comport_open($nameA, array('flow_control' => COMPORT_FLOW_NONE, 'purge' => true, 'read_interval_timeout' => null));
$pb = comport_open($nameB);
check('open A and B', is_resource($pa) && is_resource($pb));
if (!is_resource($pa) || !is_resource($pb)) {
    echo "RESULT: FAIL\n";
    exit(1);
}

$probeA = comport_probe($nameA);
check('probe busy A reports busy', $probeA['exists'] === true && $probeA['busy'] === true && $probeA['available'] === false && $probeA['reason'] === 'busy' && $probeA['error_code'] === 5);

list($ret, $err) = capture(function () use ($nameA) { return comport_open($nameA); });
check('second open of A fails', $ret === false);
$last = comport_last_error();
check('last_error records busy open', $last['operation'] === 'comport_open' && $last['reason'] === 'busy' && $last['code'] === 5 && $last['message'] !== '');

$status = comport_status($pa);
check('status has modem/queue/errors/dcb', is_array($status) && isset($status['modem']['cts'], $status['queue']['in'], $status['errors']['mask'], $status['dcb']['f_dtr_control']));
check('open clears inherited flow control', $status['dcb']['f_outx_cts_flow'] === false && $status['dcb']['f_in_x'] === false && $status['dcb']['f_out_x'] === false && $status['dcb']['f_abort_on_error'] === false);

check('set flow RTS/CTS', comport_set_flow_control($pa, COMPORT_FLOW_RTS_CTS) === true);
$status = comport_status($pa);
check('status shows RTS/CTS mode', $status['dcb']['f_outx_cts_flow'] === true && $status['dcb']['f_rts_control'] === 2);
check('set flow XON/XOFF', comport_set_flow_control($pa, COMPORT_FLOW_XON_XOFF) === true);
$status = comport_status($pa);
check('status shows XON/XOFF mode', $status['dcb']['f_outx_cts_flow'] === false && $status['dcb']['f_in_x'] === true && $status['dcb']['f_out_x'] === true);
check('set flow NONE', comport_set_flow_control($pa, COMPORT_FLOW_NONE) === true);
$status = comport_status($pa);
check('status shows no flow control', $status['dcb']['f_in_x'] === false && $status['dcb']['f_out_x'] === false);

list($ret, $err) = capture(function () use ($pa) { return comport_set_flow_control($pa, 42); });
check('invalid flow mode rejected', $ret === false && strpos($err, 'Invalid flow control mode 42') !== false);

check('set lines DTR off RTS off', comport_set_lines($pa, false, false) === true);
$status = comport_status($pa);
check('status shows DTR/RTS disabled', $status['dcb']['f_dtr_control'] === 0 && $status['dcb']['f_rts_control'] === 0);
check('set lines DTR on RTS on', comport_set_lines($pa, true, true) === true);
$status = comport_status($pa);
check('status shows DTR/RTS enabled', $status['dcb']['f_dtr_control'] === 1 && $status['dcb']['f_rts_control'] === 1);
check('set_lines null is a no-op', comport_set_lines($pa, null, null) === true);
list($ret, $err) = capture(function () use ($pa) { return comport_set_lines($pa, 'x'); });
check('set_lines invalid value rejected', $ret === false && strpos($err, 'dtr must be bool or null') !== false);

check('set timeout explicit zero', comport_set_timeout($pa, 0, 100, 0, 100, 0) === true);
check('set timeout null interval', comport_set_timeout($pa, null, 100, 0, 100, 0) === true);
check('set timeout default', comport_set_timeout($pa) === true);

check('write before purge', comport_write($pa, 'old') === 3);
$deadline = microtime(true) + 1.0;
$queued = 0;
while (microtime(true) < $deadline) {
    $st = comport_status($pb);
    $queued = $st['queue']['in'];
    if ($queued >= 3) {
        break;
    }
    usleep(10000);
}
check('B input queue received data', $queued >= 3);
check('purge input on B', comport_purge($pb, true, false) === true);
check('purged input reads empty', comport_read($pb, 8) === '');
list($ret, $err) = capture(function () use ($pa) { return comport_purge($pa, false, false); });
check('purge nothing rejected', $ret === false && strpos($err, 'At least one of input or output') !== false);

check('write for flush', comport_write($pa, 'tail') === 4);
check('flush output', comport_flush($pa) === true);
check('read after flush', comport_read($pb, 8) === 'tail');

// Explicit DTR/RTS options are applied when the port is opened
comport_close($pb);
$pb = comport_open($nameB, array(
    'dtr' => false,
    'rts' => false,
    'purge' => false,
    'read_interval_timeout' => 20,
    'read_total_timeout_constant' => 300,
    'read_total_timeout_multiplier' => 0,
    'write_total_timeout_constant' => 300,
    'write_total_timeout_multiplier' => 0,
));
check('reopen B with line and timeout options', is_resource($pb));
$statusB = comport_status($pb);
check('open options applied DTR/RTS', $statusB['dcb']['f_dtr_control'] === 0 && $statusB['dcb']['f_rts_control'] === 0);

comport_close($pa);
comport_close($pb);
echo "RESULT: DONE\n";
?>
--EXPECT--
list contains A: ok
list contains B: ok
list entry has human name: ok
list entry has hardware id key: ok
probe free B available: ok
unknown option rejected: ok
invalid flow option rejected: ok
invalid timeout option rejected: ok
open A and B: ok
probe busy A reports busy: ok
second open of A fails: ok
last_error records busy open: ok
status has modem/queue/errors/dcb: ok
open clears inherited flow control: ok
set flow RTS/CTS: ok
status shows RTS/CTS mode: ok
set flow XON/XOFF: ok
status shows XON/XOFF mode: ok
set flow NONE: ok
status shows no flow control: ok
invalid flow mode rejected: ok
set lines DTR off RTS off: ok
status shows DTR/RTS disabled: ok
set lines DTR on RTS on: ok
status shows DTR/RTS enabled: ok
set_lines null is a no-op: ok
set_lines invalid value rejected: ok
set timeout explicit zero: ok
set timeout null interval: ok
set timeout default: ok
write before purge: ok
B input queue received data: ok
purge input on B: ok
purged input reads empty: ok
purge nothing rejected: ok
write for flush: ok
flush output: ok
read after flush: ok
reopen B with line and timeout options: ok
open options applied DTR/RTS: ok
RESULT: DONE
