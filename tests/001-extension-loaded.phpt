--TEST--
comport: extension is loaded and exposes its API
--SKIPIF--
<?php if (!extension_loaded('comport')) die('skip comport extension not loaded'); ?>
--FILE--
<?php
var_dump(extension_loaded('comport'));

$functions = array(
    'comport_open',
    'comport_close',
    'comport_set_parameters',
    'comport_set_timeout',
    'comport_write',
    'comport_writeb',
    'comport_read',
    'comport_readb',
);
sort($functions);
foreach ($functions as $name) {
    echo $name, ': ', (function_exists($name) ? 'yes' : 'no'), "\n";
}

$ext = new ReflectionExtension('comport');
echo 'version: ', $ext->getVersion(), "\n";

$registered = array_keys($ext->getFunctions());
sort($registered);
echo 'registered: ', implode(', ', $registered), "\n";

$rf = new ReflectionFunction('comport_open');
echo 'open parameters: ', implode(', ', array_map(function ($p) { return $p->getName(); }, $rf->getParameters())), "\n";
echo 'open required: ', $rf->getNumberOfRequiredParameters(), "\n";

$rf = new ReflectionFunction('comport_set_parameters');
echo 'parameters: ', implode(', ', array_map(function ($p) { return $p->getName(); }, $rf->getParameters())), "\n";
echo 'required: ', $rf->getNumberOfRequiredParameters(), "\n";

$rf = new ReflectionFunction('comport_set_timeout');
echo 'timeout parameters: ', implode(', ', array_map(function ($p) { return $p->getName(); }, $rf->getParameters())), "\n";
echo 'required: ', $rf->getNumberOfRequiredParameters(), "\n";

$rf = new ReflectionFunction('comport_read');
echo 'read parameters: ', implode(', ', array_map(function ($p) { return $p->getName(); }, $rf->getParameters())), "\n";

echo 'flow constants: ', COMPORT_FLOW_NONE, ', ', COMPORT_FLOW_RTS_CTS, ', ', COMPORT_FLOW_DSR_DTR, ', ', COMPORT_FLOW_XON_XOFF, "\n";
?>
--EXPECT--
bool(true)
comport_close: yes
comport_open: yes
comport_read: yes
comport_readb: yes
comport_set_parameters: yes
comport_set_timeout: yes
comport_write: yes
comport_writeb: yes
version: 0.4.0
registered: comport_close, comport_flush, comport_last_error, comport_list, comport_open, comport_probe, comport_purge, comport_read, comport_readb, comport_set_flow_control, comport_set_lines, comport_set_parameters, comport_set_timeout, comport_status, comport_write, comport_writeb
open parameters: port, options
open required: 1
parameters: port, baud_rate, byte_size, parity, stop_bits
required: 1
timeout parameters: port, read_interval_timeout, read_total_timeout_constant, read_total_timeout_multiplier, write_total_timeout_constant, write_total_timeout_multiplier
required: 1
read parameters: port, max_bytes
flow constants: 0, 1, 2, 3
