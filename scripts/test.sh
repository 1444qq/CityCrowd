#!/bin/bash
# ============================================================
# CityCrowd - 自动化测试脚本
# 使用UE Commandlet在无头模式下运行测试
# ============================================================

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
PROJECT_NAME="CityCrowd"
UE_ENGINE_DIR="${UE_ENGINE_DIR:-/workspace/ue5-source}"
TEST_REPORT_DIR="${TEST_REPORT_DIR:-${PROJECT_ROOT}/TestResults}"
TEST_FILTER="${TEST_FILTER:-CityCrowd}"

echo "============================================"
echo " CityCrowd Test Script"
echo "============================================"
echo "Project:     ${PROJECT_NAME}"
echo "Engine:      ${UE_ENGINE_DIR}"
echo "Filter:      ${TEST_FILTER}"
echo "Report:      ${TEST_REPORT_DIR}"
echo "============================================"

# 创建测试报告目录
mkdir -p "${TEST_REPORT_DIR}"

# 运行自动化测试 (使用nullrhi跳过渲染)
echo "[1/3] Running automation tests..."
${UE_ENGINE_DIR}/Engine/Binaries/Linux/UnrealEditor-Cmd \
    "${PROJECT_ROOT}/${PROJECT_NAME}.uproject" \
    -nullrhi \
    -unattended \
    -nopause \
    -ExecCmds="Automation RunTests ${TEST_FILTER}" \
    -TestExit="Automation Test Queue Empty" \
    -log="${TEST_REPORT_DIR}/TestLog.log" \
    -ReportOutputPath="${TEST_REPORT_DIR}"

# 检查测试结果
echo "[2/3] Checking test results..."

TEST_LOG="${TEST_REPORT_DIR}/TestLog.log"
if [ -f "${TEST_LOG}" ]; then
    echo "Test log found: ${TEST_LOG}"
    
    # 统计测试结果
    TOTAL_TESTS=$(grep -c "Test Completed" "${TEST_LOG}" 2>/dev/null || echo "0")
    PASSED_TESTS=$(grep -c "Test Passed" "${TEST_LOG}" 2>/dev/null || echo "0")
    FAILED_TESTS=$(grep -c "Test Failed" "${TEST_LOG}" 2>/dev/null || echo "0")
    
    echo "Total tests:  ${TOTAL_TESTS}"
    echo "Passed:       ${PASSED_TESTS}"
    echo "Failed:       ${FAILED_TESTS}"
else
    echo "WARNING: Test log not found"
    TOTAL_TESTS=0
    PASSED_TESTS=0
    FAILED_TESTS=0
fi

# 生成测试报告
echo "[3/3] Generating test report..."
REPORT_FILE="${TEST_REPORT_DIR}/TestReport.md"

cat > "${REPORT_FILE}" << EOF
# CityCrowd Test Report

**Date:** $(date '+%Y-%m-%d %H:%M:%S')
**Project:** ${PROJECT_NAME}
**Test Filter:** ${TEST_FILTER}

## Results

| Metric | Count |
|--------|-------|
| Total Tests | ${TOTAL_TESTS} |
| Passed | ${PASSED_TESTS} |
| Failed | ${FAILED_TESTS} |

## Environment
- OS: $(uname -a)
- CPU Cores: $(nproc)
- Memory: $(free -h | grep Mem | awk '{print $2}')
- UE Engine: ${UE_ENGINE_DIR}

EOF

echo "Report generated: ${REPORT_FILE}"

# 如果有失败测试，返回非零退出码
if [ "${FAILED_TESTS}" -gt 0 ]; then
    echo ""
    echo "============================================"
    echo " TESTS FAILED: ${FAILED_TESTS} failure(s) detected"
    echo "============================================"
    exit 1
fi

echo ""
echo "============================================"
echo " All Tests Passed!"
echo "============================================"
