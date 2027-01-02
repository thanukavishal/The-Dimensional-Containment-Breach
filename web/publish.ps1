param(
    [string]$BuildPath = "$PSScriptRoot/../build-web"
)
$ErrorActionPreference = 'Stop'
$projectPath = (Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
$BuildPath = (Resolve-Path -LiteralPath $BuildPath).Path
$repository = 'https://github.com/thanukavishal/The-Dimensional-Containment-Breach.git'
$deploymentPath = Join-Path $projectPath '.tools/pages-site'
$files = @('index.html','demo.html','demo.js','demo.wasm','demo.data','GL4ES-LICENSE.txt','THREE-LICENSE.txt','mark.svg','validation.json')
$directories = @('assets','media','textures','fonts')
foreach ($file in $files) {
    if (!(Test-Path -LiteralPath (Join-Path $BuildPath $file) -PathType Leaf)) {
        throw "Missing browser build file: $file. Run web/build.ps1 first."
    }
}
# Publish only the exact payload exercised by the desktop/mobile/fallback and
# original WASM gameplay checks. A rebuild invalidates this report automatically.
$validation = Get-Content -Raw -LiteralPath (Join-Path $BuildPath 'validation.json') | ConvertFrom-Json
if ($validation.status -ne 'passed') { throw 'Run npm --prefix web test before publishing.' }
foreach ($file in $files | Where-Object { $_ -ne 'validation.json' }) {
    if (!$validation.files.PSObject.Properties[$file]) { throw "Required file was not validated: $file" }
}
foreach ($entry in $validation.files.PSObject.Properties) {
    $testedFile = [IO.Path]::GetFullPath((Join-Path $BuildPath $entry.Name))
    if (!$testedFile.StartsWith($BuildPath + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'Invalid validation file path.' }
    if (!(Test-Path -LiteralPath $testedFile -PathType Leaf)) { throw "Tested file is missing: $($entry.Name)" }
    $actual = (Get-FileHash -LiteralPath $testedFile -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $entry.Value) { throw "Build changed after validation: $($entry.Name). Run npm --prefix web test again." }
}
foreach ($directory in $directories) {
    if (!(Test-Path -LiteralPath (Join-Path $BuildPath $directory) -PathType Container)) { throw "Missing showcase directory: $directory" }
    foreach ($asset in Get-ChildItem -LiteralPath (Join-Path $BuildPath $directory) -File -Recurse) {
        $relative = $asset.FullName.Substring($BuildPath.Length + 1).Replace('\','/')
        if (!$validation.files.PSObject.Properties[$relative]) { throw "Untested showcase asset: $relative" }
    }
}
function Invoke-Git {
    param([string[]]$Arguments)
    & git @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Git command failed: $($Arguments -join ' ')" }
}
$branch = & git -C $projectPath branch --show-current
if ($branch -ne 'web/emscripten-prototype') { throw 'Publish from web/emscripten-prototype; main must remain unchanged.' }
$sourceCommit = & git -C $projectPath rev-parse HEAD
$mainBefore = Invoke-Git -Arguments @('ls-remote',$repository,'refs/heads/main')
$remoteDeployment = Invoke-Git -Arguments @('ls-remote',$repository,'refs/heads/gh-pages')

if (!(Test-Path -LiteralPath (Join-Path $deploymentPath '.git'))) {
    if (Test-Path -LiteralPath $deploymentPath) { throw 'The deployment directory already exists without a Git repository.' }
    if ($remoteDeployment) {
        Invoke-Git -Arguments @('clone','--single-branch','--branch','gh-pages',$repository,$deploymentPath)
    } else {
        Invoke-Git -Arguments @('init','-b','gh-pages',$deploymentPath)
        Invoke-Git -Arguments @('-C',$deploymentPath,'remote','add','origin',$repository)
    }
} else {
    $origin = Invoke-Git -Arguments @('-C',$deploymentPath,'remote','get-url','origin')
    if ($origin -ne $repository) { throw 'Unexpected deployment repository origin.' }
    $pending = Invoke-Git -Arguments @('-C',$deploymentPath,'status','--porcelain')
    if ($pending) { throw 'The deployment checkout has pending changes; inspect them before publishing.' }
    if ($remoteDeployment) {
        Invoke-Git -Arguments @('-C',$deploymentPath,'fetch','origin','gh-pages')
        Invoke-Git -Arguments @('-C',$deploymentPath,'merge','--ff-only','FETCH_HEAD')
    }
}

if ((Invoke-Git -Arguments @('-C',$deploymentPath,'branch','--show-current')) -ne 'gh-pages') { throw 'Deployment checkout must be on gh-pages.' }
foreach ($file in $files) {
    Copy-Item -LiteralPath (Join-Path $BuildPath $file) -Destination (Join-Path $deploymentPath $file)
}
foreach ($directory in $directories) {
    # Remove only our generated asset folders in the dedicated deployment checkout.
    $target = [IO.Path]::GetFullPath((Join-Path $deploymentPath $directory))
    $expectedRoot = [IO.Path]::GetFullPath($deploymentPath) + [IO.Path]::DirectorySeparatorChar
    if (!$target.StartsWith($expectedRoot,[StringComparison]::OrdinalIgnoreCase)) { throw 'Unsafe deployment asset path.' }
    if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Recurse -Force }
    Copy-Item -LiteralPath (Join-Path $BuildPath $directory) -Destination $target -Recurse
}
Set-Content -LiteralPath (Join-Path $deploymentPath '.nojekyll') -Value '' -Encoding ascii
# The validation report fingerprints bytes, including line endings. Prevent
# Windows Git from rewriting generated text when it stores the deployment.
Set-Content -LiteralPath (Join-Path $deploymentPath '.gitattributes') -Value '* -text' -Encoding ascii
$buildInfo = [ordered]@{
    source_branch = $branch
    source_commit = $sourceCommit
    source_dirty = [bool](& git -C $projectPath status --porcelain)
    built_with = 'Emscripten 4.0.23 / GL4ES + Vite / Three.js'
    validation_utc = $validation.tested_utc
    published_utc = [DateTime]::UtcNow.ToString('o')
}
$buildInfo | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $deploymentPath 'build-info.json') -Encoding utf8
Invoke-Git -Arguments (@('-C',$deploymentPath,'add','--') + $files + $directories + @('.nojekyll','.gitattributes','build-info.json'))
# Force Git to re-read existing files with the deployment attributes, even when
# a copied file retained the same size and timestamp as the previous checkout.
Invoke-Git -Arguments (@('-C',$deploymentPath,'add','--renormalize','--') + $files + $directories)
& node (Join-Path $PSScriptRoot 'scripts/verify-deployment.mjs') $deploymentPath (Join-Path $BuildPath 'validation.json')
if ($LASTEXITCODE -ne 0) { throw 'Staged deployment differs from the tested build; nothing was pushed.' }
& git -C $deploymentPath diff --cached --quiet
if ($LASTEXITCODE -eq 1) {
    Invoke-Git -Arguments @('-C',$deploymentPath,'commit','-m',"Deploy validated expedition showcase from $sourceCommit")
} elseif ($LASTEXITCODE -ne 0) { throw 'Could not inspect staged deployment files.' }
Invoke-Git -Arguments @('-C',$deploymentPath,'push','origin','HEAD:refs/heads/gh-pages')
$mainAfter = Invoke-Git -Arguments @('ls-remote',$repository,'refs/heads/main')
if ($mainBefore -ne $mainAfter) { throw 'The remote main ref changed during deployment; inspect before continuing.' }
Write-Host 'Published gh-pages; main is unchanged.'
Write-Host 'https://thanukavishal.github.io/The-Dimensional-Containment-Breach/'
