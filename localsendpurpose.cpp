#include <KPluginFactory>

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

#include <purpose/pluginbase.h>

class LocalSendJob : public Purpose::Job
{
    Q_OBJECT

public:
    explicit LocalSendJob(QObject *parent = nullptr)
        : Purpose::Job(parent)
    {
    }

    void start() override
    {
        const QJsonArray urls = data().value("urls").toArray();

        if (urls.isEmpty()) {
            fail("No files were selected.");
            return;
        }

        QStringList paths;

        for (const QJsonValue &value : urls) {
            const QUrl url(value.toString());

            if (!url.isLocalFile()) {
                fail("LocalSend can only send local files.");
                return;
            }

            const QString path = url.toLocalFile();

            if (!QFileInfo::exists(path)) {
                fail("Selected file does not exist: " + path);
                return;
            }

            paths.append(path);
        }

        // Use the LocalSend GUI wrapper.
        // It forwards file paths to an existing instance,
        // or starts a new instance when necessary.

        const QString app = QDir::home().filePath(
            ".local/bin/localsend_app"
        );

        if (!QFileInfo(app).isExecutable()) {
            fail("LocalSend application wrapper was not found.");
            return;
        }

        // Launch without blocking Dolphin.
        qint64 pid = 0;

        const bool started = QProcess::startDetached(
            app,
            paths,
            QDir::homePath(),
                                                     &pid
        );

        if (!started) {
            fail("Could not start LocalSend.");
            return;
        }

        emitResult();
    }

private:
    void fail(const QString &message)
    {
        setError(1);
        setErrorText(message);
        emitResult();
    }
};

class LocalSendPlugin : public Purpose::PluginBase
{
    Q_OBJECT

public:
    using PluginBase::PluginBase;

    Purpose::Job *createJob() const override
    {
        return new LocalSendJob();
    }
};

K_PLUGIN_CLASS_WITH_JSON(
    LocalSendPlugin,
    "localsendplugin.json"
)

#include "localsendpurpose.moc"
