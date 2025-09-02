#!/bin/bash
while IFS= read -r expr; do
  # strip trailing CR if file has CRLF endings
  expr=${expr//$'\r'/}
  [[ -z "$expr" ]] && continue           # skip blank lines
  printf "%-35s → " "$expr"
  echo "$expr" | ./rpn_v2
done < tests_v2.txt
