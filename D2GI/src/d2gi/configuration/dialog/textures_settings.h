#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_TEXTURES_SETTINGS_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_TEXTURES_SETTINGS_H_

#include <windows.h>

#include "d2gi/configuration/dialog/dialog.h"
#include "d2gi/configuration/dialog/tab.h"

namespace d2gi::configuration::dialog {

class TexturesSettings : public Tab {
  public:
    TexturesSettings(Dialog& dialog, HWND tab_group);

    virtual void LoadValuesFromConfiguration();
    virtual void SaveValuesToConfiguration();
    virtual void ApplyLocale();

  protected:
    virtual const TCHAR* GetTitle(const StringSet& string_set) { return string_set.textures_settings_tab_title; }

  private:
    HWND texture_overrides_group_;
    HWND texture_overrides_editor_;
};

}

#endif
