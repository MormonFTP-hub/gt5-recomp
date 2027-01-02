# Set-Exe: a new program takes the old one's place (build-launcher.ps1, coursemaker\build-coursemaker.ps1).
# Not with Move-Item -Force: that deletes the old file first, and when something holds the new one at that moment (a virus
# scanner reading it) the move fails and no program is left.
# Gives "" when the new one is there, else why not (then the old one is where it was). $script:aside is the name the old
# one goes on under when it is open: Windows lets a running program's file be renamed, and the next build removes it.
function Set-Exe([string]$new, [string]$to) {
    $script:aside = ""
    for ($i = 0; $i -lt 40; $i++) {   # 10 s at most
        try { [IO.File]::Open($new, "Open", "ReadWrite", "None").Dispose(); break } catch { Start-Sleep -Milliseconds 250 }
    }
    $old = ""
    try {
        if (Test-Path -LiteralPath $to) {
            $old = "$to.old"
            if (Test-Path -LiteralPath $old) { $old = "$to.old-" + (Get-Date -Format "yyyyMMddHHmmssfff") }
            [IO.File]::Move($to, $old)
        }
        [IO.File]::Move($new, $to)
    } catch {
        $e = $_.Exception
        if ($e.InnerException) { $e = $e.InnerException }
        if ($old -and (Test-Path -LiteralPath $old) -and -not (Test-Path -LiteralPath $to)) { try { [IO.File]::Move($old, $to) } catch { } }
        return $e.Message
    }
    if ($old) { try { [IO.File]::Delete($old) } catch { $script:aside = Split-Path $old -Leaf } }
    return ""
}
