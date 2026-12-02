#!/usr/bin/env bash
# Frame-rate benchmark: builds the game, then plays level 1 and level 75 for 20 s each,
# with the frame cap off and on. Prints the median and lowest frame rate of each run.
#
#   ./scripts/bench.sh            # uses your screen, or a virtual one (Xvfb) if there is none
#   SECONDS_PER_RUN=30 ./scripts/bench.sh
#   LEVELS="1 21 45 75" ./scripts/bench.sh
#
# Linux only. Needs the build packages from the README; Xvfb only on a machine without a screen.
set -euo pipefail
cd "$(dirname "$0")/.."

SECONDS_PER_RUN="${SECONDS_PER_RUN:-20}"
LEVELS="${LEVELS:-1 75}"

[ -x bin/opengl ] && [ bin/opengl -nt iMain.cpp ] || bash build.sh >/dev/null

XVFB_PID=""
if [ -z "${DISPLAY:-}" ]; then
  command -v Xvfb >/dev/null || { echo "No screen and no Xvfb. Install it: sudo apt install xvfb" >&2; exit 1; }
  export DISPLAY=:93
  Xvfb "$DISPLAY" -screen 0 1280x800x24 >/dev/null 2>&1 &
  XVFB_PID=$!
  sleep 1
fi
trap '[ -n "$XVFB_PID" ] && kill "$XVFB_PID" 2>/dev/null; true' EXIT

echo "Bounce Classic frame rate, ${SECONDS_PER_RUN}s per run"
echo "Renderer: $(glxinfo -B 2>/dev/null | sed -n "s/^OpenGL renderer string: //p" | grep . || echo "unknown (install mesa-utils to see it)")"
echo "CPU: $(sed -n 's/^model name\s*: //p' /proc/cpuinfo | head -1) ($(nproc) threads)"
for cap in 0 60; do
  for level in $LEVELS; do
    label=$([ "$cap" = 0 ] && echo "no cap" || echo "cap 60")
    result=$(SDL_AUDIODRIVER=dummy BOUNCE_LEVEL="$level" IGRAPHICS_FPS="$cap" \
             BOUNCE_BENCH="$SECONDS_PER_RUN" timeout $((SECONDS_PER_RUN + 30)) ./bin/opengl 2>&1 \
             | grep 'median' || echo "no result")
    printf '  %-7s %s\n' "$label" "$result"
  done
done
