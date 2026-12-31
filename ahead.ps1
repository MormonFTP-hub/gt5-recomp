# The part of a first install that needs no compiler, done while GT5-Installer.bat still downloads the compiler tools
# (10 to 30 minutes in which the PC had nothing to do): the game is copied, and its code converted (setup.ps1 -Convert).
# The installer starts this without a window, right after the port's own Python is there, and comes back to it in its
# own steps 4 to 6: they wait for what is under way here and do themselves whatever this didn't get done. So nothing
# here is ever a stop, and nothing here talks to the player.
#   powershell -ExecutionPolicy Bypass -File ahead.ps1 -Base <install folder> [-Src <PS3_GAME to copy>] -Parent <process id>
# What it leaves in .gt5\ahead: copy.pid (robocopy's process), copied.txt and converted.txt (the exit code, once that
# part has ended), setup.log (what setup.ps1 said).
param([Parameter(Mandatory = $true)][string]$Base, [string]$Src = "", [int]$Parent = 0)
$ErrorActionPreference = "Continue"
# setup.ps1 and the tools write UTF-8 into the log, as they do for the installer (the console here is this script's own).
try { [Console]::OutputEncoding = New-Object Text.UTF8Encoding($false) } catch { }
$gt5 = Join-Path $Base "GT5"
$dst = Join-Path $gt5 "vfs\PS3_GAME"
$elf = Join-Path $gt5 "input\EBOOT.elf"
$dir = Join-Path $Base ".gt5\ahead"
$jobs = @()

function Write-Mark([string]$name, [string]$text) { try { [IO.File]::WriteAllText((Join-Path $dir $name), $text) } catch { } }
# A path as one argument: a backslash before the closing quote would escape it.
function Get-Arg([string]$p) { return '"' + ($p -replace '(\\+)$', '$1$1') + '"' }
function Start-Quiet([string]$exe, [string]$arguments, [string]$log) {
    # An empty input: a question nobody can see here ends at once instead of waiting for ever.
    $p = Start-Process -FilePath $exe -ArgumentList $arguments -NoNewWindow -PassThru -RedirectStandardInput (Join-Path $dir "nothing") -RedirectStandardOutput $log -RedirectStandardError "$log.err"
    $null = $p.Handle          # (without it Windows PowerShell never learns the exit code)
    return $p
}
function Stop-All {
    foreach ($j in $script:jobs) { if (-not $j.P.HasExited) { & taskkill.exe /T /F /PID $j.P.Id 2>&1 | Out-Null } }
}

New-Item -ItemType Directory -Force $dir, (Split-Path $elf) | Out-Null
Remove-Item -Path (Join-Path $dir "*") -Force -ErrorAction SilentlyContinue
[IO.File]::WriteAllText((Join-Path $dir "nothing"), "")
$switches = "/R:1 /W:1 /NFL /NDL /NJH /NJS /NP"
if ($Src) {
    # The executable first: the conversion needs nothing else of the game. One of another game picked before goes.
    Remove-Item -LiteralPath $elf -Force -ErrorAction SilentlyContinue
    $p = Start-Quiet "robocopy.exe" "$(Get-Arg (Join-Path $Src 'USRDIR')) $(Get-Arg (Join-Path $dst 'USRDIR')) EBOOT.BIN $switches" (Join-Path $dir "first.log")
    $p.WaitForExit()
    $p = Start-Quiet "robocopy.exe" "$(Get-Arg $Src) $(Get-Arg $dst) /E /MT:8 $switches" (Join-Path $dir "copy.log")
    Write-Mark "copy.pid" "$($p.Id)"
    $jobs += @{ P = $p; Mark = "copied.txt" }
}
$bin = Join-Path $dst "USRDIR\EBOOT.BIN"
if (-not (Test-Path -LiteralPath $elf) -and (Test-Path -LiteralPath $bin)) {
    # Not locked (a dump that was decrypted): used as it is, as the installer does; setup.ps1 unlocks any other.
    try {
        $b = New-Object byte[] 4; $f = [IO.File]::OpenRead($bin); [void]$f.Read($b, 0, 4); $f.Dispose()
        if (($b -join ",") -eq "127,69,76,70") { Copy-Item -LiteralPath $bin -Destination "$elf.tmp" -Force -ErrorAction Stop; Move-Item -LiteralPath "$elf.tmp" -Destination $elf -Force }
    } catch { }
}
$setup = Join-Path $Base "setup.ps1"
$p = Start-Quiet (Join-Path $PSHOME "powershell.exe") "-NoProfile -ExecutionPolicy Bypass -File $(Get-Arg $setup) -Convert" (Join-Path $dir "setup.log")
$jobs += @{ P = $p; Mark = "converted.txt" }

while ($true) {
    $left = 0
    foreach ($j in $jobs) {
        if (-not $j.P.HasExited) { $left++; continue }
        if ($j.Mark) { $j.P.WaitForExit(); Write-Mark $j.Mark "$($j.P.ExitCode)"; $j.Mark = "" }
    }
    if ($left -eq 0) { break }
    # The installer has gone (closed, crashed): this doesn't go on behind the player's back.
    if ($Parent -gt 0 -and -not (Get-Process -Id $Parent -ErrorAction SilentlyContinue)) { Stop-All; exit 1 }
    Start-Sleep -Milliseconds 400
}
exit 0
