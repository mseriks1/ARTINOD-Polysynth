#!/bin/bash
# Installs the ad-hoc signed ARTINOD Polysynth development build for the current user only.
# Does not change any system-wide macOS security setting.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
PRODUCT="ARTINOD Polysynth"
BUNDLE_ID="no.artinod.polysynth"
EXPECTED_VERSION="__VERSION__"
ROOT="${ARTINOD_CI_TEST_ROOT:-$HOME}"

check_bundle() {
  local item="$1" ident
  [[ -f "$item/Contents/Info.plist" ]] || { echo "ERROR: missing $item"; exit 1; }
  ident="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$item/Contents/Info.plist")"
  [[ "$ident" == "$BUNDLE_ID" ]] || { echo "ERROR: unexpected bundle id $ident"; exit 1; }
  /usr/bin/codesign --verify --deep --strict "$item"
}

install_one() {
  local src="$1" dest="$2"
  check_bundle "$src"
  /bin/mkdir -p "$(dirname "$dest")"
  [[ ! -L "$dest" ]] || { echo "ERROR: refusing symlink destination $dest"; exit 1; }
  if [[ -e "$dest" ]]; then
    /bin/mv "$dest" "$dest.backup.$(date +%Y%m%d-%H%M%S)"
  fi
  /usr/bin/ditto "$src" "$dest"
  /usr/bin/xattr -dr com.apple.quarantine "$dest" 2>/dev/null || true
  echo "Installed: $dest"
}

echo "$PRODUCT $EXPECTED_VERSION, development build (not notarized)"
if [[ "${ARTINOD_CI_AUTO_CONFIRM:-0}" != "1" ]]; then
  read -r -p "Install AU and VST3 for this user? Type YES: " answer
  [[ "$answer" == "YES" ]] || { echo "Cancelled."; exit 1; }
fi

install_one "$HERE/Components/$PRODUCT.component" "$ROOT/Library/Audio/Plug-Ins/Components/$PRODUCT.component"
install_one "$HERE/VST3/$PRODUCT.vst3" "$ROOT/Library/Audio/Plug-Ins/VST3/$PRODUCT.vst3"
echo
echo "Done. Restart your DAW and load: AU Instruments > ARTINOD > $PRODUCT"
