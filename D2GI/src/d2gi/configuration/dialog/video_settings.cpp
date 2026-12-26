
#include "d2gi/configuration/dialog/video_settings.h"

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>

#include <algorithm>
#include <iterator>
#include <cstddef>
#include <optional>

#include "resource.h"
#include "d2gi/window_mode.h"
#include "d2gi/string/tstring.h"
#include "d2gi/string/operator.h"
#include "d2gi/configuration/capability_synchronizer.h"
#include "d2gi/configuration/dialog/dialog.h"

namespace d2gi::configuration::dialog {

using std::sort;
using std::tie;
using std::unique_copy;
using std::back_inserter;
using std::make_tuple;
using std::size_t;
using std::string;
using std::to_string;
using std::optional;
using d2gi::string::Tstring;
using StringOperator = d2gi::string::Operator;

VideoSettings::VideoSettings(Dialog& dialog, HWND tab_group) : Tab(dialog, tab_group, IDD_VIDEO_SETTINGS_TAB) {
    window_mode_group_ = GetDlgItem(tab_dialog_, IDC_WINDOW_MODE_GROUP);
    window_mode_combobox_ = GetDlgItem(tab_dialog_, IDC_WINDOW_MODE);
    is_vsync_enabled_checkbox_ = GetDlgItem(tab_dialog_, IDC_IS_VSYNC_ENABLED);

    resolution_group_ = GetDlgItem(tab_dialog_, IDC_RESOLUTION_GROUP);
    resolution_selector_combobox_ = GetDlgItem(tab_dialog_, IDC_RESOLUTION_SELECTOR);
    resolution_width_editor_ = GetDlgItem(tab_dialog_, IDC_RESOLUTION_WIDTH);
    resolution_x_label_ = GetDlgItem(tab_dialog_, IDC_X_LABEL);
    resolution_height_editor_ = GetDlgItem(tab_dialog_, IDC_RESOLUTION_HEIGHT);

    frame_rate_group_ = GetDlgItem(tab_dialog_, IDC_FRAME_RATE_GROUP);
    frame_limit_selector_combobox_ = GetDlgItem(tab_dialog_, IDC_FRAME_LIMIT_SELECTOR);
    frame_limit_editor_ = GetDlgItem(tab_dialog_, IDC_FRAME_LIMIT);
    frame_limit_fps_label_ = GetDlgItem(tab_dialog_, IDC_FPS_LABEL);

    anisotropy_group_ = GetDlgItem(tab_dialog_, IDC_ANISOTROPY_GROUP);
    anisotropy_level_combobox_ = GetDlgItem(tab_dialog_, IDC_ANISOTROPY_LEVEL);

    antialiasing_group_ = GetDlgItem(tab_dialog_, IDC_ANTIALIASING_GROUP);
    antialiasing_level_combobox_ = GetDlgItem(tab_dialog_, IDC_ANTIALIASING_LEVEL);

    is_alpha_fix_enabled_checkbox_ = GetDlgItem(tab_dialog_, IDC_IS_ALFA_FIX_ENABLED);

    auto display_modes = dialog_.GetCapabilitySynchronizer().GetAvailableDisplayModes();
    sort(display_modes.begin(), display_modes.end(), [](const DisplayMode& a, const DisplayMode& b) {
        return make_tuple(a.width, a.height, a.refresh_rate) < make_tuple(b.width, b.height, b.refresh_rate);
    });

    fullscreen_modes_.push_back({0, 0, 0});
    for (size_t i = 0; i < display_modes.size(); i++) {
        auto& mode = display_modes[i];

        if ((i == 0 || !mode.HasSameSizeWith(display_modes[i - 1])) && !mode.IsRefreshRateAuto())
            fullscreen_modes_.push_back({mode.width, mode.height, 0});

        fullscreen_modes_.push_back(mode);
    }

    sort(fullscreen_modes_.begin(), fullscreen_modes_.end(), [](const DisplayMode& a, const DisplayMode& b) {
        return make_tuple(a.IsAuto(), a.width, a.height, a.IsRefreshRateAuto(), a.refresh_rate)
            > make_tuple(b.IsAuto(), b.width, b.height, b.IsRefreshRateAuto(), b.refresh_rate);
    });

    unique_copy(fullscreen_modes_.begin(), fullscreen_modes_.end(), back_inserter(windowed_modes_),
                [](const DisplayMode& a, const DisplayMode& b) { return a.HasSameSizeWith(b); });
    for (auto& mode : windowed_modes_)
        mode.SetAutoRefreshRate();
}

void VideoSettings::LoadValuesFromConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetVideoSettings();

