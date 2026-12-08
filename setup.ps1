# Downloads the foobar2000 SDK (from foobar2000.org) into .\sdk next to this script.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$sdk = Join-Path $PSScriptRoot 'sdk'

function Test-Sdk($dir) {
    (Test-Path (Join-Path $dir 'pfc\pfc.vcxproj')) -and
    (Test-Path (Join-Path $dir 'foobar2000\SDK\foobar2000_SDK.vcxproj')) -and
    (Test-Path (Join-Path $dir 'foobar2000\foobar2000_component_client\foobar2000_component_client.vcxproj'))
}

if (Test-Sdk $sdk) { Write-Host 'foobar2000 SDK already present in .\sdk'; exit 0 }

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

# Find the newest SDK on the download page; fall back to a known version if the page cannot be read.
$url = $null
try {
    $html = (Invoke-WebRequest -UseBasicParsing 'https://www.foobar2000.org/SDK').Content
    $found = [regex]::Matches($html, 'downloads/SDK-\d{4}-\d{2}-\d{2}\.(?:7z|zip)') | ForEach-Object { $_.Value } | Sort-Object -Descending | Select-Object -First 1
    if ($found) { $url = 'https://www.foobar2000.org/' + $found }
} catch { }
if (-not $url) { $url = 'https://www.foobar2000.org/downloads/SDK-2026-12-03.7z'; Write-Host "Could not read the SDK page, using $url" }

$archive = Join-Path $env:TEMP (Split-Path $url -Leaf)
Write-Host "Downloading $url"
Invoke-WebRequest -UseBasicParsing $url -OutFile $archive

$tmp = Join-Path $PSScriptRoot 'sdk_extract'
if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
New-Item -ItemType Directory -Path $tmp | Out-Null

Write-Host 'Unpacking...'
$seven = @("$env:ProgramFiles\7-Zip\7z.exe", "${env:ProgramFiles(x86)}\7-Zip\7z.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if ($archive -like '*.zip') {
    Expand-Archive -Path $archive -DestinationPath $tmp -Force
} elseif ($seven) {
    & $seven x $archive "-o$tmp" -y | Out-Null
    if ($LASTEXITCODE -ne 0) { throw '7-Zip could not unpack the SDK.' }
} else {
    & tar.exe -xf $archive -C $tmp
    if ($LASTEXITCODE -ne 0) {
        Remove-Item $tmp -Recurse -Force
        throw "Windows could not unpack the .7z file. Install 7-Zip (https://www.7-zip.org), or unpack $archive yourself into a folder named 'sdk' next to this script, then run this again."
    }
}

# The SDK root is the folder that contains "pfc" and "foobar2000" (the archive may or may not have a top-level folder).
$pfc = Get-ChildItem -Path $tmp -Recurse -Filter 'pfc.vcxproj' | Select-Object -First 1
if (-not $pfc) { throw 'Unpacked the archive but found no pfc project in it.' }
$root = $pfc.Directory.Parent.FullName
if (Test-Path $sdk) { Remove-Item $sdk -Recurse -Force }
if ($root -eq $tmp) { Rename-Item $tmp 'sdk' } else { Move-Item $root $sdk; Remove-Item $tmp -Recurse -Force }

if (-not (Test-Sdk $sdk)) { throw 'The SDK was unpacked but does not look complete.' }
Write-Host ''
Write-Host 'Done. Open foo_dsp_stereo_upmixer.sln in Visual Studio and build Release | x64.'
