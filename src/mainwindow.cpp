#include "mainwindow.h"
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QMessageBox>
#include <QFileDialog>
#include <QLineEdit>
#include <QGroupBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDebug>
#include <QDesktopServices>
#include <QUrl>
#include <QFile>
#include <QDateTime>
#include <QThread>
#include <QMenuBar>
#include <QMenu>
#include "DynamicFormGenerator.hpp"
#include "demo/DynamicUIDemo.hpp"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_library(nullptr)
    , setPath(nullptr)
    , runAlgorithm(nullptr)
    , getStatus(nullptr)
    , getLastError(nullptr)
    , getVersion(nullptr)
    , getLastHtmlPath(nullptr)
    , m_runBtn(nullptr)
{
    setupUI();
    setWindowTitle("UAV Algorithm Test");
    resize(700, 500);

    if (!loadLibrary()) {
        QMessageBox::critical(this, "Error", "Failed to load algorithm library");
    }
}

MainWindow::~MainWindow()
{
    unloadLibrary();
}

bool MainWindow::loadLibrary()
{
    QString libPath = QCoreApplication::applicationDirPath() + "/uavAlgorithm.dll";
    m_library = new QLibrary(libPath, this);

    if (!m_library->load()) {
        qWarning() << "Failed to load library:" << m_library->errorString();
        return false;
    }

    setPath = (bool (*)(const QString&, const QString&))m_library->resolve("setPath");
    runAlgorithm = (bool (*)(const QString&))m_library->resolve("runAlgorithm");
    getStatus = (int (*)())m_library->resolve("getStatus");
    getLastError = (QString (*)())m_library->resolve("getLastError");
    getVersion = (QString (*)())m_library->resolve("getVersion");
    getLastHtmlPath = (QString (*)())m_library->resolve("getLastHtmlPath");

    if (!setPath || !runAlgorithm || !getStatus || !getLastError || !getVersion || !getLastHtmlPath) {
        qWarning() << "Failed to resolve functions";
        m_library->unload();
        return false;
    }

    m_versionLabel->setText("Version: " + getVersion());
    qDebug() << "Library loaded successfully";
    return true;
}

void MainWindow::unloadLibrary()
{
    if (m_library) {
        m_library->unload();
        delete m_library;
        m_library = nullptr;
    }
}

void MainWindow::openHtmlFile(const QString& htmlPath)
{
    if (htmlPath.isEmpty() || !QFile::exists(htmlPath)) {
        QMessageBox::warning(this, "Error", "HTML file not found: " + htmlPath);
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(htmlPath));
}

