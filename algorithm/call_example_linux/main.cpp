#include <QCoreApplication>
#include <QLibrary>
#include <QDebug>
#include <QThread>
#include <QString>
#include <QFileInfo>
#include <QDir>
#include <cstdio>
#include <ctime>
#include <thread>
#include <chrono>

// ── 结构体定义（与 libuavAlgorithm.so 中的定义一致）──

typedef struct {
    int    droneId;
    double latitude;
    double longitude;
    double altitude;
    double roll;
    double pitch;
    double yaw;
    double speed;
    double battery;
    double timestamp;
} UAVStatus;

typedef struct {
    int    targetId;
    double latitude;
    double longitude;
    double altitude;
    int    targetType;
    int    status;
    double confidence;
    double timestamp;
} TargetStatus;

// ── 函数指针类型 ──

typedef bool (*SetPathFunc)(const QString&, const QString&);
typedef bool (*ReceiveInitPacketFunc)(const QString&);
typedef bool (*ReceiveRealTimeDataFunc)(const QString&);
typedef bool (*RunAlgorithmFunc)(const QString&);
typedef int  (*GetStatusFunc)();
typedef const char* (*GetNameFunc)();
typedef void (*ClearRealTimeDataFunc)();

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    // ── 1. 配置库文件路径 ──
    QString soPath = "/opt/uavDemo/lib/libuavAlgorithm.so";
    if (argc > 1) {
        soPath = argv[1];  // 支持命令行指定 .so 路径
    }

    // ── 2. 加载动态库 ──
    printf("[INFO] Loading: %s\n", qPrintable(soPath));
    QLibrary lib(soPath);
    if (!lib.load()) {
        qCritical() << "[FAIL] Cannot load library:" << lib.errorString();
        return 1;
    }
    printf("[OK] Library loaded\n");

    // ── 3. 解析函数指针 ──
    auto setPath            = (SetPathFunc)            lib.resolve("setPath");
    auto receiveInitPacket  = (ReceiveInitPacketFunc)  lib.resolve("receiveInitPacket");
    auto receiveRealTimeData= (ReceiveRealTimeDataFunc)lib.resolve("receiveRealTimeData");
    auto runAlgorithm       = (RunAlgorithmFunc)       lib.resolve("runAlgorithm");
    auto getStatus          = (GetStatusFunc)          lib.resolve("getStatus");
    auto getName            = (GetNameFunc)            lib.resolve("getName");
    auto clearRealTimeData  = (ClearRealTimeDataFunc)  lib.resolve("clearRealTimeData");

    if (!setPath || !receiveInitPacket || !receiveRealTimeData ||
        !runAlgorithm || !getStatus || !getName || !clearRealTimeData) {
        qCritical() << "[FAIL] Failed to resolve function pointers";
        return 1;
    }
    printf("[OK] All 7 function pointers resolved\n");

    // ── 4. 准备场景文件（确保存在）──
    QString sceneFile = "/tmp/test_scene.xml";
    QFileInfo sceneInfo(sceneFile);
    if (!sceneInfo.exists()) {
        // 创建一个简单的场景 XML 文件作为测试
        QFile file(sceneFile);
        if (file.open(QIODevice::WriteOnly)) {
            file.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Scene><Name>TestMission</Name></Scene>\n");
            file.close();
        }
    }

    QString outputDir = "/tmp/uav_output";
    QDir().mkpath(outputDir);

    // ── 5. 接收初始化包 ──
    printf("\n[STEP 1] receiveInitPacket(\"%s\")\n", qPrintable(sceneFile));
    if (!receiveInitPacket(sceneFile)) {
        qCritical() << "[FAIL] receiveInitPacket failed";
        return 1;
    }
    printf("[OK] Init packet received\n");

    // ── 6. 设置输出路径 ──
    printf("\n[STEP 2] setPath(\"%s\", \"%s\")\n",
           qPrintable(sceneFile), qPrintable(outputDir));
    if (!setPath(sceneFile, outputDir)) {
        qCritical() << "[FAIL] setPath failed";
        return 1;
    }
    printf("[OK] Paths configured\n");

    // ── 7. 启动实时数据推送线程 ──
    printf("\n[STEP 3] Starting real-time data thread...\n");
    bool dataThreadRunning = true;
    std::thread dataThread([&]() {
        int pushCount = 0;
        while (dataThreadRunning) {
            double ts = (double)time(nullptr);

            QString xml = QString(
                "<RealTimeData>"
                "<UAV droneId=\"1\" latitude=\"30.1234\" longitude=\"120.5678\""
                "     altitude=\"150.0\" roll=\"1.5\" pitch=\"-0.3\" yaw=\"45.2\""
                "     speed=\"15.0\" battery=\"85.0\" timestamp=\"%1\"/>"
                "<UAV droneId=\"2\" latitude=\"30.2345\" longitude=\"120.6789\""
                "     altitude=\"200.0\" roll=\"0.8\" pitch=\"0.2\" yaw=\"90.0\""
                "     speed=\"12.0\" battery=\"72.0\" timestamp=\"%1\"/>"
                "<Target targetId=\"101\" latitude=\"30.15\" longitude=\"120.5\""
                "        altitude=\"5.0\" targetType=\"1\" status=\"2\""
                "        confidence=\"0.95\" timestamp=\"%1\"/>"
                "</RealTimeData>"
            ).arg(QString::number(ts));

            if (!receiveRealTimeData(xml)) {
                qWarning() << "[WARN] receiveRealTimeData failed at push #" << pushCount;
            }
            pushCount++;

            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        printf("[INFO] Data thread stopped after %d pushes\n", pushCount);
    });

    // 先推送几条数据再启动算法
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // ── 8. 后台线程执行算法 ──
    printf("\n[STEP 4] Starting algorithm in background thread...\n");
    std::thread algoThread([&]() {
        printf("[ALGO] Algorithm started...\n");
        bool ok = runAlgorithm("TestMission001");
        if (ok) {
            printf("[ALGO] Algorithm completed successfully\n");
        } else {
            qCritical() << "[ALGO] Algorithm failed";
        }
    });
    algoThread.detach();

    // ── 9. 轮询等待完成 ──
    printf("\n[STEP 5] Waiting for algorithm to complete...\n");
    int lastStatus = -99;
    while (true) {
        int status = getStatus();
        if (status != lastStatus) {
            const char* statusNames[] = {"Working(0)", "Completed(1)", "Error(-2)", "NoWork(-1)"};
            int idx = (status == 0) ? 0 : (status == 1) ? 1 : (status == -2) ? 2 : 3;
            printf("  Status: %s\n", statusNames[idx]);
            lastStatus = status;
        }
        if (status != 0) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    // ── 10. 停止数据线程 ──
    dataThreadRunning = false;
    if (dataThread.joinable()) {
        dataThread.join();
    }

    // ── 11. 获取结果 ──
    printf("\n[STEP 6] Results:\n");
    int finalStatus = getStatus();
    if (finalStatus == 1) {
        const char* zipPath = getName();
        printf("  Status : Completed\n");
        printf("  ZIP    : %s\n", zipPath ? zipPath : "(null)");
        printf("  Output : %s\n", qPrintable(outputDir));
    } else {
        printf("  Status : %d (ERROR)\n", finalStatus);
    }

    // ── 12. 清理 ──
    printf("\n[STEP 7] Cleanup...\n");
    clearRealTimeData();
    lib.unload();
    printf("[DONE] Library unloaded. Exit.\n");

    return 0;
}
