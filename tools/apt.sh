#!/bin/bash
# Installs Ubuntu packages on a CI runner, retrying when a mirror stalls or fails.
set -u
for try in 1 2 3; do
  if timeout 300 sudo apt-get update -q -o Acquire::Retries=3 &&
     timeout 600 sudo apt-get install -yq -o Acquire::Retries=3 "$@"; then
    exit 0
  fi
  echo "apt-get attempt $try failed; retrying" >&2
  sleep $((try * 15))
done
exit 1
