# Cutting a release

## OS release channels

Maintain one shared source branch, `master`, with short-lived feature branches
and PRs. Build and validate each platform independently from the exact selected
commit. Use `windows-vX.Y.Z` and `linux-vX.Y.Z` tags.

Windows releases require native MinGW build, full CTest and interactive hook/packaging verification; Linux releases require native Fcitx build, desktop matrix and Omarchy acceptance. macOS adapter compilation is not runtime certification.

## Local Windows 0.7.0 candidate

Use the matching x64 Qt MinGW kit and libuiohook 1.2.2 at commit
`23acecfe207f8a8b5161bec97a8a6fd6ad0aea88`. Start in the campaign checkout at
the exact committed revision. Put the matching CMake, Ninja, Qt and compiler
executables on the build shell's PATH. Use a fresh build and output directory.
[Windows deployment tooling](https://doc.qt.io/qt-6/windows-deployment.html)

```powershell
cmake -S . -B build/candidate-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DSCHNELLERTYPE_WERROR=ON -DSCHNELLERTYPE_BUILD_INTERACTIVE_TESTS=ON `
  "-DCMAKE_PREFIX_PATH=$qtKit" "-DUIOHOOK_ROOT=$uiohookInstall"
cmake --build build/candidate-mingw --parallel
ctest --test-dir build/candidate-mingw --output-on-failure `
  --output-junit "$PWD/build/candidate-mingw/candidate-ctest.xml"

.\tools\package-windows-mingw.ps1 -Candidate -BuildDir build/candidate-mingw `
  -QtDir $qtKit -MinGWBin $mingwBin -UiohookSourceDir $uiohookSource `
  -UiohookDll "$uiohookInstall/bin/libuiohook.dll" -OutRoot build/portable-candidate

.\tools\verify-windows-portable.ps1 `
  -ZipPath build/portable-candidate/schnellerTyp-e-0.7.0-windows-x64-mingw.zip `
  -ScratchDir build/portable-candidate-check
```

The archive contains the committed source identity, kit versions and CTest
count. Verify the archive using the accompanying `SHA256SUMS`. The extraction
test checks the runtime, settings window, preview and exit with capture disabled
and Qt developer paths removed. The smoke switches are available in test builds.
Record the separate live hook and clean Windows machine checks
before distribution. The archive is unsigned. Confirm its checksum from your
trusted copy before opening it and keep Windows protection enabled.

### Upgrade from Windows 0.4.0

1. Quit 0.4.0 from its tray menu. Keep the existing extracted folder intact.
2. Back up the current user settings and the folder opened by **Open config
   folder**, including custom rules and layout overrides. Windows settings use
   the per-user `HKCU\Software\schnellerTyp-e\schnellerTyp-e` key. Export it
   to a private location if present. Keep the backup outside this repository.
3. Extract the 0.7.0 candidate to a new folder. Use `--no-hook --no-tray` to
   check the workbench, saved language and practice first. The candidate reads
   existing language IDs and preferences. New appearance, window and
   application-rule settings have defaults for older profiles.
4. To roll back, quit 0.7.0 and reopen the saved 0.4.0 folder. Restore the
   private settings backup only if you need to revert preferences changed
   during evaluation. Removing an extracted folder leaves your settings
   available for future builds.

### Separate MSVC candidate

Use an x64 Developer PowerShell, Ninja and the MSVC Qt kit. Set
`$uiohookSource` to the clean pinned checkout above and `$msvcQtKit` to the
MSVC Qt root. Build the dependency into a fresh private prefix. Use the x64
Advapi32 import library from the SDK selected by the developer shell.

```powershell
$advapi = Join-Path $env:WindowsSdkDir "Lib\$($env:WindowsSDKVersion)um\x64\Advapi32.lib"
if (!(Test-Path -LiteralPath $advapi)) { throw 'Check the active x64 Windows SDK.' }
cmake -S $uiohookSource -B build/uiohook-msvc -G Ninja `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl "-DADVAPI32:FILEPATH=$advapi" `
  -DBUILD_SHARED_LIBS=ON "-DCMAKE_INSTALL_PREFIX=$PWD/build/uiohook-msvc-install"
cmake --build build/uiohook-msvc --parallel 4
cmake --install build/uiohook-msvc --prefix "$PWD/build/uiohook-msvc-install"

.\tools\package-windows.ps1 -Candidate -QtDir $msvcQtKit `
  -UiohookSourceDir $uiohookSource -UiohookRoot build/uiohook-msvc-install `
  -BuildDir build/candidate-msvc -OutRoot build/portable-msvc
python tools/audit-portable.py build/portable-msvc/schnellerTyp-e-0.7.0-windows-x64.zip (git rev-parse HEAD) --qt-network "$msvcQtKit/bin/Qt6Network.dll" |
  Set-Content -Encoding UTF8 build/portable-msvc/file-hashes.json
if ($LASTEXITCODE) { throw 'Portable archive preflight failed' }
.\tools\verify-windows-portable.ps1 `
  -ZipPath build/portable-msvc/schnellerTyp-e-0.7.0-windows-x64.zip `
  -ScratchDir build/check-msvc
```

Only pass the original installed Qt 6.8.3 MSVC kit to `--qt-network`. Never
use a staged or extracted file as the reference. Without a reference the
preflight rejects all private key headers. The sole recognized parser table
requires byte equality with the installed DLL, the exact root member, four
NUL-padded headers and the following public key delimiter. Any other header
or token still fails. Diagnostics use one-based ZIP order to avoid logging paths.


Use the Python 3 preflight only on a locally produced candidate. Keep its
per-file SHA-256 report outside the ZIP. It checks the expected commit,
archive, executable and hook hashes, bundled notices and selected private
file names, private key headers and GitHub token formats. It cannot prove
absence of secrets or resolve PE imports. Review the extracted dependencies
and run the Windows verifier even if the preflight succeeds.

Stop on any command failure. The MSVC wrapper configures Release with warnings
as errors, builds, runs CTest and stages Qt, `uiohook.dll` and the x64 Visual C++
runtime from the active tools. With Qt 6.11.2 and MSVC 19.52, only the generated
PersonalWords and DiagnosticsPage QML units suppress C4702 in Release. The
existing hosted Qt 6.8.3 exception is separate.

Both candidate scripts compare the tested binary and library against the source
and kit metadata, require the full passing CTest report and run an isolated
no-hook smoke before compression. Use a fresh folder for each attempt. Keep the
ZIP and `SHA256SUMS` together. Verify the archive again after extraction and
review the imported DLLs with `dumpbin /dependents` or `objdump -p`. This still
requires a separate clean-machine check without a developer kit. If Windows
blocks launch, stop and retain the prior build. Signing and distribution
require separate owner approval.

## Omarchy / Fcitx 5 release

Update `project(VERSION ...)` in `CMakeLists.txt` and `pkgver` in
`packaging/linux/fcitx5/PKGBUILD`, resetting `pkgrel` to 1 for a new version.
Update `RELEASE-NOTES.md` and the installation filename in the native setup
guide. Build with `makepkg -f` from `packaging/linux/fcitx5`; this runs all enabled
native suites before producing the package and optional debug package.

Create a versioned directory under `dist/`, copy the packages and the final
synthetic verification reports into it, and create `SHA256SUMS` using basenames
so downloads can be checked from any directory. Keep private logs, personal
configuration and failed diagnostic reports out of release uploads. Attach the
setup guide and verification notes, including tested input paths and known
limits. A version-only rebuild does not establish new desktop compatibility.

Commit the source, push the release commit and check its GitHub Actions run.
Only after all gates pass and the owner authorizes publication, tag that
exact commit. Publish with `gh release create <tag> --verify-tag --notes-file
RELEASE-NOTES.md`, uploading only the versioned release assets. Verify the
published target commit, asset names and checksums. Do not relabel an old
Windows/macOS binary as the new version.
