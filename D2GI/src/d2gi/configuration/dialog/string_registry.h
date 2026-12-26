#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_STRING_REGISTRY_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_STRING_REGISTRY_H_

#include <tchar.h>

#include <cstddef>

#include "d2gi/window_mode.h"
#include "d2gi/localization/language.h"

namespace d2gi::configuration::dialog {

class StringRegistry {
  public:
    using size_t = std::size_t;
    using Language = localization::Language;

    struct StringSet {
        const TCHAR* d2gi_settings;
        const TCHAR* is_enabled_on_game_startup;
        const TCHAR* ok;
        const TCHAR* set_defaults;

        const TCHAR* video_settings_tab_title;
        const TCHAR* hooks_settings_tab_title;
        const TCHAR* screenshots_settings_tab_title;
        const TCHAR* textures_settings_tab_title;

        const TCHAR* window_mode_names[static_cast<size_t>(WindowMode::Count)];

        const TCHAR* automatically;
        const TCHAR* manually;
        const TCHAR* disabled;
        const TCHAR* maximum;
        const TCHAR* unlimited;

        const TCHAR* window_mode;
        const TCHAR* vsync;
        const TCHAR* resolution;
        const TCHAR* frame_rate;
        const TCHAR* anisotropy;
        const TCHAR* antialiasing;
        const TCHAR* alpha_fix;

        const TCHAR* hooks_enabled;
        const TCHAR* ui_fixes;
        const TCHAR* mirrors_fix;
        const TCHAR* core_affinity_hook;

        const TCHAR* save_path;
        const TCHAR* format;

        const TCHAR* texture_overrides;

        const TCHAR* about;
        const TCHAR* authors;
    };

    static const StringSet& GetLocalizedStringSet(Language language);
};

}

#endif
