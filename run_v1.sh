#!/bin/bash
while read expr; do
  printf "%-30s → " "$expr"
  echo "$expr" | ./rpn_v1
done < tests_v1.txt
