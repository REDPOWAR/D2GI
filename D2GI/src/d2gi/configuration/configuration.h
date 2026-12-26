#ifndef D2GI_D2GI_CONFIGURATION_CONFIGURATION_H_
#define D2GI_D2GI_CONFIGURATION_CONFIGURATION_H_

#include <tchar.h>

#include <string>
#include <vector>

#include "d2gi/window_mode.h"
#include "d2gi/file/image_format.h"
#include "d2gi/localization/language.h"
#include "d2gi/string/tstring.h"

namespace d2gi::configuration {

class Configuration {
  public:
    using ImageFormat = file::ImageFormat;
    using Language = localization::Language;
    using string = std::string;
    template <typename T>
    using vector = std::vector<T>;
    using Tstring = d2gi::string::Tstring;

    struct ConfiguratorSettings {
        bool is_enabled_on_game_startup;
        Language language;
    };

    struct VideoSettings {
        static constexpr int MsaaMaxLevel = -1;

        bool IsFullscreenEnabled() { return window_mode == WindowMode::Fullscreen; }
        bool IsWidthAuto() { return width == 0; }
        bool IsHeightAuto() { return height == 0; }
        bool IsRefreshRateAuto() { return refresh_rate == 0; }
        void SetAutoRefreshRate() { refresh_rate = 0; }
        void SetMaxMsaaLevel() { msaa_level = MsaaMaxLevel; }
        bool IsMsaaLevelMax() { return msaa_level == MsaaMaxLevel; }
        bool IsMsaaEnabled() { return IsMsaaLevelMax() || msaa_level > 1; }
        void DisableMsaa() { msaa_level = 0; }
        bool IsAnisotropyEnabled() { return anisotropy_level > 1; }
        void DisableAnisotropy() { anisotropy_level = 0; }

        WindowMode window_mode;
        unsigned int width;
        unsigned int height;
        unsigned int refresh_rate;
        unsigned int anisotropy_level;
        int msaa_level;
        bool is_vertical_sync_enabled;
        bool is_alpha_fix_enabled;
        unsigned int frame_limit;
    };

    struct HooksSettings {
        bool are_hooks_enabled;
        bool are_ui_hooks_enabled;
        bool are_mirrors_hooks_enabled;
        bool is_affinity_hook_enabled;
    };

    struct ScreenshotsSettings {
        string save_path;
        ImageFormat format;
    };

    struct TextureSettings {
        vector<string> texture_addressing_overrides;
    };

    Configuration();
    void ResetToDefaults();
    void LoadFromFile();
    void SaveToFile();

    ConfiguratorSettings& GetConfiguratorSettings() { return configurator_settings_; }
    VideoSettings& GetVideoSettings() { return video_settings_; }
    HooksSettings& GetHooksSettings() { return hooks_settings_; }
    ScreenshotsSettings& GetScreenshotsSettings() { return screenshots_settings_; }
    TextureSettings& GetTextureSettings() { return texture_settings_; }

  private:
    bool ReadBoolean(const TCHAR* section_name, const TCHAR* parameter_name, bool default_value);
    string ReadString(const TCHAR* section_name, const TCHAR* parameter_name, const string& default_value);
    int ReadInteger(const TCHAR* section_name, const TCHAR* parameter_name, int default_value);
    unsigned int ReadUnsignedInteger(const TCHAR* section_name, const TCHAR* parameter_name, unsigned int default_value);
    Language ReadLanguage(const TCHAR* section_name, const TCHAR* parameter_name, Language default_value);
    WindowMode ReadWindowMode(const TCHAR* section_name, const TCHAR* parameter_name, WindowMode default_value);
    ImageFormat ReadImageFormat(const TCHAR* section_name, const TCHAR* parameter_name, ImageFormat default_value);
    vector<string> ReadSection(const TCHAR* section_name, const vector<string>& default_value);
    void WriteBoolean(const TCHAR* section_name, const TCHAR* parameter_name, bool value);
    void WriteString(const TCHAR* section_name, const TCHAR* parameter_name, const string& value);
    void WriteInteger(const TCHAR* section_name, const TCHAR* parameter_name, int value);
    void WriteUnsignedInteger(const TCHAR* section_name, const TCHAR* parameter_name, unsigned int value);
    void WriteLanguage(const TCHAR* section_name, const TCHAR* parameter_name, Language value);
    void WriteWindowMode(const TCHAR* section_name, const TCHAR* parameter_name, WindowMode value);
    void WriteImageFormat(const TCHAR* section_name, const TCHAR* parameter_name, ImageFormat value);
    void WriteSection(const TCHAR* section_name, const vector<string>& value);

    Tstring file_path_;

    ConfiguratorSettings configurator_settings_;
    VideoSettings video_settings_;
    HooksSettings hooks_settings_;
    ScreenshotsSettings screenshots_settings_;
    TextureSettings texture_settings_;
};

}

#endif