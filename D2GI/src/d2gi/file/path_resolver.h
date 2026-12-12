#ifndef D2GI_D2GI_FILE_PATH_RESOLVER_H_
#define D2GI_D2GI_FILE_PATH_RESOLVER_H_

#include <string>

namespace d2gi::file {

class PathResolver {
  public:
    using string = std::string;

    static string GetWorkingDirectoryPath();
    static string GetWorkingDirectoryFilePath(const string& subpath);
};

}

#endif