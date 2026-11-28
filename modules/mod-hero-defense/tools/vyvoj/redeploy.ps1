# Zastavi zkusebni WotLK server, sestavi ho znovu s modulem Hero Defense a nainstaluje do slozky server.
# Server pak znovu pousti samostatny krok (worldserver_runner.ps1 na pozadi).
$w = 'E:\Git_projects\HeroDefenseWotlk'; $s = "$w\server"
if (Get-Process mangosd, realmd -ErrorAction SilentlyContinue) { "PRERUSENO: bezi server 1.12"; exit 1 }
if (Get-Process worldserver -ErrorAction SilentlyContinue) {
    Add-Content "$s\prikazy.txt" "server shutdown 1"
    foreach ($i in 1..30) { Start-Sleep -Seconds 2; if (-not (Get-Process worldserver -ErrorAction SilentlyContinue)) { break } }
}
if (Get-Process worldserver -ErrorAction SilentlyContinue) { "worldserver se nevypnul"; exit 1 }
$env:VSLANG = '1033'
$sw = [Diagnostics.Stopwatch]::StartNew()
cmd /c "chcp 65001 >nul & cmake --build $w\build --config RelWithDebInfo --target worldserver --parallel -- /nologo /verbosity:minimal /p:CL_MPCount=12 > $w\sestaveni_modulu.log 2>&1"
$rc = $LASTEXITCODE
"build rc=$rc, $([int]$sw.Elapsed.TotalSeconds) s"
if ($rc -ne 0) { node "$PSScriptRoot\ctx.js" | ForEach-Object { if ($_.Length -gt 230) { $_.Substring(0, 230) } else { $_ } }; exit 1 }
cmake --install "$w\build" --config RelWithDebInfo *> "$w\instalace_serveru.log"
"install rc=$LASTEXITCODE; exe $((Get-Item "$s\worldserver.exe").LastWriteTime.ToString('HH:mm:ss'))"
Remove-Item "$s\prikazy.txt", "$s\logs\Errors.log", "$s\logs\Server.log" -ErrorAction SilentlyContinue
