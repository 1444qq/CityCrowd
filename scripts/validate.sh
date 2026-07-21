#!/bin/bash
# ============================================================
# CityCrowd - 一键验证脚本
# 编译独立验证器并运行所有测试
# ============================================================

set -e

echo "============================================"
echo " CityCrowd One-Click Validation"
echo "============================================"
echo ""

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# 1. 编译独立验证器
echo "[1/3] Building standalone validator..."
g++ -std=c++17 -O2 -o "${PROJECT_ROOT}/tests/unit/city_validator" \
    "${PROJECT_ROOT}/tests/unit/standalone_validator.cpp"
echo "       Validator built successfully"

# 2. 运行验证
echo "[2/3] Running city generation validation..."
"${PROJECT_ROOT}/tests/unit/city_validator"

# 3. 文件结构检查
echo ""
echo "[3/3] Checking project structure..."
echo ""

MODULE_COUNT=$(find "${PROJECT_ROOT}/CityCrowd/Source" -name "*.cpp" -o -name "*.h" | wc -l)
CPP_FILES=$(find "${PROJECT_ROOT}/CityCrowd/Source" -name "*.cpp" | wc -l)
H_FILES=$(find "${PROJECT_ROOT}/CityCrowd/Source" -name "*.h" | wc -l)
TOTAL_LINES=$(find "${PROJECT_ROOT}/CityCrowd/Source" -name "*.cpp" -o -name "*.h" | xargs wc -l 2>/dev/null | tail -1 | awk '{print $1}')

echo "  Module files:   ${MODULE_COUNT} (${CPP_FILES} .cpp, ${H_FILES} .h)"
echo "  Total lines:    ${TOTAL_LINES}"
echo ""

# 检查关键文件
check_file() {
    if [ -f "$1" ]; then
        echo "  [OK]   $2"
    else
        echo "  [MISS] $2"
    fi
}

echo "Critical files check:"
check_file "${PROJECT_ROOT}/CityCrowd/CityCrowd.uproject" "Project file"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityGenerator/Private/RoadNetworkGenerator.cpp" "RoadNetworkGenerator"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityGenerator/Private/DistrictPartitioner.cpp" "DistrictPartitioner"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityGenerator/Private/BuildingGenerator.cpp" "BuildingGenerator"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityGenerator/Private/CityGeneratorManager.cpp" "CityGeneratorManager"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CrowdSystem/Private/CrowdManager.cpp" "CrowdManager"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CrowdSystem/Private/MassCrowdSubsystem.cpp" "MassCrowdSubsystem"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CrowdSystem/Private/MassEntityCrowdProcessor.cpp" "MassEntityProcessor"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CrowdSystem/Private/CrowdNPC.cpp" "CrowdNPC"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CrowdSystem/Private/CrowdVehicle.cpp" "CrowdVehicle"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CrowdSystem/Private/DailyCycleSystem.cpp" "DailyCycleSystem"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/CityCrowdGameMode.cpp" "GameMode"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/CityCrowdPlayerController.cpp" "PlayerController"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/CityCrowdCharacter.cpp" "Character"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/InteractionComponent.cpp" "InteractionComponent"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/QuestSystem.cpp" "QuestSystem"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/EconomySystem.cpp" "EconomySystem"
check_file "${PROJECT_ROOT}/CityCrowd/Source/CityCrowd/CityCrowdHUD.cpp" "HUD"
check_file "${PROJECT_ROOT}/scripts/build.sh" "Build script"
check_file "${PROJECT_ROOT}/scripts/test.sh" "Test script"
check_file "${PROJECT_ROOT}/scripts/deploy.sh" "Deploy script"
check_file "${PROJECT_ROOT}/docker/Dockerfile.build" "Dockerfile.build"
check_file "${PROJECT_ROOT}/docker/Dockerfile.server" "Dockerfile.server"

echo ""
echo "============================================"
echo " Validation Complete!"
echo "============================================"
