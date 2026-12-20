#ifndef D2GI_D2GI_STRING_TSTRING_H_
#define D2GI_D2GI_STRING_TSTRING_H_

#include <tchar.h>

#include <string>
#include <vector>

namespace d2gi::string {

// just vector wrapper over default C string, always contains null-terminator
using Tstring = std::vector<TCHAR>;

}

#endif
