
#include "d2gi/configuration/dialog/hooks_settings.h"

#include <windows.h>
#include <windowsx.h>

#include "resource.h"

namespace d2gi::configuration::dialog {

HooksSettings::HooksSettings(Dialog& dialog, HWND tab_group) : Tab(dialog, tab_group, IDD_HOOKS_SETTINGS_TAB) {
    are_hooks_enabled_checkbox_ = GetDlgItem(tab_dialog_, IDC_ARE_HOOKS_ENABLED);
    are_ui_fixes_enabled_checkbox_ = GetDlgItem(tab_dialog_, IDC_ARE_UI_FIXES_ENABLED);
    are_mirror_fixes_enabled_checkbox_ = GetDlgItem(tab_dialog_, IDC_ARE_MIRROR_FIXES_ENABLED);
    is_core_affinity_hook_enabled_ = GetDlgItem(tab_dialog_, IDC_IS_CORE_AFFINITY_HOOK_ENABLED);
}

void HooksSettings::LoadValuesFromConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetHooksSettings();

    Button_SetCheck(are_hooks_enabled_checkbox_, settings.are_hooks_enabled ? BST_CHECKED : BST_UNCHECKED);
    Button_SetCheck(are_ui_fixes_enabled_checkbox_, settings.are_ui_hooks_enabled ? BST_CHECKED : BST_UNCHECKED);
    Button_SetCheck(are_mirror_fixes_enabled_checkbox_, settings.are_mirrors_hooks_enabled ? BST_CHECKED : BST_UNCHECKED);
    Button_SetCheck(is_core_affinity_hook_enabled_, settings.is_affinity_hook_enabled ? BST_CHECKED : BST_UNCHECKED);
}

void HooksSettings::SaveValuesToConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetHooksSettings();

    settings.are_hooks_enabled = static_cast<bool>(Button_GetCheck(are_hooks_enabled_checkbox_));
    settings.are_ui_hooks_enabled = static_cast<bool>(Button_GetCheck(are_ui_fixes_enabled_checkbox_));
    settings.are_mirrors_hooks_enabled = static_cast<bool>(Button_GetCheck(are_mirror_fixes_enabled_checkbox_));
    settings.is_affinity_hook_enabled = static_cast<bool>(Button_GetCheck(is_core_affinity_hook_enabled_));
}

void HooksSettings::ApplyLocale() {
    Tab::ApplyLocale();

    auto& string_set = GetCurrentLocaleStringSet();

    SetWindowText(are_hooks_enabled_checkbox_, string_set.hooks_enabled);
    SetWindowText(are_ui_fixes_enabled_checkbox_, string_set.ui_fixes);
    SetWindowText(are_mirror_fixes_enabled_checkbox_, string_set.mirrors_fix);
    SetWindowText(is_core_affinity_hook_enabled_, string_set.core_affinity_hook);
}

}