    Button_SetCheck(is_vsync_enabled_checkbox_, settings.is_vertical_sync_enabled ? BST_CHECKED : BST_UNCHECKED);
    Button_SetCheck(is_alpha_fix_enabled_checkbox_, settings.is_alpha_fix_enabled ? BST_CHECKED : BST_UNCHECKED);

    ComboBox_ResetContent(antialiasing_level_combobox_);
    ComboBox_ResetContent(anisotropy_level_combobox_);
    ComboBox_ResetContent(frame_limit_selector_combobox_);
    ComboBox_ResetContent(resolution_selector_combobox_);
    ComboBox_ResetContent(window_mode_combobox_);

    RefreshDynamicControls();
}

void VideoSettings::SaveValuesToConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetVideoSettings();

    settings.window_mode = GetSelectedWindowMode();
    settings.is_vertical_sync_enabled = static_cast<bool>(Button_GetCheck(is_vsync_enabled_checkbox_));

    auto display_mode = GetSelectedDisplayMode();
    settings.width = display_mode.width;
    settings.height = display_mode.height;
    settings.refresh_rate = display_mode.refresh_rate;

    settings.frame_limit = GetSelectedFrameLimit();

    settings.anisotropy_level = GetSelectedAnisotropyLevel();
    settings.msaa_level = GetSelectedMsaaLevel();

    settings.is_alpha_fix_enabled = static_cast<bool>(Button_GetCheck(is_alpha_fix_enabled_checkbox_));
}

void VideoSettings::ApplyLocale() {
    Tab::ApplyLocale();

    auto& string_set = GetCurrentLocaleStringSet();

    SetWindowText(window_mode_group_, string_set.window_mode);
    SetWindowText(is_vsync_enabled_checkbox_, string_set.vsync);
    SetWindowText(resolution_group_, string_set.resolution);
    SetWindowText(frame_rate_group_, string_set.frame_rate);
    SetWindowText(anisotropy_group_, string_set.anisotropy);
    SetWindowText(antialiasing_group_, string_set.antialiasing);
    SetWindowText(is_alpha_fix_enabled_checkbox_, string_set.alpha_fix);

    RefreshDynamicControls();
}

bool VideoSettings::HandleMessage(UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_COMMAND) {
        auto control_id = LOWORD(wparam);
        auto event_id = HIWORD(wparam);
        if (control_id == IDC_RESOLUTION_SELECTOR && event_id == CBN_DROPDOWN) {
            return AdjustResolutionSelectorDropdown();
        } else if (control_id == IDC_WINDOW_MODE && event_id == CBN_SELCHANGE) {
            RefreshWindowModeDependentControls();
            return true;
        } else if (control_id == IDC_RESOLUTION_SELECTOR && event_id == CBN_SELCHANGE) {
            RefreshDisplayModeDependentControls();
            return true;
        } else if (control_id == IDC_FRAME_LIMIT_SELECTOR && event_id == CBN_SELCHANGE) {
            RefreshFrameLimitDependentControls();
            return true;
        }
    }

    return false;
}

