
#include "d2gi/file/path_resolver.h"

#include <windows.h>
#include <shlwapi.h>

#include <string>

#include "d2gi/string/tstring.h"
#include "d2gi/string/operator.h"

namespace d2gi::file {

using std::string;
using d2gi::string::Tstring;
using StringOperator = d2gi::string::Operator;

string PathResolver::GetWorkingDirectoryPath() {
    Tstring path(MAX_PATH);

    while (GetModuleFileName(nullptr, path.data(), path.size()) == path.size())
        path.resize(2 * path.size());

    PathRemoveFileSpec(path.data());

    return StringOperator::ConvertToString(path);
}

string PathResolver::GetWorkingDirectoryFilePath(const string& subpath) {
    return GetWorkingDirectoryPath() += subpath;
}

}
