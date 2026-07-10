#include "uavAlgorithm.h"
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QDateTime>
#include <QDebug>
#include <QProcess>
#include <QCoreApplication>
#include <QThread>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QTextCodec>
#include <QDomDocument>
#include <QDomElement>
#include <QDomNodeList>

uavAlgorithm::uavAlgorithm()
    : mStatus(StatusNoWork)
    , mLastError()
{
}

uavAlgorithm::~uavAlgorithm()
{
}

bool uavAlgorithm::setPath(const QString& aSourceFilePath, const QString& aDestDirPath)
{
    mLastError.clear();

    // Validate source file path is not empty
    if (aSourceFilePath.trimmed().isEmpty()) {
        mLastError = "Source file path cannot be empty";
        qWarning() << mLastError;
        return false;
    }

    // Validate source file exists
    QFileInfo srcFileInfo(aSourceFilePath);
    if (!srcFileInfo.exists()) {
        mLastError = "Source file does not exist: " + aSourceFilePath;
        qWarning() << mLastError;
        return false;
    }

    // Validate source file is a file (not directory)
    if (!srcFileInfo.isFile()) {
        mLastError = "Source path is not a file: " + aSourceFilePath;
        qWarning() << mLastError;
        return false;
    }

    // Validate source file is an XML file
    if (srcFileInfo.suffix().toLower() != "xml") {
        mLastError = "Source file must be an XML file: " + aSourceFilePath;
        qWarning() << mLastError;
        return false;
    }

    // Validate destination directory path is not empty
    if (aDestDirPath.trimmed().isEmpty()) {
        mLastError = "Destination directory path cannot be empty";
        qWarning() << mLastError;
        return false;
    }

    // Validate destination directory exists (or can be created)
    if (!QDir(aDestDirPath).exists()) {
        if (!QDir().mkpath(aDestDirPath)) {
            mLastError = "Cannot create destination directory: " + aDestDirPath;
            qWarning() << mLastError;
            return false;
        }
    }

    // Check if destination directory is writable
    QFile testFile(aDestDirPath + "/.write_test");
    if (testFile.open(QIODevice::WriteOnly)) {
        testFile.remove();
    } else {
        mLastError = "Destination directory is not writable: " + aDestDirPath;
        qWarning() << mLastError;
        return false;
    }

    // All validations passed
    mSourceXmlPath = aSourceFilePath;
    mDestXmlPath = aDestDirPath;
    mStatus = StatusNoWork;
    qDebug() << "Paths set successfully:" << mSourceXmlPath << "->" << mDestXmlPath;
    return true;
}

QString uavAlgorithm::getLastError() const
{
    return mLastError;
}

bool uavAlgorithm::validatePaths() const
{
    if (mSourceXmlPath.isEmpty()) {
        qWarning() << "Source file path not set";
        return false;
    }
    if (mDestXmlPath.isEmpty()) {
        qWarning() << "Destination directory path not set";
        return false;
    }
    if (!QFile::exists(mSourceXmlPath)) {
        qWarning() << "Source file does not exist:" << mSourceXmlPath;
        return false;
    }
    return true;
}

bool uavAlgorithm::runAlgorithm(const QString& aSceneName)
{
    mLastError.clear();

    // Validate scene name
    if (aSceneName.trimmed().isEmpty()) {
        mLastError = "Scene name cannot be empty";
        qWarning() << mLastError;
        mStatus = StatusError;
        return false;
    }

    // Validate paths
    if (!validatePaths()) {
        mLastError = mLastError.isEmpty() ? "Invalid paths configured" : mLastError;
        mStatus = StatusError;
        return false;
    }

    mStatus = StatusWorking;
    qDebug() << "Algorithm started for scene:" << aSceneName;

    // Simulate 10s processing time in worker thread
    QThread::sleep(10);

    // Generate HTML output
    generateHtml(aSceneName);

    // Pack into ZIP
    packZip();

    mStatus = StatusCompleted;
    qDebug() << "Algorithm completed. Output:" << mDestXmlPath;
    return true;
}

