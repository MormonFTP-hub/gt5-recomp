# Runs the build for build.cmd (inside its Visual Studio environment) and recovers from a crashed or
# damaged compile, which heavy parallel builds do now and then, especially on some 13th/14th-gen Intel
# CPUs: a compiler crash leaves no object and is simply redone; a damaged object (the link then fails
# with undefined "llvm." symbols) is deleted so it gets compiled again. Each retry halves the jobs.
#   build_run.ps1 -Jobs <n> [targets...]      (the whole output also goes to build\last_build.log; 0: as many as this PC can)
param([int]$Jobs = 0, [Parameter(ValueFromRemainingArguments = $true)][string[]]$Targets)
$build = Join-Path (Split-Path $PSScriptRoot -Parent) "build"
$log = Join-Path $build "last_build.log"

# The compiler's warnings go to build\last_build.log (the whole output, as before) but not to the screen, and so not
# into the update window's GT5\logs\update.log: the runtime's -Wall is clang-cl's /Wall (every warning clang has), some
# 15,000 warnings and 40,000 lines of source excerpts in a full runtime build. A warning's excerpt lines, its notes and
# its "In file included from" lines go with it; errors with all of theirs, ninja's [n/total] lines and every other line
# are shown as before. GT5_BUILD_WARNINGS=1 shows the warnings too.
$showWarnings = $env:GT5_BUILD_WARNINGS -and $env:GT5_BUILD_WARNINGS -ne "0"
function Select-BuildLines {
    begin { $drop = $false; $inc = New-Object System.Collections.Generic.List[string]; $left = 0 }
    process {
        $l = [string]$_
        if ($showWarnings) { $l; Get-BuildPart $l; return }
        if ($l.StartsWith("In file included from ")) { $inc.Add($l); return }
        if ($l.StartsWith("clang-cl: warning: ")) { $drop = $true; $left++; return }   # e.g. an option it ignores
        if ($l -match '(\(\d+,\d+\)|:\d+:\d+): (warning|note|error|fatal error):') {
            $kind = $Matches[2]
            if ($kind -eq "warning") { $drop = $true; $left++ } elseif ($kind -ne "note") { $drop = $false }
            if ($drop) { $inc.Clear(); return }
        }
        elseif ($l -match '^\s*\d*\s*\|') { if ($drop) { return } }                  # a source excerpt line
        elseif ($l -match '^\d+ warnings? generated\.$') { $drop = $false; return }   # (not when errors are counted too)
        else { $drop = $false }
        foreach ($x in $inc) { $x }
        $inc.Clear()
        $l
        Get-BuildPart $l
    }
    end {
        foreach ($x in $inc) { $x }
        if ($left -gt 0) { "($left compiler warnings are not shown here; build\last_build.log has the whole output.)" }
    }
}

# Processors this PC's check found calculating wrongly are left out of the compiler too, also in a build started by
# hand (the install's pc-check.ps1 says why). When the build stops the way a wrong calculation makes it stop (a
# compiler crash, a damaged object), the processors are checked again before the next try.
$base = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$pcCheck = Join-Path $base "pc-check.ps1"
$pcPy = Join-Path $base "venv\Scripts\python.exe"
if (-not (Test-Path -LiteralPath $pcPy)) { $pcPy = Join-Path $base "tools\python\python.exe" }
$pcAgain = $false
if (Test-Path -LiteralPath $pcCheck) {
    . $pcCheck
    $pcNote = Use-KnownGoodProcessors -Base $base
    if ($pcNote) { Write-Host $pcNote }
}

