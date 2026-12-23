#!/bin/bash
# Erdős #475 one-shot verifier: compile, then run every check.  Thomas Sevc's project; written by Claude (Anthropic),
# with ChatGPT (OpenAI) and Gemini (Google) as collaborators.
#   bash verify_all.sh            quick mode (minutes)
#   bash verify_all.sh --full     also the long reruns (hours)
#   bash verify_all.sh --full --heavy   also p = 43 and p = 47 (days)
# Builds in $BUILD (default ~/.cache/erdos475-verify), so it works when the project share is mounted noexec.
HERE=$(cd "$(dirname "$0")" && pwd)
BUILD=${BUILD:-$HOME/.cache/erdos475-verify}
mkdir -p "$BUILD" && cp "$HERE"/src/* "$BUILD"/ || exit 2
cd "$BUILD" || exit 2
fails=0
for f in *.c; do
  gcc -O2 -march=native -o "${f%.c}" "$f" -lm -lpthread 2> "${f%.c}.build.log" || { echo "compile failed: $f (see $BUILD/${f%.c}.build.log)"; fails=1; }
done
[ $fails = 0 ] && echo "compiled $(ls *.c | wc -l) programs in $BUILD"
exec python3 "$HERE/verify.py" --build "$BUILD" "$@"