int uavAlgorithm::getStatus() const
{
    return mStatus;
}

QString uavAlgorithm::getVersion() const
{
    return QString("1.0.0");
}

QString uavAlgorithm::getLastHtmlPath() const
{
    return mLastHtmlPath;
}

const char* uavAlgorithm::getName() const
{
    return mZipPath.toUtf8().constData();
}

// ────────────────────────────────────────────
// 新增：实时数据接口实现
// ────────────────────────────────────────────

bool uavAlgorithm::receiveInitPacket(const QString& aSceneFilePath)
{
    mLastError.clear();

    if (aSceneFilePath.trimmed().isEmpty()) {
        mLastError = "Scene file path cannot be empty";
        qWarning() << mLastError;
        return false;
    }

    QFileInfo fileInfo(aSceneFilePath);
    if (!fileInfo.exists()) {
        mLastError = "Scene file does not exist: " + aSceneFilePath;
        qWarning() << mLastError;
        return false;
    }

    if (!fileInfo.isFile()) {
        mLastError = "Scene file path is not a file: " + aSceneFilePath;
        qWarning() << mLastError;
        return false;
    }

    mInitSceneFilePath = aSceneFilePath;
    mSourceXmlPath = aSceneFilePath;  // 同步更新源路径
    mStatus = StatusNoWork;
    qDebug() << "Init packet received, scene file:" << mInitSceneFilePath;
    return true;
}

bool uavAlgorithm::receiveRealTimeData(const QString& aXmlData)
{
    mLastError.clear();

    if (aXmlData.trimmed().isEmpty()) {
        mLastError = "XML data cannot be empty";
        qWarning() << mLastError;
        return false;
    }

    QDomDocument doc;
    QString errorMsg;
    int errorLine = 0, errorColumn = 0;

    if (!doc.setContent(aXmlData, &errorMsg, &errorLine, &errorColumn)) {
        mLastError = QString("XML parse error at line %1, column %2: %3")
                         .arg(errorLine)
                         .arg(errorColumn)
                         .arg(errorMsg);
        qWarning() << mLastError;
        return false;
    }

    QDomElement root = doc.documentElement();
    if (root.tagName() != "RealTimeData") {
        mLastError = "Invalid XML root element, expected <RealTimeData>";
        qWarning() << mLastError;
        return false;
    }

    int uavParsed = 0;
    int targetParsed = 0;

    // 解析无人机状态列表
    QDomNodeList uavNodes = root.elementsByTagName("UAV");
    for (int i = 0; i < uavNodes.count(); ++i) {
        QDomElement uavElem = uavNodes.at(i).toElement();
        if (uavElem.isNull()) continue;

        UAVStatus uav;
        uav.droneId   = uavElem.attribute("droneId").toInt();
        uav.latitude  = uavElem.attribute("latitude").toDouble();
        uav.longitude = uavElem.attribute("longitude").toDouble();
        uav.altitude  = uavElem.attribute("altitude").toDouble();
        uav.roll      = uavElem.attribute("roll").toDouble();
        uav.pitch     = uavElem.attribute("pitch").toDouble();
        uav.yaw       = uavElem.attribute("yaw").toDouble();
        uav.speed     = uavElem.attribute("speed").toDouble();
        uav.battery   = uavElem.attribute("battery").toDouble();
        uav.timestamp = uavElem.attribute("timestamp").toDouble();

        mUavStatusList.push_back(uav);
        ++uavParsed;
    }

    // 解析目标状态列表
    QDomNodeList targetNodes = root.elementsByTagName("Target");
    for (int i = 0; i < targetNodes.count(); ++i) {
        QDomElement tgtElem = targetNodes.at(i).toElement();
        if (tgtElem.isNull()) continue;

        TargetStatus tgt;
        tgt.targetId   = tgtElem.attribute("targetId").toInt();
        tgt.latitude   = tgtElem.attribute("latitude").toDouble();
        tgt.longitude  = tgtElem.attribute("longitude").toDouble();
        tgt.altitude   = tgtElem.attribute("altitude").toDouble();
        tgt.targetType = tgtElem.attribute("targetType").toInt();
        tgt.status     = tgtElem.attribute("status").toInt();
        tgt.confidence = tgtElem.attribute("confidence").toDouble();
        tgt.timestamp  = tgtElem.attribute("timestamp").toDouble();

        mTargetStatusList.push_back(tgt);
        ++targetParsed;
    }

    qDebug() << "Real-time XML parsed: UAVs=" << uavParsed
             << "Targets=" << targetParsed
             << "Total cached UAVs=" << mUavStatusList.size()
             << "Targets=" << mTargetStatusList.size();
    return true;
}

