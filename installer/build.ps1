param(
    [Parameter(Mandatory = $true)][string]$Archive,
    [Parameter(Mandatory = $true)][string]$Output,
    [string]$TestDirectory = [IO.Path]::GetTempPath(),
    [switch]$SkipTests
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$version = (Get-Content -LiteralPath (Join-Path $repo 'manifest.json') -Raw | ConvertFrom-Json).version_number
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Unexpected release version.' }
$zip = Get-Item -LiteralPath $Archive
$zipName = "AimAssistScale-$version.zip"
if ($zip.Name -cne $zipName) { throw "Expected $zipName" }
$hash = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
$build = Join-Path $repo 'build'
[void](New-Item -ItemType Directory -Force $build)
$constants = Join-Path $build 'InstallerReleasePayload.cs'
@"
internal static class ReleasePayload
{
    public const string Version = "$version";
    public const string ZipName = "$zipName";
    public const string ZipSha256 = "$hash";
}
"@ | Set-Content -LiteralPath $constants -Encoding Ascii
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (!(Test-Path -LiteralPath $csc)) { throw '.NET Framework x64 C# compiler not found.' }
$source = Join-Path $PSScriptRoot 'Installer.cs'
$manifest = Join-Path $PSScriptRoot 'installer.manifest'
$exe = [IO.Path]::GetFullPath($Output)
$common = @('/nologo', '/warnaserror+', '/target:exe', '/platform:x64', '/optimize+', '/reference:System.IO.Compression.dll')
& $csc @common "/out:$exe" "/win32manifest:$manifest" /main:Installer $source $constants
if ($LASTEXITCODE -ne 0) { throw 'Installer compilation failed.' }
if ($SkipTests) {
    Get-FileHash -LiteralPath $exe,$zip.FullName -Algorithm SHA256
    return
}
$test = Join-Path $build 'InstallerTests.exe'
& $csc @common "/out:$test" /main:InstallerTests $source $constants (Join-Path $PSScriptRoot 'InstallerTests.cs')
if ($LASTEXITCODE -ne 0) { throw 'Installer test compilation failed.' }
$fixture = Join-Path $TestDirectory ("aimscale-" + [Guid]::NewGuid().ToString("N").Substring(0, 12))
[void](New-Item -ItemType Directory $fixture)
& $test $fixture $zip.FullName
if ($LASTEXITCODE -ne 0) { throw 'Installer tests failed.' }
Get-FileHash -LiteralPath $exe,$zip.FullName -Algorithm SHA256
