#ifndef D2GI_D2GI_CONFIGURATION_DIALOG_ABOUT_INFO_H_
#define D2GI_D2GI_CONFIGURATION_DIALOG_ABOUT_INFO_H_

#include <windows.h>

#include "d2gi/configuration/dialog/dialog.h"

namespace d2gi::configuration::dialog {

class AboutInfo {
  public:
    using Language = localization::Language;

    AboutInfo(Dialog& dialog) : dialog_(dialog) {};

    void Show();

  private:
    void InitializeWindow(HWND window);
    static INT_PTR CALLBACK HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    Dialog& dialog_;
};

}

#endif