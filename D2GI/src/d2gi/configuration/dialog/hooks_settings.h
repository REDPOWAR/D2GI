#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_HOOKS_SETTINGS_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_HOOKS_SETTINGS_H_

#include <windows.h>

#include "d2gi/configuration/dialog/dialog.h"
#include "d2gi/configuration/dialog/tab.h"

namespace d2gi::configuration::dialog {

class HooksSettings : public Tab {
  public:
    HooksSettings(Dialog& dialog, HWND tab_group);

    virtual void LoadValuesFromConfiguration();
    virtual void SaveValuesToConfiguration();
    virtual void ApplyLocale();

  protected:
    virtual const TCHAR* GetTitle(const StringSet& string_set) { return string_set.hooks_settings_tab_title; }

  private:
    HWND are_hooks_enabled_checkbox_;
    HWND are_ui_fixes_enabled_checkbox_;
    HWND are_mirror_fixes_enabled_checkbox_;
    HWND is_core_affinity_hook_enabled_;
};

}

#endif