void VideoSettings::RefreshDynamicControls() {
    auto& settings = dialog_.GetConfiguration().GetVideoSettings();
    auto& string_set = GetCurrentLocaleStringSet();

    auto current_window_mode = ComboBox_GetCount(window_mode_combobox_) == 0 ? settings.window_mode : GetSelectedWindowMode();

    ComboBox_ResetContent(window_mode_combobox_);
    for (const TCHAR* mode_title : string_set.window_mode_names)
        ComboBox_AddString(window_mode_combobox_, mode_title);
    ComboBox_SetCurSel(window_mode_combobox_, current_window_mode);

    RefreshWindowModeDependentControls();

    RefreshFrameLimitSelector();

    auto current_anisotropy_level = ComboBox_GetCount(anisotropy_level_combobox_) == 0 ? settings.anisotropy_level : GetSelectedAnisotropyLevel();

    ComboBox_ResetContent(anisotropy_level_combobox_);
    ComboBox_AddString(anisotropy_level_combobox_, string_set.disabled);
    for (unsigned int level = 2; level <= dialog_.GetCapabilitySynchronizer().GetMaxAnisotropyLevel(); level++)
        ComboBox_AddString(anisotropy_level_combobox_, StringOperator::ConvertToTstring(to_string(level) + "x").data());
    ComboBox_SetCurSel(anisotropy_level_combobox_, current_anisotropy_level > 1 ? current_anisotropy_level - 1 : 0);
}

void VideoSettings::RefreshWindowModeDependentControls() {
    RefreshDisplayModeSelector();
    RefreshAntialiasingLevelSelector();
}

void VideoSettings::RefreshDisplayModeSelector() {
    auto& settings = dialog_.GetConfiguration().GetVideoSettings();

    DisplayMode current_display_mode = ComboBox_GetCount(resolution_selector_combobox_) == 0
        ? DisplayMode{settings.width, settings.height, settings.refresh_rate}
        : GetSelectedDisplayMode();

    bool is_window_mode_fullscreen = GetSelectedWindowMode() == WindowMode::Fullscreen;
    auto& string_set = GetCurrentLocaleStringSet();

    ComboBox_ResetContent(resolution_selector_combobox_);
    if (!is_window_mode_fullscreen) {
        ComboBox_AddString(resolution_selector_combobox_, string_set.manually);
        ComboBox_SetItemData(resolution_selector_combobox_, 0, nullptr);
    }

    auto& display_modes = is_window_mode_fullscreen ? fullscreen_modes_ : windowed_modes_;
    for (auto& mode : display_modes) {
        auto title = GetDisplayModeTitle(mode, is_window_mode_fullscreen, string_set);
        auto mode_index = ComboBox_GetCount(resolution_selector_combobox_);
        ComboBox_AddString(resolution_selector_combobox_, title.data());
        ComboBox_SetItemData(resolution_selector_combobox_, mode_index, &mode);
    }

    auto current_display_mode_index = FindDisplayMode(current_display_mode, display_modes, is_window_mode_fullscreen);
    if (!current_display_mode_index.has_value()) {
        current_display_mode_index.emplace(0);
    } else if (!is_window_mode_fullscreen) {
        current_display_mode_index.emplace(current_display_mode_index.value() + 1);
    }

    ComboBox_SetCurSel(resolution_selector_combobox_, current_display_mode_index.value());

    if (IsSelectedDisplayModeManual()) {
        SetDlgItemInt(tab_dialog_, IDC_RESOLUTION_WIDTH, current_display_mode.width, false);
        SetDlgItemInt(tab_dialog_, IDC_RESOLUTION_HEIGHT, current_display_mode.height, false);
    }

    RefreshDisplayModeDependentControls();
}

void VideoSettings::RefreshDisplayModeDependentControls() {
    bool is_resolution_manual = IsSelectedDisplayModeManual();

    ShowWindow(resolution_width_editor_, is_resolution_manual ? SW_SHOW : SW_HIDE);
    ShowWindow(resolution_x_label_, is_resolution_manual ? SW_SHOW : SW_HIDE);
    ShowWindow(resolution_height_editor_, is_resolution_manual ? SW_SHOW : SW_HIDE);
}

