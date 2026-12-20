#ifndef D2GI_D2GI_LAUNCHER_H_
#define D2GI_D2GI_LAUNCHER_H_

#include "common/d3d9.h"
#include "d2gi/d2gi.h"

namespace d2gi {

class Launcher {
  public:
    using IDirect3D9 = D3D9::IDirect3D9;

    static IDirect3D9* CreateDirect3d();
    static D2GI* CreateD2gi();
};

}

#endif