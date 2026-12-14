#pragma once
#include "layers.h"

struct Group : LayerManager {
    enum BlendOp {
        NONE,
        AVERAGE
    };

    BlendOp blend_op;
    bool visible = true;
};

struct GroupManager : Registry<Group> {

    // GroupManager() : layers(*this) {}

    // dsl pour le wrapper, mais j'ai besoin d'un truc qui fonctionne
    inline Group* find_group_ptr(const std::string name){
        auto bof = find_by_name(name);
        if (!bof.has_value()) return NULL;
        return &(bof.value().get());
    }

    Group& add(const std::string& name);
    void remove(const std::string &name);

    // // Access to all layers
    // struct LayerProxy {
    //     LayerProxy(GroupManager &groups) : groups(groups) {}

    //     int size() {
    //         int result = 0;
    //         for (auto &[_, g] : groups) {
    //             result += g->size();
    //         }
    //         return result;
    //     }

    //     Layer& operator[](int index) {
    //         um_assert(index >= 0 && index < size());
    //         int local_index = index;
    //         for (auto &[_, g] : groups) {
    //             if (index > ) {
    //                 local_index -= g->size();
    //                 continue;
    //             }
    //             return g[local_index];
    //         }
    //     }

    //     const T& operator[](int index) const {
    //         um_assert(index >= 0 && index < size());
    //         return *items[index].object;
    //     }

    //     GroupManager &groups
    // };

    // LayerProxy layers;
};