#pragma once
#include "Installation.h"
#include "ProcessSession.h"
#include "Provider.h"

namespace Emulators {

// How to start an installation. "file" is empty to open the emulator
// itself.
Command launchCommand(const Definition& emulator, const Installation& installation,
                      const QString& file, bool fullscreen, const Host& host);
// How to hand a firmware file to an emulator that installs it itself.
Command importCommand(const Definition& emulator, const Installation& installation,
                      const Firmware& firmware, const QString& file, const Host& host);
// How to hand over a game that has to be installed first. Without
// arguments for that, this opens the emulator.
Command packageCommand(const Definition& emulator, const Installation& installation,
                       const QString& file, const Host& host);

// The title ID in a path such as ux0/app/PCSE00000/eboot.bin.
QString titleId(const QString& file);

// Plays games in the emulators of the registry.
class StandaloneProvider : public Provider {
public:
    explicit StandaloneProvider(const Host& host) : m_host(host) {}

    QString kind() const override { return QStringLiteral("standalone"); }
    LaunchProblem suits(const LaunchRequest& request) const override;
    LaunchProblem check(const LaunchRequest& request) const override;
    GameSession* createSession(const LaunchRequest& request, QObject* parent) const override;

private:
    Host m_host;
};

} // namespace Emulators
