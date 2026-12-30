#!/bin/sh
# Usage: sh tools/ytm-sample.sh PID [interval_seconds [samples]]
set -eu
p=/proc/${1:?PID}; step=${2:-60}; samples=${3:-61}
hz=${CLK_TCK:-$(getconf CLK_TCK)}
echo 'uptime_s ticks hz rss_kib peak_kib threads socket_fds tids'
while [ "$samples" -gt 0 ]; do
    read -r now rest </proc/uptime
    ticks=$(sed 's/^.*) //' "$p/stat" | awk '{print $12+$13}')
    mem=$(awk '/^VmRSS:/{r=$2} /^VmHWM:/{h=$2} /^Threads:/{t=$2} END{print r,h,t}' "$p/status")
    sockets=$(for file in "$p"/fd/*; do readlink "$file" || :; done | awk '/^socket:/{n++} END{print n+0}')
    tids=$(ls -1 "$p/task" | paste -sd, -)
    echo "$now $ticks $hz $mem $sockets $tids"
    samples=$((samples-1))
    if [ "$samples" -gt 0 ]; then sleep "$step"; fi
done
