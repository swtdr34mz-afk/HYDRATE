#!/bin/bash
# Builds the Mac installer, DURST-macOS.pkg: VST3, AU and the standalone app, each one a choice in the installer.
#   packaging/macos/build_pkg.sh [artefacts dir] [output .pkg]
# The artefacts dir is the build's (default build/Hydrate_artefacts/Release). The version comes from CMakeLists.txt.
#
# Where it installs: "for all users" puts the plugins in /Library/Audio/Plug-Ins/{VST3/SWTDR34MZ,Components} and the app in
# /Applications; "only for me" puts them in the same folders in the home folder (~/Library/..., ~/Applications).
# Files that the Installer puts in place carry no quarantine flag, so no xattr in the Terminal is needed.
#
# Signing (optional): CODESIGN_IDENTITY signs the bundles (default "-", ad hoc, as the zip has them);
# INSTALLER_IDENTITY ("Developer ID Installer: ...") signs the .pkg. Without it the .pkg is unsigned.
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
art="${1:-$root/build/Hydrate_artefacts/Release}"
out="${2:-$root/DURST-macOS.pkg}"
version=$(sed -n 's/^project(HYDRATE VERSION \([0-9.]*\).*/\1/p' "$root/CMakeLists.txt")
[ -n "$version" ] || { echo "no version in CMakeLists.txt" >&2; exit 1; }

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# one component package per bundle: <id> <bundle> <install location>
component() {
    local id="$1" src="$2" dest="$3" name
    name="$(basename "$src")"
    [ -d "$src" ] || { echo "missing: $src" >&2; exit 1; }

    mkdir -p "$work/root-$id" "$work/scripts-$id"
    ditto "$src" "$work/root-$id/$name"
    # no extended attributes in the payload: the Installer would put them back, a quarantine flag too
    xattr -cr "$work/root-$id/$name"
    codesign --force --deep -s "${CODESIGN_IDENTITY:--}" "$work/root-$id/$name"

    # an older copy is taken away first, so no file of it stays inside the new bundle
    cat > "$work/scripts-$id/preinstall" <<EOF
#!/bin/sh
[ -n "\$2" ] && [ -d "\$2/$name" ] && rm -rf "\$2/$name"
# the plugin was called HYDRATE before 2.0.0: that copy goes too, or the host finds the same plugin twice
old="\$(echo "$name" | sed 's/^DURST/HYDRATE/')"
[ -n "\$2" ] && [ -d "\$2/\$old" ] && rm -rf "\$2/\$old"
# (VST3) a copy right in VST3, from before VST3/SWTDR34MZ: the DAW would see it twice
[ -n "\$2" ] && [ "\$(basename "\$2")" = SWTDR34MZ ] && [ -d "\$(dirname "\$2")/$name" ] && rm -rf "\$(dirname "\$2")/$name"
exit 0
EOF
    # a new AU shows up in the hosts without a restart of the Mac
    if [ "$id" = au ]; then
        printf '#!/bin/sh\nkillall -9 AudioComponentRegistrar 2>/dev/null\nexit 0\n' > "$work/scripts-$id/postinstall"
    fi
    chmod +x "$work/scripts-$id"/*

    # not relocatable: the Installer must not "upgrade" a copy of the bundle it finds somewhere else on the disk
    pkgbuild --analyze --root "$work/root-$id" "$work/$id.plist" >/dev/null
    plutil -replace 0.BundleIsRelocatable -bool NO "$work/$id.plist"

    pkgbuild --quiet --root "$work/root-$id" --component-plist "$work/$id.plist" \
        --identifier "com.swtdr34mz.hydrate.pkg.$id" --version "$version" \
        --install-location "$dest" --scripts "$work/scripts-$id" "$work/pkgs/$id.pkg"
}

mkdir -p "$work/pkgs" "$work/resources"
component vst3 "$art/VST3/DURST.vst3"      /Library/Audio/Plug-Ins/VST3/SWTDR34MZ
component au   "$art/AU/DURST.component"   /Library/Audio/Plug-Ins/Components
component clap "$art/CLAP/DURST.clap"       /Library/Audio/Plug-Ins/CLAP
component app  "$art/Standalone/DURST.app" /Applications

sed "s/@VERSION@/$version/g" "$here/resources/welcome.html" > "$work/resources/welcome.html"
cp "$here/resources/conclusion.html" "$work/resources/"
cp "$root/LICENSE" "$work/resources/LICENSE.txt"
sed "s/@VERSION@/$version/g" "$here/distribution.xml" > "$work/distribution.xml"

sign=()
[ -n "${INSTALLER_IDENTITY:-}" ] && sign=(--sign "$INSTALLER_IDENTITY")
productbuild --distribution "$work/distribution.xml" --package-path "$work/pkgs" \
    --resources "$work/resources" --version "$version" ${sign[@]+"${sign[@]}"} "$out"
echo "$out ($version)"
