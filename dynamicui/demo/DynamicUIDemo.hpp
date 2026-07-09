#ifndef DYNAMICUIDEMO_HPP
#define DYNAMICUIDEMO_HPP

#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QSplitter>
#include <QGroupBox>
#include <QJsonObject>
#include <QJsonDocument>

/**
 * @brief DynamicUIDemo - 动态界面生成演示窗口
 *
 * 演示如何使用DynamicFormGenerator根据QObject的Q_PROPERTY自动生成表单界面
 */
class DynamicUIDemo : public QMainWindow
{
    Q_OBJECT

public:
    explicit DynamicUIDemo(QWidget* parent = nullptr);
    ~DynamicUIDemo();

private slots:
    void onGenerateClicked();
    void onApplyClicked();
    void onExportJsonClicked();
    void onClearClicked();
    void onRandomGenerateClicked();

private:
    void setupUI();
    void appendLog(const QString& message);

    QWidget* m_centralWidget;
    QSplitter* m_splitter;
    QWidget* m_formWidget;
    QTextEdit* m_logEdit;
    QPushButton* m_generateBtn;
    QPushButton* m_applyBtn;
    QPushButton* m_exportJsonBtn;
    QPushButton* m_clearBtn;
};

#endif // DYNAMICUIDEMO_HPP