void VideoSettings::RefreshFrameLimitSelector() {
    static constexpr unsigned int DefaultFrameLimits[]{0, 60};

    auto& settings = dialog_.GetConfiguration().GetVideoSettings();

    auto current_limit = ComboBox_GetCount(frame_limit_selector_combobox_) == 0 ? settings.frame_limit : GetSelectedFrameLimit();

    auto& string_set = GetCurrentLocaleStringSet();

    int current_limit_index = 0;
    ComboBox_ResetContent(frame_limit_selector_combobox_);
    ComboBox_AddString(frame_limit_selector_combobox_, string_set.manually);
    for (auto limit : DefaultFrameLimits) {
        auto limit_index = ComboBox_GetCount(frame_limit_selector_combobox_);
        if (limit == current_limit)
            current_limit_index = limit_index;

        ComboBox_AddString(frame_limit_selector_combobox_,
                           limit == 0 ? string_set.unlimited : StringOperator::ConvertToTstring(to_string(limit) + " FPS").data());
        ComboBox_SetItemData(frame_limit_selector_combobox_, limit_index, limit);
    }

    ComboBox_SetCurSel(frame_limit_selector_combobox_, current_limit_index);

    if (IsSelectedFrameLimitManual())
        SetDlgItemInt(tab_dialog_, IDC_FRAME_LIMIT, current_limit, false);

    RefreshFrameLimitDependentControls();
}

void VideoSettings::RefreshFrameLimitDependentControls() {
    bool is_frame_limit_manual = IsSelectedFrameLimitManual();

    ShowWindow(frame_limit_editor_, is_frame_limit_manual ? SW_SHOW : SW_HIDE);
    ShowWindow(frame_limit_fps_label_, is_frame_limit_manual ? SW_SHOW : SW_HIDE);
}

void VideoSettings::RefreshAntialiasingLevelSelector() {
    auto& settings = dialog_.GetConfiguration().GetVideoSettings();
    auto& capability_synchronizer = dialog_.GetCapabilitySynchronizer();
    bool is_window_mode_fullscreen = GetSelectedWindowMode() == WindowMode::Fullscreen;

    auto current_msaa_level = ComboBox_GetCount(antialiasing_level_combobox_) == 0 ? settings.msaa_level : GetSelectedMsaaLevel();
    auto resolved_msaa_level = (current_msaa_level == 0 || current_msaa_level == settings.MsaaMaxLevel)
        ? current_msaa_level
        : static_cast<int>(capability_synchronizer.FindClosestMsaaLevel(current_msaa_level, is_window_mode_fullscreen));
    auto resolved_level_index = 0;

    auto& string_set = GetCurrentLocaleStringSet();

    ComboBox_ResetContent(antialiasing_level_combobox_);
    ComboBox_AddString(antialiasing_level_combobox_, string_set.disabled);
    ComboBox_SetItemData(antialiasing_level_combobox_, 0, 0);
    for (auto level : capability_synchronizer.GetMsaaLevels(is_window_mode_fullscreen)) {
        auto level_index = ComboBox_GetCount(antialiasing_level_combobox_);
        if (static_cast<int>(level) == resolved_msaa_level)
            resolved_level_index = level_index;

        ComboBox_AddString(antialiasing_level_combobox_, StringOperator::ConvertToTstring(to_string(level) + "x").data());
        ComboBox_SetItemData(antialiasing_level_combobox_, level_index, level);
    }
    ComboBox_AddString(antialiasing_level_combobox_, string_set.maximum);
    ComboBox_SetItemData(antialiasing_level_combobox_, ComboBox_GetCount(antialiasing_level_combobox_) - 1, settings.MsaaMaxLevel);

    if (resolved_msaa_level == settings.MsaaMaxLevel)
        resolved_level_index = ComboBox_GetCount(antialiasing_level_combobox_) - 1;

    ComboBox_SetCurSel(antialiasing_level_combobox_, resolved_level_index);
}

WindowMode VideoSettings::GetSelectedWindowMode() {
    return static_cast<WindowMode>(ComboBox_GetCurSel(window_mode_combobox_));
}

