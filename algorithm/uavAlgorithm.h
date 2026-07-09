#ifndef UAVALGORITHM_H
#define UAVALGORITHM_H

#include <QString>
#include <QStringList>

#ifdef ALGORITHM_EXPORTS
#define ALGORITHM_API Q_DECL_EXPORT
#else
#define ALGORITHM_API Q_DECL_IMPORT
#endif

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
}

#endif // UAVALGORITHM_H