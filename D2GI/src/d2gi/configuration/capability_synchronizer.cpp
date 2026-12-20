
#include "d2gi/configuration/capability_synchronizer.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <vector>
#include <optional>
#include <iterator>

#include "common/d3d9.h"
#include "common/logger.h"
#include "d2gi/configuration/configuration.h"
#include "d2gi/window_mode.h"

namespace d2gi::configuration {

using std::abs;
using std::copy_if;
using std::back_inserter;
using std::min;
using std::vector;
using std::optional;
using D3D9::IDirect3D9;
using D3D9::D3DDISPLAYMODE;
using D3D9::D3DCAPS9;
using D3D9::D3DDEVTYPE;
using D3D9::D3DMULTISAMPLE_TYPE;

static constexpr int OptimalRefreshRate = 60;

CapabilitySynchronizer::CapabilitySynchronizer(IDirect3D9& direct3d)
        : direct3d_(direct3d), system_display_width_(GetSystemMetrics(SM_CXSCREEN)),
          system_display_height_(GetSystemMetrics(SM_CYSCREEN)) {
    auto pixel_format = GetDisplayBufferPixelFormat();
    auto adapter_mode_count = direct3d_.GetAdapterModeCount(D3DADAPTER_DEFAULT, pixel_format);
    for (UINT mode_index = 0; mode_index < adapter_mode_count; mode_index++) {
        D3DDISPLAYMODE mode;
        if (SUCCEEDED(direct3d_.EnumAdapterModes(D3DADAPTER_DEFAULT, pixel_format, mode_index, &mode)))
            available_display_modes_.push_back({mode.Width, mode.Height, mode.RefreshRate});
    }

    LoadMsaaLevels(fullscreen_msaa_levels_, true);
    LoadMsaaLevels(windowed_msaa_levels_, false);

    D3DCAPS9 device_capabilities;
    if (SUCCEEDED(direct3d.GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE::D3DDEVTYPE_HAL, &device_capabilities))) {
        SetDeviceCapabilities(&device_capabilities);
    } else {
        SetDeviceCapabilities(nullptr);
    }
}

void CapabilitySynchronizer::SynchronizeConfigurationWithCapabilities(Configuration& configuration) {
    auto& settings = configuration.GetVideoSettings();
    
    SynchronizeConfigurationWithDisplayModeCapabilities(settings);
    SynchronizeConfigurationWithAnisotropyCapabilities(settings);
    SynchronizeConfigurationWithMsaaCapabilities(settings);
}

void CapabilitySynchronizer::SynchronizeWithDevice(IDirect3DDevice9& device) {
    D3DCAPS9 device_capabilities;
    if (SUCCEEDED(device.GetDeviceCaps(&device_capabilities))) {
        SetDeviceCapabilities(&device_capabilities);
    } else {
        SetDeviceCapabilities(nullptr);
    }
}

void CapabilitySynchronizer::DumpCapabilities() {
    D3DCAPS9 remote_capabilities;

    TCHAR capabilities_hex_dump[sizeof(remote_capabilities) * 2 + 1] = T(""); // place dump from remote GPU here
    TCHAR hex_byte[3] = {0, 0, 0};

    for (size_t i = 0; i < sizeof(remote_capabilities); i++) {
        _tcsncpy(hex_byte, capabilities_hex_dump + i * 2, 2);
        *((uint8_t*)&remote_capabilities + i) = (uint8_t)_tcstol(hex_byte, nullptr, 16);
    }
    // set breakpoint on the next line to see remote GPU caps

    for (size_t i = 0; i < sizeof(device_capabilities_); i++)
        _stprintf(capabilities_hex_dump + i * 2, T("%02X"), (int)*((uint8_t*)&device_capabilities_ + i));

    Logger::Log(T("Device capabilitiess: %s"), capabilities_hex_dump);
}

unsigned int CapabilitySynchronizer::FindClosestMsaaLevel(unsigned int target_level, bool is_for_fullscreen) {
    auto& levels = GetMsaaLevels(is_for_fullscreen);

    optional<int> closest_difference;
    for (auto level : levels) {
        int difference = static_cast<int>(level) - static_cast<int>(target_level);
        if (!closest_difference.has_value() || abs(difference) < abs(closest_difference.value()))
            closest_difference.emplace(difference);
    }

    return closest_difference.has_value() ? (target_level + closest_difference.value()) : 0;
}

