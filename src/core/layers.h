#pragma once
#include <map>
#include <optional>
#include <string>
#include <typeindex>
#include <vector>

#include "events.h"
#include "log.h"
#include "path.h"
#include "registry.h"

struct Layer {
    
    Layer();
    virtual ~Layer() = default;
    virtual void init() = 0;
    virtual void reset();
    virtual void set_default_values() {}

    virtual void render() = 0;
    virtual void destroy();


    template <typename T>
    std::optional<std::reference_wrapper<T>> as_opt() {
        static_assert(std::is_base_of_v<Layer, T>);

        if (auto* ptr = dynamic_cast<T*>(this))
            return std::ref(*ptr);

        return std::nullopt;
    }

    template <typename T>
    T& as() {
        static_assert(std::is_base_of_v<Layer, T>);
        return static_cast<T&>(*this);
    }

    bool visible = true;

    static inline int max_id = 0;
    int id;
    std::string group_name;
};

struct MeshLayer : public Layer {

    MeshLayer(MeshPath path) : mesh_path(path) {}

    void init() final override {
        do_init();
        bind_attribute({});
    }


    virtual void bind_attribute(AttributePath attr_path) = 0;
    inline bool attr_active() const { return (ContainerBase *)attr_path != nullptr; } // deso pour le jeu de mot

    virtual AttributeBase::TYPE primitive_type() = 0;
    
    virtual int convert_primitive_id(int raw_primitive_id, AttributeBase::TYPE requested_primitive_type) { 
        Log::error("Cannot convert into this primitive"); return -1; 
    }


    MeshPath mesh_path;
    AttributePath attr_path;

    protected:
    virtual void do_init() = 0;

};




using LayerFactory = std::function<std::unique_ptr<MeshLayer>(MeshPath&)>;

inline auto& default_layers_factory() {
    static std::map<std::type_index, LayerFactory> factories;
    return factories;
}

inline void register_default_layer(std::type_index type, LayerFactory factory) {
    default_layers_factory()[type] = std::move(factory);
}

template<class MeshPath>
struct MeshForMeshPath; // specialize for supported path types

template<>
struct MeshForMeshPath<PointSetPath> {
    using type = PointSet;
};

template<>
struct MeshForMeshPath<MultiMeshPath::PolyLines::PolyLine> {
    using type = PolyLine;
};

template<>
struct MeshForMeshPath<MultiMeshPath::Volumes::Volume> {
    using type = Hexahedra;
};

template<class Path>
using MeshForMeshPathT = typename MeshForMeshPath<Path>::type;

struct LayerManager : Registry<Layer> {



    template<typename T = Layer> std::optional<std::reference_wrapper<T>> find_by_id(int id) {
        return find_first_opt<T>([id](T &layer) { return layer.id == id; });
    }

    template<class T> T& add(std::string name, std::string group_name) {
        auto &layer = emplace_back<T>(name); 
        layer.group_name = group_name;
        return layer;
    }

    template<std::derived_from<MeshLayer> T> T& add(std::string name, MeshPath &mesh_path, std::string group_name) {
        auto &layer = emplace_back<T>(name, mesh_path); 
        layer.group_name = group_name;
        layer.init();
        return layer;
    }

    template<class T> T& add_or_replace(std::string name, std::string group_name) {
        if (index_of(name) != -1) kill(name);
        return add<T>(name, group_name);
    }

    template<std::derived_from<MeshLayer> T> T& add_or_replace(std::string name, MeshPath mesh_path, std::string group_name) {
        if (index_of(name) != -1) kill(name);
        return add<T>(name, mesh_path, group_name);
    }

    // template<std::derived_from<MeshPath> TMeshPath> auto& add_default(std::string name, TMeshPath mesh_path, std::string group_name) {
        // // Get mesh type according to mesh path type
        // using MeshType = MeshForMeshPathT<TMeshPath>;
        // auto &layer = add_default<MeshType>(name, group_name);
        // layer.init(mesh_path);
        // return layer;
    // }
    // template<class TMeshLayer = MeshLayer>
    // TMeshLayer& add_default(std::string name, MeshPath &mesh_path, std::string group_name) {
    //     if (Hexahedra *hex = mesh_path) {
    //         return add_default<Hexahedra>(name, group_name);
    //     } else if (Tetrahedra *tet = mesh_path) {
    //         return add_default<Tetrahedra>(name, group_name);
    //     }
    // }

    template<class T> MeshLayer& add_default(std::string name, MeshPath mesh_path, const std::string &group_name) {
        auto layer_ptr = default_layers_factory().at(typeid(T))(mesh_path);
        auto &layer = emplace_back(name, std::move(layer_ptr));
        layer.group_name = group_name;
        layer.init();
        return static_cast<MeshLayer&>(layer);
    }

    std::vector<std::reference_wrapper<Layer>> from_group(const std::string &group_name);
    bool is_group_empty(std::string name);


    void render(const std::string &group_name);
    void handle(Event event);
    void kill(std::string layer_name);
    void kill(int idx);

    void destroy();
};

