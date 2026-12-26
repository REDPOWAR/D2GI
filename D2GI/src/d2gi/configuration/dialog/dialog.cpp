
#include "d2gi/configuration/dialog/dialog.h"

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>

#include <memory>
#include <vector>

#include "resource.h"
#include "d2gi/localization/language.h"
#include "d2gi/configuration/dialog/video_settings.h"
#include "d2gi/configuration/dialog/hooks_settings.h"
#include "d2gi/configuration/dialog/screenshots_settings.h"
#include "d2gi/configuration/dialog/textures_settings.h"
#include "d2gi/configuration/dialog/string_registry.h"
#include "d2gi/configuration/dialog/about_info.h"

namespace d2gi::configuration::dialog {

using std::vector;
using std::make_unique;
using localization::Language;

static constexpr unsigned int ButtonIconSize = 16;
static constexpr TCHAR* SystemIconsModule = TEXT("user32");
static constexpr int QuestionIconId = 102;

Dialog::Dialog(Configuration& configuration, CapabilitySynchronizer& capability_synchronizer)
    : configuration_(configuration), capability_synchronizer_(capability_synchronizer),
      application_module_instance_(GetCurrentModuleInstance()) {
    rf_flag_icon_ = LoadButtonIcon(application_module_instance_, IDI_FLAG_RF);
    uk_flag_icon_ = LoadButtonIcon(application_module_instance_, IDI_FLAG_UK);
    question_icon_ = LoadButtonIcon(nullptr, QuestionIconId);

    big_settings_icon_ = reinterpret_cast<HICON>(LoadImage(application_module_instance_, MAKEINTRESOURCE(IDI_SETTINGS), IMAGE_ICON,
                                                           GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0));

    small_settings_icon_ = reinterpret_cast<HICON>(LoadImage(application_module_instance_, MAKEINTRESOURCE(IDI_SETTINGS), IMAGE_ICON,
                                                             GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));

    INITCOMMONCONTROLSEX initializing_controls;
    ZeroMemory(&initializing_controls, sizeof(initializing_controls));
    initializing_controls.dwSize = sizeof(initializing_controls);
    initializing_controls.dwICC = ICC_STANDARD_CLASSES | ICC_TAB_CLASSES | ICC_LINK_CLASS;

    InitCommonControlsEx(&initializing_controls);
}

Dialog::~Dialog() {
    DestroyIcon(small_settings_icon_);
    DestroyIcon(big_settings_icon_);
    DestroyIcon(question_icon_);
    DestroyIcon(uk_flag_icon_);
    DestroyIcon(rf_flag_icon_);
}

void Dialog::Show() {
    auto parent_window = GetActiveWindow();

    WNDPROC original_message_handler = nullptr;
    if (parent_window != nullptr) {
        original_message_handler = reinterpret_cast<WNDPROC>(GetWindowLong(parent_window, GWL_WNDPROC));
        SetWindowLong(parent_window, GWL_WNDPROC, reinterpret_cast<LONG>(DefWindowProc));
    }

    DialogBoxParam(application_module_instance_, MAKEINTRESOURCE(IDD_CONFIGURATION), parent_window, HandleMessage,
                   reinterpret_cast<LPARAM>(this));

    if (original_message_handler != nullptr)
        SetWindowLong(parent_window, GWL_WNDPROC, reinterpret_cast<LONG>(original_message_handler));
}

void Dialog::InitializeWindow(HWND window) {
    window_ = window;
    SendMessage(window_, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(big_settings_icon_));
    SendMessage(window_, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(small_settings_icon_));

    is_enabled_on_game_startup_checkbox_ = GetDlgItem(window_, IDC_IS_ENABLED_ON_GAME_STARTUP);
    language_switch_button_ = GetDlgItem(window_, IDC_LANGUAGE_SWITCH);
    ok_button_ = GetDlgItem(window_, IDOK);
    set_defaults_button_ = GetDlgItem(window_, IDC_SET_DEFAULTS);
    tab_group_ = GetDlgItem(window_, IDC_SETTINGS_TABS);

    SendMessage(GetDlgItem(window_, IDC_ABOUT), BM_SETIMAGE, IMAGE_ICON, reinterpret_cast<LPARAM>(question_icon_));

    tabs_.push_back(make_unique<VideoSettings>(*this, tab_group_));
    tabs_.push_back(make_unique<HooksSettings>(*this, tab_group_));
    tabs_.push_back(make_unique<ScreenshotsSettings>(*this, tab_group_));
    tabs_.push_back(make_unique<TexturesSettings>(*this, tab_group_));

    LoadValuesFromConfiguration();
    ApplyLocale();
    ShowCurrentTab();
}

void Dialog::UnloadWindow() {
    SaveValuesToConfiguration();

    tabs_.clear();
    tab_group_ = nullptr;
    set_defaults_button_ = nullptr;
    ok_button_ = nullptr;
    language_switch_button_ = nullptr;
    is_enabled_on_game_startup_checkbox_ = nullptr;
    window_ = nullptr;
}

void Dialog::ShowCurrentTab() {
    size_t current_tab_index = TabCtrl_GetCurSel(tab_group_);
    for (size_t i = 0; i < tabs_.size(); i++)
        tabs_[i]->SetVisibility(i == current_tab_index);
}

void Dialog::ApplyLocale() {
    auto& settings = configuration_.GetConfiguratorSettings();

    SendMessage(language_switch_button_, BM_SETIMAGE, IMAGE_ICON,
                reinterpret_cast<LPARAM>(settings.language == Language::Russian ? rf_flag_icon_ : uk_flag_icon_));

    auto& string_set = StringRegistry::GetLocalizedStringSet(configuration_.GetConfiguratorSettings().language);

    SetWindowText(window_, string_set.d2gi_settings);
    SetWindowText(is_enabled_on_game_startup_checkbox_, string_set.is_enabled_on_game_startup);
    SetWindowText(ok_button_, string_set.ok);
    SetWindowText(set_defaults_button_, string_set.set_defaults);

    for (auto& tab : tabs_)
        tab->ApplyLocale();
}

void Dialog::LoadValuesFromConfiguration() {
    auto& settings = configuration_.GetConfiguratorSettings();

    Button_SetCheck(is_enabled_on_game_startup_checkbox_, settings.is_enabled_on_game_startup ? BST_CHECKED : BST_UNCHECKED);

    for (auto& tab : tabs_)
        tab->LoadValuesFromConfiguration();
}

void Dialog::SaveValuesToConfiguration() {
    auto& settings = configuration_.GetConfiguratorSettings();

    settings.is_enabled_on_game_startup = static_cast<bool>(Button_GetCheck(is_enabled_on_game_startup_checkbox_));

    for (auto& tab : tabs_)
        tab->SaveValuesToConfiguration();

    capability_synchronizer_.SynchronizeConfigurationWithCapabilities(configuration_);
}

void Dialog::ToggleLanguage() {
    auto& settings = configuration_.GetConfiguratorSettings();

    settings.language = settings.language == Language::English ? Language::Russian : Language::English;

    ApplyLocale();
}

void Dialog::SetDefaults() {
    auto language = configuration_.GetConfiguratorSettings().language;
    configuration_.ResetToDefaults();
    configuration_.GetConfiguratorSettings().language = language;

    capability_synchronizer_.SynchronizeConfigurationWithCapabilities(configuration_);

    LoadValuesFromConfiguration();
    ApplyLocale();
}

HICON Dialog::LoadButtonIcon(HINSTANCE module_instance, int icon_id) {
    if (module_instance == nullptr)
        module_instance = GetModuleHandle(SystemIconsModule);

    return reinterpret_cast<HICON>(LoadImage(module_instance, MAKEINTRESOURCE(icon_id), IMAGE_ICON, ButtonIconSize, ButtonIconSize, 0));
}

HINSTANCE Dialog::GetCurrentModuleInstance() {
    HMODULE module_handle;

    if (!GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPTSTR>(GetCurrentModuleInstance), &module_handle)) {
        return nullptr;
    }