void CapabilitySynchronizer::ResolveConfigurationAutoValues(Configuration& configuration) {
    auto& settings = configuration.GetVideoSettings();

    ResolveConfigurationDisplayModeAutoValues(settings);
    ResolveConfigurationMsaaAutoValues(settings);
}

void CapabilitySynchronizer::LoadMsaaLevels(vector<unsigned int>& levels, bool is_for_fullscreen) {
    levels.clear();

    for (unsigned int current_level = D3DMULTISAMPLE_TYPE::D3DMULTISAMPLE_2_SAMPLES;
         current_level <= D3DMULTISAMPLE_TYPE::D3DMULTISAMPLE_16_SAMPLES;
         current_level++) {
        if (SUCCEEDED(direct3d_.CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE::D3DDEVTYPE_HAL,
                                                           GetDisplayBufferPixelFormat(), !is_for_fullscreen,
                                                           static_cast<D3DMULTISAMPLE_TYPE>(current_level), nullptr))) {
            levels.push_back(current_level);
        }
    }
}

vector<CapabilitySynchronizer::DisplayMode> CapabilitySynchronizer::GetAvailableDisplayModesForResolution(unsigned int width,
                                                                                                          unsigned int height) {
    vector<DisplayMode> suitable_display_modes;
    copy_if(available_display_modes_.begin(), available_display_modes_.end(), back_inserter(suitable_display_modes),
            [width, height](const DisplayMode& mode) { return mode.width == width && mode.height == height; });

    return suitable_display_modes;
}

optional<int> CapabilitySynchronizer::GetDifferenceToClosestRefreshRate(const vector<DisplayMode>& modes, unsigned int refresh_rate) {
    optional<int> difference;
    for (const auto& mode : modes) {
        if (mode.refresh_rate == 0)
            continue;

        int current_difference = static_cast<int>(mode.refresh_rate) - static_cast<int>(refresh_rate);
        if (!difference.has_value() || abs(current_difference) < abs(difference.value()))
            difference.emplace(current_difference);
    }

    return difference;
}

void CapabilitySynchronizer::SetDeviceCapabilities(const D3DCAPS9* capabilities) {
    if (capabilities != nullptr) {
        device_capabilities_ = *capabilities;
    } else {
        Logger::Warning(TEXT("Failed to get device capabilities, some features won't work."));
        ZeroMemory(&device_capabilities_, sizeof(device_capabilities_));
    }

    is_minifying_anisotropy_supported_ = !!(device_capabilities_.TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC);
    is_magnifying_anisotropy_supported_ = !!(device_capabilities_.TextureFilterCaps & D3DPTFILTERCAPS_MAGFANISOTROPIC);
    if ((device_capabilities_.RasterCaps & D3DPRASTERCAPS_ANISOTROPY)
        && (is_minifying_anisotropy_supported_ || is_magnifying_anisotropy_supported_)
        && device_capabilities_.MaxAnisotropy > 1) {
        max_anisotropy_level_ = device_capabilities_.MaxAnisotropy;
    } else {
        max_anisotropy_level_ = 0;
    }
}

