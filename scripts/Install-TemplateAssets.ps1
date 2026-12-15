[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string]$EngineRoot
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$templateRoot = Join-Path (Resolve-Path -LiteralPath $EngineRoot).Path 'Templates\TemplateResources\Standard'
$assetRoots = @(
    @{ Source = 'Mannequin\Content\Character'; Target = 'Mannequin\Character' }
    @{ Source = 'Weapons\Content\Rifle\Textures'; Target = 'Weapons\Rifle\Textures' }
)
$singleAssets = @(
    @{ Source = 'Mannequin\Content\Animations\ThirdPersonIdle.uasset'; Target = 'Mannequin\Animations\ThirdPersonIdle.uasset' }
    @{ Source = 'Mannequin\Content\Animations\ThirdPersonRun.uasset'; Target = 'Mannequin\Animations\ThirdPersonRun.uasset' }
    @{ Source = 'Weapons\Content\Rifle\Meshes\SM_Rifle.uasset'; Target = 'Weapons\Rifle\Meshes\SM_Rifle.uasset' }
    @{ Source = 'Weapons\Content\Rifle\Materials\M_Rifle.uasset'; Target = 'Weapons\Rifle\Materials\M_Rifle.uasset' }
    @{ Source = 'Building\Content\Materials\MI_StdOpaque_Concrete_Ground.uasset'; Target = 'Building\Materials\MI_StdOpaque_Concrete_Ground.uasset' }
    @{ Source = 'Building\Content\Materials\MI_StdOpaque_Concrete.uasset'; Target = 'Building\Materials\MI_StdOpaque_Concrete.uasset' }
    @{ Source = 'Building\Content\Textures\T_FineConcrete01_N.uasset'; Target = 'Building\Textures\T_FineConcrete01_N.uasset' }
    @{ Source = 'Building\Content\Textures\T_PolishedConcrete01_BC.uasset'; Target = 'Building\Textures\T_PolishedConcrete01_BC.uasset' }
)

foreach ($asset in $assetRoots + $singleAssets) {
    $sourcePath = Join-Path $templateRoot $asset.Source
    if (-not (Test-Path -LiteralPath $sourcePath)) {
        throw "Missing Unreal template resource: $($asset.Source). Install the template resources for Unreal Engine 5.9 and retry."
    }
}

$files = foreach ($asset in $assetRoots) {
    $sourceFolder = Join-Path $templateRoot $asset.Source
    foreach ($file in Get-ChildItem -LiteralPath $sourceFolder -Recurse -File -Filter '*.uasset') {
        $relative = $file.FullName.Substring($sourceFolder.Length + 1)
        @{ Source = $file.FullName; Target = (Join-Path $asset.Target $relative) }
    }
}
$files += foreach ($asset in $singleAssets) {
    @{ Source = (Join-Path $templateRoot $asset.Source); Target = $asset.Target }
}

$contentRoot = Join-Path $projectRoot 'Content'
foreach ($file in $files) {
    $target = Join-Path $contentRoot $file.Target
    if (Test-Path -LiteralPath $target) { continue }
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $file.Source -Destination $target
}
Write-Output ('Unreal template assets are ready in ' + $contentRoot)
