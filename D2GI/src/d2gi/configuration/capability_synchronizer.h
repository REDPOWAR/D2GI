#ifndef D2GI_D2GI_CONFIGURATION_CAPABILITY_SYNCHRONIZER_H_
#define D2GI_D2GI_CONFIGURATION_CAPABILITY_SYNCHRONIZER_H_

#include <vector>
#include <optional>

#include "common/d3d9.h"
#include "d2gi/configuration/configuration.h"

namespace d2gi::configuration {

class CapabilitySynchronizer {
  public:
    using IDirect3D9 = D3D9::IDirect3D9;
    using IDirect3DDevice9 = D3D9::IDirect3DDevice9;
    using D3DFORMAT = D3D9::D3DFORMAT;
    using D3DCAPS9 = D3D9::D3DCAPS9;
    template <typename T>
    using vector = std::vector<T>;
    template <typename T>
    using optional = std::optional<T>;

    struct DisplayMode {
        bool IsRefreshRateAuto() const { return refresh_rate == 0; }
        bool IsWidthAuto() const { return width == 0; }
        bool IsHeightAuto() const { return height == 0; }
        bool IsAuto() const { return IsWidthAuto() && IsHeightAuto() && IsRefreshRateAuto(); }
        void SetAutoRefreshRate() { refresh_rate = 0; }
        bool HasSameSizeWith(const DisplayMode& other_mode) const { return width == other_mode.width && height == other_mode.height; }

        unsigned int width;
        unsigned int height;
        unsigned int refresh_rate;
    };

    CapabilitySynchronizer(IDirect3D9& direct3d);

    void SynchronizeWithDevice(IDirect3DDevice9& device);
    void DumpCapabilities();
    void SynchronizeConfigurationWithCapabilities(Configuration& configuration);
    void ResolveConfigurationAutoValues(Configuration& configuration);
    unsigned int FindClosestMsaaLevel(unsigned int target_level, bool is_for_fullscreen);

    const vector<DisplayMode>& GetAvailableDisplayModes() { return available_display_modes_; };
    D3DFORMAT GetDisplayBufferPixelFormat() { return D3DFORMAT::D3DFMT_X8R8G8B8; }
    bool IsMinifyingAnisotropySupported() { return is_minifying_anisotropy_supported_; }
    bool IsMagnifyingAnisotropySupported() { return is_magnifying_anisotropy_supported_; }
    unsigned int GetMaxAnisotropyLevel() { return max_anisotropy_level_; }
    unsigned int GetSystemDisplayWidth() { return system_display_width_; }
    unsigned int GetSystemDisplayHeight() { return system_display_height_; }
    unsigned int GetMaxPrimitiveCount() { return device_capabilities_.MaxPrimitiveCount; }
    const vector<unsigned int>& GetMsaaLevels(bool is_for_fullscreen) { return is_for_fullscreen ? fullscreen_msaa_levels_ : windowed_msaa_levels_; }

  private:
    void LoadMsaaLevels(vector<unsigned int>& levels, bool is_for_fullscreen);
    vector<DisplayMode> GetAvailableDisplayModesForResolution(unsigned int width, unsigned int height);
    optional<int> GetDifferenceToClosestRefreshRate(const vector<DisplayMode>& modes, unsigned int refresh_rate);
    void SetDeviceCapabilities(const D3DCAPS9* capabilities);
    void SynchronizeConfigurationWithDisplayModeCapabilities(Configuration::VideoSettings& settings);
    void SynchronizeConfigurationWithAnisotropyCapabilities(Configuration::VideoSettings& settings);
    void SynchronizeConfigurationWithMsaaCapabilities(Configuration::VideoSettings& settings);
    void ResolveConfigurationDisplayModeAutoValues(Configuration::VideoSettings& settings);
    void ResolveConfigurationMsaaAutoValues(Configuration::VideoSettings& settings);

    IDirect3D9& direct3d_;

    vector<DisplayMode> available_display_modes_;
    unsigned int system_display_width_;
    unsigned int system_display_height_;

    vector<unsigned int> fullscreen_msaa_levels_;
    vector<unsigned int> windowed_msaa_levels_;

    D3DCAPS9 device_capabilities_;
    bool is_minifying_anisotropy_supported_;
    bool is_magnifying_anisotropy_supported_;
    unsigned int max_anisotropy_level_;
};

}

#endif
