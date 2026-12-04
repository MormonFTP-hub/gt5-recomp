# Installs (or removes) a GT5 game mod that comes as a zip of PDIPFS files, such as the GT5 Master Mod:
#   powershell -ExecutionPolicy Bypass -File GT5\scripts\install_mod.ps1 <mod.zip> [-Gt5 <GT5 folder>]
#   powershell -ExecutionPolicy Bypass -File GT5\scripts\install_mod.ps1 -Remove   [-Gt5 <GT5 folder>]
#   powershell -ExecutionPolicy Bypass -File GT5\scripts\install_mod.ps1 -Addon <name> [-Zip <mod.zip>] [-Off]
# (The launcher's Help page has a button for it; the Mods page has the add-on's tick.)
#
# Such a mod is a PDIPFS folder whose files go over the game's own update data, here
# GT5\hdd0\game\<title ID>\USRDIR\PDIPFS (on a PS3 or in RPCS3: dev_hdd0\game\<title ID>\USRDIR\PDIPFS).
# This copies them there straight from the zip. Nothing in the zip is run, and nothing else in it is used.
#
# - The mod has to fit the game: the Master Mod needs game update 2.11 exactly, and its zip for the same
#   release (Europe BCES00569, North America BCUS98114 ...), as the game's files are locked per release.
#   A zip that brings the game's original files (the Master Mod's PDIPFS_ORIGINAL folder) is checked against
#   the installed game before anything is copied; one that doesn't fit is refused.
# - Every game file the mod replaces is kept in USRDIR\PDIPFS_before_mod, and USRDIR\mod_installed.txt lists
#   what was added and replaced, so -Remove puts the game back exactly. Installing another mod (or a newer
#   version of the same one) into a game first removes the one that is there.
# - A Master Mod copied into the game by hand (its own guide's way) is replaced too: the same version is still
#   recognised by its files, an older one by the zip's name (the game's ID and update in it, as the mod's own
#   downloads are named); the zip's originals are what Remove puts back. master_mod.ps1 downloads the newest
#   Master Mod for the game and runs this.
# - A save made with a mod may not load without it (cars and tracks the game doesn't have).
# - Add-ons: a folder beside the mod's PDIPFS with a PDIPFS of its own (the Master Mod's Debug_Cam_Addon) goes over
#   the installed mod when asked for, as the mod's own guide says. Installing the mod keeps the zip's add-ons in
#   USRDIR\mod_addons\<name> (for a mod installed before that, -Zip names the mod's zip to take them from).
#   -Addon <name> puts one on: the mod's files it replaces are kept in USRDIR\PDIPFS_before_addon, and
#   USRDIR\addon_installed.txt lists what it added and replaced; -Addon <name> -Off puts the mod's own files back.
#   Removing or replacing the mod takes its add-on off first.
param([Parameter(Position = 0)][string]$Zip = "", [switch]$Remove, [string]$Gt5 = "", [string]$Addon = "", [switch]$Off)
$ErrorActionPreference = "Stop"
if (-not $Gt5) { $Gt5 = Split-Path $PSScriptRoot -Parent }

