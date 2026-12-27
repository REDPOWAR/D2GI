
#include "d2gi/configuration/dialog/screenshots_settings.h"

#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>

#include <string>

#include "resource.h"
#include "d2gi/file/image_format.h"
#include "d2gi/string/operator.h"
#include "d2gi/string/tstring.h"

namespace d2gi::configuration::dialog {

using std::string;
using file::ImageFormat;
using StringOperator = d2gi::string::Operator;
using d2gi::string::Tstring;

static constexpr const TCHAR* FormatTitles[]{TEXT("PNG"), TEXT("JPEG"), TEXT("BMP")};

ScreenshotsSettings::ScreenshotsSettings(Dialog& dialog, HWND tab_group) : Tab(dialog, tab_group, IDD_SCREENSHOTS_SETTINGS_TAB) {
    save_path_group_ = GetDlgItem(tab_dialog_, IDC_SCREENSHOTS_PATH_GROUP);
    save_path_selector_button_ = GetDlgItem(tab_dialog_, IDC_SCREENSHOTS_PATH_SELECTOR);
    save_path_editor_ = GetDlgItem(tab_dialog_, IDC_SCREENSHOTS_PATH);

    format_group_ = GetDlgItem(tab_dialog_, IDC_SCREENSHOT_FORMAT_GROUP);
    format_combobox_ = GetDlgItem(tab_dialog_, IDC_SCREENSHOT_FORMAT);

    for (auto title : FormatTitles)
        ComboBox_AddString(format_combobox_, title);
};

void ScreenshotsSettings::LoadValuesFromConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetScreenshotsSettings();

    SetWindowText(save_path_editor_, StringOperator::ConvertToTstring(settings.save_path).data());

    ComboBox_SetCurSel(format_combobox_, settings.format);
}

void ScreenshotsSettings::SaveValuesToConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetScreenshotsSettings();

    settings.save_path = GetSelectedSavePath();
    settings.format = static_cast<ImageFormat>(ComboBox_GetCurSel(format_combobox_));
}

void ScreenshotsSettings::ApplyLocale() {
    Tab::ApplyLocale();

    auto& string_set = GetCurrentLocaleStringSet();

    SetWindowText(save_path_group_, string_set.save_path);
    SetWindowText(format_group_, string_set.format);
}

bool ScreenshotsSettings::HandleMessage(UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_COMMAND && LOWORD(wparam) == IDC_SCREENSHOTS_PATH_SELECTOR && HIWORD(wparam) == BN_CLICKED) {
        ShowSavePathSelectDialog();
        return true;
    }

    return false;
}

string ScreenshotsSettings::GetSelectedSavePath() {
    Tstring path(GetWindowTextLength(save_path_editor_) + 1);

    GetWindowText(save_path_editor_, path.data(), path.size());

    return StringOperator::ConvertToString(path);
}

void ScreenshotsSettings::ShowSavePathSelectDialog() {
    auto current_path = StringOperator::ConvertToTstring(GetSelectedSavePath());

    auto is_com_initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));

    BROWSEINFO browse_info;
    ZeroMemory(&browse_info, sizeof(browse_info));
    browse_info.hwndOwner = dialog_.GetWindow();
    browse_info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    browse_info.lParam = reinterpret_cast<LPARAM>(current_path.data());
    browse_info.lpfn = [](HWND window, UINT message, LPARAM lparam, LPARAM data) {
        if (message == BFFM_INITIALIZED) {
            SendMessage(window, BFFM_SETSELECTION, true, data);
            PostMessage(window, BFFM_SETEXPANDED, true, data);
        }
        return 0;
    };

    TCHAR path[MAX_PATH];
    auto item_id_list = SHBrowseForFolder(&browse_info);
    if (item_id_list != nullptr) {
        if (SHGetPathFromIDList(item_id_list, path))
            SetWindowText(save_path_editor_, path);

        CoTaskMemFree(item_id_list);
    }

    if (is_com_initialized)
        CoUninitialize();
}

}
