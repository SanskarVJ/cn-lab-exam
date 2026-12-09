#!/bin/bash
# compiles every program, each in its own folder
cd "$(dirname "$0")"
find . -name "*.cpp" | while read -r f; do
  g++ "$f" -o "${f%.cpp}" -pthread && echo "OK  $f"
done