void CapabilitySynchronizer::SynchronizeConfigurationWithDisplayModeCapabilities(Configuration::VideoSettings& settings) {
    auto width = settings.IsWidthAuto() ? system_display_width_ : settings.width;
    auto height = settings.IsHeightAuto() ? system_display_height_ : settings.height;

    auto suitable_display_modes = GetAvailableDisplayModesForResolution(width, height);
    if (settings.IsFullscreenEnabled() && suitable_display_modes.empty()) {
        Logger::Warning(TEXT("Requested fullscreen mode %ux%u is not supported by system, switching to borderless window mode"),
                        width, height);
        settings.window_mode = WindowMode::Borderless;
    }

    if (!settings.IsFullscreenEnabled()) {
        if (settings.width > system_display_width_) {
            Logger::Warning(TEXT("Requested width %u is too big, setting it to system display max (%u)"), settings.width, system_display_width_);
            settings.width = system_display_width_;
        }

        if (settings.height > system_display_height_) {
            Logger::Warning(TEXT("Requested height %u is too big, setting it to system display max (%u)"), settings.height, system_display_height_);
            settings.height = system_display_height_;
        }
    } else if (!settings.IsRefreshRateAuto()) {
        auto refresh_rate_difference = GetDifferenceToClosestRefreshRate(suitable_display_modes, settings.refresh_rate);
        if (!refresh_rate_difference.has_value()) {
            Logger::Warning(TEXT("Requested refresh rate for %ux%u can be only default, switching to auto mode"), width, height);
            settings.SetAutoRefreshRate();
        } if (refresh_rate_difference.value() != 0) {
            settings.refresh_rate += refresh_rate_difference.value();
            Logger::Warning(TEXT("Requested refresh rate for %ux%u is not supported by system, setting it to closest (%u Hz)"),
                            width, height, settings.refresh_rate);
        }
    }
}

void CapabilitySynchronizer::SynchronizeConfigurationWithAnisotropyCapabilities(Configuration::VideoSettings& settings) {
    if (settings.anisotropy_level == 1) {
        Logger::Warning(TEXT("Anisotropy level of 1 is meaningless, disabling anisotropy"));
        settings.DisableAnisotropy();
    }

    if (!settings.IsAnisotropyEnabled())
        return;

    if (settings.anisotropy_level > max_anisotropy_level_) {
        Logger::Warning(TEXT("Anisotropy %ux is not supported by device, setting it to max (%ux)"),
                        settings.anisotropy_level, max_anisotropy_level_);
        settings.anisotropy_level = max_anisotropy_level_;
    }
}

void CapabilitySynchronizer::SynchronizeConfigurationWithMsaaCapabilities(Configuration::VideoSettings& settings) {
    if (settings.msaa_level == 1) {
        Logger::Warning(TEXT("MSAA level of 1 is meaningless, disabling MSAA"));
        settings.DisableMsaa();
    }

    if (!settings.IsMsaaEnabled() || settings.IsMsaaLevelMax())
        return;

    auto closest_level = FindClosestMsaaLevel(settings.msaa_level, settings.IsFullscreenEnabled());
    if (closest_level == 0) {
        Logger::Warning(TEXT("MSAA is not supported in %s mode, disabling it"),
                        settings.IsFullscreenEnabled() ? TEXT("fullscreen") : TEXT("windowed"));
        settings.DisableMsaa();
        return;
    }

    if (static_cast<unsigned int>(settings.msaa_level) != closest_level) {
        Logger::Warning(TEXT("MSAA %ix is not supported in %s mode, setting it to closest (%ux)"), settings.msaa_level,
                        (settings.IsFullscreenEnabled() ? TEXT("fullscreen") : TEXT("windowed")), closest_level);
        settings.msaa_level = closest_level;
    }
}

void CapabilitySynchronizer::ResolveConfigurationDisplayModeAutoValues(Configuration::VideoSettings& settings) {
    if (settings.IsWidthAuto())
        settings.width = system_display_width_;

    if (settings.IsHeightAuto())
        settings.height = system_display_height_;

    if (settings.IsFullscreenEnabled() && settings.IsRefreshRateAuto()) {
        auto suitable_display_modes = GetAvailableDisplayModesForResolution(settings.width, settings.height);
        auto refresh_rate_difference = GetDifferenceToClosestRefreshRate(suitable_display_modes, OptimalRefreshRate);

        if (refresh_rate_difference.has_value())
            settings.refresh_rate = OptimalRefreshRate + refresh_rate_difference.value();
    }
}

void CapabilitySynchronizer::ResolveConfigurationMsaaAutoValues(Configuration::VideoSettings& settings) {
    if (settings.IsMsaaLevelMax()) {
        auto& levels = GetMsaaLevels(settings.IsFullscreenEnabled());

        settings.msaa_level = levels.empty() ? 0 : levels.back();
    }
}

}
