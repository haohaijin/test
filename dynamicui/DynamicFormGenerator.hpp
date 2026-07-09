#ifndef DYNAMICFORMGENERATOR_HPP
#define DYNAMICFORMGENERATOR_HPP

#include <QWidget>
#include <QMap>
#include <QVariant>
#include <QList>

class QFormLayout;
class QObject;
class QMetaProperty;

/**
 * @brief DynamicFormGenerator - 根据QObject属性动态生成表单界面
 *
 * 使用Qt元对象系统，根据对象的Q_PROPERTY自动生成对应的输入控件
 * 支持的类型：QString, int, double, bool, QDate, QTime, QDateTime, QColor, enum
 */
class DynamicFormGenerator : public QWidget
{
    Q_OBJECT

public:
    explicit DynamicFormGenerator(QWidget* parent = nullptr);
    ~DynamicFormGenerator();

    /**
     * @brief 从QObject对象生成表单界面
     * @param obj QObject对象指针，其类必须继承QObject并使用Q_OBJECT宏
     * @param readOnly 是否只读模式
     */
    void generateForm(QObject* obj, bool readOnly = false);

    /**
     * @brief 切换到新的QObject对象，重新生成整个表单布局
     * @param obj 新的QObject对象指针
     * @param readOnly 是否只读模式
     */
    void switchObject(QObject* obj, bool readOnly = false);

    /**
     * @brief 从类名生成表单界面（需要注册对象工厂）
     * @param className 类名
     * @param readOnly 是否只读模式
     */
    void generateForm(const QString& className, bool readOnly = false);

    /**
     * @brief 切换表单类型（传入新的对象类型信息）
     * @param typeInfo 类型信息，包含类名和属性列表
     * @param readOnly 是否只读模式
     */
    void switchFormType(const QString& className, const QVariantList& properties, bool readOnly = false);

    /**
     * @brief 清空表单
     */
    void clearForm();

    /**
     * @brief 获取表单数据到QVariantMap
     */
    QVariantMap getFormData() const;

    /**
     * @brief 设置表单数据
     * @param data QVariantMap数据
     */
    void setFormData(const QVariantMap& data);

    /**
     * @brief 设置属性值到对象
     */
    void applyToObject(QObject* obj) const;

    /**
     * @brief 获取关联的对象
     */
    QObject* object() const { return m_object; }

signals:
    void formDataChanged();

private slots:
    void onValueChanged();

private:
    /**
     * @brief 根据属性类型创建对应的编辑控件
     */
    QWidget* createEditorForProperty(const QMetaProperty& prop, bool readOnly);

    /**
     * @brief 获取类型名称对应的Qt类型ID
     */
    int getQtTypeId(const char* typeName) const;

    /**
     * @brief 创建只读显示控件
     */
    QWidget* createReadOnlyEditor(const QMetaProperty& prop);

    /**
     * @brief 字符串转QVariant
     */
    QVariant stringToVariant(const QString& value, int typeId) const;

    /**
     * @brief 根据类型名和值动态创建编辑器
     */
    QWidget* createDynamicEditor(const QString& typeName, const QVariant& value, bool readOnly);

    QFormLayout* m_formLayout;
    QObject* m_object;
    QMap<QString, QWidget*> m_editorMap;       // 属性名 -> 编辑器控件
    QMap<QString, QVariant> m_originalValues;  // 属性名 -> 原始值
    bool m_readOnly;
};

/**
 * @brief 动态对象注册表 - 用于通过类名创建对象
 */
class DynamicObjectFactory
{
public:
    static DynamicObjectFactory& instance();

    /**
     * @brief 注册对象创建函数
     * @param className 类名
     * @param creator 创建函数
     */
    void registerCreator(const QString& className, QObject* (*creator)());

    /**
     * @brief 创建对象实例
     * @param className 类名
     */
    QObject* create(const QString& className) const;

    /**
     * @brief 是否已注册
     */
    bool isRegistered(const QString& className) const;

private:
    DynamicObjectFactory() = default;
    QMap<QString, QObject* (*)()> m_creators;
};

#define REGISTER_DYNAMIC_OBJECT(className) \
    static QObject* create##className() { return new className(); } \
    static struct Register##className { \
        Register##className() { \
            DynamicObjectFactory::instance().registerCreator(#className, create##className); \
        } \
    } s_register##className;

