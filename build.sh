#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
target=${1:-test}
base=.sdk/base
python3 tools/bootstrap.py "$target"
if [ ! -x .venv/bin/python ]; then python3 -m venv .venv; fi
py="$PWD/.venv/bin/python"
"$py" -c 'import PIL; assert PIL.__version__=="13.0.0"' 2>/dev/null || "$py" -m pip install pillow==13.0.0
export PATH="$PWD/.venv/bin:$PATH"
export ZIG_GLOBAL_CACHE_DIR="$PWD/.sdk/zig-cache"
case "$target" in
 host|test)
   "$py" "$base/tools/build.py" app --host
   if [ "$target" = test ]; then
     "$py" tests/cues.py > app/build/host/cues.txt
     app/build/host/mirthmancer_host app/build/host/cues.txt app/build/host
     for t in tests/*.txt; do app/build/host/mirthmancer_host "$t" app/build/host; done
     "$py" tests/check.py
     "$py" tests/visuals.py
   fi ;;
 web|preview)
   bash "$base/tools/setup_toolchain.sh" --only zig
   "$py" "$base/tools/build.py" app --web
   if [ "$target" = preview ]; then
     mkdir -p .sdk/preview
     cp -R app/build/emu .sdk/preview/
     if [ -d app/build/fonts ]; then cp -R app/build/fonts .sdk/preview/; fi
     echo 'http://127.0.0.1:5187/emu/'
     exec "$py" -m http.server 5187 --bind 127.0.0.1 --directory .sdk/preview
   fi ;;
 package)
   bash "$base/tools/setup_toolchain.sh" --only jieli
   shift
   FM1B_ISOLATE=1 AC79_SDK="$PWD/.sdk/ac79" "$py" "$base/tools/build.py" app "$@" ;;
 *) echo "Usage: ./build.sh {test|host|web|preview|package}" >&2; exit 2;;
esac