function Say([string]$s, [string]$c = "Gray") { Write-Host $s -ForegroundColor $c }
function Fail([string]$s) { Say $s Yellow; exit 2 }
function Same([byte[]]$a, [byte[]]$b) {
    if ($null -eq $a -or $null -eq $b -or $a.Length -ne $b.Length) { return $false }
    for ($i = 0; $i -lt $a.Length; $i++) { if ($a[$i] -ne $b[$i]) { return $false } }
    return $true
}
function Read-Sfo([string]$path) {
    try { $b = [IO.File]::ReadAllBytes($path) } catch { return $null }
    if ($b.Length -lt 20 -or $b[1] -ne 0x50 -or $b[2] -ne 0x53 -or $b[3] -ne 0x46) { return $null }
    $keyT = [BitConverter]::ToUInt32($b, 8); $dataT = [BitConverter]::ToUInt32($b, 12)
    $n = [BitConverter]::ToUInt32($b, 16); $r = @{}
    for ($i = 0; $i -lt $n; $i++) {
        $e = 20 + $i * 16
        if ($e + 16 -gt $b.Length) { break }
        $ko = [BitConverter]::ToUInt16($b, $e); $fmt = [BitConverter]::ToUInt16($b, $e + 2)
        $len = [BitConverter]::ToUInt32($b, $e + 4); $do = [BitConverter]::ToUInt32($b, $e + 12)
        $k = ""; $p = $keyT + $ko
        while ($p -lt $b.Length -and $b[$p] -ne 0) { $k += [char]$b[$p]; $p++ }
        if ($dataT + $do + $len -gt $b.Length) { continue }
        if ($fmt -ne 0x0404) { $r[$k] = [Text.Encoding]::UTF8.GetString($b, $dataT + $do, $len).TrimEnd([char]0) }
    }
    return $r
}
function Game-Ver([string]$dir) {
    $s = Read-Sfo (Join-Path $dir "PARAM.SFO")
    if ($s -and $s["APP_VER"]) { return ([string]$s["APP_VER"]).Trim().TrimStart("0") }
    return ""
}
# The save as it is now, kept as a zip in GT5\save_backups before a mod goes on or comes off (a save made with a mod
# may not load without it). save_backup.py does it and keeps the newest 10 of these; a failure here stops nothing.
function Keep-Save([string]$why) {
    try {
        $tool = Join-Path $PSScriptRoot "save_backup.py"
        $py = Join-Path (Split-Path $Gt5 -Parent) "venv\Scripts\python.exe"
        if (-not (Test-Path -LiteralPath $tool) -or -not (Test-Path -LiteralPath $py)) { return }
        $out = & $py $tool backup --auto --reason $why --gt5 $Gt5 2>$null
        if ($LASTEXITCODE -eq 0 -and $out) { Say "  $(@($out)[-1])" }
    } catch { }
}

# ---- The game folders in GT5\hdd0(one per release that was installed or updated here) ----------------------
$gameRoot = Join-Path $Gt5 "hdd0\game"
$games = @()
if (Test-Path -LiteralPath $gameRoot) {
    $games = @(Get-ChildItem -LiteralPath $gameRoot -Directory | Where-Object {
        $_.Name -match '^[A-Z]{4}\d{5}$' -and (Test-Path -LiteralPath (Join-Path $_.FullName "USRDIR\PDIPFS")) })
}

# Puts back the mod's own files an add-on replaced and deletes what it added, from its list. Returns the number of
# files handled, -1 when no add-on is on.
function Remove-Addon([string]$usr) {
    $list = Join-Path $usr "addon_installed.txt"
    if (-not (Test-Path -LiteralPath $list)) { return -1 }
    $keep = Join-Path $usr "PDIPFS_before_addon"
    $pd = Join-Path $usr "PDIPFS"
    $n = 0; $missing = @()
    foreach ($l in [IO.File]::ReadAllLines($list)) {
        if ($l.Length -lt 3 -or ($l[0] -ne '+' -and $l[0] -ne '*')) { continue }
        $rel = $l.Substring(2).Trim()
        if (-not $rel -or $rel.Contains("..") -or [IO.Path]::IsPathRooted($rel)) { continue }
        $dst = Join-Path $pd $rel
        if ($l[0] -eq '*') {
            $old = Join-Path $keep $rel
            # The mod's own copy is gone (the folder deleted by hand, say): the add-on's file stays for now and the rest
            # goes on, so turning it off, removing the mod or installing it again still works (both put that file right).
            if (-not (Test-Path -LiteralPath $old)) { $missing += $rel; continue }
            Copy-Item -LiteralPath $old -Destination $dst -Force
        } elseif (Test-Path -LiteralPath $dst) { Remove-Item -LiteralPath $dst -Force }
        $n++
    }
    if ($missing.Count) {
        Say "  note: the mod's own copy of $($missing.Count) file(s) wasn't in PDIPFS_before_addon ($($missing[0])$(if ($missing.Count -gt 1) { ', ...' })), so the add-on's copy stays there. Installing the mod again puts the mod's own back; removing the mod puts the game's own back." Yellow
    }
    # The list first: without it nothing points at the folder, so a stop between the two leaves no add-on "on".
    Remove-Item -LiteralPath $list -Force
    Remove-Item -LiteralPath $keep -Recurse -Force -ErrorAction SilentlyContinue
    return $n
}

