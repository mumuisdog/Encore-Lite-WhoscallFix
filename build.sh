#!/usr/bin/env bash
# Builds every variant into dist/. Needs THEOS to point at roothide/theos,
# which supports the rootless, roothide and rootful schemes.
set -euo pipefail
cd "$(dirname "$0")"
: "${THEOS:?set THEOS to your Theos folder}"

version=$(sed -n 's/^Version: *//p' control)
mkdir -p dist

for scheme in rootless roothide rootful; do
    value=$scheme
    if [ "$scheme" = rootful ]; then value=; fi
    make clean THEOS_PACKAGE_SCHEME="$value"
    make package FINALPACKAGE=1 THEOS_PACKAGE_SCHEME="$value" THEOS_PACKAGE_DIR="packages/$scheme"
    cp "packages/$scheme/"com.h4x.whoscallfix_"$version"_*.deb "dist/WhoscallFix_${version}_${scheme}.deb"
    if [ "$scheme" = rootless ]; then
        # No Substrate dependency, so the same dylib can be injected directly.
        cp .theos/_/var/jb/Library/MobileSubstrate/DynamicLibraries/WhoscallFix.dylib \
            "dist/WhoscallFix_${version}_TrollFools.dylib"
    fi
done

(cd dist && sha256sum WhoscallFix_"$version"_* > SHA256SUMS.txt)
ls -l dist
