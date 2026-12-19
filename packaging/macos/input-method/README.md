# macOS InputMethodKit host

This is an opt-in native input method that runs the shared `CompositionSession`
engine inside Apple's InputMethodKit. It is separate from the desktop app's
existing CGEvent hook and text injector.

## Local installation

1. Build the `schnellerTyp-e-input-method` bundle for macOS.
2. Copy `schnellerTyp-e-input-method.app` to `~/Library/Input Methods/`.
3. Open **System Settings → Keyboard → Text Input → Edit**, add schnellerTyp-e,
   then select its **Automatic** input source. [Apple's guide](https://support.apple.com/en-euro/guide/mac-help/mchl84525d76/mac) describes the current Input Sources settings path.
4. If the source does not appear, log out and back in, or restart the affected
   text application.

This directory does not install or register the bundle automatically. The
bundle is a local development artifact; signing and notarization for public
distribution remain future work. Do not represent it as a signed or notarized
release.

InputMethodKit exposes marked-text APIs to compatible text clients, but support
varies by application. The host bypasses transformation while macOS secure
event input is active; that system-wide signal cannot identify which field
enabled it, and it is not a guarantee for every password field.

## Candidate verification on a Mac

The [external Apple Silicon verification](https://github.com/peteVo/schnellerTyp-e/pull/7)
used `7c17a22` on macOS 26.5.2. The binary built, passed 17/17 CTest and
started. Input Sources did not list it. TIS returned success on registration
and then enumerated zero matching sources. Gatekeeper also rejected the
ad-hoc-signed bundle. Treat registration, Gatekeeper assessment and typing
as separate results.

Build the exact selected commit with the architecture and Qt kit you will
test. Inspect the bundle IDs and the Mach-O deployment target before staging.

```sh
qt_prefix=$(brew --prefix qt)
cmake -S . -B build-native -DCMAKE_BUILD_TYPE=Release \
  -DSCHNELLERTYPE_BUILD_APP=OFF -DSCHNELLERTYPE_BUILD_MACOS_INPUT_METHOD=ON \
  -DSCHNELLERTYPE_WERROR=ON -DCMAKE_PREFIX_PATH="$qt_prefix"
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure

bundle=build-native/schnellerTyp-e-input-method.app
plutil -lint "$bundle/Contents/Info.plist"
otool -L "$bundle/Contents/MacOS/schnellerTyp-e-input-method"
xcrun vtool -show-build "$bundle/Contents/MacOS/schnellerTyp-e-input-method"
```

The bundle ID is `org.schnellertype.inputmethod`, the input mode is
`org.schnellertype.inputmethod.Auto` and the connection is
`org.schnellertype.inputmethod.Connection`. Keep these IDs consistent with
the controller and main executable. The current build inherits its deployment
target from the toolchain and linked Qt kit. Record both targets before
claiming a minimum OS. [Qt macOS requirements](https://doc.qt.io/qt-6/macos.html)

For an authorized signing run, copy the built bundle to a new staging
directory. With an existing Developer ID Application identity and matching
Qt deployment tool, deploy and sign the Qt frameworks before assessing the
result. Check all nested Mach-O dependencies for developer-only paths. Use
the owner's existing Keychain profile for notarization.

```sh
mkdir -p build-native/stage
staged=build-native/stage/schnellerTyp-e-input-method.app
ditto "$bundle" "$staged"
"$qt_prefix/bin/macdeployqt" "$staged" -no-plugins -sign-for-notarization="$developer_id"
otool -L "$staged/Contents/MacOS/schnellerTyp-e-input-method"
codesign --verify --deep --strict --verbose=2 "$staged"
ditto -c -k --keepParent "$staged" build-native/input-method-notary.zip
xcrun notarytool submit build-native/input-method-notary.zip --keychain-profile "$notary_profile" --wait
xcrun stapler staple "$staged"
xcrun stapler validate "$staged"
spctl --assess --type execute --verbose=4 "$staged"
```

Use the matching Qt kit's deployment tool and retain the notarization
result. [Qt bundle deployment](https://doc.qt.io/qt-6/macos-deployment.html)
[Apple notarization requirements](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)

In the owner-approved test account, follow Local installation and verify the
source appears, can be selected and commits a synthetic sample in a scratch
window. For the secure check, use a dedicated dummy password field and confirm
the literal sample remains untouched. Keep Gatekeeper and SIP enabled. If
registration still fails, record the opt-in source listing, bundle version,
signature assessment and OS without personal diagnostics. Restore the prior
source by selecting it in Keyboard Settings and removing the scratch bundle
after it is deselected.