/**
 * @brief 示例：无人机参数配置对象
 */
class UAVParameters : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName)
    Q_PROPERTY(double maxAltitude READ maxAltitude WRITE setMaxAltitude)
    Q_PROPERTY(double maxSpeed READ maxSpeed WRITE setMaxSpeed)
    Q_PROPERTY(int flightTime READ flightTime WRITE setFlightTime)
    Q_PROPERTY(bool hasCamera READ hasCamera WRITE setHasCamera)
    Q_PROPERTY(QStringList supportedTasks READ supportedTasks WRITE setSupportedTasks)
    Q_PROPERTY(int status READ status WRITE setStatus)

public:
    enum Status { Idle = 0, Flying = 1, Error = -1 };
    Q_ENUM(Status)

    UAVParameters(QObject* parent = nullptr)
        : QObject(parent)
        , m_maxAltitude(120.0)
        , m_maxSpeed(15.0)
        , m_flightTime(45)
        , m_hasCamera(true)
        , m_status(Idle)
    {}

    QString name() const { return m_name; }
    void setName(const QString& v) { m_name = v; }

    double maxAltitude() const { return m_maxAltitude; }
    void setMaxAltitude(double v) { m_maxAltitude = v; }

    double maxSpeed() const { return m_maxSpeed; }
    void setMaxSpeed(double v) { m_maxSpeed = v; }

    int flightTime() const { return m_flightTime; }
    void setFlightTime(int v) { m_flightTime = v; }

    bool hasCamera() const { return m_hasCamera; }
    void setHasCamera(bool v) { m_hasCamera = v; }

    QStringList supportedTasks() const { return m_supportedTasks; }
    void setSupportedTasks(const QStringList& v) { m_supportedTasks = v; }

    int status() const { return m_status; }
    void setStatus(int v) { m_status = v; }

private:
    QString m_name;
    double m_maxAltitude;
    double m_maxSpeed;
    int m_flightTime;
    bool m_hasCamera;
    QStringList m_supportedTasks;
    int m_status;
};

/**
 * @brief 示例：无人机任务配置对象（与UAVParameters完全不同的属性集）
 */
class UAVMissionConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString missionId READ missionId WRITE setMissionId)
    Q_PROPERTY(QString missionType READ missionType WRITE setMissionType)
    Q_PROPERTY(double startLatitude READ startLatitude WRITE setStartLatitude)
    Q_PROPERTY(double startLongitude READ startLongitude WRITE setStartLongitude)
    Q_PROPERTY(double endLatitude READ endLatitude WRITE setEndLatitude)
    Q_PROPERTY(double endLongitude READ endLongitude WRITE setEndLongitude)
    Q_PROPERTY(int priority READ priority WRITE setPriority)
    Q_PROPERTY(bool enableNightVision READ enableNightVision WRITE setEnableNightVision)

public:
    UAVMissionConfig(QObject* parent = nullptr)
        : QObject(parent)
        , m_priority(1)
        , m_enableNightVision(false)
        , m_startLatitude(31.2304)
        , m_startLongitude(121.4737)
        , m_endLatitude(31.2400)
        , m_endLongitude(121.4800)
    {}

    QString missionId() const { return m_missionId; }
    void setMissionId(const QString& v) { m_missionId = v; }

    QString missionType() const { return m_missionType; }
    void setMissionType(const QString& v) { m_missionType = v; }

    double startLatitude() const { return m_startLatitude; }
    void setStartLatitude(double v) { m_startLatitude = v; }

    double startLongitude() const { return m_startLongitude; }
    void setStartLongitude(double v) { m_startLongitude = v; }

    double endLatitude() const { return m_endLatitude; }
    void setEndLatitude(double v) { m_endLatitude = v; }

    double endLongitude() const { return m_endLongitude; }
    void setEndLongitude(double v) { m_endLongitude = v; }

    int priority() const { return m_priority; }
    void setPriority(int v) { m_priority = v; }

    bool enableNightVision() const { return m_enableNightVision; }
    void setEnableNightVision(bool v) { m_enableNightVision = v; }

private:
    QString m_missionId;
    QString m_missionType;
    double m_startLatitude;
    double m_startLongitude;
    double m_endLatitude;
    double m_endLongitude;
    int m_priority;
    bool m_enableNightVision;
};

#endif // DYNAMICFORMGENERATOR_HPP