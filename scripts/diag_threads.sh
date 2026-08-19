#!/bin/bash
pid=$(pgrep -f hw_bzxt_v1_placeholder | head -1)
echo "PID=$pid"
if [ -z "$pid" ]; then
  echo "Node not running"
  exit 0
fi
echo "=== /proc/$pid/status ==="
cat /proc/$pid/status | grep -E 'State|Threads|VmRSS|voluntary'
echo "=== /proc/$pid/wchan ==="
cat /proc/$pid/wchan 2>/dev/null; echo
echo "=== Threads ==="
ls /proc/$pid/task/ 2>/dev/null
echo "=== Thread states & wchan ==="
for tid in $(ls /proc/$pid/task/ 2>/dev/null); do
  state=$(awk '{print $3}' /proc/$tid/stat 2>/dev/null)
  wchan=$(cat /proc/$tid/wchan 2>/dev/null)
  comm=$(cat /proc/$tid/comm 2>/dev/null)
  echo "tid=$tid state=$state wchan=$wchan comm=$comm"
done
echo "=== strace 3s ==="
timeout 3 strace -p $pid -f 2>&1 | head -40 || echo "strace failed (need sudo?)"
