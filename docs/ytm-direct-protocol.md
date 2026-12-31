# YTM Direct — protocol, not measurement results

> Since 1 January 2027 one binary holds both modes: `ytmusic.direct` in the
> config file, or *YouTube Music settings > Streaming mode*, picks Direct (the
> default) or Cached. The log says `YTM mode:` at startup. The separate `_direct`
> build and the `YTM build:` line named in the dated records below are gone.

Paths below are relative to sonix-player/src/system.

* AAC: library/mp4adts.c parses fragment sample sizes and emits ADTS frames.
  decode/decode.c:2329,2775,3047–3086,3148 owns the file, AAC decoder and
  bookmarks through adts_state_free. adts_fill feeds PCM; count frames ×
  samples/frame divided by sample rate for duration when complete. Cached
  seeks by ADTS bookmark, flushes input and PCM and discards run-up samples.
  Direct needs MP4 sample times, durations and fragment byte offsets instead.
* Opus: library/webmogg.c:17–20 identifies WebM clusters and blocks for Ogg
  conversion. decode/opusdec.c:347–385,444–476 reads via libopusfile at 48 kHz;
  op_pcm_total and op_pcm_seek require seekability. Growing callbacks cannot
  supply that: use track duration pending WebM timestamps and final packet end.
  op_free releases an opened stream; caller cleans failed callback opens.
  Restart from an earlier source cluster with headers, reset granule/pre-skip
  accounting and discard preroll. Never request Ogg or ADTS output offsets.
* On replacement cancel and join producer, close decoder before releasing its
  callback context, index and ring. Rebuild per actual format.

## Paired runs

Use only local authorized fixtures (>1 MiB compressed each, distinct fresh
IDs) served by a local range responder on isolated test media. No external
music, user cache cleanup or credential logging. For each simulator/AP80 ×
AAC/Opus pair run Cached first, then Direct on same revision, actual codec,
track and network profile. Record binary digest and mode; fallback does not count.
Trace all threads and children from launch through idle, mapping descriptors
including temporary/unlinked files and prefetch to writes and byte counts
without recording contents. Require positive Cached audio bytes before accepting
zero Direct bytes during play, seek, skip and disconnect. Mark gaps unverified.

Timestamp selection callback and first track PCM rendered at output with
monotonic clock. Sample process CPU (user+system delta / elapsed), RSS and
high-water, thread IDs and open sockets before play idle, after first track
(warm-up), every minute and track change for 60 stable minutes, and after stop
idle. Count transitions to starved output excluding pause/EOF; compare post-warm
trends and return to idle. Separately exercise pause-full, navigation, seek
against Cached timestamps (≤1 s), invalid ranges, late replies and outages;
record configured timeouts, retries, recovery and stop latency before verdict.

## Capture checklist (host and AP80)

Use a fresh, isolated card and config per build, synthetic data only. Record
revision, `sha256sum` of the executable, startup mode, actual codec at first
PCM, fixture ID, network profile and monotonic selection/output timestamps.
For each codec compare 51.750, 5.500 and 79.750 s on the same 80 s fixture.
First PCM write latency in the log excludes UI work and hardware buffering;
measure tap to audible onset independently (external synchronized timer).
Count rebuffer episodes separately from actual output underruns. Direct limits:
20 s startup, 5 s/chunk, 3 retries with 250 ms delay, 10 s from first failure.

From a separate shell sample idle and post-stop with `sh tools/ytm-sample.sh
PID 5 3`, and stable playback with `sh tools/ytm-sample.sh PID 60 61`.
Take extra one-shot samples at transitions (`PID 1 1`). CPU % of one core =
100 × delta ticks / Hz / delta uptime. Compare warmed RSS, peak and thread
IDs. Socket descriptors are not a connection count: match their inode numbers
from `/proc/PID/fd` to column 10 in `/proc/PID/net/tcp{,6}` and count unique
established (state 01) connections; do not retain endpoints. On AP80 supply
CLK_TCK if getconf is absent. Missing proc access or utilities = unverified.

