# jobs_plan.ps1: the build's job counts when the lifted PPU files have a job pool of their own (GT5_HEAVY_JOBS,
# opt-in; GT5\CMakeLists.txt). Prints "<jobs> <heavy>": ninja's job count and the pool's depth.
#
#   -Heavy auto   from this PC's memory and threads (the default)
#   -Heavy <n>    the pool's depth as given; the job count from memory as below
#
# A lifted PPU file takes about $HeavyGB of memory to compile, any other file about $LightGB; the build keeps
# $ReserveGB for Windows and what is open beside it. The pool gets as many lifted files as fit next to two other
# jobs; the other jobs fill what memory is left, up to one per thread. GT5_JOBS still sets the job count outright.
# The two sizes are first figures (GT5_HEAVY_GB, GT5_LIGHT_GB change them): measure them on a real build with
# overhaul\install\tools\mem_watch.ps1 before turning this on for players.
param([string]$Heavy = "auto")
$ErrorActionPreference = "Stop"
function Get-Number([string]$v, [double]$otherwise) {
    $d = 0.0
    if ($v -and [double]::TryParse($v, [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref]$d) -and $d -gt 0) { return $d }
    return $otherwise
}
try {
    $threads = [Environment]::ProcessorCount
    $ramGB = [double](Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB
    $HeavyGB = Get-Number $env:GT5_HEAVY_GB 1.5
    $LightGB = Get-Number $env:GT5_LIGHT_GB 0.5
    $ReserveGB = 2.0
    $free = [math]::Max(1.0, $ramGB - $ReserveGB)
    if ($Heavy -match '^\d+$' -and [int]$Heavy -gt 0) { $h = [int]$Heavy }
    else { $h = [int][math]::Floor(($free - 2 * $LightGB) / $HeavyGB) }
    $h = [math]::Max(1, [math]::Min($threads, $h))
    $j = $h + [int][math]::Floor([math]::Max(0.0, $free - $h * $HeavyGB) / $LightGB)
    if ("$env:GT5_JOBS" -match '^\d+$' -and [int]$env:GT5_JOBS -gt 0) { $j = [int]$env:GT5_JOBS }
    $j = [math]::Max($h, [math]::Min($threads, $j))
    "$j $h"
} catch {
    "0 0"
}
