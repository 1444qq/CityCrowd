#!/bin/bash
# ============================================================
# CityCrowd - UE5 Linux Server 构建脚本
# 用于在CloudStudio或CI环境中编译UE项目
# ============================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
PROJECT_NAME="CityCrowd"
UE_ENGINE_DIR="${UE_ENGINE_DIR:-/workspace/ue5-source}"
BUILD_CONFIG="${BUILD_CONFIG:-Development}"
BUILD_PLATFORM="${BUILD_PLATFORM:-Linux}"
BUILD_TARGET="${BUILD_TARGET:-Server}"
OUTPUT_DIR="${OUTPUT_DIR:-${PROJECT_ROOT}/Build}"

echo "============================================"
echo " CityCrowd Build Script"
echo "============================================"
echo "Project:     ${PROJECT_NAME}"
echo "Engine:      ${UE_ENGINE_DIR}"
echo "Config:      ${BUILD_CONFIG}"
echo "Platform:    ${BUILD_PLATFORM}"
echo "Target:      ${BUILD_TARGET}"
echo "Output:      ${OUTPUT_DIR}"
echo "============================================"

# 检查UE引擎
if [ ! -f "${UE_ENGINE_DIR}/Engine/Build/BatchFiles/RunUAT.sh" ]; then
    echo "ERROR: UE engine not found at ${UE_ENGINE_DIR}"
    echo "Set UE_ENGINE_DIR environment variable to UE5 source directory"
    exit 1
fi

# 生成项目文件
echo "[1/4] Generating project files..."
${UE_ENGINE_DIR}/Engine/Build/BatchFiles/RunUAT.sh \
    GenerateProjectFiles \
    -project="${PROJECT_ROOT}/${PROJECT_NAME}.uproject" \
    -game \
    -engine \
    -progress

# 编译项目
echo "[2/4] Building ${PROJECT_NAME}${BUILD_TARGET}..."
${UE_ENGINE_DIR}/Engine/Build/BatchFiles/RunUAT.sh \
    BuildCookRun \
    -project="${PROJECT_ROOT}/${PROJECT_NAME}.uproject" \
    -platform=${BUILD_PLATFORM} \
    -clientconfig=${BUILD_CONFIG} \
    -serverconfig=${BUILD_CONFIG} \
    -server \
    -build \
    -nop4 \
    -utf8output

# 创建输出目录
mkdir -p "${OUTPUT_DIR}"

# Cook 资产
echo "[3/4] Cooking content..."
${UE_ENGINE_DIR}/Engine/Build/BatchFiles/RunUAT.sh \
    BuildCookRun \
    -project="${PROJECT_ROOT}/${PROJECT_NAME}.uproject" \
    -platform=${BUILD_PLATFORM} \
    -serverconfig=${BUILD_CONFIG} \
    -server \
    -cook \
    -stage \
    -pak \
    -archive \
    -archivedirectory="${OUTPUT_DIR}" \
    -nop4 \
    -utf8output

echo "[4/4] Build complete!"
echo ""
echo "Build output: ${OUTPUT_DIR}"
echo "Server binary: ${OUTPUT_DIR}/${PROJECT_NAME}/Binaries/${BUILD_PLATFORM}/${PROJECT_NAME}Server"

# 统计
if [ -f "${OUTPUT_DIR}/${PROJECT_NAME}/Binaries/${BUILD_PLATFORM}/${PROJECT_NAME}Server" ]; then
    BINARY_SIZE=$(du -h "${OUTPUT_DIR}/${PROJECT_NAME}/Binaries/${BUILD_PLATFORM}/${PROJECT_NAME}Server" | cut -f1)
    echo "Binary size: ${BINARY_SIZE}"
fi

echo "============================================"
echo " Build Successful!"
echo "============================================"
