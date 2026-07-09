#include "DynamicFormGenerator.hpp"
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QTimeEdit>
#include <QDateTimeEdit>
#include <QTextEdit>
#include <QLabel>
#include <QColorDialog>
#include <QDebug>
#include <QMetaProperty>
#include <QMetaEnum>
#include <QDateTime>

DynamicFormGenerator::DynamicFormGenerator(QWidget* parent)
    : QWidget(parent)
    , m_object(nullptr)
    , m_readOnly(false)
{
    m_formLayout = new QFormLayout(this);
    m_formLayout->setContentsMargins(10, 10, 10, 10);
    m_formLayout->setSpacing(8);
}

DynamicFormGenerator::~DynamicFormGenerator()
{
}

void DynamicFormGenerator::generateForm(QObject* obj, bool readOnly)
{
    if (!obj) return;

    clearForm();
    m_object = obj;
    m_readOnly = readOnly;

    const QMetaObject* meta = obj->metaObject();

    for (int i = 0; i < meta->propertyCount(); ++i) {
        QMetaProperty prop = meta->property(i);
        if (!prop.isValid()) continue;

        // 跳过只读属性（除非是只读模式）
        if (!readOnly && !prop.isWritable()) continue;

        QString propName = prop.name();
        QString labelText = propName;
        // 驼峰命名转空格分隔
        for (int j = 0; j < labelText.length(); ++j) {
            if (j > 0 && labelText[j].isUpper()) {
                labelText[j] = labelText[j].toLower();
                labelText.insert(j, ' ');
            }
        }
        labelText[0] = labelText[0].toUpper();

        QWidget* editor = createEditorForProperty(prop, readOnly);
        if (editor) {
            m_formLayout->addRow(labelText, editor);

            // 记录原始值
            m_originalValues[propName] = prop.read(obj);
        }
    }
}

void DynamicFormGenerator::switchObject(QObject* obj, bool readOnly)
{
    clearForm();
    m_object = obj;
    m_readOnly = readOnly;

    if (!obj) return;

    const QMetaObject* meta = obj->metaObject();

    for (int i = 0; i < meta->propertyCount(); ++i) {
        QMetaProperty prop = meta->property(i);
        if (!prop.isValid()) continue;

        if (!readOnly && !prop.isWritable()) continue;

        QString propName = prop.name();
        QString labelText = propName;
        for (int j = 0; j < labelText.length(); ++j) {
            if (j > 0 && labelText[j].isUpper()) {
                labelText[j] = labelText[j].toLower();
                labelText.insert(j, ' ');
            }
        }
        labelText[0] = labelText[0].toUpper();

        QWidget* editor = createEditorForProperty(prop, readOnly);
        if (editor) {
            m_formLayout->addRow(labelText, editor);
            m_originalValues[propName] = prop.read(obj);
        }
    }
}

void DynamicFormGenerator::switchFormType(const QString& className, const QVariantList& properties, bool readOnly)
{
    clearForm();
    m_readOnly = readOnly;

    for (const QVariant& propVar : properties) {
        QVariantMap propMap = propVar.toMap();
        QString propName = propMap["name"].toString();
        QString typeName = propMap["type"].toString();
        QVariant value = propMap["value"];

        QString labelText = propName;
        for (int j = 0; j < labelText.length(); ++j) {
            if (j > 0 && labelText[j].isUpper()) {
                labelText[j] = labelText[j].toLower();
                labelText.insert(j, ' ');
            }
        }
        labelText[0] = labelText[0].toUpper();

        QWidget* editor = createDynamicEditor(typeName, value, readOnly);
        if (editor) {
            m_formLayout->addRow(labelText, editor);
            m_editorMap[propName] = editor;
            m_originalValues[propName] = value;
        }
    }

    Q_UNUSED(className);
}

