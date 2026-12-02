#!/bin/bash

# S0=100, K=100, T=1.0, r=0.05, sigma=0.2
for n in 1000 10000 100000 1000000 10000000 100000000; do
    for t in 1 2 4 8 16; do
        echo "Running n=$n, threads=$t..." >&2
        ./build/fourth_task $t $n 100 100 1.0 0.05 0.2 >> exp_results_fourth.csv
    done
done

# thread_count=4, n=10000000
for S0 in 80 100 120; do
    for K in 90 100 110; do
        for T in 0.5 1.0 2.0; do
            for r in 0.02 0.05 0.10; do
                for sigma in 0.1 0.2 0.4; do
                    ./build/fourth_task 4 10000000 $S0 $K $T $r $sigma >> exp_results_fourth.csv
                done
            done
        done
    done
done