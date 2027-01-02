--TEST--
comport_list(), comport_probe() and comport_last_error() work without an open port
--SKIPIF--
<?php if (!extension_loaded('comport')) die('skip comport extension not loaded'); ?>
--FILE--
<?php
$last = comport_last_error();
var_dump($last);

$list = comport_list();
var_dump(is_array($list));
$valid = true;
foreach ($list as $entry) {
    if (!is_array($entry) ||
        !isset($entry['port'], $entry['name'], $entry['hardware_id']) ||
        !is_string($entry['port']) || strncmp($entry['port'], 'COM', 3) !== 0 ||
        !is_string($entry['name']) || $entry['name'] === '' ||
        !is_string($entry['hardware_id'])) {
        $valid = false;
    }
}
var_dump($valid);

$probe = comport_probe('COM255');
var_dump($probe);

$msg = null;
set_error_handler(function ($errno, $errstr) use (&$msg) { $msg = $errstr; return true; });
$ret = comport_open('COM255');
restore_error_handler();
var_dump($ret, $msg !== null && strpos($msg, 'Failed to open port') !== false);
$err = comport_last_error();
var_dump($err['operation'], $err['reason'], is_int($err['code']) && $err['code'] > 0, is_string($err['message']) && $err['message'] !== '');

// A valid PHP resource of another type is reported in last error too
$fp = fopen(__FILE__, 'r');
$msg = null;
set_error_handler(function ($errno, $errstr) use (&$msg) { $msg = $errstr; return true; });
try {
    $ret = comport_read($fp);
} catch (Throwable $e) {
    // PHP 8 throws TypeError after the error has been recorded
}
restore_error_handler();
fclose($fp);
$err = comport_last_error();
var_dump($err['operation'], $err['code'], $err['reason']);
?>
--EXPECT--
NULL
bool(true)
bool(true)
array(6) {
  ["port"]=>
  string(6) "COM255"
  ["exists"]=>
  bool(false)
  ["busy"]=>
  bool(false)
  ["available"]=>
  bool(false)
  ["error_code"]=>
  int(2)
  ["reason"]=>
  string(9) "not_found"
}
bool(false)
bool(true)
string(12) "comport_open"
string(9) "not_found"
bool(true)
bool(true)
string(12) "comport_read"
int(0)
string(16) "invalid_resource"
