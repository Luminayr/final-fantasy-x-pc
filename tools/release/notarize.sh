#!/bin/bash
# Notarizes a signed macOS release archive with Apple, staples the ticket to Final Fantasy X.app,
# verifies Gatekeeper acceptance, and rebuilds the release zip and SHA256SUMS.
#
#   tools/release/notarize.sh <signed zip>   (profile: FFX_NOTARY_PROFILE, default "parasite-eve")
#
# To create a notarytool keychain profile on a new machine:
#   xcrun notarytool store-credentials <profile> --apple-id <id> --team-id <team> --password <app-specific password>
set -euo pipefail

zip=${1:?signed archive from tools/package.py}
profile=${FFX_NOTARY_PROFILE:-parasite-eve}

dir=$(cd "$(dirname "$zip")" && pwd)
file=$(basename "$zip")
name=${file%.zip}

xcrun notarytool submit "$dir/$file" --keychain-profile "$profile" --wait
rm -rf "$dir/$name"
ditto -x -k "$dir/$file" "$dir"
for app in "$dir/$name"/*.app; do
    xcrun stapler staple "$app"
    codesign --verify --strict --verbose=2 "$app"
    spctl --assess --type execute --verbose=2 "$app"
done
rm -f "$dir/$file"
(cd "$dir" && ditto -c -k --sequesterRsrc --keepParent "$name" "$file" && shasum -a 256 "$file" > SHA256SUMS)
echo "$dir/$file"
