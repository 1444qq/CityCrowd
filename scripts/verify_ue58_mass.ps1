# CityCrowd - UE 5.8 Mass Entity 依赖自检和修复指引
# 在 PowerShell 中运行：
#   Set-ExecutionPolicy -Scope Process Bypass
#   .\scripts\verify_ue58_mass.ps1 -EngineRoot "E:\UE_5.8"

param(
    [string]$EngineRoot = "E:\UE_5.8"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot "CityCrowd\CityCrowd.uproject"

function Write-Result([string]$Status, [string]$Message) {
    $Color = switch ($Status) {
        "OK" { "Green" }
        "WARN" { "Yellow" }
        "FAIL" { "Red" }
        default { "White" }
    }
    Write-Host ("[{0}] {1}" -f $Status, $Message) -ForegroundColor $Color
}

Write-Host ""
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " CityCrowd - UE5.8 Mass Entity 环境自检" -ForegroundColor Cyan
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""

if (-not (Test-Path $EngineRoot -PathType Container)) {
    Write-Result "FAIL" "未找到 UE 根目录：$EngineRoot"
    Write-Host "请传入正确路径，例如：.\scripts\verify_ue58_mass.ps1 -EngineRoot 'E:\UE_5.8'"
    exit 1
}

$EditorPath = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"
if (Test-Path $EditorPath -PathType Leaf) {
    Write-Result "OK" "检测到 UnrealEditor.exe"
} else {
    Write-Result "FAIL" "未找到 UnrealEditor.exe：$EditorPath"
    exit 1
}

if (Test-Path $ProjectFile -PathType Leaf) {
    Write-Result "OK" "检测到 CityCrowd.uproject"
} else {
    Write-Result "FAIL" "未找到项目文件：$ProjectFile"
    exit 1
}

# 从引擎插件目录递归查找，兼容不同UE版本的插件目录布局。
$RequiredPlugins = @(
    "MassEntity",
    "MassAI",
    "MassGameplay",
    "MassCrowd",
    "MassNavigation"
)

$EnginePluginRoot = Join-Path $EngineRoot "Engine\Plugins"
if (-not (Test-Path $EnginePluginRoot -PathType Container)) {
    Write-Result "FAIL" "未找到引擎插件目录：$EnginePluginRoot"
    exit 1
}

Write-Host ""
Write-Host "Mass 插件检查：" -ForegroundColor Cyan
$MissingPlugins = @()

foreach ($PluginName in $RequiredPlugins) {
    $Plugin = Get-ChildItem -Path $EnginePluginRoot -Filter "$PluginName.uplugin" -File -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -ne $Plugin) {
        Write-Result "OK" "$PluginName -> $($Plugin.FullName)"
    } else {
        Write-Result "FAIL" "$PluginName.uplugin 不在当前 UE 安装中"
        $MissingPlugins += $PluginName
    }
}

Write-Host ""
if ($MissingPlugins.Count -gt 0) {
    Write-Host "============================================================" -ForegroundColor Red
    Write-Host "结果：当前 UE 安装缺失 Mass 引擎插件，项目无法继续打开。" -ForegroundColor Red
    Write-Host "缺失：$($MissingPlugins -join ', ')" -ForegroundColor Red
    Write-Host "============================================================" -ForegroundColor Red
    Write-Host ""
    Write-Host "正确修复方式（保留 Mass Entity 架构）：" -ForegroundColor Yellow
    Write-Host "1. 若由 Epic Games Launcher 安装：Library -> UE 5.8 的 ⋯ -> Verify（验证）。"
    Write-Host "2. 若 Verify 后仍缺失：卸载该安装，重新安装完整 UE 5.8（不要使用精简/裁剪版）。"
    Write-Host "3. 若是源码引擎：确认源码来自 EpicGames/UnrealEngine，并运行 Setup.bat 后重新编译。"
    Write-Host ""
    Write-Host "MassEntity 是引擎自带插件，不能用普通项目插件或 Marketplace 安装包替代。"
    exit 2
}

Write-Host "============================================================" -ForegroundColor Green
Write-Host "结果：Mass Entity 引擎插件齐全。" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Green
Write-Host ""
Write-Host "下一步将自动生成项目文件并打开项目：" -ForegroundColor Cyan

$UBTProjectFiles = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
if (Test-Path $UBTProjectFiles -PathType Leaf) {
    Write-Host "运行：& '$EditorPath' '$ProjectFile'"
    Write-Host "若弹出 C++ 编译提示，请选择 Yes。"
} else {
    Write-Result "WARN" "未检测到 Build.bat，请直接双击 CityCrowd.uproject。"
}