VideoSettings::DisplayMode* VideoSettings::GetResolutionSelectorCurrentData() {
    auto selector_index = ComboBox_GetCurSel(resolution_selector_combobox_);

    return reinterpret_cast<DisplayMode*>(ComboBox_GetItemData(resolution_selector_combobox_, selector_index));
}

bool VideoSettings::IsSelectedDisplayModeManual() {
    return GetResolutionSelectorCurrentData() == nullptr;
}

VideoSettings::DisplayMode VideoSettings::GetSelectedDisplayMode() {
    if (!IsSelectedDisplayModeManual()) {
        return *GetResolutionSelectorCurrentData();
    }

    BOOL is_number_translated;
    auto width = GetDlgItemInt(tab_dialog_, IDC_RESOLUTION_WIDTH, &is_number_translated, false);
    if (!is_number_translated)
        width = 0;

    auto height = GetDlgItemInt(tab_dialog_, IDC_RESOLUTION_HEIGHT, &is_number_translated, false);
    if (!is_number_translated)
        height = 0;

    return {width, height, 0};
}

bool VideoSettings::IsSelectedFrameLimitManual() {
    return ComboBox_GetCurSel(frame_limit_selector_combobox_) == 0;
}

unsigned int VideoSettings::GetSelectedFrameLimit() {
    if (!IsSelectedFrameLimitManual())
        return ComboBox_GetItemData(frame_limit_selector_combobox_, ComboBox_GetCurSel(frame_limit_selector_combobox_));

    BOOL is_number_translated;
    auto limit = GetDlgItemInt(tab_dialog_, IDC_FRAME_LIMIT, &is_number_translated, false);
    if (!is_number_translated)
        limit = 0;

    return limit;
}

unsigned int VideoSettings::GetSelectedAnisotropyLevel() {
    auto index = ComboBox_GetCurSel(anisotropy_level_combobox_);

    return index > 0 ? index + 1 : 0;
}

int VideoSettings::GetSelectedMsaaLevel() {
    auto selector_index = ComboBox_GetCurSel(antialiasing_level_combobox_);

    return static_cast<int>(ComboBox_GetItemData(antialiasing_level_combobox_, selector_index));
}

Tstring VideoSettings::GetDisplayModeTitle(const DisplayMode& mode, bool is_for_fullscreen, const StringSet& string_set) {
    if (mode.IsAuto())
        return StringOperator::ConvertToTstring(string_set.automatically);

    string title = to_string(mode.width) + "x" + to_string(mode.height);

    if (is_for_fullscreen && !mode.IsRefreshRateAuto())
        title += " (" + to_string(mode.refresh_rate) + " Hz)";

    return StringOperator::ConvertToTstring(title);
}

optional<size_t> VideoSettings::FindDisplayMode(const DisplayMode& mode, const vector<DisplayMode>& mode_list, bool is_refresh_rate_involved) {
    for (size_t i = 0; i < mode_list.size(); i++) {
        if (mode.HasSameSizeWith(mode_list[i]) && (!is_refresh_rate_involved || mode.refresh_rate == mode_list[i].refresh_rate))
            return optional<size_t>(i);
    }

    return optional<size_t>();
}

bool VideoSettings::AdjustResolutionSelectorDropdown() {
    COMBOBOXINFO combobox_info;
    ZeroMemory(&combobox_info, sizeof(combobox_info));
    combobox_info.cbSize = sizeof(combobox_info);

    if (!GetComboBoxInfo(resolution_selector_combobox_, &combobox_info))
        return false;

    RECT dropdown_area;
    GetClientRect(combobox_info.hwndList, &dropdown_area);
    auto dropdown_height = dropdown_area.bottom - dropdown_area.top;

    auto item_height = ComboBox_GetItemHeight(resolution_selector_combobox_);

    if (item_height <= 0 || ComboBox_GetCurSel(resolution_selector_combobox_) >= dropdown_height / item_height)
        return false;
    
    PostMessage(resolution_selector_combobox_, CB_SETTOPINDEX, 0, 0);

    return true;
}

}
