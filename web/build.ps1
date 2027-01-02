param(
    [string]$SdkPath = "$PSScriptRoot/../.tools/emsdk",
    [string]$BuildPath = "$PSScriptRoot/../build-web"
)
$ErrorActionPreference = 'Stop'
& npm.cmd --prefix $PSScriptRoot ci --no-audit --no-fund --cache "$PSScriptRoot/../.tools/npm-cache"
if ($LASTEXITCODE -ne 0) { throw 'Showcase dependency installation failed.' }
$env:EMSDK_QUIET = '1'
$SdkPath = (Resolve-Path -LiteralPath $SdkPath).Path
$environmentScript = Join-Path $SdkPath 'emsdk_env.bat'
if (!(Test-Path -LiteralPath $environmentScript)) { throw 'Install and activate Emscripten first. See web/README.md.' }
# Import the SDK environment into this PowerShell process.
& cmd.exe /d /c "`"$environmentScript`" >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($matches[1],$matches[2],'Process') }
}
if (!(Get-Command cmake -ErrorAction SilentlyContinue)) {
    $vsCmake = 'C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake'
    if (Test-Path -LiteralPath $vsCmake) { $env:PATH = "$vsCmake/CMake/bin;$vsCmake/Ninja;$env:PATH" }
}
$configure = @('cmake','-S',$PSScriptRoot,'-B',$BuildPath,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release')
$localGl4es = "$PSScriptRoot/../.tools/gl4es"
if (Test-Path -LiteralPath "$localGl4es/CMakeLists.txt") {
    $configure += "-DFETCHCONTENT_SOURCE_DIR_GL4ES=$((Resolve-Path -LiteralPath $localGl4es).Path)"
}
& emcmake @configure
if ($LASTEXITCODE -ne 0) { throw 'Browser CMake configuration failed.' }
& cmake --build $BuildPath --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Browser compilation failed.' }
Write-Host "Browser build ready: $BuildPath/demo.html"
Write-Host "Expedition showcase ready: $BuildPath/index.html"
