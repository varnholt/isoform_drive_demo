#!/bin/bash
# milestone.sh NAME: keeps the current programs together with everything needed to rebuild them. Never overwrites.
set -e
cd "$(dirname "$0")/.."
folder=milestones/$(date +%Y-%m-%d_%H%M)_$1
[ -n "$1" ] && [ ! -e "$folder" ] || { echo "no name given, or $folder exists already"; exit 1; }
mkdir -p "$folder/source"
cp build/drive.exe "$folder/drive_$1.exe"
cp build/drive_test.exe "$folder/test_version.exe"
cp -r build.sh src tools "$folder/source/"
mkdir "$folder/source/isoform" "$folder/source/music"
cp isoform/drive.isoform "$folder/source/isoform/"
cp music/song.py "$folder/source/music/"
rm -rf "$folder/source/tools/__pycache__"
ls -l "$folder"/*.exe