QWidget* DynamicFormGenerator::createDynamicEditor(const QString& typeName, const QVariant& value, bool readOnly)
{
    int typeId = getQtTypeId(typeName.toUtf8().constData());

    if (readOnly) {
        QLabel* label = new QLabel(this);
        label->setText(value.toString());
        label->setStyleSheet("background-color: #f0f0f0; padding: 4px; border-radius: 2px;");
        return label;
    }

    switch (typeId) {
        case QMetaType::QString:
        case QMetaType::Long:
        case QMetaType::ULong: {
            QLineEdit* edit = new QLineEdit(this);
            edit->setText(value.toString());
            edit->setProperty("value", value);
            connect(edit, &QLineEdit::textChanged, this, &DynamicFormGenerator::onValueChanged);
            return edit;
        }
        case QMetaType::Int:
        case QMetaType::UInt: {
            QSpinBox* spin = new QSpinBox(this);
            spin->setValue(value.toInt());
            spin->setProperty("value", value);
            connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &DynamicFormGenerator::onValueChanged);
            return spin;
        }
        case QMetaType::Double:
        case QMetaType::Float: {
            QDoubleSpinBox* spin = new QDoubleSpinBox(this);
            spin->setValue(value.toDouble());
            spin->setProperty("value", value);
            connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &DynamicFormGenerator::onValueChanged);
            return spin;
        }
        case QMetaType::Bool: {
            QCheckBox* check = new QCheckBox(this);
            check->setChecked(value.toBool());
            check->setProperty("value", value);
            connect(check, &QCheckBox::toggled, this, &DynamicFormGenerator::onValueChanged);
            return check;
        }
        default: {
            QLineEdit* edit = new QLineEdit(this);
            edit->setText(value.toString());
            edit->setProperty("value", value);
            connect(edit, &QLineEdit::textChanged, this, &DynamicFormGenerator::onValueChanged);
            return edit;
        }
    }
}

void DynamicFormGenerator::clearForm()
{
    // 清除所有行
    while (m_formLayout->count() > 0) {
        QLayoutItem* item = m_formLayout->takeAt(0);
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }
    m_editorMap.clear();
    m_originalValues.clear();
    m_object = nullptr;
}

QVariantMap DynamicFormGenerator::getFormData() const
{
    QVariantMap data;
    for (auto it = m_editorMap.constBegin(); it != m_editorMap.constEnd(); ++it) {
        data[it.key()] = it.value()->property("value");
    }
    return data;
}

void DynamicFormGenerator::setFormData(const QVariantMap& data)
{
    for (auto it = data.constBegin(); it != data.constEnd(); ++it) {
        QWidget* editor = m_editorMap.value(it.key());
        if (editor) {
            editor->setProperty("value", it.value());
        }
    }
}

void DynamicFormGenerator::applyToObject(QObject* obj) const
{
    if (!obj) return;

    const QMetaObject* meta = obj->metaObject();
    for (auto it = m_editorMap.constBegin(); it != m_editorMap.constEnd(); ++it) {
        QString propName = it.key();
        QVariant value = it.value()->property("value");

        int propIndex = meta->indexOfProperty(propName.toUtf8().constData());
        if (propIndex >= 0) {
            QMetaProperty prop = meta->property(propIndex);
            prop.write(obj, value);
        }
    }
}

void DynamicFormGenerator::onValueChanged()
{
    emit formDataChanged();
}