# Puts back what a mod replaced and deletes what it added, from its list. Returns the number of files handled.
function Remove-Mod([string]$usr) {
    $list = Join-Path $usr "mod_installed.txt"
    $keep = Join-Path $usr "PDIPFS_before_mod"
    $pd = Join-Path $usr "PDIPFS"
    # Its add-on first, so the files below are the mod's own again.
    $null = Remove-Addon $usr
    $n = 0
    foreach ($l in [IO.File]::ReadAllLines($list)) {
        if ($l.Length -lt 3 -or ($l[0] -ne '+' -and $l[0] -ne '*')) { continue }
        $rel = $l.Substring(2).Trim()
        if (-not $rel -or $rel.Contains("..") -or [IO.Path]::IsPathRooted($rel)) { continue }
        $dst = Join-Path $pd $rel
        if ($l[0] -eq '*') {
            $old = Join-Path $keep $rel
            if (-not (Test-Path -LiteralPath $old)) { Fail "The game's own copy of PDIPFS\$rel is missing from PDIPFS_before_mod: nothing more was changed. Install the game update again to put the game back." }
            Copy-Item -LiteralPath $old -Destination $dst -Force
        } elseif (Test-Path -LiteralPath $dst) { Remove-Item -LiteralPath $dst -Force }
        $n++
    }
    Remove-Item -LiteralPath $keep -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath (Join-Path $usr "mod_addons") -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $list -Force
    return $n
}

