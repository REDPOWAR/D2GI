
#include "d2gi/configuration/configuration.h"

#include <tchar.h>

#include <cstddef>
#include <array>
#include <string>
#include <vector>

#include "common/logger.h"
#include "d2gi/localization/language.h"
#include "d2gi/file/image_format.h"
#include "d2gi/file/path_resolver.h"
#include "d2gi/string/operator.h"
#include "d2gi/string/null_delimited_string_reader.h"
#include "d2gi/window_mode.h"

namespace d2gi::configuration {

using std::string_view;
using std::string;
using std::array;
using std::size_t;
using std::vector;
using std::char_traits;
using std::to_string;
using d2gi::localization::Language;
using d2gi::file::ImageFormat;
using d2gi::file::PathResolver;
using StringOperator = d2gi::string::Operator;
using d2gi::string::NullDelimitedStringReader;

static constexpr size_t DefaultStringOptionSize = 256;
static constexpr size_t DefaultTextBuffernSize = 32767;

static constexpr string_view ConfigurationFileName = "\\d2gi.ini";

static constexpr TCHAR* ConfiguratorSectionName = TEXT("CONFIGURATOR");
static constexpr TCHAR* EnableOnGameStartupOptionName = TEXT("EnableOnGameStartup");
static constexpr TCHAR* LanguageOptionName = TEXT("Language");
static constexpr Configuration::ConfiguratorSettings DefaultConfiguratorSettings{true,
                                                                                 Language::English};

static constexpr TCHAR* VideoSectionName = TEXT("VIDEO");
static constexpr TCHAR* WindowModeOptionName = TEXT("WindowMode");
static constexpr TCHAR* WidthOptionName = TEXT("Width");
static constexpr TCHAR* HeightOptionName = TEXT("Height");
static constexpr TCHAR* RefreshRateOptionName = TEXT("RefreshRate");
static constexpr TCHAR* AnisotropyLevelOptionName = TEXT("AnisotropyLevel");
static constexpr TCHAR* MsaaLevelOptionName = TEXT("MSAALevel");
static constexpr TCHAR* EnableVsyncOptionName = TEXT("EnableVSync");
static constexpr TCHAR* FixAlphaOptionName = TEXT("FixAlpha");
static constexpr TCHAR* FrameLimitOptionName = TEXT("FrameLimit");
static constexpr Configuration::VideoSettings DefaultVideoSettings{WindowMode::Borderless, 0, 0, 0,
                                                                   16, 0, true, true, 60};

static constexpr TCHAR* HooksSectionName = TEXT("HOOKS");
static constexpr TCHAR* EnableHooksOptionName = TEXT("EnableHooks");
static constexpr TCHAR* EnableUiFixOptionName = TEXT("EnableUIFix");
static constexpr TCHAR* EnableMirrorsFixOptionName = TEXT("EnableMirrorsFix");
static constexpr TCHAR* AllCoresAffinityOptionName = TEXT("AllCoresAffinity");
static constexpr Configuration::HooksSettings DefaultHooksSettings{true, true, true, true};

static constexpr TCHAR* ScreenshotsSectionName = TEXT("SCREENSHOTS");
static constexpr TCHAR* SavePathOptionName = TEXT("SavePath");
static constexpr TCHAR* ImageFormatOptionName = TEXT("ImageFormat");
static constexpr string_view DefaultScreenshotsSavePath = ".\\\\screenshots";
static constexpr ImageFormat DefaultScreenshotsFormat = ImageFormat::Jpeg;

static constexpr TCHAR* TextureOverridesSectionName = TEXT("TEXTUREUVOVERRIDES");
static constexpr array<string_view, 1> DefaultTextureAddressingOverrides{"aq.forest1, CLAMP, WRAP"};

static constexpr array<string_view, 2> LanguageCodes{"en", "ru"};
static constexpr array<string_view, 3> WindowModeCodes{"windowed", "borderless", "fullscreen"};
static constexpr array<string_view, 3> ImageFormatCodes{"png", "jpg", "bmp"};
static constexpr string_view MaxValueCode = "max";

Configuration::Configuration()
        : file_path_(StringOperator::ConvertToTstring(PathResolver::GetWorkingDirectoryFilePath(string(ConfigurationFileName)))) {
    ResetToDefaults();
}

void Configuration::ResetToDefaults() {
    configurator_settings_ = DefaultConfiguratorSettings;
    video_settings_ = DefaultVideoSettings;
    hooks_settings_ = DefaultHooksSettings;
    screenshots_settings_ = {string(DefaultScreenshotsSavePath), DefaultScreenshotsFormat};

    texture_settings_.texture_addressing_overrides.assign(DefaultTextureAddressingOverrides.begin(),
                                                          DefaultTextureAddressingOverrides.end());
}

void Configuration::LoadFromFile() {
    configurator_settings_.is_enabled_on_game_startup = ReadBoolean(ConfiguratorSectionName, EnableOnGameStartupOptionName,
                                                                    DefaultConfiguratorSettings.is_enabled_on_game_startup);

    configurator_settings_.language = ReadLanguage(ConfiguratorSectionName, LanguageOptionName, DefaultConfiguratorSettings.language);

    video_settings_.window_mode = ReadWindowMode(VideoSectionName, WindowModeOptionName, DefaultVideoSettings.window_mode);
    video_settings_.width = ReadUnsignedInteger(VideoSectionName, WidthOptionName, DefaultVideoSettings.width);
    video_settings_.height = ReadUnsignedInteger(VideoSectionName, HeightOptionName, DefaultVideoSettings.height);
    video_settings_.refresh_rate = ReadUnsignedInteger(VideoSectionName, RefreshRateOptionName, DefaultVideoSettings.refresh_rate);
    video_settings_.anisotropy_level = ReadUnsignedInteger(VideoSectionName, AnisotropyLevelOptionName, DefaultVideoSettings.anisotropy_level);
    video_settings_.is_vertical_sync_enabled = ReadBoolean(VideoSectionName, EnableVsyncOptionName, DefaultVideoSettings.is_vertical_sync_enabled);
    video_settings_.is_alpha_fix_enabled = ReadBoolean(VideoSectionName, FixAlphaOptionName, DefaultVideoSettings.is_alpha_fix_enabled);
    video_settings_.frame_limit = ReadUnsignedInteger(VideoSectionName, FrameLimitOptionName, DefaultVideoSettings.frame_limit);

    if (StringOperator::AreStringsEqualIgnoringCase(string(MaxValueCode), ReadString(VideoSectionName, MsaaLevelOptionName, ""))) {
        video_settings_.SetMaxMsaaLevel();
    } else {
        video_settings_.msaa_level = ReadUnsignedInteger(VideoSectionName, MsaaLevelOptionName, DefaultVideoSettings.msaa_level);
    }

    hooks_settings_.are_hooks_enabled = ReadBoolean(HooksSectionName, EnableHooksOptionName, DefaultHooksSettings.are_hooks_enabled);
    hooks_settings_.are_ui_hooks_enabled = ReadBoolean(HooksSectionName, EnableUiFixOptionName, DefaultHooksSettings.are_ui_hooks_enabled);
    hooks_settings_.are_mirrors_hooks_enabled = ReadBoolean(HooksSectionName, EnableMirrorsFixOptionName, DefaultHooksSettings.are_mirrors_hooks_enabled);
    hooks_settings_.is_affinity_hook_enabled = ReadBoolean(HooksSectionName, AllCoresAffinityOptionName, DefaultHooksSettings.is_affinity_hook_enabled);

    screenshots_settings_.save_path = ReadString(ScreenshotsSectionName, SavePathOptionName, string(DefaultScreenshotsSavePath));
    screenshots_settings_.format = ReadImageFormat(ScreenshotsSectionName, ImageFormatOptionName, DefaultScreenshotsFormat);

    texture_settings_.texture_addressing_overrides = ReadSection(TextureOverridesSectionName, vector<string>(DefaultTextureAddressingOverrides.begin(),
                                                                                                             DefaultTextureAddressingOverrides.end()));
}

void Configuration::SaveToFile() {
    WriteBoolean(ConfiguratorSectionName, EnableOnGameStartupOptionName, configurator_settings_.is_enabled_on_game_startup);
    WriteLanguage(ConfiguratorSectionName, LanguageOptionName, configurator_settings_.language);

    WriteWindowMode(VideoSectionName, WindowModeOptionName, video_settings_.window_mode);
    WriteUnsignedInteger(VideoSectionName, WidthOptionName, video_settings_.width);
    WriteUnsignedInteger(VideoSectionName, HeightOptionName, video_settings_.height);
    WriteUnsignedInteger(VideoSectionName, RefreshRateOptionName, video_settings_.refresh_rate);
    WriteUnsignedInteger(VideoSectionName, AnisotropyLevelOptionName, video_settings_.anisotropy_level);
    WriteBoolean(VideoSectionName, EnableVsyncOptionName, video_settings_.is_vertical_sync_enabled);
    WriteBoolean(VideoSectionName, FixAlphaOptionName, video_settings_.is_alpha_fix_enabled);
    WriteUnsignedInteger(VideoSectionName, FrameLimitOptionName, video_settings_.frame_limit);
    if (video_settings_.IsMsaaLevelMax()) {
        WriteString(VideoSectionName, MsaaLevelOptionName, string(MaxValueCode));
    } else {
        WriteUnsignedInteger(VideoSectionName, MsaaLevelOptionName, video_settings_.msaa_level);
    }

    WriteBoolean(HooksSectionName, EnableHooksOptionName, hooks_settings_.are_hooks_enabled);
    WriteBoolean(HooksSectionName, EnableUiFixOptionName, hooks_settings_.are_ui_hooks_enabled);
    WriteBoolean(HooksSectionName, EnableMirrorsFixOptionName, hooks_settings_.are_mirrors_hooks_enabled);
    WriteBoolean(HooksSectionName, AllCoresAffinityOptionName, hooks_settings_.is_affinity_hook_enabled);

    WriteString(ScreenshotsSectionName, SavePathOptionName, screenshots_settings_.save_path);
    WriteImageFormat(ScreenshotsSectionName, ImageFormatOptionName, screenshots_settings_.format);

    WriteSection(TextureOverridesSectionName, texture_settings_.texture_addressing_overrides);

    WritePrivateProfileString(nullptr, nullptr, nullptr, file_path_.data());
}

bool Configuration::ReadBoolean(const TCHAR* section_name, const TCHAR* parameter_name, bool default_value) {
    return !!GetPrivateProfileInt(section_name, parameter_name, default_value, file_path_.data());
}

string Configuration::ReadString(const TCHAR* section_name, const TCHAR* parameter_name, const string& default_value) {
    Tstring value(DefaultStringOptionSize);
    auto converted_default_value = StringOperator::ConvertToTstring(default_value);

    while (GetPrivateProfileString(section_name, parameter_name, converted_default_value.data(),
                                   value.data(), value.size(), file_path_.data()) == (value.size() - 1)) {
        value.resize(2 * value.size());
    }

    return StringOperator::ConvertToString(value);
}

Language Configuration::ReadLanguage(const TCHAR* section_name, const TCHAR* parameter_name, Language default_value) {
    auto code = ReadString(section_name, parameter_name, string(LanguageCodes[static_cast<size_t>(default_value)]));
    for (size_t i = 0; i < LanguageCodes.size(); i++) {
        if (StringOperator::AreStringsEqualIgnoringCase(code, string(LanguageCodes[i])))
            return static_cast<Language>(i);
    }

    Logger::Warning(TEXT("Unknown language specified inside configuration, setting it to default"));

    return default_value;
}

WindowMode Configuration::ReadWindowMode(const TCHAR* section_name, const TCHAR* parameter_name, WindowMode default_value) {
    auto code = ReadString(section_name, parameter_name, string(WindowModeCodes[static_cast<size_t>(default_value)]));
    for (size_t i = 0; i < WindowModeCodes.size(); i++) {
        if (StringOperator::AreStringsEqualIgnoringCase(code, string(WindowModeCodes[i])))
            return static_cast<WindowMode>(i);
    }

    Logger::Warning(TEXT("Unknown window mode specified inside configuration, setting it to default"));

    return default_value;
}

int Configuration::ReadInteger(const TCHAR* section_name, const TCHAR* parameter_name, int default_value) {
    return GetPrivateProfileInt(section_name, parameter_name, default_value, file_path_.data());
}

unsigned int Configuration::ReadUnsignedInteger(const TCHAR* section_name, const TCHAR* parameter_name, unsigned int default_value) {
    int value = ReadInteger(section_name, parameter_name, default_value);
    if (value < 0) {
        Logger::Warning(TEXT("Negative number specified inside configuration where not allowed, setting it to 0"));
        value = 0;
    }

    return value;
}

ImageFormat Configuration::ReadImageFormat(const TCHAR* section_name, const TCHAR* parameter_name, ImageFormat default_value) {
    auto code = ReadString(section_name, parameter_name, string(ImageFormatCodes[static_cast<size_t>(default_value)]));
    for (size_t i = 0; i < ImageFormatCodes.size(); i++) {
        if (StringOperator::AreStringsEqualIgnoringCase(code, string(ImageFormatCodes[i])))
            return static_cast<ImageFormat>(i);
    }

    Logger::Warning(TEXT("Unknown image format specified inside configuration, setting it to default"));

    return default_value;
}

vector<string> Configuration::ReadSection(const TCHAR* section_name, const vector<string>& default_value) {
    Tstring text_buffer(DefaultTextBuffernSize);

    while (GetPrivateProfileSectionNames(text_buffer.data(), text_buffer.size(), file_path_.data()) == (text_buffer.size() - 2))
        text_buffer.resize(2 * text_buffer.size());

    bool is_section_found = false;
    NullDelimitedStringReader<TCHAR> section_names_reader(text_buffer.data());
    const TCHAR* current_string;
    while ((current_string = section_names_reader.GetString()) != nullptr) {
        if (StringOperator::AreStringsEqualIgnoringCase(current_string, section_name)) {
            is_section_found = true;
            break;
        }
    }

    if (!is_section_found)
        return default_value;

    while (GetPrivateProfileSection(section_name, text_buffer.data(), text_buffer.size(), file_path_.data()) == (text_buffer.size() - 2))
        text_buffer.resize(2 * text_buffer.size());

    vector<string> result;
    NullDelimitedStringReader<TCHAR> section_reader(text_buffer.data());
    size_t current_string_length;
    while ((current_string = section_reader.GetString(&current_string_length)) != nullptr)
        result.push_back(StringOperator::ConvertToString(Tstring(current_string, current_string + current_string_length + 1)));
    
    return result;
}

void Configuration::WriteBoolean(const TCHAR* section_name, const TCHAR* parameter_name, bool value) {
    WriteInteger(section_name, parameter_name, value);
}

void Configuration::WriteString(const TCHAR* section_name, const TCHAR* parameter_name, const string& value) {
    auto converted_value = StringOperator::ConvertToTstring(value);

    WritePrivateProfileString(section_name, parameter_name, converted_value.data(), file_path_.data());
}

void Configuration::WriteInteger(const TCHAR* section_name, const TCHAR* parameter_name, int value) {
    WriteString(section_name, parameter_name, to_string(value));
}

void Configuration::WriteUnsignedInteger(const TCHAR* section_name, const TCHAR* parameter_name, unsigned int value) {
    WriteInteger(section_name, parameter_name, value);
}

void Configuration::WriteLanguage(const TCHAR* section_name, const TCHAR* parameter_name, Language value) {
    WriteString(section_name, parameter_name, string(LanguageCodes[static_cast<size_t>(value)]));
}

void Configuration::WriteWindowMode(const TCHAR* section_name, const TCHAR* parameter_name, WindowMode value) {
    WriteString(section_name, parameter_name, string(WindowModeCodes[static_cast<size_t>(value)]));
}

void Configuration::WriteImageFormat(const TCHAR* section_name, const TCHAR* parameter_name, ImageFormat value) {
    WriteString(section_name, parameter_name, string(ImageFormatCodes[static_cast<size_t>(value)]));
}

void Configuration::WriteSection(const TCHAR* section_name, const vector<string>& value) {
    Tstring converted_value;

    for (const auto& current_string : value) {
        auto converted_current_string = StringOperator::ConvertToTstring(current_string);

        converted_value.insert(converted_value.end(), converted_current_string.begin(), converted_current_string.end());
    }

    converted_value.push_back(0);

    WritePrivateProfileString(section_name, nullptr, nullptr, file_path_.data());
    WritePrivateProfileSection(section_name, converted_value.data(), file_path_.data());
}

}
