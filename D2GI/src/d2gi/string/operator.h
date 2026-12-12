#ifndef D2GI_D2GI_STRING_OPERATOR_H_
#define D2GI_D2GI_STRING_OPERATOR_H_

#include <windows.h>
#include <tchar.h>

#include <string>
#include <vector>

#include "d2gi/string/tstring.h"

namespace d2gi::string {

class Operator {
  public:
    using string = std::string;
    using wstring = std::wstring;
    template <typename T>
    using vector = std::vector<T>;

    static bool AreStringsEqualIgnoringCase(const string& string_a, const string& string_b);
    static bool AreStringsEqualIgnoringCase(const TCHAR* string_a, const TCHAR* string_b);

    static Tstring ConvertToTstring(const string& string);
    static Tstring ConvertToTstring(const TCHAR* string);
    static string ConvertToString(const Tstring& string);
    static string ConvertToString(const TCHAR* string);
    static wstring ConvertToWstring(const string& string);
  private:
    static vector<wchar_t> ConvertMultiByteStringToWideString(const char* string, UINT code_page);

#ifndef _UNICODE
    static Tstring SwitchCodePage(const TCHAR* string, UINT source_code_page, UINT destination_code_page);
#endif
};

}

#endif