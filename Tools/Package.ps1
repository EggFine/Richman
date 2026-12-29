# Run from the repository root after cmake --install.
param(
    [string]$BuildDir = "out/build/release",
    [string]$Install = "out/Richman-win64",
    [string]$Output = "out/packages"
)
$ErrorActionPreference = 'Stop'
$cache = Join-Path $BuildDir 'CMakeCache.txt'
$version = (Select-String -LiteralPath $cache -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(.+)$').Matches[0].Groups[1].Value
if ($env:GITHUB_REF_TYPE -eq 'tag' -and $env:GITHUB_REF_NAME -ne "v$version") {
    throw "Expected a release tag of v$version"
}
$notes = "Docs/Releases/v$version.md"
New-Item -ItemType Directory -Path $Output -Force | Out-Null
$archive = Join-Path $Output 'Richman-win64.zip'
Compress-Archive -LiteralPath $Install -DestinationPath $archive -CompressionLevel Optimal -Force

# Validate the bytes that will be published, from a directory outside the install tree.
$check = Join-Path 'out' ("Package check " + [guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $archive -DestinationPath $check
$game = Join-Path $check 'Richman-win64'
foreach ($item in @('Richman.exe','Play.txt','Assets/Seaside.png','Assets/Skyliner.gltf','Assets/Harbor.glb','Assets/Title.png','Assets/Table.ttf',
    'Assets/Marina.ogg','Assets/Arcade.ogg','Assets/Express.ogg','Assets/Lagoon.ogg',
    'Assets/Tap.wav','Assets/Roll.wav','Assets/Build.wav','Assets/Win.wav','Assets/Loss.wav',
    'Licenses/bEngine.txt','Licenses/bEngine-NOTICE.txt','Licenses/Noto-OFL.txt','Licenses/cgltf.txt','Licenses/Richman.txt')) {
    if (!(Test-Path -LiteralPath (Join-Path $game $item) -PathType Leaf)) { throw "Missing $item" }
}
$frame = Join-Path $check 'menu.png'
& (Join-Path $game 'Richman.exe') --smoke-test $frame | Out-Host
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $frame -PathType Leaf)) { throw 'Installed game failed to start' }
$city = Join-Path $check 'city.png'
& (Join-Path $game 'Richman.exe') --smoke-city $city | Out-Host
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $city -PathType Leaf)) { throw 'Installed city failed to start' }
$guide = Join-Path $check 'guide.png'
& (Join-Path $game 'Richman.exe') --smoke-guide $guide | Out-Host
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $guide -PathType Leaf)) { throw 'Installed tutorial failed to start' }
$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText((Join-Path $Output 'SHA256SUMS.txt'), "$hash  Richman-win64.zip" + [char]10)
if (Test-Path -LiteralPath $notes) {
    Copy-Item -LiteralPath $notes -Destination (Join-Path $Output 'Release.md') -Force
} elseif ($env:GITHUB_REF_TYPE -eq 'tag') {
    throw "Missing release notes in $notes"
}
Write-Output "Verified Richman v$version for Windows x64 ($hash)"
