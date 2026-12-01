param([string]$Generator)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$build = Join-Path $root 'build'
$addon = Join-Path $root 'addon'
$native = Join-Path $build 'native'
$package = Join-Path $build 'Captain-2.2-final.nvda-addon'

function Invoke-CMake {
    & cmake @args
    if ($LASTEXITCODE -ne 0) { throw "CMake failed (exit code $LASTEXITCODE)." }
}

$generatorArgs = @()
if ($Generator) { $generatorArgs = @('-G', $Generator) }

foreach ($target in @(@{Name='x86'; Platform='Win32'}, @{Name='x64'; Platform='x64'})) {
    $directory = Join-Path $build $target.Name
    Invoke-CMake -S $root -B $directory @generatorArgs -A $target.Platform
    Invoke-CMake --build $directory --config Release --parallel
    Invoke-CMake --install $directory --config Release --prefix $native
}

Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$temporaryPackage = Join-Path $build ([guid]::NewGuid().ToString() + '.tmp')
try {
    $archive = [IO.Compression.ZipFile]::Open($temporaryPackage, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($file in (Get-ChildItem -LiteralPath $addon -File -Recurse)) {
            $entry = $file.FullName.Substring($addon.Length + 1).Replace('\', '/')
            if ($entry -match '(^|/)__pycache__/' -or $entry -like 'synthDrivers/captain/lib/*' -or
                $file.Extension -in '.pyc', '.po') {
                continue
            }
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $file.FullName, $entry) | Out-Null
        }
        foreach ($architecture in 'x86', 'x64') {
            foreach ($library in 'captaintts4nvda.dll', 'sonic.dll') {
                $entry = "synthDrivers/captain/lib/$architecture/$library"
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $native $entry), $entry) | Out-Null
            }
        }
    } finally {
        $archive.Dispose()
    }
    Move-Item -LiteralPath $temporaryPackage -Destination $package -Force
} finally {
    if (Test-Path -LiteralPath $temporaryPackage) { Remove-Item -LiteralPath $temporaryPackage }
}
Write-Host $package
