#!/bin/bash
# ============================================================
# CityCrowd - Docker 部署脚本
# 将编译好的Server打包为Docker镜像并部署
# ============================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
PROJECT_NAME="CityCrowd"
DOCKER_IMAGE="citycrowd-server"
DOCKER_TAG="${DOCKER_TAG:-latest}"
BUILD_DIR="${BUILD_DIR:-${PROJECT_ROOT}/Build}"
DOCKER_DIR="${PROJECT_ROOT}/docker"

echo "============================================"
echo " CityCrowd Docker Deploy Script"
echo "============================================"
echo "Project:     ${PROJECT_NAME}"
echo "Image:       ${DOCKER_IMAGE}:${DOCKER_TAG}"
echo "Build Dir:   ${BUILD_DIR}"
echo "============================================"

# 检查构建产物
SERVER_DIR="${BUILD_DIR}/LinuxServer"
if [ ! -d "${SERVER_DIR}" ]; then
    echo "ERROR: Build output not found at ${SERVER_DIR}"
    echo "Run build.sh first"
    exit 1
fi

# 复制构建产物到Docker上下文
echo "[1/4] Preparing Docker context..."
mkdir -p "${DOCKER_DIR}/LinuxServer"
cp -r "${SERVER_DIR}"/* "${DOCKER_DIR}/LinuxServer/"

# 构建Docker镜像
echo "[2/4] Building Docker image..."
docker build \
    -t "${DOCKER_IMAGE}:${DOCKER_TAG}" \
    -f "${DOCKER_DIR}/Dockerfile.server" \
    "${DOCKER_DIR}"

# 清理临时文件
echo "[3/4] Cleaning up..."
rm -rf "${DOCKER_DIR}/LinuxServer"

# 显示镜像信息
echo "[4/4] Docker image built successfully!"
docker images "${DOCKER_IMAGE}:${DOCKER_TAG}"

echo ""
echo "============================================"
echo " Deploy Instructions"
echo "============================================"
echo ""
echo "# Run server locally:"
echo "docker run -d \\"
echo "  --name citycrowd-server \\"
echo "  -p 7777:7777/udp \\"
echo "  -e UE_SERVER_MAP=/Game/Maps/CityMap \\"
echo "  ${DOCKER_IMAGE}:${DOCKER_TAG}"
echo ""
echo "# View logs:"
echo "docker logs -f citycrowd-server"
echo ""
echo "# Stop server:"
echo "docker stop citycrowd-server && docker rm citycrowd-server"
echo ""
echo "============================================"
