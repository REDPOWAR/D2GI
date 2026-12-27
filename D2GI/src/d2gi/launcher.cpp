
#include "common/d3d9.h"
#include "common/logger.h"
#include "d2gi/launcher.h"

namespace d2gi {

using D3D9::IDirect3D9;
using D3D9::Direct3DCreate9;

IDirect3D9* Launcher::CreateDirect3d() {
    auto direct3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (direct3d == nullptr)
        Logger::Error(TEXT("Failed to obtain IDirect3D9 interface"));

    return direct3d;
}

#ifdef D2GI_LOADER_CODE

D2GI* Launcher::CreateD2gi() {
    static int instance_count = 0;

    auto d2gi = new D2GI(CreateDirect3d());
    d2gi->Initialize(instance_count++ == 0);

    return d2gi;
}

#endif

}
