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

void LayerManager::render(const std::string &group_name) {
    for (int l = 0; l < God::layers.size(); ++l) {
            auto group_opt = groups.find_by_name(group_name);
            if (!group_opt.has_value()) return;

        Layer &layer = God::layers[l];

        if (layer.group_name == group_name && group_opt.value().get().visible && layer.visible)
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
    auto group_name = items[idx].object->group_name;
    items.erase(items.begin() + idx);

    // Eventually remove group
    if (God::layers.is_group_empty(group_name))
        God::layers.groups.remove_group(group_name);

    // Broadcast event
    root.layers[layer_name].broadcast(Event::KILLED);
}

void LayerManager::kill(std::string layer_name){
    int idx = find(layer_name);        
    kill(idx);
}

Group& GroupManager::add_group(const std::string& name) {
    return emplace_back<Group>(name);
}

void GroupManager::remove_group(const std::string &name) {
    erase(name);
}

bool LayerManager::is_group_empty(std::string name) {
    for (int l = 0; l < size(); ++l) {
        auto &layer = Registry<Layer>::operator[](l);
        if (layer.group_name == name)
            return false;
    }

    return true;
}

std::vector<std::reference_wrapper<Layer>> LayerManager::from_group(const std::string &group_name) {
    std::vector<std::reference_wrapper<Layer>> result;
    for (auto& e : items) {
        if (e.object->group_name == group_name) {
            result.push_back(*e.object);
        }
    }
    return result;
}



void LayerManager::destroy() {
    for (auto& [name, obj] : items)
        obj->destroy();
}
