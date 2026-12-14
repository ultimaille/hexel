#include "core.h"

#define _USE_MATH_DEFINES
#include <cmath>
#include <core/all.h>

namespace God {
    UM::XCF xcf;
    LayerManager layers;
    GroupManager groups;
    ShaderManager shaders;
    ModeManager modes;
    MouseState mouse;
    KeyboardState keys;
    WindowContext context;
    TrackBallCamera camera;
    EventManager events;
    PanelManager panels;
}

RootPath root;

