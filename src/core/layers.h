#pragma once
#include <optional>
#include "events.h"
#include "registry.h"
#include "basic.h"
#include <typeindex>

struct Layer {
    Layer();
    virtual ~Layer() = default;
    virtual void reset();
    virtual void set_default_values() {}

    virtual void render() = 0;
    virtual void render_primitive_id();
    virtual void render_constant_color(int layerid);
    virtual void destroy();

    virtual bool contains(Path path) const { return false; }

    bool visible = true;
    virtual AttributeBase::TYPE primitive_type() { Log::error("This layer has no identified primtives"); return AttributeBase::TYPE::GENERIC; } // number in the collections PointAttributes, PolyLineAttributes, SurfaceAttributes and VolumeAttributes
    virtual int convert_primitive_id(int raw_primitive_id, AttributeBase::TYPE requested_primitive_type){ Log::error("Cannot convert into this primitive"); return -1; }

    template <typename T>
    std::optional<std::reference_wrapper<T>> as() {
        static_assert(std::is_base_of_v<Layer, T>);

        if (auto* ptr = dynamic_cast<T*>(this))
            return std::ref(*ptr);

        return std::nullopt;
    }

    template <typename T>
    std::reference_wrapper<T> as_static() {
        static_assert(std::is_base_of_v<Layer, T>);
        return std::ref(static_cast<T&>(*this));
    }

    static inline int max_id = 0;
    int id;
    int group;
};

struct MeshLayer : public Layer {

    void init(MeshPath path) {
        mesh = path;
        do_init();
        bind_attribute({});
    }


    virtual void bind_attribute(AttributePath attr_id) = 0;
    bool contains(Path path) const final override { return mesh == path; }
    inline bool attr_active() const { return (ContainerBase *)attr_id != nullptr; } // deso pour le jeu de mot

    MeshPath mesh;
    AttributePath attr_id;

    protected:
    virtual void do_init() = 0;

};

struct Group {
    enum BlendOp {
        NONE,
        AVERAGE
    };

    int id;
    BlendOp blend_op;
    std::string name;
    bool visible = true;
};

struct GroupManager {




    template <typename Pred>
    std::optional<std::reference_wrapper<Group>> find_group(Pred &&pred);
    std::optional<std::reference_wrapper<Group>> find_group(const std::string name);
    std::optional<std::reference_wrapper<Group>> find_group(int id);

    // dsl pour le wrapper, mais j'ai besoin d'un truc qui fonctionne
    inline Group* find_group_ptr(const std::string name){
        auto bof = find_group(name);
        if (!bof.has_value()) return NULL;
        return &(bof.value().get());
    }

    int add_group(const std::string& name);
    void remove_group(int group_id);

    int size() { return static_cast<int>(groups.size()); }

    Group& operator[](std::size_t index) {
        return groups[index];
    }

    bool empty() { return groups.empty(); }

    auto begin() { return groups.begin(); }
    auto end()   { return groups.end(); }

    auto begin() const { return groups.begin(); }
    auto end()   const { return groups.end(); }

    private:
    std::vector<Group> groups;
    static inline int max_group = 0;

};

struct LayerManager : Registry<Layer> {

    // template <typename T>
    // std::vector<std::reference_wrapper<T>> find_all() {
    //     static_assert(std::is_base_of_v<Layer, T>);

    //     std::vector<std::reference_wrapper<T>> matches;

    //     for (const auto& layer : this) {
    //         if (auto match = layer->as<T>())
    //             matches.push_back(*match);
    //     }

    //     return matches;
    // }

    template<typename T = Layer> std::optional<std::reference_wrapper<T>> find_by_id(int id) {
        static_assert(std::is_base_of_v<Layer, T>);

        for (auto& [name, obj] : items) {
            if (obj->id == id) {
                if (auto match = obj->as<T>())
                    return match;
            }
        }

        return std::nullopt;
    }
    
    template<typename T = Layer> std::optional<std::reference_wrapper<T>> find_by_name(const std::string &name);

    template<class T> T& add(std::string str, int group)  { 
        if (find(str) != -1)kill(str);
        auto &layer = emplace_back<T>(str); 
        layer.group = group;
        return layer; 
    }

    template<class T> MeshLayer& add_default(std::string str, int group) {
        auto layer_ptr = default_layers_factory.at(typeid(T))();
        auto &layer = emplace_back(str, std::move(layer_ptr));
        return static_cast<MeshLayer&>(layer);
    }

    std::vector<std::reference_wrapper<Layer>> from_group(int group_id);
    bool is_group_empty(int group_id);

    void render(int group_id);
    void handle(Event event);
    void kill(std::string layer_name);
    void kill(int idx);

    void destroy();

    void register_default_layer(std::type_index type, std::function<std::unique_ptr<MeshLayer>()> factory) {
        default_layers_factory[type] = factory;
    }

    GroupManager groups;

    private:
    std::map<std::type_index, std::function<std::unique_ptr<MeshLayer>()>> default_layers_factory;
};
