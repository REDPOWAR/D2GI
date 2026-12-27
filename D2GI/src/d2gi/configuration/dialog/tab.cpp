
#include "d2gi/configuration/dialog/tab.h"

#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>

#include "d2gi/configuration/dialog/dialog.h"
#include "d2gi/configuration/dialog/string_registry.h"

namespace d2gi::configuration::dialog {

Tab::Tab(Dialog& dialog, HWND tab_group, int tab_dialog_id) : dialog_(dialog), tab_group_(tab_group) {
    tab_index_ = TabCtrl_GetItemCount(tab_group);

    auto tab_item = CreateTabItem(TEXT(""));
    TabCtrl_InsertItem(tab_group_, tab_index_, &tab_item);

    auto main_window = dialog_.GetWindow();

    tab_dialog_ = CreateDialogParam(dialog_.GetApplicationModuleInstance(), MAKEINTRESOURCE(tab_dialog_id), main_window,
                                    HandleMessage, reinterpret_cast<LPARAM>(this));
    SetWindowLongPtr(tab_dialog_, DWLP_USER, reinterpret_cast<LONG>(this));

    RECT tab_dialog_rectangle;
    GetClientRect(tab_group_, &tab_dialog_rectangle);
    TabCtrl_AdjustRect(tab_group_, false, &tab_dialog_rectangle);
    MapWindowPoints(tab_group_, main_window, reinterpret_cast<LPPOINT>(&tab_dialog_rectangle), 2);

    SetWindowPos(tab_dialog_, HWND_TOP, tab_dialog_rectangle.left, tab_dialog_rectangle.top,
                 tab_dialog_rectangle.right - tab_dialog_rectangle.left, tab_dialog_rectangle.bottom - tab_dialog_rectangle.top, 0);
}

Tab::~Tab() {
    SetWindowLongPtr(tab_dialog_, DWLP_USER, 0);
}

void Tab::SetVisibility(bool is_visible) {
    ShowWindow(tab_dialog_, is_visible ? SW_SHOW : SW_HIDE);
}

void Tab::ApplyLocale() {
    auto& string_set = GetCurrentLocaleStringSet();
    auto tab_item = CreateTabItem(GetTitle(string_set));

    TabCtrl_SetItem(tab_group_, tab_index_, &tab_item);
}

const StringRegistry::StringSet& Tab::GetCurrentLocaleStringSet() {
    return StringRegistry::GetLocalizedStringSet(dialog_.GetConfiguration().GetConfiguratorSettings().language);
}

INT_PTR CALLBACK Tab::HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    bool is_message_handled = false;
    if (message == WM_INITDIALOG) {
        EnableThemeDialogTexture(window, ETDT_ENABLETAB);
        is_message_handled = true;
    }

    auto tab = reinterpret_cast<Tab*>(GetWindowLongPtr(window, DWLP_USER));
    if (tab == nullptr)
        return is_message_handled;

    return tab->HandleMessage(message, wparam, lparam) || is_message_handled;
}

TCITEM Tab::CreateTabItem(const TCHAR* title) {
    TCITEM item;

    ZeroMemory(&item, sizeof(item));
    item.pszText = const_cast<TCHAR*>(title);
    item.mask = TCIF_TEXT;

    return item;
}

}
