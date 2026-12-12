
#include "d2gi/configuration/dialog/textures_settings.h"

#include <windows.h>

#include <string>
#include <cstddef>

#include "resource.h"
#include "d2gi/string/tstring.h"
#include "d2gi/string/operator.h"

namespace d2gi::configuration::dialog {

using std::string;
using std::string_view;
using std::size_t;
using StringOperator = d2gi::string::Operator;
using d2gi::string::Tstring;

static constexpr const char* TextRowDelimiter = "\r\n";

TexturesSettings::TexturesSettings(Dialog& dialog, HWND tab_group) : Tab(dialog, tab_group, IDD_TEXTURES_SETTINGS_TAB) {
    texture_overrides_group_ = GetDlgItem(tab_dialog_, IDC_TEXTURE_OVERRIDES_GROUP);
    texture_overrides_editor_ = GetDlgItem(tab_dialog_, IDC_TEXTURE_OVERRIDES);
};

void TexturesSettings::LoadValuesFromConfiguration() {
    auto& settings = dialog_.GetConfiguration().GetTextureSettings();

    string overrides_text;
    for (auto& row : settings.texture_addressing_overrides)
        overrides_text += row + TextRowDelimiter;

    SetWindowText(texture_overrides_editor_, StringOperator::ConvertToTstring(overrides_text).data());
}

void TexturesSettings::SaveValuesToConfiguration() {
    Tstring buffer(GetWindowTextLength(texture_overrides_editor_) + 1);

    GetWindowText(texture_overrides_editor_, buffer.data(), buffer.size());

    auto overrides_text = StringOperator::ConvertToString(buffer);

    auto& settings = dialog_.GetConfiguration().GetTextureSettings();
    settings.texture_addressing_overrides.clear();

    string_view delimiter(TextRowDelimiter);
    size_t current_row_position = 0;
    size_t current_delimiter_position;
    do {
        current_delimiter_position = overrides_text.find(delimiter, current_row_position);
        auto current_row_end = current_delimiter_position == string::npos ? overrides_text.size() : current_delimiter_position;
        
        settings.texture_addressing_overrides.push_back(overrides_text.substr(current_row_position, current_row_end - current_row_position));

        current_row_position = current_row_end + delimiter.size();
    } while (current_delimiter_position != string::npos);
}

void TexturesSettings::ApplyLocale() {
    Tab::ApplyLocale();

    SetWindowText(texture_overrides_group_, GetCurrentLocaleStringSet().texture_overrides);
}

}
