# UAV Algorithm Linux 动态库接口说明

## 概述

UAV Algorithm Linux 版本动态库：`libuavAlgorithm.so`，用于无人机性能评估数据处理。

库文件部署路径：`/opt/uavDemo/lib/libuavAlgorithm.so`
头文件路径：`/opt/uavDemo/include/uavAlgorithm.h`

---

## 依赖安装（Ubuntu / Debian）

```bash
sudo apt-get update
sudo apt-get install -y qtbase5-dev libqt5xml5-dev
```

---

## 加载方式（QLibrary）

```cpp
#include <QLibrary>
#include <QDebug>

QLibrary* lib = new QLibrary("/opt/uavDemo/lib/libuavAlgorithm.so");
if (!lib->load()) {
    qWarning() << "Failed to load libuavAlgorithm.so:" << lib->errorString();
    return -1;
}
```

### 解析函数指针

```cpp
// 配置
bool (*setPath)(const QString&, const QString&) =
    (bool (*)(const QString&, const QString&))lib->resolve("setPath");

// 初始化
bool (*receiveInitPacket)(const QString&) =
    (bool (*)(const QString&))lib->resolve("receiveInitPacket");

// 实时数据
bool (*receiveRealTimeData)(const QString&) =
    (bool (*)(const QString&))lib->resolve("receiveRealTimeData");

// 执行
bool (*runAlgorithm)(const QString&) =
    (bool (*)(const QString&))lib->resolve("runAlgorithm");

// 状态
int (*getStatus)() =
    (int (*)())lib->resolve("getStatus");

// 输出路径
const char* (*getName)() =
    (const char* (*)())lib->resolve("getName");

// 清理
void (*clearRealTimeData)() =
    (void (*)())lib->resolve("clearRealTimeData");
```

---

## 数据结构

### UAVStatus — 无人机状态
```cpp
typedef struct {
    int    droneId;
    double latitude, longitude, altitude;
    double roll, pitch, yaw;
    double speed, battery, timestamp;
} UAVStatus;
```

### TargetStatus — 目标状态
```cpp
typedef struct {
    int    targetId;
    double latitude, longitude, altitude;
    int    targetType;   // 0=未知, 1=固定, 2=移动, 3=空中
    int    status;       // 0=未发现, 1=跟踪中, 2=已锁定, 3=已摧毁
    double confidence;   // 0.0-1.0
    double timestamp;
} TargetStatus;
```

### Status 枚举
| 值 | 说明 |
|----|------|
| -1 | 无任务 |
| 0 | 处理中 |
| 1 | 已完成 |
| -2 | 错误 |

---

## 接口列表

### 1. setPath — 设置路径
```cpp
bool setPath(const QString& aSourceFilePath, const QString& aDestDirPath);
```
设置源 XML 文件路径和输出目录路径。

### 2. receiveInitPacket — 接收初始化包
```cpp
bool receiveInitPacket(const QString& aSceneFilePath);
```
接收场景文件完整路径（如 `/home/user/scenarios/mission_001.xml`）。

### 3. receiveRealTimeData — 接收实时数据
```cpp
bool receiveRealTimeData(const QString& aXmlData);
```
接收 XML 格式实时数据包：

```xml
<RealTimeData>
    <UAV droneId="1" latitude="30.1234" longitude="120.5678" altitude="150.0"
         roll="1.5" pitch="-0.3" yaw="45.2" speed="15.0"
         battery="85.0" timestamp="1750900000.0"/>
    <Target targetId="101" latitude="30.15" longitude="120.5" altitude="5.0"
            targetType="1" status="2" confidence="0.95"
            timestamp="1750900000.0"/>
</RealTimeData>
```

### 4. runAlgorithm — 执行算法
```cpp
bool runAlgorithm(const QString& aSceneName);
```
执行算法，阻塞 10 秒，生成 HTML/XML/ZIP 到输出目录。

### 5. getStatus — 获取状态
```cpp
int getStatus();
```

### 6. getName — 获取 ZIP 路径
```cpp
const char* getName();
```

### 7. clearRealTimeData — 清空缓存
```cpp
void clearRealTimeData();
```

---

## 调用示例

```cpp
// 1. 接收初始化包
receiveInitPacket("/home/user/scenarios/mission_001.xml");

// 2. 设置输出目录
setPath("/home/user/scenarios/mission_001.xml", "/home/user/output");

// 3. 推送实时数据
QString xml = QString(
    "<RealTimeData>"
    "<UAV droneId=\"1\" latitude=\"30.1\" longitude=\"120.5\" altitude=\"100.0\""
    "     roll=\"0\" pitch=\"0\" yaw=\"45.0\" speed=\"10.0\""
    "     battery=\"80.0\" timestamp=\"%1\"/>"
    "<Target targetId=\"101\" latitude=\"30.15\" longitude=\"120.55\" altitude=\"0\""
    "        targetType=\"1\" status=\"2\" confidence=\"0.95\" timestamp=\"%1\"/>"
    "</RealTimeData>"
).arg(QString::number(time(nullptr)));
receiveRealTimeData(xml);

// 4. 后台线程执行算法
std::thread algoThread([&]() {
    runAlgorithm("Mission001");
});

// 5. 轮询状态
while (getStatus() == 0) {
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
}
printf("ZIP: %s\n", getName());

// 6. 清理
clearRealTimeData();
```

---

## 编译命令

```bash
g++ -std=c++11 -fPIC \
    -I/usr/include/x86_64-linux-gnu/qt5 \
    -I/usr/include/x86_64-linux-gnu/qt5/QtCore \
    -I/opt/uavDemo/include \
    -L/opt/uavDemo/lib \
    call_example_linux.cpp \
    -lQt5Core -lQLibrary \
    -o call_example_linux
```

或使用 qmake / CMake：

```cmake
find_package(Qt5 COMPONENTS Core REQUIRED)
target_link_libraries(call_example_linux Qt5::Core)
```

---

## 运行时

```bash
export LD_LIBRARY_PATH=/opt/uavDemo/lib:$LD_LIBRARY_PATH
./call_example_linux
```

---

## 版本历史

- v1.0.0 (2026-06-15): setPath, runAlgorithm, getStatus, getName
- v1.1.0 (2026-07-10): 新增 receiveInitPacket, receiveRealTimeData, clearRealTimeData