void MainWindow::setupUI()
{
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // Title
    QLabel* titleLabel = new QLabel("UAV Algorithm Interface Test", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold;");
    mainLayout->addWidget(titleLabel);

    // Version
    m_versionLabel = new QLabel("Version: (not loaded)", this);
    m_versionLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(m_versionLabel);

    mainLayout->addSpacing(10);

    // Path Configuration Group
    QGroupBox* pathGroup = new QGroupBox("1. Path Configuration", this);
    QVBoxLayout* pathLayout = new QVBoxLayout(pathGroup);

    // Source path
    QHBoxLayout* sourceLayout = new QHBoxLayout();
    QLabel* sourceLabel = new QLabel("Source Dir:", this);
    m_sourcePathEdit = new QLineEdit(this);
    m_sourcePathEdit->setPlaceholderText("Select source directory...");
    m_sourcePathEdit->setReadOnly(true);
    QPushButton* sourceBtn = new QPushButton("Browse", this);
    connect(sourceBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getExistingDirectory(this, "Select Source Directory");
        if (!path.isEmpty()) {
            m_sourcePathEdit->setText(path);
        }
    });
    sourceLayout->addWidget(sourceLabel);
    sourceLayout->addWidget(m_sourcePathEdit);
    sourceLayout->addWidget(sourceBtn);
    pathLayout->addLayout(sourceLayout);

    // Dest path
    QHBoxLayout* destLayout = new QHBoxLayout();
    QLabel* destLabel = new QLabel("Output Dir:", this);
    m_destPathEdit = new QLineEdit(this);
    m_destPathEdit->setPlaceholderText("Select output directory...");
    m_destPathEdit->setReadOnly(true);
    QPushButton* destBtn = new QPushButton("Browse", this);
    connect(destBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getExistingDirectory(this, "Select Output Directory");
        if (!path.isEmpty()) {
            m_destPathEdit->setText(path);
        }
    });
    destLayout->addWidget(destLabel);
    destLayout->addWidget(m_destPathEdit);
    destLayout->addWidget(destBtn);
    pathLayout->addLayout(destLayout);

    // Set Path button
    QPushButton* setPathBtn = new QPushButton("Set Path", this);
    connect(setPathBtn, &QPushButton::clicked, this, [this]() {
        if (!m_library || !m_library->isLoaded()) {
            QMessageBox::warning(this, "Error", "Algorithm library not loaded");
            return;
        }

        QString source = m_sourcePathEdit->text();
        QString dest = m_destPathEdit->text();

        if (source.isEmpty() || dest.isEmpty()) {
            QMessageBox::warning(this, "Error", "Please select both source and destination paths");
            return;
        }

        if (setPath(source, dest)) {
            QMessageBox::information(this, "Success", "Paths configured successfully");
        } else {
            QMessageBox::warning(this, "Path Error", getLastError());
        }
    });
    pathLayout->addWidget(setPathBtn);

    mainLayout->addWidget(pathGroup);

    // Algorithm Run Group
    QGroupBox* algoGroup = new QGroupBox("2. Run Algorithm", this);
    QVBoxLayout* algoLayout = new QVBoxLayout(algoGroup);

    QHBoxLayout* sceneLayout = new QHBoxLayout();
    QLabel* sceneLabel = new QLabel("Scene Name:", this);
    m_sceneNameEdit = new QLineEdit(this);
    m_sceneNameEdit->setPlaceholderText("Enter scene name...");
    m_sceneNameEdit->setText("TestScene");
    sceneLayout->addWidget(sceneLabel);
    sceneLayout->addWidget(m_sceneNameEdit);
    algoLayout->addLayout(sceneLayout);

    // Status display
    m_statusLabel = new QLabel("Status: No Work (-1)", this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("font-size: 14px; padding: 5px; background: #f0f0f0;");
    algoLayout->addWidget(m_statusLabel);

    // Error display
    m_errorLabel = new QLabel("", this);
    m_errorLabel->setAlignment(Qt::AlignCenter);
    m_errorLabel->setStyleSheet("color: red;");
    algoLayout->addWidget(m_errorLabel);

    // Run button
    m_runBtn = new QPushButton("Run Algorithm", this);
    m_runBtn->setStyleSheet("background-color: #4CAF50; color: white; font-weight: bold; padding: 10px;");
    connect(m_runBtn, &QPushButton::clicked, this, [this]() {
        if (!m_library || !m_library->isLoaded()) {
            m_errorLabel->setText("Error: Algorithm library not loaded");
            QMessageBox::warning(this, "Error", "Algorithm library not loaded");
            return;
        }

        m_errorLabel->clear();

        QString source = m_sourcePathEdit->text();
        QString dest = m_destPathEdit->text();
        QString scene = m_sceneNameEdit->text();

        if (source.isEmpty() || dest.isEmpty()) {
            m_errorLabel->setText("Error: Please configure paths first");
            QMessageBox::warning(this, "Error", "Please configure paths first");
            return;
        }

        // Set path if not already set
        setPath(source, dest);

        // Update UI to show working status
        m_statusLabel->setText("Status: Working (0) - Processing...");
        m_statusLabel->setStyleSheet("font-size: 14px; padding: 5px; background: #FFFACD;");
        m_runBtn->setEnabled(false);

        // Run algorithm in separate thread
        runAlgorithmInThread(source, dest, scene);
    });
    algoLayout->addWidget(m_runBtn);

    mainLayout->addWidget(algoGroup);

    // Status Query Group
    QGroupBox* statusGroup = new QGroupBox("3. Query Status", this);
    QVBoxLayout* statusLayout = new QVBoxLayout(statusGroup);

    QPushButton* queryBtn = new QPushButton("Get Status", this);
    connect(queryBtn, &QPushButton::clicked, this, [this]() {
        if (!m_library || !m_library->isLoaded()) {
            QMessageBox::warning(this, "Error", "Algorithm library not loaded");
            return;
        }

        int status = getStatus();
        QString statusText;
        switch (status) {
            case -1: statusText = "No Work (-1)"; break;
            case 0: statusText = "Working (0)"; break;
            case 1: statusText = "Completed (1)"; break;
            case -2: statusText = "Error (-2)"; break;
            default: statusText = QString("Unknown (%1)").arg(status);
        }
        QMessageBox::information(this, "Status", "Current Status: " + statusText);
    });
    statusLayout->addWidget(queryBtn);

    // View HTML button
    QPushButton* viewHtmlBtn = new QPushButton("View HTML Report", this);
    viewHtmlBtn->setStyleSheet("background-color: #2196F3; color: white; padding: 8px;");
    connect(viewHtmlBtn, &QPushButton::clicked, this, [this]() {
        if (m_lastHtmlPath.isEmpty() || !QFile::exists(m_lastHtmlPath)) {
            QMessageBox::warning(this, "Info", "Please run algorithm first to generate HTML report");
            return;
        }
        openHtmlFile(m_lastHtmlPath);
    });
    statusLayout->addWidget(viewHtmlBtn);

    mainLayout->addWidget(statusGroup);

    mainLayout->addStretch();

    setCentralWidget(centralWidget);

    // 添加菜单栏
    QMenuBar* menuBar = new QMenuBar(this);
    QMenu* demoMenu = new QMenu("演示", this);
    QAction* dynamicUIAction = new QAction("动态界面生成", this);
    connect(dynamicUIAction, &QAction::triggered, this, &MainWindow::onOpenDynamicUIDemo);
    demoMenu->addAction(dynamicUIAction);
    menuBar->addMenu(demoMenu);
    setMenuBar(menuBar);
}