# How far the build is by the time its steps take, for whoever shows it: "GT5_BUILD <percent> compile", and "link"
# once only gt5.exe is left. ninja's own [n/total] counts files, and the game's own code, a minute a file, comes last:
# at 90 of 100 files half of the time is still to come. The steps are ninja's dry run (told the build file by its full
# path it doesn't set the build up again first, which a dry run would stop at), their seconds update_estimate.py's.
$plan = @{}; $planDone = 0.0; $planSaid = -1.0; $planOver = -1
function Read-Plan([int]$j, [string]$t) {
    $plan.Clear(); $script:planOver = -1
    $est = Join-Path $PSScriptRoot "update_estimate.py"
    if (-not (Test-Path -LiteralPath $pcPy) -or -not (Test-Path -LiteralPath $est)) { return }
    try {
        foreach ($l in @(cmd /c "cmake --build `"$build`"$t -- -n -f `"$build\build.ninja`" 2>nul | `"$pcPy`" -I `"$est`" plan --jobs $j 2>nul")) {
            $i = "$l".IndexOf("`t"); if ($i -lt 1) { continue }
            $k = "$l".Substring($i + 1)
            $plan[$k] = [double]$plan[$k] + [double]::Parse("$l".Substring(0, $i), [Globalization.CultureInfo]::InvariantCulture)
        }
    } catch { $plan.Clear() }
    $global:LASTEXITCODE = 0
    if (-not $plan.Count) { return }
    Send-Part "compile" 0
    # One long step (cmake\ppu_fast.cmake) keeps nearly all others waiting and says nothing meanwhile: how much of the
    # build it is, so that whoever shows this goes on by the time until its line comes.
    $k = @($plan.Keys -like "Preparing the game code*")
    if ($k.Count) {
        $all = $planDone; foreach ($v in $plan.Values) { $all += $v }
        "GT5_BUILD_AHEAD $((100 * $plan[$k[0]] / [math]::Max(0.001, $all)).ToString('0.0', [Globalization.CultureInfo]::InvariantCulture))"
    }
}
function Send-Part([string]$what, [double]$pct) {
    if ($pct -lt $script:planSaid) { $pct = $script:planSaid }
    $script:planSaid = $pct
    "GT5_BUILD $($pct.ToString('0.0', [Globalization.CultureInfo]::InvariantCulture)) $what"
}
function Get-BuildPart([string]$l) {
    if (-not $plan.Count -or $l -notmatch '^\[(\d+)/(\d+)\] (.+)$') { return }
    $n = [int]$Matches[1]; $of = [int]$Matches[2]; $k = $Matches[3]
    if (-not $plan.ContainsKey($k)) { return }
    # ninja's total has a few steps of its own that never come ("[260/263] Linking" is the last one).
    if ($script:planOver -lt 0) { $script:planOver = [math]::Max(0, $of - $n + 1 - $plan.Count) }
    $left = [math]::Max(1, $of - $n - $script:planOver)
    $script:planDone += $plan[$k]; $plan.Remove($k)
    if (-not $plan.Count) { return }
    $rest = 0.0; foreach ($v in $plan.Values) { $rest += $v }
    # Steps whose source came out as it was are dropped from ninja's count: so is their part of what is left.
    $rest *= [math]::Min(1.0, [double]$left / $plan.Count)
    $pct = [math]::Min(99.5, 100 * $script:planDone / [math]::Max(0.001, $script:planDone + $rest))
    if ($left -eq 1 -and @($plan.Keys -like "*gt5.exe").Count) { Send-Part "link" $pct }
    elseif ($pct -ge $script:planSaid + 0.2) { Send-Part "compile" $pct }
}

# How many compilers at once: one per thread, as far as the memory goes. A compiler takes about 0.4 GB for a file of the
# game's code and 1 GB for the biggest SPU job, of which there is one; with debug information in that code (a build folder
# from before, GT5_GEN_DEBUG in CMakeLists.txt) it is twice as much. 3.2 GB stay with Windows and what is open beside.
# scripts\update_estimate.py (pc_facts) and GT5-Installer.bat reckon the same way.
function Get-BuildJobs {
    $threads = [math]::Max(1, [Environment]::ProcessorCount)
    try { $gb = [double](Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB } catch { return [math]::Min($threads, 4) }
    $j = [int][math]::Floor($gb / 2)
    if (Select-String -LiteralPath (Join-Path $build "CMakeCache.txt") -Pattern '^GT5_GEN_DEBUG_NOW:INTERNAL=none$' -Quiet -ErrorAction SilentlyContinue) {
        $j = [math]::Max($j, [int][math]::Floor(($gb - 3.2) / 0.65))
    }
    return [math]::Max(1, [math]::Min($threads, $j))
}

function Invoke-Build([int]$j) {
    $t = if ($Targets) { " --target " + ($Targets -join " ") } else { "" }
    # CMake's own part first, when the list of source files changed: the build file still names the files that have gone,
    # and the dry run would stop at them.
    cmd /c "cmake --build `"$build`" --target build.ninja 2>&1" | Tee-Object -FilePath $log |
        Where-Object { "$_" -notmatch '^ninja: no work to do|\] Re-checking globbed' } | Out-Host
    if ($LASTEXITCODE) { return $LASTEXITCODE }
    if ($j -lt 1) {      # (after CMake's part, which decides on the debug information)
        $j = Get-BuildJobs
        $script:Jobs = $j
        Write-Host "Building with $j parallel jobs (set GT5_JOBS to change)."
    }
    Read-Plan $j $t | Out-Host
    cmd /c "cmake --build `"$build`" -j $j$t 2>&1" | Tee-Object -FilePath $log -Append | Select-BuildLines | Out-Host
    return $LASTEXITCODE
}

# Objects the linker found calling "llvm.*" (compiler-internal names): written damaged, so delete them.
function Remove-DamagedObjects {
    $bad = @{}; $inLlvm = $false
    foreach ($l in (Get-Content -LiteralPath $log -ErrorAction SilentlyContinue)) {
        if ($l -match 'error: undefined symbol: (\S+)') { $inLlvm = $Matches[1].StartsWith("llvm.") }
        elseif ($inLlvm -and $l -match '>>>\s+(\S+\.obj):') { $bad[$Matches[1]] = $true }
    }
    foreach ($o in $bad.Keys) {
        $p = Join-Path $build $o
        if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force; Write-Host "  removed damaged $o (it will be compiled again)" }
    }
}

# A GT5\spu from an older version may have a closed permission list ("Access is denied" from ninja).
& (Join-Path $PSScriptRoot "fix_spu_access.ps1")
if ($LASTEXITCODE -ne 0) { exit 1 }
# The game's data: joins a GT.VOL split by a FAT32 dump, and says when it's missing (the build itself
# doesn't need it, so this never stops the build).
& (Join-Path $PSScriptRoot "fix_game_files.ps1")
$global:LASTEXITCODE = 0
# After a good build: Microsoft's Visual C++ runtime files beside gt5.exe from the compiler's own redistributable, so
# the game starts on a PC without (or with an old) Visual C++ Redistributable (copy_vcrt.ps1; it never stops the
# build), then the launcher (GT5Launcher.exe in the install folder), rebuilt with every update.
function Exit-Built {
    if (-not $Targets -or $Targets -contains "gt5") {
        try { & (Join-Path $PSScriptRoot "copy_vcrt.ps1") } catch { Write-Host "Visual C++ runtime: nothing was copied ($($_.Exception.Message))." }
        $global:LASTEXITCODE = 0
    }
    $lb = Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) "launcher\build-launcher.ps1"
    if ((-not $Targets -or $Targets -contains "gt5") -and (Test-Path $lb)) { & $lb }
    exit 0
}
if ($Jobs -ge 1) { Write-Host "Building with $Jobs parallel jobs (set GT5_JOBS to change)." }
if ((Invoke-Build $Jobs) -eq 0) { Exit-Built }
if ($Jobs -lt 1) { $Jobs = Get-BuildJobs }       # (it stopped in CMake's part)
# Up to four retries: the linker names only a few files per error, so damaged objects surface one at a time.
foreach ($try in 1..4) {
    $Jobs = [math]::Max(1, [int][math]::Floor($Jobs / 2))
    Write-Host ""
    Write-Host "The build stopped. Trying again with $Jobs parallel jobs; it carries on where it stopped..." -ForegroundColor Yellow
    if (-not $pcAgain -and (Get-Command Test-WrongCalculation -ErrorAction SilentlyContinue) -and
        (Test-WrongCalculation -Lines @(Get-Content -LiteralPath $log -ErrorAction SilentlyContinue))) {
        $pcAgain = $true
        Write-Host "The compiler crashed or wrote a damaged file: checking the processors first (under a minute)." -ForegroundColor Yellow
        $pcNote = Use-GoodProcessors -Base $base -Py $pcPy -Again
        if ($pcNote) { Write-Host $pcNote -ForegroundColor Yellow }
    }
    Remove-DamagedObjects
    if ((Invoke-Build $Jobs) -eq 0) { Exit-Built }
}
exit 1