QWidget* DynamicFormGenerator::createEditorForProperty(const QMetaProperty& prop, bool readOnly)
{
    const char* typeName = prop.typeName();
    int typeId = getQtTypeId(typeName);

    // 处理枚举类型
    if (prop.isEnumType()) {
        QMetaEnum metaEnum = prop.enumerator();
        if (readOnly) {
            QLabel* label = new QLabel(this);
            int value = prop.read(m_object).toInt();
            label->setText(metaEnum.valueToKey(value));
            return label;
        } else {
            QComboBox* combo = new QComboBox(this);
            for (int i = 0; i < metaEnum.keyCount(); ++i) {
                combo->addItem(metaEnum.key(i), metaEnum.value(i));
            }
            combo->setCurrentIndex(combo->findData(prop.read(m_object)));
            combo->setProperty("value", prop.read(m_object));
            connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                    this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = combo;
            return combo;
        }
    }

    if (readOnly) {
        return createReadOnlyEditor(prop);
    }

    switch (typeId) {
        case QMetaType::QString:
        case QMetaType::Long:
        case QMetaType::ULong:
        case QMetaType::LongLong:
        case QMetaType::ULongLong: {
            QLineEdit* edit = new QLineEdit(this);
            edit->setText(prop.read(m_object).toString());
            edit->setProperty("value", prop.read(m_object));
            connect(edit, &QLineEdit::textChanged, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = edit;
            return edit;
        }
        case QMetaType::Int:
        case QMetaType::UInt: {
            QSpinBox* spin = new QSpinBox(this);
            spin->setValue(prop.read(m_object).toInt());
            spin->setProperty("value", prop.read(m_object));
            connect(spin, QOverload<int>::of(&QSpinBox::valueChanged),
                    this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = spin;
            return spin;
        }
        case QMetaType::Double:
        case QMetaType::Float: {
            QDoubleSpinBox* spin = new QDoubleSpinBox(this);
            spin->setValue(prop.read(m_object).toDouble());
            spin->setProperty("value", prop.read(m_object));
            connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                    this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = spin;
            return spin;
        }
        case QMetaType::Bool: {
            QCheckBox* check = new QCheckBox(this);
            check->setChecked(prop.read(m_object).toBool());
            check->setProperty("value", prop.read(m_object));
            connect(check, &QCheckBox::toggled, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = check;
            return check;
        }
        case QMetaType::QStringList: {
            QLineEdit* edit = new QLineEdit(this);
            edit->setText(prop.read(m_object).toStringList().join(", "));
            edit->setProperty("value", prop.read(m_object));
            connect(edit, &QLineEdit::textChanged, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = edit;
            return edit;
        }
        case QMetaType::QDate: {
            QDateEdit* edit = new QDateEdit(this);
            edit->setDate(prop.read(m_object).toDate());
            edit->setProperty("value", prop.read(m_object));
            connect(edit, &QDateEdit::dateChanged, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = edit;
            return edit;
        }
        case QMetaType::QTime: {
            QTimeEdit* edit = new QTimeEdit(this);
            edit->setTime(prop.read(m_object).toTime());
            edit->setProperty("value", prop.read(m_object));
            connect(edit, &QTimeEdit::timeChanged, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = edit;
            return edit;
        }
        case QMetaType::QDateTime: {
            QDateTimeEdit* edit = new QDateTimeEdit(this);
            edit->setDateTime(prop.read(m_object).toDateTime());
            edit->setProperty("value", prop.read(m_object));
            connect(edit, &QDateTimeEdit::dateTimeChanged, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = edit;
            return edit;
        }
        default: {
            QLineEdit* edit = new QLineEdit(this);
            edit->setText(prop.read(m_object).toString());
            edit->setProperty("value", prop.read(m_object));
            connect(edit, &QLineEdit::textChanged, this, &DynamicFormGenerator::onValueChanged);
            m_editorMap[prop.name()] = edit;
            return edit;
        }
    }
}

int DynamicFormGenerator::getQtTypeId(const char* typeName) const
{
    // 常用类型映射
    QMap<QString, int> typeMap;
    typeMap["QString"] = QMetaType::QString;
    typeMap["int"] = QMetaType::Int;
    typeMap["uint"] = QMetaType::UInt;
    typeMap["long"] = QMetaType::Long;
    typeMap["ulong"] = QMetaType::ULong;
    typeMap["qlonglong"] = QMetaType::LongLong;
    typeMap["qulonglong"] = QMetaType::ULongLong;
    typeMap["double"] = QMetaType::Double;
    typeMap["float"] = QMetaType::Float;
    typeMap["bool"] = QMetaType::Bool;
    typeMap["QStringList"] = QMetaType::QStringList;
    typeMap["QDate"] = QMetaType::QDate;
    typeMap["QTime"] = QMetaType::QTime;
    typeMap["QDateTime"] = QMetaType::QDateTime;
    typeMap["QColor"] = QMetaType::QColor;

    QString name(typeName);
    // 移除const和指针
    name.replace("const ", "").replace("*", "").replace("&", "");
    name = name.trimmed();

    if (typeMap.contains(name)) {
        return typeMap.value(name);
    }

    // 尝试从QMetaType获取
    int id = QMetaType::type(typeName);
    if (id != QMetaType::UnknownType) {
        return id;
    }

    return QMetaType::UnknownType;
}

QWidget* DynamicFormGenerator::createReadOnlyEditor(const QMetaProperty& prop)
{
    QLabel* label = new QLabel(this);
    QVariant value = prop.read(m_object);

    int typeId = getQtTypeId(prop.typeName());

    switch (typeId) {
        case QMetaType::Bool:
            label->setText(value.toBool() ? "是" : "否");
            break;
        case QMetaType::QStringList:
            label->setText(value.toStringList().join(", "));
            break;
        default:
            label->setText(value.toString());
    }

    label->setStyleSheet("background-color: #f0f0f0; padding: 4px; border-radius: 2px;");
    return label;
}

QVariant DynamicFormGenerator::stringToVariant(const QString& value, int typeId) const
{
    switch (typeId) {
        case QMetaType::Int:
        case QMetaType::UInt:
            return value.toInt();
        case QMetaType::Double:
        case QMetaType::Float:
            return value.toDouble();
        case QMetaType::Bool:
            return QVariant(value).toBool();
        default:
            return value;
    }
}

// DynamicObjectFactory 实现
DynamicObjectFactory& DynamicObjectFactory::instance()
{
    static DynamicObjectFactory factory;
    return factory;
}

void DynamicObjectFactory::registerCreator(const QString& className, QObject* (*creator)())
{
    m_creators[className] = creator;
}

QObject* DynamicObjectFactory::create(const QString& className) const
{
    QObject* (*creator)() = m_creators.value(className, nullptr);
    if (creator) {
        return creator();
    }
    return nullptr;
}

bool DynamicObjectFactory::isRegistered(const QString& className) const
{
    return m_creators.contains(className);
}