### Write calibration

Run from launch through post-stop in an isolated fixture environment without
accounts or external URLs. Keep logs off the test card, mode 0600. Example:

```sh
umask 077
strace -f -ttt -yy -s 0 -o "$TRACE" \
  -e trace=write,writev,pwrite64,pwritev,sendfile,splice,copy_file_range,openat,close,rename,unlink,unlinkat,mmap,msync \
  "$PLAYER"
```

Never enable payload dumps. `-s 0` still prints filenames: only use synthetic
paths. Correlate timestamp and TID with scenario boundaries, pair unfinished
and resumed calls, follow destination FD paths (including deleted inodes),
rename and close. Sum positive return bytes, not requested lengths. Classify
by known destination and writer: audio, metadata, other. Include temporary
files and next-track writes. Investigate unknown FDs, shared writable mappings,
async I/O or missing trace coverage before declaring zero. Report only relative
time, anonymous file category, operation and byte counts. Repeat Cached first
per codec; require nonzero audio bytes on that same setup. Repeat on AP80 with
compatible tracing or leave unverified. Never clear a user cache.

## Short local regression (not the 60-minute matrix)

From `sonix-player/`, use a Linux host with build dependencies, FDK AAC,
FFmpeg (AAC, libopus and libmp3lame), Python 3 and writable tmpfs. These
harnesses link the player objects with a test entry point and use null PCM.

```sh
make build_tests/test_cached_audio
python3 tests/cached_audio.py
make build_tests/test_direct_audio
build_tests/test_direct_audio opus
build_tests/test_direct_audio aac
```

Cached uses a private loopback responder and disposable synthetic files on
`/dev/shm`. Direct uses an FFmpeg-generated memfd and fake Range source;
exclude only fixture creation from write accounting. Neither verifies real
service responses, device audio or the UI. Do not compare their latencies.

## Simulator — 30 December 2026

Revision 23bf011 (player code b780d75). SHA256:
    c11dfdf3cb368d997d824d8c7c36fa950579f147cd6e03dd4b9c8ab65fee2a98  sonix-player/sonix_player_host
    fa7f7058583dcc509391080780327f7e75cd03ad962f98fd722a8689bb1ab475  sonix-player/sonix_player_host_direct

Short local regression repeated: loopback Cached AAC/Opus, WAV and Radio;
fake Range Direct AAC/Opus, null PCM. Both passed pause/resume, double seek,
blocked navigation, single EOF and stop. test_ytmrange and test_ytmdirect
passed. No matched transport or encoder; no real YTM results.

Scenario | AAC synthetic | Opus synthetic | Live AAC / live Opus
---|---|---|---
60 min stable, minute samples, drift and idle return | short only | short only | unverified / unverified
Writes (prior task 15 trace, not repeated) | Cached 1628868 B | Cached 1087816 B | unverified / unverified
Controls, full pause, active progress, rapid skip during starvation | partial | partial | unverified / unverified
80 s >1 MiB adapter seeks vs linear PCM, not Cached | correlation ≥0.9781 zero lag | 1 within 20 ms | unverified / unverified
Ignored, shifted, short and late Range | component only | component only | unverified / unverified
Outages, stop/skip timing | simulated recovery only | simulated recovery only | unverified / unverified

Prior Direct traces saw no audio file writes in either harness. Not proof for
UI, prefetch or disconnect. Prior 33 ms request-to-PCM per codec is not
selection-to-output. No paired CPU/RSS/start or underrun measurements.

### Run sheet (copy separately for AAC and Opus on each platform)

Follow Paired runs and Capture checklist above. Record each mode separately:
revision/hash, mode, actual codec per track, fixture ID, network, duration,
onset ms, underruns, stutter/crash/deadlock, minute and transition samples
(time, CPU %, RSS KiB, peak, worker IDs, connections), idle before/after,
warmed trend, audio bytes per action and trace coverage. Reject mismatched pairs.
Run one uninterrupted 60 min Direct queue per codec plus matched Cached runs.

