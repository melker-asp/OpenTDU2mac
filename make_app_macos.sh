#!/bin/sh
# Make a double-clickable OpenTDU2.app from the finished build (run build_macos.sh first).
#   ./make_app_macos.sh [folder for the app, default build]
# The app holds the program and MoltenVK (Vulkan on Metal), so it needs neither Homebrew nor the
# Vulkan SDK. It holds no game files: the game finds your Steam copy or asks for the folder.
set -e
cd "$(dirname "$0")"
OUT="${1:-build}"
EXE=build/bin/opentdu2
APP="$OUT/OpenTDU2.app"

[ -x "$EXE" ] || { echo "No $EXE: run ./build_macos.sh first."; exit 1; }

MOLTENVK=""
for f in "$VULKAN_SDK/lib/libMoltenVK.dylib" /opt/homebrew/lib/libMoltenVK.dylib /usr/local/lib/libMoltenVK.dylib; do
    if [ -f "$f" ]; then MOLTENVK="$f"; break; fi
done
[ -n "$MOLTENVK" ] || { echo "MoltenVK not found: brew install molten-vk"; exit 1; }

rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks" "$APP/Contents/Resources"
cp "$EXE" "$APP/Contents/MacOS/opentdu2"
# SDL looks for MoltenVK in Contents/Frameworks first.
cp "$MOLTENVK" "$APP/Contents/Frameworks/libMoltenVK.dylib"
chmod u+w "$APP/Contents/Frameworks/libMoltenVK.dylib"
install_name_tool -id @rpath/libMoltenVK.dylib "$APP/Contents/Frameworks/libMoltenVK.dylib"
# The build's own library folders are not on another Mac.
otool -l "$EXE" | awk '/LC_RPATH/ { r = 1 } r && $1 == "path" { print $2; r = 0 }' | while read -r p; do
    install_name_tool -delete_rpath "$p" "$APP/Contents/MacOS/opentdu2"
done

# The icon: the launcher's own drawing (tools/launcher/artwork).
ICONSET="$(mktemp -d)/opentdu2.iconset"
mkdir "$ICONSET"
for s in 16 32 128 256; do
    sips -s format png -z $s $s tools/launcher/artwork/opentdu2.ico --out "$ICONSET/icon_${s}x${s}.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/opentdu2.icns"
rm -rf "$(dirname "$ICONSET")"

MINOS="$(otool -l "$EXE" | awk '$1 == "minos" { print $2; exit }')"
BUILD="$(git rev-list --count HEAD 2>/dev/null || echo 0)"
cat > "$APP/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>OpenTDU2</string>
    <key>CFBundleDisplayName</key><string>OpenTDU2</string>
    <key>CFBundleIdentifier</key><string>org.opentdu2.game</string>
    <key>CFBundleExecutable</key><string>opentdu2</string>
    <key>CFBundleIconFile</key><string>opentdu2</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>0.$BUILD</string>
    <key>CFBundleVersion</key><string>$BUILD</string>
    <key>LSMinimumSystemVersion</key><string>$MINOS</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.racing-games</string>
    <key>NSHighResolutionCapable</key><true/>
    <key>NSSupportsAutomaticGraphicsSwitching</key><false/>
</dict>
</plist>
EOF

# Ad-hoc signature: enough on the Mac that built it (another Mac asks first).
codesign --force --sign - "$APP/Contents/Frameworks/libMoltenVK.dylib"
codesign --force --sign - "$APP"
codesign --verify --deep --strict "$APP"
echo "Done: $APP ($(du -sh "$APP" | cut -f1))"
