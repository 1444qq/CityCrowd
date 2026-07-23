# CityCrowd - UE 5.8 Windows 自动构建入口
# 此脚本由项目根目录的 BuildCityCrowd.bat 自动调用。
# 它会清理旧中间产物、生成 Visual Studio 项目文件、构建 Editor，并将完整日志写入 Saved\BuildLogs。

param(
    [string]$EngineRoot = "E:\UE_5.8",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot "CityCrowd\CityCrowd.uproject"
$LogDirectory = Join-Path $ProjectRoot "CityCrowd\Saved\BuildLogs"
$BuildLog = Join-Path $LogDirectory "CityCrowdEditor-Win64.log"
$BuildBatch = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$ProjectFilesBatch = Join-Path $EngineRoot "Engine\Build\BatchFiles\GenerateProjectFiles.bat"

New-Item -ItemType Directory -Force -Path $LogDirectory | Out-Null

function Stop-WithLog([string]$Message) {
    $Message | Tee-Object -FilePath $BuildLog -Append
    exit 1
}

"=== CityCrowd UE5.8 Build ===" | Tee-Object -FilePath $BuildLog
"Engine:  $EngineRoot" | Tee-Object -FilePath $BuildLog -Append
"Project: $ProjectFile" | Tee-Object -FilePath $BuildLog -Append

if (-not (Test-Path $ProjectFile -PathType Leaf)) { Stop-WithLog "ERROR: 项目文件不存在：$ProjectFile" }
if (-not (Test-Path $BuildBatch -PathType Leaf)) { Stop-WithLog "ERROR: 未找到 UE Build.bat：$BuildBatch" }
if (-not (Test-Path $ProjectFilesBatch -PathType Leaf)) { Stop-WithLog "ERROR: 未找到 UE GenerateProjectFiles.bat：$ProjectFilesBatch" }

if ($Clean) {
    "清理 Binaries / Intermediate..." | Tee-Object -FilePath $BuildLog -Append
    Remove-Item (Join-Path $ProjectRoot "CityCrowd\Binaries") -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item (Join-Path $ProjectRoot "CityCrowd\Intermediate") -Recurse -Force -ErrorAction SilentlyContinue
}

"生成项目文件..." | Tee-Object -FilePath $BuildLog -Append
& $ProjectFilesBatch -project="$ProjectFile" -game -engine *>&1 | Tee-Object -FilePath $BuildLog -Append
if ($LASTEXITCODE -ne 0) { Stop-WithLog "ERROR: GenerateProjectFiles 失败。" }

"构建 CityCrowdEditor Win64 Development..." | Tee-Object -FilePath $BuildLog -Append
& $BuildBatch CityCrowdEditor Win64 Development -Project="$ProjectFile" -WaitMutex -FromMsBuild -NoHotReload *>&1 | Tee-Object -FilePath $BuildLog -Append
if ($LASTEXITCODE -ne 0) { Stop-WithLog "ERROR: CityCrowdEditor 构建失败。日志：$BuildLog" }

"BUILD SUCCESS" | Tee-Object -FilePath $BuildLog -Append
Write-Host "构建成功。日志：$BuildLog" -ForegroundColor Green
