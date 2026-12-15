#!/bin/bash

set -e

echo "Building MiniOS-Sim..."
make clean
make

echo ""
echo "Running FCFS test suite..."

for file in tests/sched-io.txt \
            tests/sched-ties.txt \
            tests/sched-idle.txt \
            tests/sched-io-return.txt
do
    echo ""
    echo "================================"
    echo "Testing: $file"
    echo "================================"

    ./minios sched -a fcfs "$file"
done

echo ""
echo "All FCFS test executions completed."
