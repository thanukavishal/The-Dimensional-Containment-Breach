param(
    [string]$BuildPath = "$PSScriptRoot/../build-web"
)
$ErrorActionPreference = 'Stop'
$projectPath = (Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
$BuildPath = (Resolve-Path -LiteralPath $BuildPath).Path
$repository = 'https://github.com/thanukavishal/The-Dimensional-Containment-Breach.git'
$deploymentPath = Join-Path $projectPath '.tools/pages-site'
$files = @('index.html','demo.html','demo.js','demo.wasm','demo.data','GL4ES-LICENSE.txt')
foreach ($file in $files) {
    if (!(Test-Path -LiteralPath (Join-Path $BuildPath $file) -PathType Leaf)) {
        throw "Missing browser build file: $file. Run web/build.ps1 first."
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

foreach ($file in $files) {
    Copy-Item -LiteralPath (Join-Path $BuildPath $file) -Destination (Join-Path $deploymentPath $file)
}
Set-Content -LiteralPath (Join-Path $deploymentPath '.nojekyll') -Value '' -Encoding ascii
$buildInfo = [ordered]@{
    source_branch = $branch
    source_commit = $sourceCommit
    built_with = 'Emscripten 4.0.23 / GL4ES'
    published_utc = [DateTime]::UtcNow.ToString('o')
}
$buildInfo | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $deploymentPath 'build-info.json') -Encoding utf8
Invoke-Git -Arguments (@('-C',$deploymentPath,'add','--') + $files + @('.nojekyll','build-info.json'))
& git -C $deploymentPath diff --cached --quiet
if ($LASTEXITCODE -eq 1) {
    Invoke-Git -Arguments @('-C',$deploymentPath,'commit','-m',"Deploy browser prototype from $sourceCommit")
} elseif ($LASTEXITCODE -ne 0) { throw 'Could not inspect staged deployment files.' }
Invoke-Git -Arguments @('-C',$deploymentPath,'push','origin','HEAD:refs/heads/gh-pages')
$mainAfter = Invoke-Git -Arguments @('ls-remote',$repository,'refs/heads/main')
if ($mainBefore -ne $mainAfter) { throw 'The remote main ref changed during deployment; inspect before continuing.' }
Write-Host 'Published gh-pages; main is unchanged.'
Write-Host 'https://thanukavishal.github.io/The-Dimensional-Containment-Breach/demo.html'
