#pragma once
#include <functional>
#include <map>
#include <memory>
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

    void init(MeshPath path) {
        mesh_path = path;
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

struct Group {
    enum BlendOp {
        NONE,
        AVERAGE
    };

    BlendOp blend_op;
    bool visible = true;

};

struct GroupManager : Registry<Group> {

    // dsl pour le wrapper, mais j'ai besoin d'un truc qui fonctionne
    inline Group* find_group_ptr(const std::string name){
        auto bof = find_by_name(name);
        if (!bof.has_value()) return NULL;
        return &(bof.value().get());
    }

    Group& add_group(const std::string& name);
    void remove_group(const std::string &name);
    
};


using LayerFactory = std::function<std::unique_ptr<MeshLayer>()>;

inline auto& default_layers_factory() {
    static std::map<std::type_index, LayerFactory> factories;
    return factories;
}

inline void register_default_layer(std::type_index type, LayerFactory factory) {
    default_layers_factory()[type] = std::move(factory);
}

struct LayerManager : Registry<Layer> {



    template<typename T = Layer> std::optional<std::reference_wrapper<T>> find_by_id(int id) {
        return find_first_opt<T>([id](T &layer) { return layer.id == id; });
    }

    // TODO rename add_or_replace
    template<class T> T& add(std::string str, std::string group_name)  { 
        if (find(str) != -1)kill(str);
        auto &layer = emplace_back<T>(str); 
        layer.group_name = group_name;
        return layer; 
    }

    template<class T> MeshLayer& add_default(std::string str, const std::string &group_name) {
        auto layer_ptr = default_layers_factory().at(typeid(T))();
        auto &layer = emplace_back(str, std::move(layer_ptr));
        layer.group_name = group_name;
        return static_cast<MeshLayer&>(layer);
    }

    std::vector<std::reference_wrapper<Layer>> from_group(const std::string &group_name);
    bool is_group_empty(std::string name);


    void render(const std::string &group_name);
    void handle(Event event);
    void kill(std::string layer_name);
    void kill(int idx);

    void destroy();



    GroupManager groups;

    private:

};
