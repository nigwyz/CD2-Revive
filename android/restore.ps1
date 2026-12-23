param(
    [string]$Adb = 'C:\Program Files\BlueStacks_polar\HD-Adb.exe',
    [string]$Device = '127.0.0.1:6610',
    [string]$Base = '/sdcard/Android/data/com.cubex.cdrevive/files/titan/titanDTS.cdrevive_cubex'
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$orig = Join-Path $here 'backup\boot.py.orig'
if (-not (Test-Path $orig)) { throw "missing backup: $orig" }
& $Adb -s $Device push $orig "$Base/Documents/cdrevive/boot.py" 2>&1 | Out-Null
& $Adb -s $Device shell "rm -rf $Base/Documents/cdrevive/autorun/90_troy.py $Base/Documents/cdrevive/troy $Base/Documents/cdrevive/troy-settings.json"
'restored boot.py; removed loader, agent dir and settings'
