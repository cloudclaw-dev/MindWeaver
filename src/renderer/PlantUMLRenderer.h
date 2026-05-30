#pragma once

#include <QObject>
#include <QProcess>
#include <QByteArray>
#include <QImage>
#include <QString>
#include <functional>

class PlantUMLRenderer : public QObject {
    Q_OBJECT

public:
    explicit PlantUMLRenderer(QObject* parent = nullptr);

    static QString findJavaPath();
    static QString findPlantUMLJarPath();
    bool isAvailable() const;

    void renderToImage(const QString& plantumlText);

signals:
    void renderingComplete(const QImage& image);
    void renderingFailed(const QString& error);

private slots:
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    QProcess* m_process = nullptr;
    QString m_tempFile;
    static QString appResourcePath();
};
