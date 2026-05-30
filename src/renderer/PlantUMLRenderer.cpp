#include "PlantUMLRenderer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryFile>
#include <QStandardPaths>
#include <spdlog/spdlog.h>

PlantUMLRenderer::PlantUMLRenderer(QObject* parent)
    : QObject(parent)
{
}

QString PlantUMLRenderer::appResourcePath()
{
    QString appDir = QCoreApplication::applicationDirPath();

    // Development mode: app is in build/ dir, resources are in ../resources/
    QString devPath = appDir + "/../resources";
    if (QFile::exists(devPath + "/plantuml.jar")) {
        return QDir(devPath).canonicalPath();
    }

    // Installed mode: resources/ is alongside the executable
    QString installPath = appDir + "/resources";
    if (QFile::exists(installPath + "/plantuml.jar")) {
        return QDir(installPath).canonicalPath();
    }

    return QString();
}

QString PlantUMLRenderer::findJavaPath()
{
    QString resourcePath = appResourcePath();
    if (resourcePath.isEmpty())
        return QString();

#ifdef Q_OS_WIN
    QString javaPath = resourcePath + "/jre/bin/java.exe";
#else
    QString javaPath = resourcePath + "/jre/bin/java";
#endif

    if (QFile::exists(javaPath))
        return javaPath;

    return QString();
}

QString PlantUMLRenderer::findPlantUMLJarPath()
{
    QString resourcePath = appResourcePath();
    if (resourcePath.isEmpty())
        return QString();

    QString jarPath = resourcePath + "/plantuml.jar";
    if (QFile::exists(jarPath))
        return jarPath;

    return QString();
}

bool PlantUMLRenderer::isAvailable() const
{
    return !findJavaPath().isEmpty() && !findPlantUMLJarPath().isEmpty();
}

void PlantUMLRenderer::renderToImage(const QString& plantumlText)
{
    QString javaPath = findJavaPath();
    QString jarPath = findPlantUMLJarPath();

    if (javaPath.isEmpty() || jarPath.isEmpty()) {
        emit renderingFailed("PlantUML JRE or JAR not found");
        return;
    }

    // Write PlantUML text to a temp file
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QDir().mkpath(tempDir);

    m_tempFile = tempDir + "/mindweaver_plantuml_" +
                 QString::number(reinterpret_cast<quintptr>(this)) + ".puml";

    QFile file(m_tempFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit renderingFailed("Cannot create temp file for PlantUML");
        return;
    }
    file.write(plantumlText.toUtf8());
    file.close();

    // Wait for any previous process to finish
    if (m_process) {
        if (m_process->state() != QProcess::NotRunning) {
            m_process->kill();
            m_process->waitForFinished(3000);
        }
        m_process->deleteLater();
        m_process = nullptr;
    }

    m_process = new QProcess(this);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &PlantUMLRenderer::onProcessFinished);

    QStringList args;
    args << "-DPLANTUML_LIMIT_SIZE=16384"
         << "-DPLANTUML_DPI=800"
         << "-jar" << jarPath
         << "-tpng"
         << "-charset" << "UTF-8"
         << m_tempFile;

    spdlog::info("PlantUML rendering: {} -jar {} -tsvg {}",
                 javaPath.toStdString(), jarPath.toStdString(), m_tempFile.toStdString());

    m_process->start(javaPath, args);
}

void PlantUMLRenderer::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    QString pngFile = m_tempFile;
    pngFile.replace(".puml", ".png");

    if (exitStatus != QProcess::NormalExit || exitCode != 0) {
        QString stderr_output = m_process->readAllStandardError();
        QString stdout_output = m_process->readAllStandardError();
        spdlog::error("PlantUML failed (exit {}): stderr={}, stdout={}",
                      exitCode, stderr_output.toStdString(), stdout_output.toStdString());
        spdlog::error("PlantUML input was saved to: {}", m_tempFile.toStdString());
        emit renderingFailed(QString("PlantUML rendering failed (exit %1): %2").arg(exitCode).arg(stderr_output.left(200)));

        // Cleanup
        QFile::remove(m_tempFile);
        QFile::remove(pngFile);
        m_process->deleteLater();
        m_process = nullptr;
        return;
    }

    if (!QFile::exists(pngFile)) {
        spdlog::error("PlantUML: PNG output not found: {}", pngFile.toStdString());
        emit renderingFailed("PlantUML produced no output file");
        QFile::remove(m_tempFile);
        m_process->deleteLater();
        m_process = nullptr;
        return;
    }

    QImage image(pngFile);
    if (image.isNull()) {
        spdlog::error("PlantUML: cannot read PNG: {}", pngFile.toStdString());
        emit renderingFailed("Failed to read PlantUML PNG output");
    } else {
        spdlog::info("PlantUML rendered PNG: {}x{} from {}", image.width(), image.height(), pngFile.toStdString());
        emit renderingComplete(image);
    }

    // Cleanup temp files
    QFile::remove(m_tempFile);
    QFile::remove(pngFile);

    m_process->deleteLater();
    m_process = nullptr;
}
