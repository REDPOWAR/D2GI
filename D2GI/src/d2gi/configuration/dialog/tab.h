#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_TAB_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_TAB_H_

#include <windows.h>
#include <commctrl.h>

#include <string>

#include "d2gi/configuration/dialog/string_registry.h"

namespace d2gi::configuration::dialog {

class Dialog;

class Tab {
  public:
    using StringSet = StringRegistry::StringSet;

    Tab(Dialog& dialog, HWND tab_group, int tab_dialog_id);
    virtual ~Tab();

    virtual void SetVisibility(bool is_visible);
    virtual void LoadValuesFromConfiguration() = 0;
    virtual void SaveValuesToConfiguration() = 0;
    virtual void ApplyLocale();

  protected:
    const StringSet& GetCurrentLocaleStringSet();
    virtual const TCHAR* GetTitle(const StringSet& string_set) = 0;
    virtual bool HandleMessage(UINT message, WPARAM wparam, LPARAM lparam) { return false; };

    Dialog& dialog_;
    HWND tab_dialog_;

  private:
    TCITEM CreateTabItem(const TCHAR* title);
    static INT_PTR CALLBACK HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    HWND tab_group_;
    unsigned int tab_index_;
};

}

#endif