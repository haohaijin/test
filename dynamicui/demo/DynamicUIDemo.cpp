#include "DynamicUIDemo.hpp"
#include "../DynamicFormGenerator.hpp"
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QRandomGenerator>
#include <QCoreApplication>
#include <QComboBox>

DynamicUIDemo::DynamicUIDemo(QWidget* parent)
    : QMainWindow(parent)
{
    setupUI();
    setWindowTitle("Qt动态界面生成演示");
    resize(900, 600);
}

DynamicUIDemo::~DynamicUIDemo()
{
}

void DynamicUIDemo::setupUI()
{
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(m_centralWidget);

    // 标题
    QLabel* titleLabel = new QLabel("Qt 元对象系统动态表单生成演示", this);
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    // 说明
    QLabel* descLabel = new QLabel(
        "本演示展示如何根据 QObject 的 Q_PROPERTY 动态生成和切换表单界面。\n"
        "选择不同的类型会生成完全不同的表单布局，点击随机按钮会切换对象类型并生成随机数据。",
        this
    );
    descLabel->setStyleSheet("color: #666; padding: 5px;");
    descLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(descLabel);

    // 类型选择
    QGroupBox* typeGroup = new QGroupBox("表单类型切换", this);
    QHBoxLayout* typeLayout = new QHBoxLayout(typeGroup);
    QLabel* typeLabel = new QLabel("选择类型:", this);
    QComboBox* typeCombo = new QComboBox(this);
    typeCombo->addItem("无人机参数 (UAVParameters)", QVariant::fromValue(0));
    typeCombo->addItem("任务配置 (UAVMissionConfig)", QVariant::fromValue(1));
    typeLayout->addWidget(typeLabel);
    typeLayout->addWidget(typeCombo);
    mainLayout->addWidget(typeGroup);

    // 水平分割器
    m_splitter = new QSplitter(Qt::Horizontal, this);

    // 左侧：表单区域
    QWidget* leftWidget = new QWidget(this);
    QVBoxLayout* leftLayout = new QVBoxLayout(leftWidget);

    // 创建两种对象
    UAVParameters* params = new UAVParameters(this);
    params->setObjectName("UAVParams");
    params->setName("测试无人机");
    params->setMaxAltitude(150.0);
    params->setMaxSpeed(20.0);
    params->setFlightTime(60);
    params->setHasCamera(true);
    params->setSupportedTasks(QStringList() << "航测建模" << "精细巡检" << "夜间作业");
    params->setStatus(UAVParameters::Idle);

    UAVMissionConfig* mission = new UAVMissionConfig(this);
    mission->setObjectName("UAVMission");
    mission->setMissionId("MISSION-001");
    mission->setMissionType("航测建模");
    mission->setStartLatitude(31.2304);
    mission->setStartLongitude(121.4737);
    mission->setEndLatitude(31.2400);
    mission->setEndLongitude(121.4800);
    mission->setPriority(1);
    mission->setEnableNightVision(false);

    // 使用DynamicFormGenerator生成表单
    DynamicFormGenerator* formGen = new DynamicFormGenerator(this);
    formGen->setObjectName("FormGenerator");
    formGen->generateForm(params);

    leftLayout->addWidget(new QLabel("动态生成的表单:", this));
    leftLayout->addWidget(formGen);

    // 按钮组
    QGroupBox* btnGroup = new QGroupBox("操作", this);
    QVBoxLayout* btnLayout = new QVBoxLayout(btnGroup);

    m_generateBtn = new QPushButton("重新生成表单", this);
    m_applyBtn = new QPushButton("应用更改到对象", this);
    m_exportJsonBtn = new QPushButton("导出为JSON", this);
    QPushButton* randomBtn = new QPushButton("随机切换类型", this);
    m_clearBtn = new QPushButton("清空日志", this);

    btnLayout->addWidget(m_generateBtn);
    btnLayout->addWidget(m_applyBtn);
    btnLayout->addWidget(m_exportJsonBtn);
    btnLayout->addWidget(randomBtn);
    btnLayout->addWidget(m_clearBtn);
    btnLayout->addStretch();

    leftLayout->addWidget(btnGroup);
    leftLayout->addStretch();

    // 右侧：日志区域
    QWidget* rightWidget = new QWidget(this);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightWidget);

    rightLayout->addWidget(new QLabel("运行日志:", this));
    m_logEdit = new QTextEdit(this);
    m_logEdit->setReadOnly(true);
    m_logEdit->setStyleSheet("background-color: #1e1e1e; color: #d4d4d4; font-family: Consolas;");
    rightLayout->addWidget(m_logEdit);

    m_splitter->addWidget(leftWidget);
    m_splitter->addWidget(rightWidget);
    m_splitter->setStretchFactor(0, 3);
    m_splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(m_splitter);

    // 类型切换信号
    connect(typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
        [this, formGen, params, mission](int index) {
            appendLog(QString("切换到类型: %1").arg(index == 0 ? "UAVParameters" : "UAVMissionConfig"));
            if (index == 0) {
                formGen->switchObject(params);
                appendLog(QString("  包含 %1 个属性").arg(params->metaObject()->propertyCount()));
            } else {
                formGen->switchObject(mission);
                appendLog(QString("  包含 %1 个属性").arg(mission->metaObject()->propertyCount()));
            }
        });

    // 随机切换类型按钮
    connect(randomBtn, &QPushButton::clicked, this,
        [this, formGen, params, mission, typeCombo, randomBtn]() {
            Q_UNUSED(randomBtn);
            // 随机选择类型
            int randomType = QRandomGenerator::global()->bounded(2);
            typeCombo->setCurrentIndex(randomType);

            appendLog(QString("随机切换到类型: %1").arg(randomType == 0 ? "UAVParameters" : "UAVMissionConfig"));

            if (randomType == 0) {
                // 随机生成UAVParameters数据
                QStringList tasks = QStringList() << "航测建模" << "精细巡检" << "夜间作业" << "海上飞行" << "高原作业";
                QStringList randomTasks;
                int taskCount = 1 + QRandomGenerator::global()->bounded(tasks.size());
                for (int i = 0; i < taskCount; ++i) {
                    QString task = tasks[QRandomGenerator::global()->bounded(tasks.size())];
                    if (!randomTasks.contains(task)) {
                        randomTasks.append(task);
                    }
                }

                QVariantMap randomData;
                randomData["name"] = QString("无人机-%1").arg(1000 + QRandomGenerator::global()->bounded(9000));
                randomData["maxAltitude"] = 50.0 + QRandomGenerator::global()->bounded(200);
                randomData["maxSpeed"] = 10.0 + QRandomGenerator::global()->bounded(30);
                randomData["flightTime"] = 20 + QRandomGenerator::global()->bounded(60);
                randomData["hasCamera"] = (QRandomGenerator::global()->bounded(2) == 0);
                randomData["supportedTasks"] = randomTasks;
                randomData["status"] = QRandomGenerator::global()->bounded(3) - 1;

                formGen->setFormData(randomData);
                appendLog("随机数据:");
                for (auto it = randomData.constBegin(); it != randomData.constEnd(); ++it) {
                    appendLog(QString("  %1 = %2").arg(it.key()).arg(it.value().toString()));
                }
            } else {
                // 随机生成UAVMissionConfig数据
                QStringList missionTypes = QStringList() << "航测建模" << "精细巡检" << "夜间作业" << "物流运输" << "应急救援";

                QVariantMap randomData;
                randomData["missionId"] = QString("MISSION-%1").arg(100 + QRandomGenerator::global()->bounded(900));
                randomData["missionType"] = missionTypes[QRandomGenerator::global()->bounded(missionTypes.size())];
                randomData["startLatitude"] = 30.0 + QRandomGenerator::global()->bounded(2) + QRandomGenerator::global()->bounded(1000) / 1000.0;
                randomData["startLongitude"] = 120.0 + QRandomGenerator::global()->bounded(2) + QRandomGenerator::global()->bounded(1000) / 1000.0;
                randomData["endLatitude"] = 30.0 + QRandomGenerator::global()->bounded(2) + QRandomGenerator::global()->bounded(1000) / 1000.0;
                randomData["endLongitude"] = 120.0 + QRandomGenerator::global()->bounded(2) + QRandomGenerator::global()->bounded(1000) / 1000.0;
                randomData["priority"] = 1 + QRandomGenerator::global()->bounded(5);
                randomData["enableNightVision"] = (QRandomGenerator::global()->bounded(2) == 0);

                formGen->setFormData(randomData);
                appendLog("随机数据:");
                for (auto it = randomData.constBegin(); it != randomData.constEnd(); ++it) {
                    appendLog(QString("  %1 = %2").arg(it.key()).arg(it.value().toString()));
                }
            }
        });

    // 重新生成表单
    connect(m_generateBtn, &QPushButton::clicked, this,
        [this, formGen, params, typeCombo]() {
            int currentType = typeCombo->currentIndex();
            appendLog(QString("重新生成表单 (当前类型: %1)").arg(currentType == 0 ? "UAVParameters" : "UAVMissionConfig"));
            if (currentType == 0) {
                formGen->generateForm(params);
            } else {
                UAVMissionConfig* mission = new UAVMissionConfig(this);
                formGen->generateForm(mission);
            }
            appendLog("表单已重新生成");
        });

    // 应用更改
    connect(m_applyBtn, &QPushButton::clicked, this,
        [this, formGen, params, typeCombo]() {
            int currentType = typeCombo->currentIndex();
            formGen->applyToObject(currentType == 0 ? (QObject*)params : (QObject*)new UAVMissionConfig(this));
            appendLog(QString("已应用更改到 %1").arg(currentType == 0 ? "UAVParameters" : "UAVMissionConfig"));

            if (currentType == 0) {
                appendLog(QString("  name = %1").arg(params->name()));
                appendLog(QString("  maxAltitude = %1").arg(params->maxAltitude()));
                appendLog(QString("  flightTime = %1").arg(params->flightTime()));
            }
        });

    // 导出JSON
    connect(m_exportJsonBtn, &QPushButton::clicked, this, [this, formGen]() {
        QJsonObject json;
        QVariantMap data = formGen->getFormData();
        for (auto it = data.constBegin(); it != data.constEnd(); ++it) {
            json[it.key()] = QJsonValue::fromVariant(it.value());
        }
        QJsonDocument doc(json);
        QString jsonStr = doc.toJson(QJsonDocument::Indented);
        appendLog("导出为JSON:");
        appendLog(jsonStr);
    });

    // 清空日志
    connect(m_clearBtn, &QPushButton::clicked, this, [this]() {
        m_logEdit->clear();
    });

    appendLog("演示程序已启动");
    appendLog("当前类型: UAVParameters");
    appendLog(QString("UAVParameters 包含 %1 个 Q_PROPERTY").arg(params->metaObject()->propertyCount()));
    appendLog(QString("UAVMissionConfig 包含 %1 个 Q_PROPERTY").arg(mission->metaObject()->propertyCount()));
}

void DynamicUIDemo::appendLog(const QString& message)
{
    m_logEdit->append(QDateTime::currentDateTime().toString("hh:mm:ss ") + message);
}

void DynamicUIDemo::onGenerateClicked()
{
}

void DynamicUIDemo::onApplyClicked()
{
}

void DynamicUIDemo::onExportJsonClicked()
{
}

void DynamicUIDemo::onClearClicked()
{
}

void DynamicUIDemo::onRandomGenerateClicked()
{
}