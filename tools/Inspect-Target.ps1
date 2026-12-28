# Windows only. Read system properties and the current Microsoft loader.
# Does not assign a drive letter, mount an ESP, or change boot settings.
[CmdletBinding()]
param([switch]$ExportPrivate)
$ErrorActionPreference = 'Stop'
$board = (Get-CimInstance Win32_BaseBoard).Product
$bios = (Get-CimInstance Win32_BIOS).SMBIOSBIOSVersion
$cpu = (Get-CimInstance Win32_Processor).Name
$os = Get-Partition -DriveLetter $env:SystemDrive.Substring(0,1)
$disk = Get-Disk -Number $os.DiskNumber
$esp = Get-Partition -DiskNumber $disk.Number -PartitionNumber 1
$matchesLayout = $disk.BusType -eq 'NVMe' -and $disk.PartitionStyle -eq 'GPT' -and
    $disk.LogicalSectorSize -eq 512 -and $esp.IsSystem -and
    $esp.GptType -eq '{c12a7328-f81f-11d2-ba4b-00a0c93ec93b}' -and
    $esp.Offset -eq 2097152 -and $esp.Size -eq 314572800
[pscustomobject]@{Board=$board; BIOS=$bios; CPU=$cpu; ExpectedLayout=$matchesLayout}
if ($board -ne 'GX502GW' -or $bios -ne 'GX502GW.308' -or $cpu -notmatch 'i7-9750H' -or !$matchesLayout) {
    throw 'This is not a supported hardware, BIOS or disk layout. Stop.'
}
if (!$ExportPrivate) {return}
if (!([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltinRole]::Administrator)) {
    throw 'Export requires an elevated Windows PowerShell session.'
}
$volume = @($esp.AccessPaths | Where-Object { $_.StartsWith('\\?\Volume{') })
if ($volume.Count -ne 1) {throw 'Cannot identify exactly one system volume.'}
$loader = $volume[0] + 'EFI\Microsoft\Boot\bootmgfw.efi'
$bytes = [IO.File]::ReadAllBytes($loader)
$hasher = [Security.Cryptography.SHA256]::Create()
try {$digest = [BitConverter]::ToString($hasher.ComputeHash($bytes)).Replace('-','')}
finally {$hasher.Dispose()}
$reference = Join-Path $env:windir 'Boot\EFI\bootmgfw.efi'
$sig = Get-AuthenticodeSignature -LiteralPath $reference
if ($sig.Status -ne 'Valid' -or $sig.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation(,|$)' -or
    (Get-FileHash -Algorithm SHA256 -LiteralPath $reference).Hash -ne $digest) {
    throw 'ESP loader does not match the verified Microsoft Windows reference. Stop.'
}
$folder = Join-Path (Split-Path $PSScriptRoot -Parent) 'private'
[IO.Directory]::CreateDirectory($folder) | Out-Null
$path = Join-Path $folder 'target.json'
$obj = [ordered]@{
    Signature='Valid'; Bus='NVMe'; SectorBytes=512; Partition=1; StartLBA=4096
    Sectors=614400; PartitionGuid=$esp.Guid.ToString().Trim('{}')
    Bytes=$bytes.Length; SHA256=$digest
}
$record = [Text.Encoding]::UTF8.GetBytes(($obj | ConvertTo-Json))
$stream = [IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try {$stream.Write($record,0,$record.Length)} finally {$stream.Dispose()}
Write-Output 'Created private/target.json. Keep the file and bound build private.'
