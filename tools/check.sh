#!/bin/bash
set -u
cd "$(dirname "$0")/.."
mkdir -p build
${CC:-cc} -std=c99 -g -O1 -Wall -Wextra -Wpedantic -Wshadow -fsanitize=address,undefined \
  -fno-sanitize-recover=all test/test.c -o build/test || exit 1
pids=()
names=(strips pair detail button edit touch refresh care contrast limits paging root fonts qr colors steps cut more pictures input callout about order rtl golden parity live epaper)
for t in "${names[@]}"; do
  ./build/test "$t" >"build/$t.log" 2>&1 &
  pids+=($!)
done
status=0
for i in "${!pids[@]}"; do
  if wait "${pids[$i]}"; then
    echo "ok ${names[$i]}"
  else
    echo "FAIL ${names[$i]}: $(grep -m1 -E 'test_|ERROR|runtime error' "build/${names[$i]}.log")"
    status=1
  fi
done
exit $status
