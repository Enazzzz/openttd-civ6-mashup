# Launch the locally built OpenTTD against the CMake build data dirs.
# Working directory is build/ so baseset, lang, ai, and game resolve correctly.

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build"
$exe = Join-Path $build "RelWithDebInfo\openttd.exe"

if (-not (Test-Path $exe)) {
	Write-Error "Missing $exe — build first:`n  cmake --build build --config RelWithDebInfo"
}

# Keep BinaryDir data in sync with the shared build outputs (lang/baseset/ai/game).
foreach ($d in @("ai", "game", "lang", "baseset")) {
	$src = Join-Path $build $d
	$dst = Join-Path $build "RelWithDebInfo\$d"
	if (Test-Path $src) {
		New-Item -ItemType Directory -Path $dst -Force | Out-Null
		Copy-Item "$src\*" -Destination $dst -Recurse -Force -ErrorAction SilentlyContinue
	}
}

Start-Process -FilePath $exe -WorkingDirectory $build
Write-Host "Started OpenTTD from $exe (cwd=$build)"