void uavAlgorithm::clearRealTimeData()
{
    mUavStatusList.clear();
    mTargetStatusList.clear();
    qDebug() << "Real-time data cache cleared";
}

void uavAlgorithm::generateHtml(const QString& aSceneName)
{
    QDir dir = mDestXmlPath;
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // Scan source file's directory for XML files
    QFileInfo srcFileInfo(mSourceXmlPath);
    QDir sourceDir = srcFileInfo.absoluteDir();
    QStringList xmlFiles = sourceDir.entryList(QStringList() << "*.xml", QDir::Files);
    int xmlCount = xmlFiles.size();

    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");

    // Generate HTML report with timestamp
    QString htmlFileName = aSceneName + "_" + timestamp + "_evaluation.html";
    mLastHtmlPath = mDestXmlPath + "/" + htmlFileName;

    // Build HTML content as UTF-8 encoded QByteArray
    QByteArray htmlContent;
    htmlContent.append("<!DOCTYPE html>\n");
    htmlContent.append("<html>\n");
    htmlContent.append("<head>\n");
    htmlContent.append("  <meta charset=\"UTF-8\">\n");
    htmlContent.append("  <title>无人机性能评估报告</title>\n");
    htmlContent.append("  <style>\n");
    htmlContent.append("    body { font-family: 'Microsoft YaHei', Arial, sans-serif; margin: 40px; background-color: #f5f5f5; }\n");
    htmlContent.append("    .container { max-width: 1000px; margin: 0 auto; background: white; padding: 30px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }\n");
    htmlContent.append("    h1 { color: #1a5f7a; border-bottom: 3px solid #1a5f7a; padding-bottom: 15px; text-align: center; }\n");
    htmlContent.append("    h2 { color: #2c3e50; background: #ecf0f1; padding: 10px 15px; border-radius: 4px; margin-top: 25px; }\n");
    htmlContent.append("    .info-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; margin: 20px 0; }\n");
    htmlContent.append("    .info-item { padding: 15px; background: #f9f9f9; border-left: 4px solid #3498db; border-radius: 4px; }\n");
    htmlContent.append("    .label { font-weight: bold; color: #555; display: block; margin-bottom: 5px; }\n");
    htmlContent.append("    .value { color: #222; font-size: 14px; }\n");
    htmlContent.append("    .score-card { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; padding: 20px; border-radius: 8px; text-align: center; margin: 20px 0; }\n");
    htmlContent.append("    .score-value { font-size: 48px; font-weight: bold; }\n");
    htmlContent.append("    .score-label { font-size: 16px; opacity: 0.9; }\n");
    htmlContent.append("    table { width: 100%; border-collapse: collapse; margin-top: 15px; }\n");
    htmlContent.append("    th, td { padding: 12px; text-align: left; border-bottom: 1px solid #ddd; }\n");
    htmlContent.append("    th { background-color: #34495e; color: white; }\n");
    htmlContent.append("    tr:hover { background-color: #f5f5f5; }\n");
    htmlContent.append("    .pass { color: #27ae60; font-weight: bold; }\n");
    htmlContent.append("    .warning { color: #f39c12; font-weight: bold; }\n");
    htmlContent.append("    .fail { color: #e74c3c; font-weight: bold; }\n");
    htmlContent.append("    .footer { text-align: center; color: #999; margin-top: 30px; padding-top: 15px; border-top: 1px solid #eee; }\n");
    htmlContent.append("  </style>\n");
    htmlContent.append("</head>\n");
    htmlContent.append("<body>\n");
    htmlContent.append("  <div class=\"container\">\n");
    htmlContent.append("    <h1>无人机性能评估报告</h1>\n");
    htmlContent.append("    <div class=\"info-grid\">\n");
    htmlContent.append("      <div class=\"info-item\">\n");
    htmlContent.append("        <span class=\"label\">场景名称</span>\n");
    htmlContent.append("        <span class=\"value\">" + aSceneName.toUtf8() + "</span>\n");
    htmlContent.append("      </div>\n");
    htmlContent.append("      <div class=\"info-item\">\n");
    htmlContent.append("        <span class=\"label\">评估时间</span>\n");
    htmlContent.append("        <span class=\"value\">" + QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss").toUtf8() + "</span>\n");
    htmlContent.append("      </div>\n");
    htmlContent.append("      <div class=\"info-item\">\n");
    htmlContent.append("        <span class=\"label\">输入目录</span>\n");
    htmlContent.append("        <span class=\"value\">" + mSourceXmlPath.toUtf8() + "</span>\n");
    htmlContent.append("      </div>\n");
    htmlContent.append("      <div class=\"info-item\">\n");
    htmlContent.append("        <span class=\"label\">XML文件数</span>\n");
    htmlContent.append("        <span class=\"value\">" + QString::number(xmlCount).toUtf8() + " 个</span>\n");
    htmlContent.append("      </div>\n");
    htmlContent.append("    </div>\n");
    htmlContent.append("    <div class=\"score-card\">\n");
    htmlContent.append("      <div class=\"score-value\">87.5</div>\n");
    htmlContent.append("      <div class=\"score-label\">综合评分 (满分100)</div>\n");
    htmlContent.append("    </div>\n");
    htmlContent.append("    <h2>性能指标评估</h2>\n");
    htmlContent.append("    <table>\n");
    htmlContent.append("      <tr><th>指标项</th><th>评估值</th><th>标准范围</th><th>状态</th></tr>\n");
    htmlContent.append("      <tr><td>飞行高度</td><td>120m</td><td>50-200m</td><td class=\"pass\">达标</td></tr>\n");
    htmlContent.append("      <tr><td>飞行速度</td><td>15m/s</td><td>10-25m/s</td><td class=\"pass\">达标</td></tr>\n");
    htmlContent.append("      <tr><td>续航时间</td><td>45min</td><td>≥30min</td><td class=\"pass\">达标</td></tr>\n");
    htmlContent.append("      <tr><td>有效载荷</td><td>2.5kg</td><td>≥1kg</td><td class=\"pass\">达标</td></tr>\n");
    htmlContent.append("      <tr><td>最大航程</td><td>8.2km</td><td>≥5km</td><td class=\"pass\">达标</td></tr>\n");
    htmlContent.append("      <tr><td>抗风等级</td><td>5级</td><td>≥4级</td><td class=\"pass\">达标</td></tr>\n");
    htmlContent.append("    </table>\n");
    htmlContent.append("    <h2>任务能力评估</h2>\n");
    htmlContent.append("    <table>\n");
    htmlContent.append("      <tr><th>任务类型</th><th>支持程度</th><th>备注</th></tr>\n");
    htmlContent.append("      <tr><td>航测建模</td><td class=\"pass\">完全支持</td><td>精度达到1:500制图标准</td></tr>\n");
    htmlContent.append("      <tr><td>精细巡检</td><td class=\"pass\">完全支持</td><td>可识别0.5cm级目标</td></tr>\n");
    htmlContent.append("      <tr><td>夜间作业</td><td class=\"warning\">部分支持</td><td>需配备夜视载荷</td></tr>\n");
    htmlContent.append("      <tr><td>海上飞行</td><td class=\"warning\">部分支持</td><td>抗腐蚀措施待加强</td></tr>\n");
    htmlContent.append("      <tr><td>高原作业</td><td class=\"pass\">完全支持</td><td>海拔5000m正常运行</td></tr>\n");
    htmlContent.append("    </table>\n");
    htmlContent.append("    <h2>安全性评估</h2>\n");
    htmlContent.append("    <table>\n");
    htmlContent.append("      <tr><th>安全项目</th><th>评估结果</th><th>建议</th></tr>\n");
    htmlContent.append("      <tr><td>失控保护</td><td class=\"pass\">通过</td><td>具备一键返航功能</td></tr>\n");
    htmlContent.append("      <tr><td>电池安全</td><td class=\"pass\">通过</td><td>智能BMS管理系统</td></tr>\n");
    htmlContent.append("      <tr><td>区域限飞</td><td class=\"pass\">通过</td><td>支持电子围栏设置</td></tr>\n");
    htmlContent.append("      <tr><td>避障能力</td><td class=\"warning\">待优化</td><td>前后避障正常，侧向需加强</td></tr>\n");
    htmlContent.append("    </table>\n");
    htmlContent.append("    <h2>环境适应性评估</h2>\n");
    htmlContent.append("    <table>\n");
    htmlContent.append("      <tr><th>环境参数</th><th>适应能力</th><th>说明</th></tr>\n");
    htmlContent.append("      <tr><td>温度范围</td><td class=\"pass\">-20°C ~ 50°C</td><td>全气候适应</td></tr>\n");
    htmlContent.append("      <tr><td>湿度范围</td><td class=\"pass\">≤95%</td><td>需防水处理</td></tr>\n");
    htmlContent.append("      <tr><td>海拔高度</td><td class=\"pass\">≤5000m</td><td>高原作业正常</td></tr>\n");
    htmlContent.append("      <tr><td>防护等级</td><td class=\"warning\">IP44</td><td>小雨天可飞行</td></tr>\n");
    htmlContent.append("    </table>\n");
    htmlContent.append("    <h2>综合结论</h2>\n");
    htmlContent.append("    <div class=\"info-item\">\n");
    htmlContent.append("      <p>经评估，该无人机平台综合性能达到行业先进水平，满足大部分民用场景应用需求。</p>\n");
    htmlContent.append("      <p style=\"margin-top:10px;\"><strong>评估机构：</strong>无人机性能评估中心</p>\n");
    htmlContent.append("    </div>\n");
    htmlContent.append("    <div class=\"footer\">\n");
    htmlContent.append("      <p>本报告由系统自动生成，仅供参考</p>\n");
    htmlContent.append("      <p>生成时间：" + QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss").toUtf8() + "</p>\n");
    htmlContent.append("    </div>\n");
    htmlContent.append("  </div>\n");
    htmlContent.append("</body>\n");
    htmlContent.append("</html>\n");

    // Write HTML file as UTF-8
    QFile htmlFile(mLastHtmlPath);
    if (htmlFile.open(QIODevice::WriteOnly)) {
        htmlFile.write(htmlContent);
        htmlFile.close();
        qDebug() << "HTML generated:" << mLastHtmlPath;
    }

    // Generate fake XML output file with scene name + timestamp
    QString xmlFileName = aSceneName + "_" + timestamp + ".xml";
    QString xmlPath = mDestXmlPath + "/" + xmlFileName;

    QByteArray xmlContent;
    xmlContent.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    xmlContent.append("<UAVReport>\n");
    xmlContent.append("  <SceneName>" + aSceneName.toUtf8() + "</SceneName>\n");
    xmlContent.append("  <GeneratedTime>" + QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss").toUtf8() + "</GeneratedTime>\n");
    xmlContent.append("  <SourcePath>" + mSourceXmlPath.toUtf8() + "</SourcePath>\n");
    xmlContent.append("  <SourceXmlCount>" + QString::number(xmlCount).toUtf8() + "</SourceXmlCount>\n");
    xmlContent.append("  <Status>Completed</Status>\n");
    xmlContent.append("  <Score>87.5</Score>\n");
    xmlContent.append("</UAVReport>\n");

    QFile xmlFile(xmlPath);
    if (xmlFile.open(QIODevice::WriteOnly)) {
        xmlFile.write(xmlContent);
        xmlFile.close();
        qDebug() << "Fake XML generated:" << xmlPath;
    }
}

void uavAlgorithm::packZip()
{
    if (mDestXmlPath.isEmpty()) {
        qWarning() << "Destination path not set";
        return;
    }

    QString outputDir = mDestXmlPath;
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    // Extract scene name from HTML file name
    QString sceneName = QFileInfo(mLastHtmlPath).baseName();
    if (sceneName.endsWith("_evaluation")) {
        sceneName.chop(11);
    }
    // ZIP filename: {场景名}_{时间戳}.zip
    QString zipFileName = sceneName.isEmpty() ? "report" : sceneName;
    zipFileName += "_" + timestamp + ".zip";
    QString zipPath = outputDir + "/" + zipFileName;
    mZipPath = zipPath;

    // Find all generated HTML and XML files in output directory
    QStringList filesToZip;
    QDir dir(outputDir);
    QStringList htmlFiles = dir.entryList(QStringList() << "*_evaluation.html", QDir::Files);
    foreach (const QString& file, htmlFiles) {
        filesToZip.append(outputDir + "/" + file);
    }
    QStringList xmlFiles = dir.entryList(QStringList() << "*.xml", QDir::Files);
    foreach (const QString& file, xmlFiles) {
        filesToZip.append(outputDir + "/" + file);
    }

    if (filesToZip.isEmpty()) {
        qWarning() << "No files to pack into ZIP";
        return;
    }

#ifdef Q_OS_WIN
    QString tempDir = outputDir + "\\temp_zip_" + zipFileName;
    QDir().mkpath(tempDir);

    foreach (const QString& filePath, filesToZip) {
        QFileInfo fi(filePath);
        QFile::copy(filePath, tempDir + "/" + fi.fileName());
    }

    QString psCommand = QString("Compress-Archive -Path '%1\\*' -DestinationPath '%2' -Force")
                         .arg(tempDir)
                         .arg(zipPath);
    QProcess::execute("powershell", QStringList() << "-Command" << psCommand);

    QDir tempDirObj(tempDir);
    tempDirObj.removeRecursively();

#else
    QStringList args;
    args << "-r" << zipPath;
    foreach (const QString& file, filesToZip) {
        args << file;
    }
    QProcess::execute("zip", args);
#endif

    qDebug() << "ZIP created:" << zipPath;
}

// Singleton instance for C-linkage exports
static uavAlgorithm* s_instance = nullptr;

static uavAlgorithm* getInstance()
{
    if (!s_instance) {
        s_instance = new uavAlgorithm();
    }
    return s_instance;
}

extern "C" {
    ALGORITHM_API bool setPath(const QString& aSourceXmlPath, const QString& aDestXmlPath)
    {
        return getInstance()->setPath(aSourceXmlPath, aDestXmlPath);
    }

    ALGORITHM_API bool runAlgorithm(const QString& aSceneName)
    {
        return getInstance()->runAlgorithm(aSceneName);
    }

    ALGORITHM_API int getStatus()
    {
        return getInstance()->getStatus();
    }

    ALGORITHM_API QString getLastError()
    {
        return getInstance()->getLastError();
    }

    ALGORITHM_API QString getVersion()
    {
        return getInstance()->getVersion();
    }

    ALGORITHM_API QString getLastHtmlPath()
    {
        return getInstance()->getLastHtmlPath();
    }

    ALGORITHM_API const char* getName()
    {
        return getInstance()->getName();
    }

    ALGORITHM_API bool receiveInitPacket(const QString& aSceneFilePath)
    {
        return getInstance()->receiveInitPacket(aSceneFilePath);
    }

    ALGORITHM_API bool receiveRealTimeData(const QString& aXmlData)
    {
        return getInstance()->receiveRealTimeData(aXmlData);
    }

    ALGORITHM_API void clearRealTimeData()
    {
        getInstance()->clearRealTimeData();
    }
}