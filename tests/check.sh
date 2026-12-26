#!/bin/bash
# check.sh: everything to look at before handing out a new version, about a minute. Needs the screen: hands off meanwhile.
# Set SKIP_LIVE=1 to leave out the two full-screen runs.
set -e
cd "$(dirname "$0")/.."
size=$(stat -c %s build/drive.exe)
echo "size: $size of 16384 bytes"; [ "$size" -le 16384 ]
echo "--- speed over the opening lap, 1920x1200"
INTRO=1 build/drive_test.exe film 0 16.2 30 1920 1200 - 2>&1 | tail -1
echo "--- join"
python tests/lap_join.py
if [ -z "$SKIP_LIVE" ]; then
   echo "--- live run"
   TRACE=build/trace.txt timeout 60 build/drive_test.exe || true
   python tests/frame_times.py build/trace.txt | tail -1
   pwsh -NoProfile -File tests/live_run.ps1
fi
echo "--- virus scan"
"/c/Program Files/Windows Defender/MpCmdRun.exe" -Scan -ScanType 3 -File "$(cygpath -w "$PWD/build/drive.exe")" -DisableRemediation | tail -1
