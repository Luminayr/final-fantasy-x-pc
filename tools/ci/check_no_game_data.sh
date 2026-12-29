#!/bin/sh
# Fail if the repository tracks anything that looks like game data, disc images,
# release archives, or private signing material. Run from CI and before a release.
set -eu
cd "$(dirname "$0")/../.."

bad=$(git ls-files | grep -Ei '\.(iso|bin|cue|img|elf|irx|exe|pss|psf2|zip|7z|dmg|app|p12|cer|key|pem)$' || true)
bad="$bad
$(git ls-files | grep -E '^(dist|showcase|build|build_[^/]+|build-[^/]+|data)/' || true)"
bad="$bad
$(git ls-files | grep -E '(^|/)(SCES_|SLES_|SLUS_|SLPS_|SLPM_)' || true)"
bad=$(printf '%s\n' "$bad" | sed '/^$/d')

if [ -n "$bad" ]; then
    echo "Tracked files that must not be in the repository:" >&2
    printf '%s\n' "$bad" >&2
    exit 1
fi

big=$(git ls-files -z | xargs -0 ls -l 2>/dev/null | awk '$5 > 10000000 {print $9 " (" $5 " bytes)"}')
if [ -n "$big" ]; then
    echo "Unexpectedly large tracked files (>10 MB):" >&2
    printf '%s\n' "$big" >&2
    exit 1
fi

echo "no game data tracked"
