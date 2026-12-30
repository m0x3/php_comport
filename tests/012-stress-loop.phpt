--TEST--
comport: repeated open/write/read/close cycles do not leak memory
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

function run_cycle($nameA, $nameB) {
    $a = comport_open($nameA);
    $b = comport_open($nameB);
    if (!is_resource($a) || !is_resource($b)) {
        if (is_resource($a)) comport_close($a);
        if (is_resource($b)) comport_close($b);
        return false;
    }
    $ok = comport_set_parameters($a, 115200, 8, 0, 0) === true
        && comport_set_parameters($b, 115200, 8, 0, 0) === true
        && comport_set_timeout($b, 20, 200, 0, 500, 0) === true
        && comport_write($a, 'PING') === 4
        && comport_read($b, 16) === 'PING';
    $closed = comport_close($a) === true && comport_close($b) === true;
    return $ok && $closed;
}

$warmup = 0;
for ($i = 0; $i < 5; $i++) {
    if (run_cycle($nameA, $nameB)) {
        $warmup++;
    }
}
check('warmup cycles', $warmup === 5);

gc_collect_cycles();
$before = memory_get_usage();
$ok = 0;
for ($i = 0; $i < 200; $i++) {
    if (run_cycle($nameA, $nameB)) {
        $ok++;
    }
}
gc_collect_cycles();
$after = memory_get_usage();

check('200 open/write/read/close cycles', $ok === 200);
echo 'memory growth: ', $after - $before, "\n";
check('memory growth below 8 KB', ($after - $before) < 8192);
echo "RESULT: DONE\n";
?>
--EXPECTF--
warmup cycles: ok
200 open/write/read/close cycles: ok
memory growth: %d
memory growth below 8 KB: ok
RESULT: DONE
