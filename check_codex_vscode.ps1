Write-Host "== VS Code command =="
Get-Command code -ErrorAction SilentlyContinue | Select-Object Name,CommandType,Source,Version | Format-List

Write-Host "== VS Code version =="
code --version

Write-Host "== OpenAI/Codex VS Code extension =="
code --list-extensions --show-versions | Select-String -Pattern "openai|codex|chatgpt" -CaseSensitive:$false

Write-Host "== Codex command =="
Get-Command codex -ErrorAction SilentlyContinue | Select-Object Name,CommandType,Source,Version | Format-List

Write-Host "== Codex version =="
codex --version

Write-Host "== Codex config files =="
$codexHome = Join-Path $env:USERPROFILE ".codex"
if (Test-Path $codexHome) {
    Get-ChildItem -LiteralPath $codexHome -Force | Select-Object Mode,Length,Name,LastWriteTime
} else {
    Write-Host "No .codex directory found at $codexHome"
}

Write-Host "== Done =="
