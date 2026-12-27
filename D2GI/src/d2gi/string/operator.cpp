
#include "d2gi/string/operator.h"

#include <windows.h>
#include <tchar.h>

#include <string>
#include <vector>

#include "common/logger.h"

namespace d2gi::string {

using std::vector;
using std::string;
using std::wstring;
using std::char_traits;

bool Operator::AreStringsEqualIgnoringCase(const string& string_a, const string& string_b) {
    auto wide_string_a = ConvertMultiByteStringToWideString(string_a.c_str(), CP_UTF8);
    auto wide_string_b = ConvertMultiByteStringToWideString(string_b.c_str(), CP_UTF8);

    return CompareStringW(LOCALE_INVARIANT, NORM_IGNORECASE, wide_string_a.data(), -1, wide_string_b.data(), -1) == CSTR_EQUAL;
}

bool Operator::AreStringsEqualIgnoringCase(const TCHAR* string_a, const TCHAR* string_b) {
    return CompareString(LOCALE_INVARIANT, NORM_IGNORECASE, string_a, -1, string_b, -1) == CSTR_EQUAL;
}

Tstring Operator::ConvertToTstring(const string& string) {
    if (string.empty())
        return Tstring(1, 0);

#ifdef _UNICODE
    auto required_buffer_length = MultiByteToWideChar(CP_UTF8, 0, string.c_str(), string.size(), nullptr, 0);
    if (required_buffer_length == 0)
        Logger::Error(T("Failed to get buffer size of string conversion to Tstring (%u)"), GetLastError());

    Tstring result(required_buffer_length + 1, 0);
    if (MultiByteToWideChar(CP_UTF8, 0, string.c_str(), string.size(), result.data(), required_buffer_length) == 0)
        Logger::Error(T("Failed convert string to Tstring (%u)"), GetLastError());

    return result;
#else
    return SwitchCodePage(string.c_str(), CP_UTF8, CP_ACP);
#endif
}

Tstring Operator::ConvertToTstring(const TCHAR* string) {
    return Tstring(string, string + char_traits<TCHAR>::length(string) + 1);
}

string Operator::ConvertToString(const Tstring& string) {
    return ConvertToString(string.data());
}

string Operator::ConvertToString(const TCHAR* string) {
    if (*string == 0)
        return std::string();

#ifdef _UNICODE
    auto required_buffer_length = WideCharToMultiByte(CP_UTF8, 0, string, -1, nullptr, 0, nullptr, nullptr);
    if (required_buffer_length == 0)
        Logger::Error(T("Failed to get buffer size for TCHAR* conversion to string (%u)"), GetLastError());

    vector<char> buffer(required_buffer_length);
    if (WideCharToMultiByte(CP_UTF8, 0, string, -1, buffer.data(), required_buffer_length, nullptr, nullptr) == 0)
        Logger::Error(T("Failed convert TCHAR* to string (%u)"), GetLastError());

    return std::string(buffer.data());
#else
    auto result = SwitchCodePage(string, CP_ACP, CP_UTF8);

    return std::string(result.data());
#endif
}

wstring Operator::ConvertToWstring(const string& string) {
    return wstring(ConvertMultiByteStringToWideString(string.c_str(), CP_UTF8).data());
}

vector<wchar_t> Operator::ConvertMultiByteStringToWideString(const char* string, UINT code_page) {
    auto required_wide_buffer_length = MultiByteToWideChar(code_page, 0, string, -1, nullptr, 0);
    if (required_wide_buffer_length == 0)
        Logger::Error(T("Failed to get buffer size of string conversion to wide string (%u)"), GetLastError());

    vector<wchar_t> wide_buffer(required_wide_buffer_length);
    if (MultiByteToWideChar(code_page, 0, string, -1, wide_buffer.data(), required_wide_buffer_length) == 0)
        Logger::Error(T("Failed to convert string to wide string (%u)"), GetLastError());
    
    return wide_buffer;
}

#ifndef _UNICODE
Tstring Operator::SwitchCodePage(const TCHAR* string, UINT source_code_page, UINT destination_code_page) {
    auto wide_buffer = ConvertMultiByteStringToWideString(string, source_code_page);

    auto required_buffer_length = WideCharToMultiByte(destination_code_page, 0, wide_buffer.data(), wide_buffer.size(),
                                                      nullptr, 0, nullptr, nullptr);
    if (required_buffer_length == 0)
        Logger::Error(T("Failed to get buffer size of wide string conversion to string (%u)"), GetLastError());

    Tstring result(required_buffer_length);
    if (WideCharToMultiByte(destination_code_page, 0, wide_buffer.data(), wide_buffer.size(),
                            result.data(), required_buffer_length, nullptr, nullptr) == 0) {
        Logger::Error(T("Failed to convert wide string to string (%u)"), GetLastError());
    }

    return result;
}
#endif

}

