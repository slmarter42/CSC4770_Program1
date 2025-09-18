#!/bin/bash

SERVER="./server"
CLIENT="./client"

echo "=== Starting server in background ==="
$SERVER &
SERVER_PID=$!
sleep 1  # server start time

echo
echo " =-=-= Test 1. OUT: Store tuple (\"foo\",\"bar\") =-=-= "
echo "\$CLIENT -out '("foo","bar")'"
$CLIENT -out '("foo","bar")'

echo
echo " =-=-= Test 2. RD: Read tuple (\"foo\", ?) (should match foo,bar) =-=-= "
echo "\$CLIENT -rd '("foo",?)'"
$CLIENT -rd '("foo",?)'

echo
echo " =-=-= Test 3. IN: Remove tuple (\"foo\", ?) (should remove foo,bar) =-=-= "
echo "\$CLIENT -in '("foo",?)'"
$CLIENT -in '("foo",?)'

echo
echo " =-=-= Test 4. RD after removal (should block until timeout or no match) =-=-= "
# read of non-existent tuple:
echo "\$CLIENT -rd '("foo", ?)' (timeout after 2 seconds)"
timeout 2 $CLIENT -rd '("foo", ?)' || echo "No tuple found (expected)."

echo
echo " =-=-= Test 5. Store multiple 3-tuples to test returns =-=-= "
echo "\$CLIENT -out '("alpha", "beta", 42)'"
$CLIENT -out '("alpha", "beta", 42)'
echo "\$CLIENT -out '("alpha", "beta", 99)'"
$CLIENT -out '("alpha", "beta", 99)'
echo "\$CLIENT -out '("alpha", "beta", 123)'"
$CLIENT -out '("alpha", "beta", 123)'

echo
echo " =-=-= Test 6. RD with multiple wildcards (random match) =-=-= "
echo "\$CLIENT -rd '(?, "beta", ?)'"
$CLIENT -rd '(?, "beta", ?)'

echo
echo " =-=-= Test 7. IN with exact match (\"alpha\",\"beta\",99) =-=-="
echo "\$CLIENT -in '("alpha", "beta", 99)'"
$CLIENT -in '("alpha", "beta", 99)'

echo
echo " =-=-= Test 8. IN with multiple wildcards (remove one remaining alpha, beta, ?) =-=-= "
echo "\$CLIENT -in '(?, "beta", ?)'"
$CLIENT -in '(?, "beta", ?)'

echo
echo " =-=-= Test 9. Non-matching case (should not find anything) =-=-= "
echo "\$CLIENT -rd '("none", ?)' (timeout after 2 seconds)"
timeout 2 $CLIENT -rd '("none", ?)' || echo "No tuple found (expected)."

echo
echo " =-=-= Stopping server =-=-= "
kill $SERVER_PID
wait $SERVER_PID 2>/dev/null # wait for server to terminate

echo
echo "  ᕕ(⌐■_■)ᕗ ♪♬    COMPLETE    ᕕ(⌐■_■)ᕗ ♪♬ "