Separately pause to full then resume at same position; next, previous, EOF
once and rapid skip while empty: check duration, cursor and no stale output.
Compare all three seek points against Cached audio and cursor within 1 s;
ensure backward data was evicted. Inject 200, shifted 206 and truncated bodies;
reject before decode. Delay seek A past B; only B may update output or queue.
Drain to frozen progress, restore within recovery and check continuity. Repeat
beyond recovery: error without advance. Repeat with stop and skip separately;
time to silence/replacement must not wait for retry or network timeout.

Beyond ring: 64 KiB Range plus sentinel and NUL, resolver body up to 6 MiB
each, parser input limit 512 KiB. AAC adapter ≤417 KiB including 128 KiB
prefix; Opus <686 KiB including 2048-point index. Not total RSS: include
codec, parser, TLS and thread costs in samples.

## AP80 developer handoff — 30 December 2026

No deployment or hardware observations. MIPS32 little-endian, player code
b780d75, task 15 regression revision 23bf011. SHA256 (unsuffixed = Cached):

    adf71c0a964408a9d69ace88e7cb7bdcfaae8c783e6cc5aed2df633e3cc34a6d  sonix-player/sonix_player
    b0f556c5250ee1cf768d3cbc391029638f58ca84accf44268f845e03ecb21e6f  sonix-player/sonix_player_direct

Use docs/ytm-direct-protocol.md §Capture checklist and §Run sheet, including
memory limits. Developer: verify the selected executable digest before launch
and mode at startup on separate test media. Do not replace the user card.
Use the same AP80, output, volume, Wi-Fi and authorized uncached queue for
each pair. Record actual codec, not preference. The host mock is not a
source selector on these builds; controlled injection needs a separate test
setup. Keep real playback observations distinct from fixtures.

Scenario | AP80 AAC | AP80 Opus
---|---|---
Cached positive then Direct trace through stop (temporary and prefetch included) | unverified | unverified
60 min stable each, onset, underruns, CPU/RSS trend, idle return | unverified | unverified
Pause-full/resume, navigation, EOF, rapid skip and cursor | unverified | unverified
Three >1 MiB seeks vs Cached | unverified | unverified
Invalid Range and stale seek injection | unverified | unverified
Short/long outages, stop and skip latency | unverified | unverified

Return sanitized run sheets and trace counts per action only. Include first
failure time, retry count and recovery/error time separately from stable runs.
If tooling cannot observe all writes or output, leave those cells unverified.

## Verdict — Belum terverifikasi (30 December 2026)

Report complete; AP80 feasibility not established. Keep Cached default and
Direct experimental, YTM only. No reproduced acceptance violation in the
available checks. Unknown is not zero. Deltas are Direct minus Cached.

Platform / actual codec | Audio write evidence | Δ RSS | Δ CPU | Δ selection-to-output | Verdict
---|---|---|---|---|---
Simulator AAC | harness only: Cached 1628868 B, Direct none observed | unknown | unknown | unknown | unverified
Simulator Opus | harness only: Cached 1087816 B, Direct none observed | unknown | unknown | unknown | unverified
AP80 AAC | no trace | unknown | unknown | unknown | unverified
AP80 Opus | no trace | unknown | unknown | unknown | unverified

Task 15 passed make test, sh tests/run.sh, Cached/Direct host and target
builds, synthetic Cached playback, local WAV and loopback Radio. Task 16
repeated targeted checks. Different transports and null PCM prevent paired
claims. Still required: four stable 60-minute queues with minute samples,
matched Cached references, calibrated full write coverage, audible controls,
seek and separate fault runs per matrix above. A fallback only identifies
the codec actually played. Reassess after receiving these results.
