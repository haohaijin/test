#!/bin/bash
# =============================================
#  UAV Algorithm Linux 调用示例 编译脚本
# =============================================

set -e

echo "=== Building UAV Algorithm Call Example ==="

# 1. 创建 build 目录
mkdir -p build
cd build

# 2. CMake 配置
cmake .. -DCMAKE_BUILD_TYPE=Release

# 3. 编译
make -j$(nproc)

echo ""
echo "=== Build complete ==="
echo "Binary: $(pwd)/call_uav_algorithm"
echo ""
echo "Usage:"
echo "  ./call_uav_algorithm                          # 使用默认 .so 路径"
echo "  ./call_uav_algorithm /path/to/libuavAlgorithm.so  # 指定 .so 路径"
echo ""
echo "Note: Make sure libuavAlgorithm.so is accessible."
echo "      export LD_LIBRARY_PATH=/opt/uavDemo/lib:\$LD_LIBRARY_PATH"
