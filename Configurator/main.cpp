
#include <windows.h>
#include <tchar.h>

#include "common/logger.h"
#include "d2gi/launcher.h"
#include "d2gi/configuration/configuration.h"
#include "d2gi/configuration/capability_synchronizer.h"
#include "d2gi/configuration/dialog/dialog.h"

using d2gi::Launcher;
using d2gi::configuration::Configuration;
using d2gi::configuration::CapabilitySynchronizer;
using d2gi::configuration::dialog::Dialog;

INT WINAPI _tWinMain(HINSTANCE instance, HINSTANCE previous_instance, LPTSTR command_line, INT show_flags) {
    Logger::Log(TEXT("D2GI %s configurator started"), TEXT(D2GI_VERSION_STRING));

    auto direct3d = Launcher::CreateDirect3d();

    CapabilitySynchronizer capability_synchronizer(*direct3d);
    Configuration configuration;
    Dialog dialog(configuration, capability_synchronizer);

    configuration.LoadFromFile();
    capability_synchronizer.SynchronizeConfigurationWithCapabilities(configuration);

    dialog.Show();
    configuration.SaveToFile();

    direct3d->Release();

    Logger::Log(TEXT("D2GI configurator finished\n"));

    return 0;
}
