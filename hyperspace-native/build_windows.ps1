param([string]$Workspace = (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)))
$ErrorActionPreference = 'Stop'
$ff = (Resolve-Path (Split-Path -Parent $PSScriptRoot)).Path
$root = (Resolve-Path $Workspace).Path
$sdk = Join-Path $root 'OpenXR-SDK'
$prefix = Join-Path $root 'xr-install'
function Check { if ($LASTEXITCODE -ne 0) { throw "Command failed: $LASTEXITCODE" } }
if (!(Test-Path "$sdk/CMakeLists.txt")) { throw 'Clone OpenXR-SDK at revision 24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8 first.' }
$revision = git -C $sdk rev-parse HEAD
Check
if ($revision -ne '24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8') { throw "Incorrect OpenXR SDK revision: $revision" }
cmake -S $sdk -B "$root/xr-build" -A x64 -DCMAKE_INSTALL_PREFIX="$prefix" -DBUILD_TESTS=OFF -DBUILD_API_LAYERS=OFF
Check
cmake --build "$root/xr-build" --config Release --target install
Check
cmake -S "$ff/hyperspace-native/openxr" -B "$root/presenter-build" -A x64 -DCMAKE_PREFIX_PATH="$prefix"
Check
cmake --build "$root/presenter-build" --config Release
Check
$dist = Join-Path $ff 'obj-hyperspace/dist/bin'
if (!(Test-Path $dist)) { throw 'Run mach bootstrap and mach build in the Firefox tree first.' }
Copy-Item "$root/presenter-build/Release/hyperspace-xr.exe" $dist -Force
$dll = Get-ChildItem $prefix -Recurse -Filter openxr_loader.dll | Select-Object -First 1
if ($dll) { Copy-Item $dll.FullName $dist -Force }
Write-Host 'Presenter installed. Use a new development profile.'
