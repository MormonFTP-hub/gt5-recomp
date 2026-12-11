# A texture pack from a zip, into GT5\textures\replace\<name> (the launcher's Mods page: Install a texture pack).
# The game reads every picture in textures\replace and the folders in it, by the names it dumps them with
# (PS3_TEX_DUMP=1 writes them to textures\dump); a pack moved to textures\off is kept but not used. DirectX 12 and
# Vulkan on Windows; not the Linux build.
#   powershell -ExecutionPolicy Bypass -File add_texpack.ps1 <pack.zip> [-Gt5 <GT5 folder>]
param([Parameter(Mandatory = $true, Position = 0)][string]$Zip, [string]$Gt5 = "")
$ErrorActionPreference = "Stop"
if (-not $Gt5) { $Gt5 = Split-Path -Parent $PSScriptRoot }
function Fail([string]$m) { Write-Output $m; exit 1 }

if (-not (Test-Path -LiteralPath $Zip -PathType Leaf)) { Fail "There's no file $Zip" }
$name = ([IO.Path]::GetFileNameWithoutExtension($Zip) -replace '[^\w\-. ()]+', '_').Trim(' ', '.')
if (-not $name) { $name = "pack" }
$replace = Join-Path $Gt5 "textures\replace"
$dest = Join-Path $replace $name
if ((Test-Path -LiteralPath $dest) -or (Test-Path -LiteralPath (Join-Path $Gt5 "textures\off\$name"))) {
    Fail "A pack named $name is already there: remove it first (Mods page, Open the textures folder)"
}
$tmp = Join-Path $Gt5 "textures\.adding"
if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force }
New-Item -ItemType Directory -Force $tmp | Out-Null
Write-Output "Unpacking $([IO.Path]::GetFileName($Zip))..."
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    # ExtractToDirectory refuses names that would land outside the folder.
    [IO.Compression.ZipFile]::ExtractToDirectory($Zip, $tmp)
} catch {
    Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
    Fail "This isn't a zip that can be read: $($_.Exception.Message)"
}
# A zip with one folder at the top: that folder is the pack.
$top = @(Get-ChildItem -LiteralPath $tmp -Force)
$src = $tmp
if ($top.Count -eq 1 -and $top[0].PSIsContainer) { $src = $top[0].FullName }
$files = @(Get-ChildItem -LiteralPath $src -Recurse -File | Where-Object { $_.Extension -in @(".dds", ".png") })
if ($files.Count -eq 0) {
    Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
    Fail "This zip has no texture files (.dds or .png) in it"
}
New-Item -ItemType Directory -Force $replace | Out-Null
Move-Item -LiteralPath $src -Destination $dest
if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue }
Write-Output "Added $name ($($files.Count) texture files): used the next time the game starts (DirectX 12)."
exit 0
