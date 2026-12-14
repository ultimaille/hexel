#include "groups.h"

Group& GroupManager::add(const std::string& name) {
    return emplace_back<Group>(name);
}

void GroupManager::remove(const std::string &name) {
    erase(name);
}