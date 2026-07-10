#ifndef UAVALGORITHM_H
#define UAVALGORITHM_H

#include <QString>
#include <QStringList>
#include <vector>

#ifdef ALGORITHM_EXPORTS
#define ALGORITHM_API Q_DECL_EXPORT
#else
#define ALGORITHM_API Q_DECL_IMPORT
#endif

// ── 实时数据 C 结构体（ABI 安全，跨平台/跨编译器兼容）──

/// 无人机状态数据包
typedef struct {
    int    droneId;       // 无人机ID
    double latitude;      // 纬度 (WGS84)
    double longitude;     // 经度 (WGS84)
    double altitude;      // 高度, 单位: 米
    double roll;          // 滚转角, 单位: 度
    double pitch;         // 俯仰角, 单位: 度
    double yaw;           // 偏航角, 单位: 度
    double speed;         // 速度, 单位: m/s
    double battery;       // 电量, 0-100
    double timestamp;     // 时间戳 (Unix epoch, 秒)
} UAVStatus;

/// 任务目标状态数据包
typedef struct {
    int    targetId;      // 目标ID
    double latitude;      // 纬度 (WGS84)
    double longitude;     // 经度 (WGS84)
    double altitude;      // 高度, 单位: 米
    int    targetType;    // 目标类型 (0=未知, 1=固定, 2=移动, 3=空中)
    int    status;        // 状态 (0=未发现, 1=跟踪中, 2=已锁定, 3=已摧毁)
    double confidence;    // 置信度, 0.0-1.0
    double timestamp;     // 时间戳 (Unix epoch, 秒)
} TargetStatus;

class ALGORITHM_API uavAlgorithm
{
public:
    // Global status: -1 = no work, 0 = working, 1 = completed, -2 = error
    enum Status {
        StatusNoWork = -1,
        StatusWorking = 0,
        StatusCompleted = 1,
        StatusError = -2
    };

    uavAlgorithm();
    ~uavAlgorithm();

    // Set paths for algorithm
    // aSourceFilePath: source XML file path including filename (must exist)
    // aDestDirPath: destination directory path for output (directory only, no filename)
    // Returns: true if paths are valid, false otherwise
    bool setPath(const QString& aSourceFilePath, const QString& aDestDirPath);

    // Get last error message
    QString getLastError() const;

    // Run algorithm with scene name (no return value)
    // Algorithm processes source XML and generates output
    // Returns: true if algorithm ran successfully, false otherwise
    bool runAlgorithm(const QString& aSceneName);

    // Get current global status
    int getStatus() const;

    // Get version
    QString getVersion() const;

    // Get last generated HTML path
    QString getLastHtmlPath() const;

    // Get generated ZIP file path
    const char* getName() const;

    // ── 新增：实时数据接口 ──

    /// 接收初始化包（场景文件全路径，含文件名）
    /// 在 runAlgorithm 之前调用，由外部系统推送场景配置
    bool receiveInitPacket(const QString& aSceneFilePath);

    /// 接收实时运行数据（XML 格式）
    /// 运行过程中外部系统持续推送 XML 数据包，内部解析后以 vector 存储
    bool receiveRealTimeData(const QString& aXmlData);

    /// 获取已缓存的无人机状态数据
    const std::vector<UAVStatus>& getUAVStatusList() const { return mUavStatusList; }

    /// 获取已缓存的目标状态数据
    const std::vector<TargetStatus>& getTargetStatusList() const { return mTargetStatusList; }

    /// 清空实时数据缓存
    void clearRealTimeData();

private:
    // Validate paths
    bool validatePaths() const;

    // Generate static HTML page
    void generateHtml(const QString& aSceneName);

    // Pack output into ZIP file
    void packZip();

    QString mSourceXmlPath;
    QString mDestXmlPath;
    QString mLastError;
    int mStatus;
    QString mLastHtmlPath;
    QString mZipPath;

    // ── 实时数据缓存 ──
    std::vector<UAVStatus>   mUavStatusList;
    std::vector<TargetStatus> mTargetStatusList;
    QString                  mInitSceneFilePath;   // 初始化包中的场景文件路径
};

// C-linkage exports for dynamic loading
extern "C" {
    ALGORITHM_API bool setPath(const QString& aSourceXmlPath, const QString& aDestXmlPath);
    ALGORITHM_API bool runAlgorithm(const QString& aSceneName);
    ALGORITHM_API int getStatus();
    ALGORITHM_API QString getLastError();
    ALGORITHM_API QString getVersion();
    ALGORITHM_API QString getLastHtmlPath();
    ALGORITHM_API const char* getName();

    // ── 新增 C 导出 ──
    ALGORITHM_API bool receiveInitPacket(const QString& aSceneFilePath);
    ALGORITHM_API bool receiveRealTimeData(const QString& aXmlData);
    ALGORITHM_API void clearRealTimeData();
}

#endif // UAVALGORITHM_H