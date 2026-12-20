#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_DIALOG_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_DIALOG_H_

#include <windows.h>

#include <vector>
#include <memory>

#include "d2gi/configuration/configuration.h"
#include "d2gi/configuration/capability_synchronizer.h"
#include "d2gi/configuration/dialog/tab.h"

namespace d2gi::configuration::dialog {

class Dialog {
  public:
    template <typename T>
    using vector = std::vector<T>;
    template <typename T>
    using unique_ptr = std::unique_ptr<T>;

    Dialog(Configuration& configuration, CapabilitySynchronizer& capability_synchronizer);
    ~Dialog();

    void Show();

    HINSTANCE GetApplicationModuleInstance() { return application_module_instance_; }
    HWND GetWindow() { return window_; }
    Configuration& GetConfiguration() { return configuration_; }
    CapabilitySynchronizer& GetCapabilitySynchronizer() { return capability_synchronizer_; }
  private:
    void InitializeWindow(HWND window);
    void UnloadWindow();
    void LoadValuesFromConfiguration();
    void SaveValuesToConfiguration();
    void ApplyLocale();
    void ShowCurrentTab();
    void ToggleLanguage();
    void SetDefaults();
    HICON LoadButtonIcon(HINSTANCE module_instance, int icon_id);
    static HINSTANCE GetCurrentModuleInstance();
    static DWORD WINAPI RunThread(LPVOID context);
    static INT_PTR CALLBACK HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    HINSTANCE application_module_instance_;
    Configuration& configuration_;
    CapabilitySynchronizer& capability_synchronizer_;

    HICON rf_flag_icon_;
    HICON uk_flag_icon_;
    HICON question_icon_;
    HICON small_settings_icon_;
    HICON big_settings_icon_;

    HWND window_ = nullptr;
    HWND is_enabled_on_game_startup_checkbox_ = nullptr;
    HWND language_switch_button_ = nullptr;
    HWND ok_button_ = nullptr;
    HWND set_defaults_button_ = nullptr;
    HWND tab_group_ = nullptr;

    vector<unique_ptr<Tab>> tabs_;
};

}

#endif