    return module_handle;
}

INT_PTR CALLBACK Dialog::HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_INITDIALOG)
        SetWindowLongPtr(window, DWLP_USER, lparam);

    auto dialog = reinterpret_cast<Dialog*>(GetWindowLongPtr(window, DWLP_USER));
    if (dialog == nullptr)
        return false;

    if (message == WM_INITDIALOG) {
        dialog->InitializeWindow(window);
        return true;
    } else if (message == WM_NOTIFY) {
        if (reinterpret_cast<LPNMHDR>(lparam)->code == TCN_SELCHANGE) {
            dialog->ShowCurrentTab();
            return true;
        }
    } else if (message == WM_COMMAND) {
        auto control_id = LOWORD(wparam);
        auto event_id = HIWORD(wparam);
        if ((control_id == IDOK || control_id == IDCANCEL) && event_id == BN_CLICKED) {
            SetWindowLongPtr(window, DWLP_USER, 0);
            dialog->UnloadWindow();
            EndDialog(window, control_id);
            return true;
        } else if (control_id == IDC_LANGUAGE_SWITCH && event_id == BN_CLICKED) {
            dialog->ToggleLanguage();
            return true;
        } else if (control_id == IDC_ABOUT && event_id == BN_CLICKED) {
            (AboutInfo(*dialog)).Show();
            return true;
        } else if (control_id == IDC_SET_DEFAULTS && event_id == BN_CLICKED) {
            dialog->SetDefaults();
            return true;
        }
    }

    return false;
}

}