# The add-ons in a mod's zip: { name = { rel = entry } }, from the folders beside the mod's PDIPFS ($parent: the path
# above it in the zip, "" at the top) that have a PDIPFS of their own.
function Zip-Addons($entries, [string]$parent) {
    $r = @{}; $bad = @{}
    foreach ($e in $entries) {
        $n = $e.FullName.Replace('\', '/')
        if (-not $e.Name -or -not $n.StartsWith($parent)) { continue }
        $parts = $n.Substring($parent.Length).Split('/')
        if ($parts.Length -lt 3 -or $parts[1] -ne "PDIPFS" -or $parts[0] -eq "PDIPFS" -or $parts[0] -eq "PDIPFS_ORIGINAL") { continue }
        if ($parts[0] -notmatch '^[A-Za-z0-9_.\-]+$') { continue }
        $rel = ($parts[2..($parts.Length - 1)]) -join '/'
        # a file name this won't write: the whole add-on is left out
        if ($rel -notmatch '^[A-Za-z0-9_.\-]+(/[A-Za-z0-9_.\-]+)*$' -or $rel.Contains("..")) { $bad[$parts[0]] = $true; continue }
        if (-not $r.ContainsKey($parts[0])) { $r[$parts[0]] = @{} }
        $r[$parts[0]][$rel] = $e
    }
    foreach ($k in @($bad.Keys)) { $r.Remove($k) }
    return $r
}

# Writes a zip's add-on into USRDIR\mod_addons\<name>: its PDIPFS files, and from.txt naming the mod it belongs to.
function Keep-Addon([string]$usr, [string]$name, $files, [string]$modLine) {
    $dir = Join-Path $usr "mod_addons\$name"
    Remove-Item -LiteralPath $dir -Recurse -Force -ErrorAction SilentlyContinue
    foreach ($rel in $files.Keys) {
        $dst = Join-Path $dir ("PDIPFS\" + $rel.Replace('/', '\'))
        New-Item -ItemType Directory -Force (Split-Path $dst -Parent) | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($files[$rel], $dst, $true)
    }
    [IO.File]::WriteAllLines((Join-Path $dir "from.txt"), [string[]]@($modLine))
}

if ($Remove) {
    $done = 0
    foreach ($g in $games) {
        $usr = Join-Path $g.FullName "USRDIR"
        if (-not (Test-Path -LiteralPath (Join-Path $usr "mod_installed.txt"))) { continue }
        $name = ([IO.File]::ReadAllLines((Join-Path $usr "mod_installed.txt")) | Where-Object { $_ -like "mod: *" } | Select-Object -First 1) -replace '^mod: ', ''
        if (-not $done) { Keep-Save "before removing $name" }
        $n = Remove-Mod $usr
        Say "Removed the mod from $($g.Name): $name ($n files; the game's own files are back)." Green
        $done++
    }
    if (-not $done) { Say "No mod is installed here." White }
    exit 0
}

# ---- An add-on of the installed mod, on or off ----------------------------------------------------------------
if ($Addon) {
    if ($Addon -notmatch '^[A-Za-z0-9_.\-]+$' -or $Addon -like "PDIPFS*") { Fail "`"$Addon`" isn't an add-on name this knows." }
    $g = $games | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName "USRDIR\mod_installed.txt") } | Select-Object -First 1
    if (-not $g) {
        if ($Off) { Say "No game mod is installed here, so no add-on is on." White; exit 0 }
        Fail "No game mod is installed here. Install the mod first, then its add-on."
    }
    $usr = Join-Path $g.FullName "USRDIR"
    $modLine = [IO.File]::ReadAllLines((Join-Path $usr "mod_installed.txt")) | Where-Object { $_ -like "mod: *" } | Select-Object -First 1
    $onList = Join-Path $usr "addon_installed.txt"
    $onName = if (Test-Path -LiteralPath $onList) { ([IO.File]::ReadAllLines($onList) | Where-Object { $_ -like "addon: *" } | Select-Object -First 1) -replace '^addon: ', '' } else { "" }
    if ($Off) {
        if ($onName -ne $Addon) { Say "The add-on $Addon isn't on: nothing to change." White; exit 0 }
        $n = Remove-Addon $usr
        Say "Turned the add-on $Addon off: the mod's own files are back ($n files)." Green
        exit 0
    }
    if ($onName -eq $Addon) { Say "The add-on $Addon is on already." Green; exit 0 }

    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    $kept = Join-Path $usr "mod_addons\$Addon"
    $from = Join-Path $kept "from.txt"
    if (-not ((Test-Path -LiteralPath $from) -and ([IO.File]::ReadAllLines($from) | Select-Object -First 1) -eq $modLine)) {
        # A mod installed before its add-ons were kept: they come from the mod's own zip, which has to be the one installed.
        if (-not $Zip) { Fail "The add-on's files aren't here. Installing the mod again keeps them." }
        $Zip = $Zip.Trim('"')
        if (-not (Test-Path -LiteralPath $Zip -PathType Leaf)) { Fail "Not found: $Zip" }
        if ("mod: " + [IO.Path]::GetFileNameWithoutExtension($Zip) -ne $modLine) { Fail "That zip isn't the mod that is installed ($($modLine -replace '^mod: ', '')): nothing was changed." }
        try { $z = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Zip).Path) } catch { Fail "That file isn't a zip that can be read." }
        try {
            $parent = $null
            foreach ($e in @($z.Entries | Where-Object { $_.Name })) {
                $parts = $e.FullName.Replace('\', '/').Split('/')
                $i = [Array]::IndexOf($parts, "PDIPFS")
                if ($i -ge 0 -and $i -lt $parts.Length - 1 -and ($null -eq $parent -or $i -lt $parent.Count)) { $parent = @(if ($i -gt 0) { $parts[0..($i - 1)] }) }
            }
            if ($null -eq $parent) { Fail "That zip has no PDIPFS folder in it, so it isn't a mod this can install." }
            $pfx = if ($parent.Count) { ($parent -join "/") + "/" } else { "" }
            $all = Zip-Addons $z.Entries $pfx
            if (-not $all.ContainsKey($Addon)) { Fail "The mod's zip has no add-on named $Addon." }
            # The installed mod's files the add-on replaces must still be exactly the zip's.
            foreach ($rel in $all[$Addon].Keys) {
                $me = $z.GetEntry($pfx + "PDIPFS/" + $rel)
                if (-not $me) { continue }
                $have = Join-Path $usr ("PDIPFS\" + $rel.Replace('/', '\'))
                if (-not (Test-Path -LiteralPath $have)) { Fail "The installed mod's PDIPFS\$rel is missing: install the mod again, then its add-on." }
                $s = $me.Open(); $m = New-Object IO.MemoryStream
                try { $s.CopyTo($m) } finally { $s.Close() }
                if (-not (Same ([IO.File]::ReadAllBytes($have)) $m.ToArray())) { Fail "The installed mod's files aren't the ones in that zip: install the mod again, then its add-on." }
            }
            Keep-Addon $usr $Addon $all[$Addon] $modLine
        } finally { $z.Dispose() }
    }
    $src = Join-Path $kept "PDIPFS"
    $files = @(Get-ChildItem -LiteralPath $src -Recurse -File -ErrorAction SilentlyContinue)
    if (-not $files) { Fail "The add-on's files aren't here. Installing the mod again keeps them." }
    # Another add-on is on: off first, so what gets kept below is the mod's own files.
    if ($onName) { $null = Remove-Addon $usr; Say "  turned the add-on $onName off first" }
    $pd = Join-Path $usr "PDIPFS"
    $keep = Join-Path $usr "PDIPFS_before_addon"
    $lines = New-Object Collections.Generic.List[string]
    $lines.Add("# Written by install_mod.ps1: the add-on that is on, and what it added (+) and replaced (*) in PDIPFS. -Addon <name> -Off reads this.")
    $lines.Add("addon: $Addon")
    $lines.Add("installed: " + (Get-Date).ToString("yyyy-MM-dd HH:mm"))
    $rels = @()
    foreach ($f in $files) {
        $rel = $f.FullName.Substring($src.Length + 1).Replace('\', '/')
        if ($rel -notmatch '^[A-Za-z0-9_.\-]+(/[A-Za-z0-9_.\-]+)*$') { Fail "The add-on has a file name this won't write ($rel): nothing was changed." }
        $rels += $rel
    }
    $added = 0; $replaced = 0
    foreach ($rel in ($rels | Sort-Object)) {
        $dst = Join-Path $pd $rel.Replace('/', '\')
        if (Test-Path -LiteralPath $dst) {
            $old = Join-Path $keep $rel.Replace('/', '\')
            New-Item -ItemType Directory -Force (Split-Path $old -Parent) | Out-Null
            Copy-Item -LiteralPath $dst -Destination $old -Force
            $lines.Add("* $rel"); $replaced++
        } else { $lines.Add("+ $rel"); $added++ }
    }
    # The list before the first file, as for the mod: a copy cut short can still be taken off.
    [IO.File]::WriteAllLines($onList, $lines)
    foreach ($rel in $rels) {
        $dst = Join-Path $pd $rel.Replace('/', '\')
        New-Item -ItemType Directory -Force (Split-Path $dst -Parent) | Out-Null
        Copy-Item -LiteralPath (Join-Path $src $rel.Replace('/', '\')) -Destination $dst -Force
    }
    Say "Turned the add-on $Addon on: $added files added, $replaced replaced (the mod's own kept in PDIPFS_before_addon)." Green
    exit 0
}

if (-not $Zip) { Fail "No mod given. Usage: install_mod.ps1 <mod.zip>   (or -Remove)" }
$Zip = $Zip.Trim('"')
if (-not (Test-Path -LiteralPath $Zip -PathType Leaf)) { Fail "Not found: $Zip" }
if (-not $games) { Fail "This install has no game update data yet (GT5\hdd0\game\<title ID>\USRDIR\PDIPFS). Install the game update the mod needs first: the launcher's Help page, Install a game update." }

Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
try { $z = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Zip).Path) } catch { Fail "That file isn't a zip that can be read." }
try {
    # The mod's files: every entry under the PDIPFS folder nearest the top of the zip.
    $files = @($z.Entries | Where-Object { $_.Name })      # folders have an empty Name
    $root = $null
    foreach ($e in $files) {
        $parts = $e.FullName.Replace('\', '/').Split('/')
        $i = [Array]::IndexOf($parts, "PDIPFS")
        if ($i -ge 0 -and $i -lt $parts.Length - 1 -and ($null -eq $root -or $i + 1 -lt $root.Count)) { $root = @($parts[0..$i]) }
    }
    if ($null -eq $root) { Fail "That zip has no PDIPFS folder in it, so it isn't a mod this can install." }
    $prefix = ($root -join "/") + "/"
    $origPrefix = $prefix.Substring(0, $prefix.Length - "PDIPFS/".Length) + "PDIPFS_ORIGINAL/"
    $mod = @{}; $orig = @{}
    foreach ($e in $files) {
        $n = $e.FullName.Replace('\', '/')
        foreach ($set in @(@($prefix, $mod), @($origPrefix, $orig))) {
            if (-not $n.StartsWith($set[0])) { continue }
            $rel = $n.Substring($set[0].Length)
            if ($rel -notmatch '^[A-Za-z0-9_.\-]+(/[A-Za-z0-9_.\-]+)*$' -or $rel.Contains("..")) { Fail "That zip has a file name this won't write ($n): nothing was changed." }
            $set[1][$rel] = $e
        }
    }
    function Bytes($entry) {
        $s = $entry.Open(); $m = New-Object IO.MemoryStream
        try { $s.CopyTo($m) } finally { $s.Close() }
        return $m.ToArray()
    }
    $modName = [IO.Path]::GetFileNameWithoutExtension($Zip)
    Say "Mod: $modName ($($mod.Count) files)" White

    # Which game it is for.
    # The zip's own name, where it says (the Master Mod's "GT5_2.11_Master_Mod_2.0.1_(EU-BCES00569).zip"): the game's
    # ID and the update it was made for.
    $nameId = if ($modName -match '([A-Z]{4}\d{5})') { $Matches[1] } else { "" }
    $nameVer = if ($modName -match '^GT5_(\d\.\d\d)_') { $Matches[1] } else { "" }
    $target = $null
    $changed = @()   # the game's own files (of the zip's originals) that a mod copied in by hand had changed already
    if ($orig.Count) {
        # The zip brings the game files it was made from: the game here must have exactly those. Where a mod
        # is installed already, the game's own copy of a file it replaced is the one in PDIPFS_before_mod.
        # A Master Mod copied in by hand (as its own guide says, before the launcher could install it) changed
        # them in place: this same version's copy of a file still shows the game is the right one; an older
        # version's doesn't, and then the zip's name has to say this game's ID and update.
        $weak = $null; $weakChanged = @()
        foreach ($g in $games) {
            $fits = $true; $other = $false; $chg = @(); $exact = 0
            foreach ($rel in $orig.Keys) {
                $have = Join-Path $g.FullName ("USRDIR\PDIPFS_before_mod\" + $rel.Replace('/', '\'))
                if (-not (Test-Path -LiteralPath $have)) { $have = Join-Path $g.FullName ("USRDIR\PDIPFS\" + $rel.Replace('/', '\')) }
                if (-not (Test-Path -LiteralPath $have)) { $fits = $false; break }
                $hb = [IO.File]::ReadAllBytes($have)
                if (Same $hb (Bytes $orig[$rel])) { $exact++; continue }
                $chg += $rel
                if (-not ($mod.ContainsKey($rel) -and (Same $hb (Bytes $mod[$rel])))) { $other = $true }
            }
            if (-not $fits) { continue }
            if (-not $other) { $target = $g; $changed = $chg; break }
            # An older version copied in by hand: the zip's name must say this game, and the game's update the one the
            # zip was made for. Update data copied in by hand can lack its PARAM.SFO (no version to read): then at least
            # one of the game's own files must still be exactly the zip's original (the same release's file).
            $gv = Game-Ver $g.FullName
            if (-not $weak -and $nameId -eq $g.Name -and (-not $nameVer -or $gv -eq $nameVer -or (-not $gv -and $exact -gt 0))) { $weak = $g; $weakChanged = $chg }
        }
        if (-not $target -and $weak) { $target = $weak; $changed = $weakChanged }
        if ($target -and $changed.Count) {
            Say "  the game's own $($changed -join ', ') had been changed already (a mod copied in by hand): replaced now, and the zip's originals kept for Remove" Yellow
        }
        if (-not $target) {
            $here = ($games | ForEach-Object { "$($_.Name) $(Game-Ver $_.FullName)".Trim() }) -join ", "
            Fail ("This mod doesn't fit the game that is installed here ($here). It needs the game update it was made for, and its zip for the same release of the game " +
                  "(the Master Mod: update 2.11 exactly, and the zip named for your game's ID). Nothing was changed.")
        }
    } elseif ($games.Count -eq 1) {
        $target = $games[0]
        Say "  note: this zip doesn't bring the game's original files, so it couldn't be checked that it fits this game version" Yellow
    } else {
        Fail "More than one game is installed here ($(($games | ForEach-Object Name) -join ', ')) and this zip doesn't say which it is for. Nothing was changed."
    }

    $usr = Join-Path $target.FullName "USRDIR"
    $pd = Join-Path $usr "PDIPFS"
    $keep = Join-Path $usr "PDIPFS_before_mod"
    $tv = Game-Ver $target.FullName
    Say "Game: $($target.Name) $(if ($tv) { $tv } else { '(an update whose version can''t be read: no PARAM.SFO)' })" White
    Keep-Save "before installing $modName"
    # A mod already in this game is taken out first, so what gets kept below is the game's own files.
    if (Test-Path -LiteralPath (Join-Path $usr "mod_installed.txt")) {
        $n = Remove-Mod $usr
        Say "  took out the mod that was installed first ($n files)"
    }
    $lines = New-Object Collections.Generic.List[string]
    $lines.Add("# Written by install_mod.ps1: what the mod added (+) and replaced (*) in PDIPFS. -Remove reads this.")
    $lines.Add("mod: $modName")
    $lines.Add("installed: " + (Get-Date).ToString("yyyy-MM-dd HH:mm"))
    # The list is written before the first file, and again complete at the end: a copy that is cut short can
    # still be taken out.
    $list = Join-Path $usr "mod_installed.txt"
    $added = 0; $replaced = 0
    # Over a mod copied in by hand, the files it brought aren't the game's: the zip's originals are the game's own
    # files it replaces (the Master Mod's guide reverts with exactly those), everything else of the mod's is new.
    $byHand = $changed.Count -gt 0
    foreach ($rel in ($mod.Keys | Sort-Object)) {
        $dst = Join-Path $pd $rel.Replace('/', '\')
        $old = Join-Path $keep $rel.Replace('/', '\')
        if ($orig.ContainsKey($rel)) {
            New-Item -ItemType Directory -Force (Split-Path $old -Parent) | Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($orig[$rel], $old, $true)
            $lines.Add("* $rel"); $replaced++
        } elseif ((Test-Path -LiteralPath $dst) -and -not $byHand) {
            New-Item -ItemType Directory -Force (Split-Path $old -Parent) | Out-Null
            Copy-Item -LiteralPath $dst -Destination $old -Force
            $lines.Add("* $rel"); $replaced++
        } else { $lines.Add("+ $rel"); $added++ }
    }
    # The game's own files a mod copied in by hand had changed and this one leaves alone: they stay as they are, but
    # their originals are kept, so Remove puts the game back exactly.
    foreach ($rel in $changed) {
        if ($mod.ContainsKey($rel)) { continue }
        $old = Join-Path $keep $rel.Replace('/', '\')
        New-Item -ItemType Directory -Force (Split-Path $old -Parent) | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($orig[$rel], $old, $true)
        $lines.Add("* $rel"); $replaced++
    }
    [IO.File]::WriteAllLines($list, $lines)
    foreach ($rel in ($mod.Keys | Sort-Object)) {
        $dst = Join-Path $pd $rel.Replace('/', '\')
        New-Item -ItemType Directory -Force (Split-Path $dst -Parent) | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($mod[$rel], $dst, $true)
    }
    # The zip's add-ons (the Master Mod's Debug_Cam_Addon), kept for -Addon; none is put on here.
    $all = Zip-Addons $z.Entries $prefix.Substring(0, $prefix.Length - "PDIPFS/".Length)
    foreach ($a in $all.Keys) {
        Keep-Addon $usr $a $all[$a] "mod: $modName"
        Say "  kept its add-on $a ($($all[$a].Count) files): off until it is turned on"
    }
    Say "Installed the mod: $added files added, $replaced replaced (kept in PDIPFS_before_mod)." Green
    Say "The first start after this can take a while: the game rebuilds its lists."
    Say "To take it out again: install_mod.ps1 -Remove (the launcher's Help page has it too)."
} finally { $z.Dispose() }
exit 0
