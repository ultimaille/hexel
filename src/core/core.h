#pragma once
struct EventManager;
struct ModeManager;
namespace UM{
    struct XCF;
};
struct MouseState;
struct KeyboardState;
struct EventManager;
struct TrackBallCamera;
struct GroupManager;
struct LayerManager;
struct PanelManager;
struct WindowContext;
struct ShaderManager;
struct RootPath;

namespace God {
    extern ModeManager modes; 
    extern UM::XCF xcf;
    extern MouseState mouse;
    extern KeyboardState keys;
    extern EventManager events;
    extern TrackBallCamera camera;
    extern GroupManager groups;
    extern LayerManager layers;
    extern PanelManager panels;
    extern WindowContext context;
    extern ShaderManager shaders;
};

extern RootPath root;

