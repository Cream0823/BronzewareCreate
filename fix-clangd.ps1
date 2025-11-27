# fix-clangd.ps1
# 小心：会删除 clangd 索引缓存（可恢复：只是删缓存）
Write-Output "Stopping clangd processes..."
Get-Process clangd -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }

$pathsToTry = @(
    "$env:LOCALAPPDATA\clangd\index",
    "$env:APPDATA\clangd\index",
    "$env:USERPROFILE\.cache\clangd\index",
    "$env:USERPROFILE\AppData\Local\Temp\clangd*"
)

foreach ($p in $pathsToTry) {
    if (Test-Path $p) {
        Write-Output "Removing: $p"
        Remove-Item -Path $p -Recurse -Force -ErrorAction SilentlyContinue
    } else {
        Write-Output "Not found: $p"
    }
}

# 在当前目录创建项目级缓存目录（.clangd_index）
$projIndex = Join-Path (Get-Location) ".clangd_index"
if (Test-Path $projIndex) { Remove-Item $projIndex -Recurse -Force -ErrorAction SilentlyContinue }
New-Item -ItemType Directory -Path $projIndex | Out-Null
Write-Output "Created project index directory: $projIndex"

# 在项目里放一个 .clangd 强制 clangd 使用本地缓存
$clangdConf = @"
Index:
  Background: true
  CacheDirectory: ./.clangd_index
CompileFlags:
  Add: [-std=c++17]
"@
$confPath = Join-Path (Get-Location) ".clangd"
Set-Content -Path $confPath -Value $clangdConf -Encoding UTF8
Write-Output "Wrote .clangd to project root."

# Optionally restart VSCode (comment out if you don't want automatic restart)
# Note: this will close VSCode; unsaved files will be lost if not saved.
$codePaths = Get-Process Code -ErrorAction SilentlyContinue
if ($codePaths) {
    Write-Output "Restarting VSCode..."
    Get-Process Code -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
    Start-Sleep -Seconds 2
    Start-Process "code"
} else {
    Write-Output "VSCode not running."
}

Write-Output "Done. Open project in VSCode and run 'Clangd: Restart language server' (or just reopen)."
