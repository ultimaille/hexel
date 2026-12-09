#pragma once
#include <string>
#include <vector>
#include <ultimaille/all.h>
#include "core/path.h"

// Horrible global variables
extern Path grad_and_drop_objectid;


inline std::string to_string(Path obj) {
    std::string res;
    for (int i = 0; i < obj.path.size(); i++)
        if (!obj.path[i].empty())
            res += (i == 0 ? ": " : "->") + obj.path[i];
    return  res;
}

bool FilePopup(const char* id, std::string in, std::string& out, std::vector<const char*> extensions);
bool SaveFilePopup(const char* id, std::string in, std::string& out, const std::vector<const char*>& extensions);
void ImGui_help(const char* desc);
void look_at_pointset(PointSet& ps);
void load_mm_with_default_layers(std::string path);

