#!/bin/bash
# Re-point deps/host/bin symlinks (stage1 reinstalls them with server-absolute
# targets on every pass) at the repo's real tools, theos/bin, or a libtool
# wrapper around llvm-libtool-darwin; drop the rest.
cd "$(dirname "$0")"
for f in deps/host/bin/*; do
  [ -L "$f" ] || continue
  n=$(basename "$f")
  if [ -e "hackios/kernel/deps/host/bin/$n" ]; then
    ln -sf "$(pwd)/hackios/kernel/deps/host/bin/$n" "$f"
  elif [ -e "theos/bin/$n" ]; then
    ln -sf "$(pwd)/theos/bin/$n" "$f"
  elif [ "$n" = libtool ]; then
    rm -f "$f"
    printf '#!/bin/sh\nexec llvm-libtool-darwin-19 "$@"\n' > "$f"
    chmod +x "$f"
  else
    rm -f "$f"
  fi
done
chmod -R +x deps/host/bin hackios/kernel/deps/host/bin 2>/dev/null || true
