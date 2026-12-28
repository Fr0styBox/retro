#include "ProcessSession.h"

namespace Emulators {

ProcessSession::ProcessSession(Command command, const QString& directory, const QString& name, QObject* parent)
    : GameSession(parent), m_command(std::move(command)), m_name(name)
{
    m_process.setProcessChannelMode(QProcess::ForwardedChannels);
    m_process.setWorkingDirectory(directory);
    if (!m_command.environment.isEmpty()) {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        for (auto it = m_command.environment.constBegin(); it != m_command.environment.constEnd(); ++it)
            environment.insert(it.key(), it.value());
        m_process.setProcessEnvironment(environment);
    }
    connect(&m_process, &QProcess::started, this, &GameSession::started);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            emit failedToStart(m_process.errorString());
    });
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        emit ended(code, status == QProcess::CrashExit);
    });
}

void ProcessSession::start() { m_process.start(m_command.program, m_command.arguments); }

} // namespace Emulators
