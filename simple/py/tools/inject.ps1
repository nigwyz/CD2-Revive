# Sends Python source to the CDRevive dev console (127.0.0.1:47777) and prints the reply.
#   .\inject.ps1 -File .\esp_stable.py          # inject a script file
#   .\inject.ps1 -Code "print ESP.get('frames')" # run a one-liner
param(
    [string]$Code = '',
    [string]$File = '',
    [int]$Port = 47777,
    [int]$TimeoutMs = 30000
)
$ErrorActionPreference = 'Stop'
if ($File) {
    $Code = [System.IO.File]::ReadAllText((Resolve-Path $File), [System.Text.Encoding]::UTF8)
}
if (-not $Code) { throw 'nothing to send: pass -File or -Code' }

$client = New-Object System.Net.Sockets.TcpClient
$iar = $client.BeginConnect('127.0.0.1', $Port, $null, $null)
if (-not $iar.AsyncWaitHandle.WaitOne(1500) -or -not $client.Connected) {
    throw "cannot connect to the dev console on 127.0.0.1:$Port (is the game running with dev_console=true?)"
}
$stream = $client.GetStream()
$stream.ReadTimeout = $TimeoutMs
$stream.WriteTimeout = $TimeoutMs
$bytes = [System.Text.Encoding]::UTF8.GetBytes($Code)
$stream.Write($bytes, 0, $bytes.Length)
$client.Client.Shutdown([System.Net.Sockets.SocketShutdown]::Send)
$reader = New-Object System.IO.StreamReader($stream, [System.Text.Encoding]::UTF8)
$reply = $reader.ReadToEnd()
$client.Close()
Write-Output $reply
