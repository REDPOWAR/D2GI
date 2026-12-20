
#include "d2gi/configuration/dialog/about_info.h"

#include <windows.h>

#include <string>

#include "resource.h"

#include "d2gi/string/operator.h"
#include "d2gi/configuration/dialog/string_registry.h"

namespace d2gi::configuration::dialog {

using std::string;
using StringOperator = d2gi::string::Operator;

static constexpr TCHAR* OpenOperation = TEXT("open");

void AboutInfo::Show() {
    DialogBoxParam(dialog_.GetApplicationModuleInstance(), MAKEINTRESOURCE(IDD_ABOUT), dialog_.GetWindow(),
                   HandleMessage, reinterpret_cast<LPARAM>(this));
}

void AboutInfo::InitializeWindow(HWND window) {
    auto& string_set = StringRegistry::GetLocalizedStringSet(dialog_.GetConfiguration().GetConfiguratorSettings().language);

    SetWindowText(window, string_set.about);

    string about_info = "D2GI v" D2GI_VERSION_STRING "\n\n"
        + StringOperator::ConvertToString(string_set.authors) + ": " D2GI_AUTHORS "\n\n"
        + "<a href=\"" D2GI_REPOSITORY_URL "\">" D2GI_REPOSITORY_URL "</a>";

    SetDlgItemText(window, IDC_ABOUT_INFO, StringOperator::ConvertToTstring(about_info).data());

    SetDlgItemText(window, IDOK, string_set.ok);
}

INT_PTR CALLBACK AboutInfo::HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_INITDIALOG) {
        reinterpret_cast<AboutInfo*>(lparam)->InitializeWindow(window);
        return true;
    } else if (message == WM_NOTIFY && reinterpret_cast<LPNMHDR>(lparam)->idFrom == IDC_ABOUT_INFO
               && reinterpret_cast<LPNMHDR>(lparam)->code == NM_CLICK) {
        auto link = reinterpret_cast<PNMLINK>(lparam);
        if (link->item.szUrl[0] != 0) {
            ShellExecute(nullptr, OpenOperation, link->item.szUrl, nullptr, nullptr, 0);
            return true;
        }
    } else if (message == WM_COMMAND && (LOWORD(wparam) == IDOK || LOWORD(wparam) == IDCANCEL) && HIWORD(wparam) == BN_CLICKED) {
        EndDialog(window, LOWORD(wparam));
        return true;
    }

    return false;
}

}

