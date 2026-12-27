#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_VIDEO_SETTINGS_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_VIDEO_SETTINGS_H_

#include <windows.h>

#include <cstddef>
#include <vector>
#include <optional>

#include "d2gi/window_mode.h"
#include "d2gi/string/tstring.h"
#include "d2gi/configuration/capability_synchronizer.h"
#include "d2gi/configuration/dialog/dialog.h"
#include "d2gi/configuration/dialog/tab.h"

namespace d2gi::configuration::dialog {

class VideoSettings : public Tab {
  public:
    template <typename T>
    using vector = std::vector<T>;
    template <typename T>
    using optional = std::optional<T>;
    using size_t = std::size_t;
    using DisplayMode = CapabilitySynchronizer::DisplayMode;
    using Tstring = d2gi::string::Tstring;

    VideoSettings(Dialog& dialog, HWND tab_group);

    virtual void LoadValuesFromConfiguration();
    virtual void SaveValuesToConfiguration();
    virtual void ApplyLocale();

  protected:
    virtual const TCHAR* GetTitle(const StringSet& string_set) { return string_set.video_settings_tab_title; }

    virtual bool HandleMessage(UINT message, WPARAM wparam, LPARAM lparam);

  private:
    void RefreshDynamicControls();
    void RefreshWindowModeDependentControls();
    void RefreshDisplayModeSelector();
    void RefreshDisplayModeDependentControls();
    void RefreshAntialiasingLevelSelector();
    void RefreshFrameLimitSelector();
    void RefreshFrameLimitDependentControls();
    WindowMode GetSelectedWindowMode();
    DisplayMode GetSelectedDisplayMode();
    bool IsSelectedDisplayModeManual();
    DisplayMode* GetResolutionSelectorCurrentData();
    unsigned int GetSelectedAnisotropyLevel();
    int GetSelectedMsaaLevel();
    unsigned int GetSelectedFrameLimit();
    bool IsSelectedFrameLimitManual();
    Tstring GetDisplayModeTitle(const DisplayMode& mode, bool is_for_fullscreen, const StringSet& string_set);
    optional<size_t> FindDisplayMode(const DisplayMode& mode, const vector<DisplayMode>& mode_list, bool is_refresh_rate_involved);
    bool AdjustResolutionSelectorDropdown();

    HWND window_mode_group_;
    HWND window_mode_combobox_;
    HWND is_vsync_enabled_checkbox_;

    HWND resolution_group_;
    HWND resolution_selector_combobox_;
    HWND resolution_width_editor_;
    HWND resolution_x_label_;
    HWND resolution_height_editor_;

    HWND frame_rate_group_;
    HWND frame_limit_selector_combobox_;
    HWND frame_limit_editor_;
    HWND frame_limit_fps_label_;

    HWND anisotropy_group_;
    HWND anisotropy_level_combobox_;

    HWND antialiasing_group_;
    HWND antialiasing_level_combobox_;

    HWND is_alpha_fix_enabled_checkbox_;

    vector<DisplayMode> fullscreen_modes_;
    vector<DisplayMode> windowed_modes_;
};

}

#endif
