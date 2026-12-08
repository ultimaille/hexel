#include "layers.h"

#include "camera.h"
#include "xcf.h"
#include "window.h"
#include "panels.h"
#include "shaders.h"
#include "mode.h"

Layer::Layer() : id(max_id) { ++max_id; }
void Layer::reset() { Log::error("reset called for a layer that does not implement it"); };

void Layer::destroy() {}

void LayerManager::render(int group_id) {
    for (int l = 0; l < God::layers.size(); ++l) {
            auto group_opt = groups.find_by_id(group_id);
            if (!group_opt.has_value()) return;

        Layer &layer = God::layers[l];

        if (layer.group == group_id && group_opt.value().get().visible && layer.visible)
            layer.render();
    }
}

void LayerManager::handle(Event event) {
    // Manage lifecycle events (KILLED MESH)
    if (event.what_happened == Event::KILLED) {
        for (int i = 0; i < this->size(); i) {
            auto mesh_layer_opt = (*this)[i].as_opt<MeshLayer>();
            if (mesh_layer_opt.has_value() && mesh_layer_opt.value().get().mesh_path == event.who)
                kill(i);
            else 
                i++;
        }
    }
    // TODO here triggered each time mouse update !
    if (event.what_happened == Event::UPDATED) {
        auto mesh_layers = find_all<MeshLayer>([event](auto &l) { return l.mesh_path == event.who; });
        for (auto &mesh_layer : mesh_layers)
            mesh_layer.get().reset();
    }
}

void LayerManager::kill(int idx){
    std::string layer_name = ith_name(idx);

    // Clean GPU memory
    (*this)[idx].destroy();

    // Erase element
    int group_id = items[idx].object->group;
    items.erase(items.begin() + idx);

    // Eventually remove group
    if (God::layers.is_group_empty(group_id))
        God::layers.groups.remove_group(group_id);

    // Broadcast event
    root.layers[layer_name].broadcast(Event::KILLED);
}

void LayerManager::kill(std::string layer_name){
    int idx = find(layer_name);        
    kill(idx);
}

template <typename Pred>
std::optional<std::reference_wrapper<Group>> GroupManager::find_first_opt(Pred &&pred) {
    for (auto &group : groups) {
        if (pred(group))
            return std::ref(group);
    }
    return std::nullopt;
}

template <typename Pred>
std::vector<std::reference_wrapper<Group>> GroupManager::find_all(Pred &&pred) {
    std::vector<std::reference_wrapper<Group>> result;
    for (auto &group : groups) {        
        if (pred(group))
            result.push_back(std::ref(group));
    }

    return result;
}

std::optional<std::reference_wrapper<Group>> GroupManager::find_by_name(const std::string &name) {
    return find_first_opt([&name](const Group &g) { return g.name == name; });
}

std::optional<std::reference_wrapper<Group>> GroupManager::find_by_id(int id) {
    return find_first_opt([&id](const Group &g) { return g.id == id; });
}

int GroupManager::add_group(const std::string& name) {
    groups.emplace_back(max_group++, Group::BlendOp::NONE, name);
    return max_group - 1;
}

void GroupManager::remove_group(int group_id) {
    auto it = std::find_if(groups.begin(), groups.end(), [&group_id](const auto &g) { return g.id == group_id; });
    if (it != groups.end())
        groups.erase(it);
}

bool LayerManager::is_group_empty(int group_id) {
    for (int l = 0; l < size(); ++l) {
        auto &layer = Registry<Layer>::operator[](l);
        if (layer.group == group_id)
            return false;
    }

    return true;
}

std::vector<std::reference_wrapper<Layer>> LayerManager::from_group(int group_id) {
    std::vector<std::reference_wrapper<Layer>> result;
    for (auto& e : items) {
        if (e.object->group == group_id) {
            result.push_back(*e.object);
        }
    }
    return result;
}



void LayerManager::destroy() {
    for (auto& [name, obj] : items)
        obj->destroy();
}
