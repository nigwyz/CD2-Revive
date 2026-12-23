param(
    [string]$Adb = 'C:\Program Files\BlueStacks_polar\HD-Adb.exe',
    [string]$Device = '127.0.0.1:6610',
    [string]$Base = '/sdcard/Android/data/com.cubex.cdrevive/files/titan/titanDTS.cdrevive_cubex',
    [switch]$SettingsOnly
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$backup = Join-Path $here 'backup'
New-Item -ItemType Directory -Force -Path $backup | Out-Null
function Sh([string]$cmd) { & $Adb -s $Device shell $cmd }
function Pull([string]$remote, [string]$local) { & $Adb -s $Device pull $remote $local 2>&1 | Out-Null }
function Push([string]$local, [string]$remote) { & $Adb -s $Device push $local $remote 2>&1 | Out-Null }

if (-not $SettingsOnly) {
    # 1) back up the factory boot.py once
    $orig = Join-Path $backup 'boot.py.orig'
    if (-not (Test-Path $orig)) {
        Pull "$Base/Documents/cdrevive/boot.py" $orig
    }
    # 2) allow-list the loader in boot.py (idempotent)
    $tmp = Join-Path $backup 'boot.py.new'
    $text = [IO.File]::ReadAllText($orig)
    if ($text -notmatch "'90_troy\.py'") {
        $text = $text.Replace('_CD_ALLOWED = (', "_CD_ALLOWED = ('90_troy.py', ")
        [IO.File]::WriteAllText($tmp, $text, (New-Object System.Text.UTF8Encoding($false)))
        Push $tmp "$Base/Documents/cdrevive/boot.py"
        "boot.py patched (90_troy.py allow-listed)"
    } else { 'boot.py already allow-lists 90_troy.py' }

    # 3) loader + agent
    Push (Join-Path $here '90_troy.py') "$Base/Documents/cdrevive/autorun/90_troy.py"
    Sh "mkdir -p $Base/Documents/cdrevive/troy"
    Push (Join-Path $here 'esp_android.py') "$Base/Documents/cdrevive/troy/esp_android.py"
    "pushed 90_troy.py + troy/esp_android.py"
}

# 4) settings: only seed when missing (keeps live-tuned settings)
$remoteSettings = "$Base/Documents/cdrevive/troy-settings.json"
$exists = (Sh "test -f $remoteSettings && echo yes || echo no").Trim()
if ($SettingsOnly -or $exists -ne 'yes') {
    Push (Join-Path $here 'troy-settings.json') $remoteSettings
    "settings pushed -> $remoteSettings"
} else {
    "settings kept on device (use -SettingsOnly to overwrite)"
}

Sh "ls -la $Base/Documents/cdrevive/autorun/90_troy.py $Base/Documents/cdrevive/troy/esp_android.py $remoteSettings; grep -n '90_troy' $Base/Documents/cdrevive/boot.py"
