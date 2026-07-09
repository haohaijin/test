#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QLabel>
#include <QLibrary>
#include <QThread>
#include <QPushButton>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onAlgorithmFinished();
    void onOpenDynamicUIDemo();

private:
    void setupUI();
    bool loadLibrary();
    void unloadLibrary();
    void openHtmlFile(const QString& htmlPath);
    void runAlgorithmInThread(const QString& source, const QString& dest, const QString& scene);

    QLibrary* m_library;

    // Function pointers
    bool (*setPath)(const QString&, const QString&);
    bool (*runAlgorithm)(const QString&);
    int (*getStatus)();
    QString (*getLastError)();
    QString (*getVersion)();
    QString (*getLastHtmlPath)();

    // UI elements
    QLineEdit* m_sourcePathEdit;
    QLineEdit* m_destPathEdit;
    QLineEdit* m_sceneNameEdit;
    QLabel* m_statusLabel;
    QLabel* m_errorLabel;
    QLabel* m_versionLabel;
    QPushButton* m_runBtn;
    QString m_lastHtmlPath;
};

#endif // MAINWINDOW_H