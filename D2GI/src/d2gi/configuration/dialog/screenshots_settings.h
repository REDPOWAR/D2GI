#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_SCREENSHOTS_SETTINGS_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_SCREENSHOTS_SETTINGS_H_

#include <windows.h>

#include <string>

#include "d2gi/configuration/dialog/dialog.h"
#include "d2gi/configuration/dialog/tab.h"

namespace d2gi::configuration::dialog {

class ScreenshotsSettings : public Tab {
  public:
    using string = std::string;

    ScreenshotsSettings(Dialog& dialog, HWND tab_group);

    virtual void LoadValuesFromConfiguration();
    virtual void SaveValuesToConfiguration();
    virtual void ApplyLocale();

  protected:
    virtual bool HandleMessage(UINT message, WPARAM wparam, LPARAM lparam);

    virtual const TCHAR* GetTitle(const StringSet& string_set) { return string_set.screenshots_settings_tab_title; }

  private:
    string GetSelectedSavePath();
    void ShowSavePathSelectDialog();

    HWND save_path_group_;
    HWND save_path_selector_button_;
    HWND save_path_editor_;

    HWND format_group_;
    HWND format_combobox_;
};

}

#endif
