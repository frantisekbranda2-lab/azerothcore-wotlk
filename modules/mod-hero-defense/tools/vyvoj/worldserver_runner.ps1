# Spusti worldserver s prikazy ctenymi ze souboru (kazdy novy radek se posle na jeho konzoli).
param([string]$Server, [string]$CmdFile)
$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = Join-Path $Server 'worldserver.exe'
$psi.WorkingDirectory = $Server
$psi.UseShellExecute = $false
$psi.RedirectStandardInput = $true
$psi.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($psi)
"worldserver spusten, pid $($p.Id)"
# Prvni radek z PowerShellu nese znacku BOM a server ho odmitne: at je to prazdny radek.
$p.StandardInput.WriteLine(''); $p.StandardInput.Flush()
$sent = 0
while (-not $p.HasExited) {
    if (Test-Path $CmdFile) {
        $lines = @(Get-Content $CmdFile)
        if ($lines.Count -lt $sent) { $sent = 0 }      # soubor byl zalozen znovu
        while ($sent -lt $lines.Count) {
            $p.StandardInput.WriteLine($lines[$sent]); $p.StandardInput.Flush()
            "poslano: $($lines[$sent])"
            $sent++
        }
    } else { $sent = 0 }
    Start-Sleep -Milliseconds 500
}
"worldserver skoncil, rc=$($p.ExitCode)"
