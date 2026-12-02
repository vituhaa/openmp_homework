#!/bin/bash

for n in 100 1000 10000 100000 1000000; do
	for t in 1 2 5 8 10 20 100 500 1000; do
		build/first_task $n $t
	done
done > exp_results_first.csv
