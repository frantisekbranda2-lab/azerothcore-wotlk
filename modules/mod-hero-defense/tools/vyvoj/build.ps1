# Sestavi modul Hero Defense (jen cil "modules") a vypise souhrn chyb.
#   build.ps1 [-Translate]   -Translate: nejdriv znovu prelozi prevod -> src
param([switch]$Translate, [string]$Mode = 'sum', [string]$Arg = '')
$w = 'E:\Git_projects\HeroDefenseWotlk'
if ($Translate) { node "$w\azerothcore\modules\mod-hero-defense\tools\prevod\translate.js" }
$env:VSLANG = '1033'
$sw = [Diagnostics.Stopwatch]::StartNew()
cmd /c "chcp 65001 >nul & cmake --build $w\build --config RelWithDebInfo --target modules --parallel -- /nologo /verbosity:minimal /p:CL_MPCount=12 > $w\sestaveni_modulu.log 2>&1"
"build rc=$LASTEXITCODE, $([int]$sw.Elapsed.TotalSeconds) s"
node "$PSScriptRoot\errs.js" "$w\sestaveni_modulu.log" $Mode $Arg