void MainWindow::runAlgorithmInThread(const QString& source, const QString& dest, const QString& scene)
{
    QThread* thread = new QThread(this);
    QObject* worker = new QObject();
    worker->moveToThread(thread);

    connect(thread, &QThread::started, [this, scene]() {
        bool result = runAlgorithm(scene);
        QMetaObject::invokeMethod(this, "onAlgorithmFinished", Qt::QueuedConnection);
        Q_UNUSED(result);
    });
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);

    thread->start();
}

void MainWindow::onAlgorithmFinished()
{
    m_runBtn->setEnabled(true);

    QString scene = m_sceneNameEdit->text();
    QString destDir = m_destPathEdit->text();
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString xmlPath = destDir + "/" + scene + "_" + timestamp + ".xml";
    m_lastHtmlPath = getLastHtmlPath();

    int status = getStatus();
    if (status == 1) {
        m_statusLabel->setText("Status: Completed (1)");
        m_statusLabel->setStyleSheet("font-size: 14px; padding: 5px; background: #90EE90;");
        QMessageBox::information(this, "Success", "Algorithm completed successfully\n\nXML: " + xmlPath + "\nHTML: " + m_lastHtmlPath);
    } else {
        m_statusLabel->setText("Status: Error (-2)");
        m_statusLabel->setStyleSheet("font-size: 14px; padding: 5px; background: #FFB6C1;");
        m_errorLabel->setText("Error: " + getLastError());
        QMessageBox::warning(this, "Error", getLastError());
    }
}

void MainWindow::onOpenDynamicUIDemo()
{
    DynamicUIDemo* demo = new DynamicUIDemo(this);
    demo->setAttribute(Qt::WA_DeleteOnClose);
    demo->show();
}