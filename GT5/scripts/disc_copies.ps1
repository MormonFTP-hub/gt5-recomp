# Runs disc_copies.py with the port's own Python, for the launcher (? > Folders > Free up space).
param([Parameter(Mandatory = $true)][ValidateSet('delete')][string]$What)
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = New-Object Text.UTF8Encoding $false
$py = Join-Path $PSScriptRoot '..\..\venv\Scripts\python.exe'
if (-not (Test-Path -LiteralPath $py)) { Write-Host 'GT5_ADD fail - Update first'; exit 1 }
& $py -X utf8 -u (Join-Path $PSScriptRoot 'disc_copies.py') $What
exit $LASTEXITCODE
