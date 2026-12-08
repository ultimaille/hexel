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
    int group;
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

    int id;
    BlendOp blend_op;
    std::string name;
    bool visible = true;
};

struct GroupManager {


    template <typename Pred> std::optional<std::reference_wrapper<Group>> find_first_opt(Pred &&pred);
    template <typename Pred> std::vector<std::reference_wrapper<Group>> find_all(Pred &&pred);
    std::optional<std::reference_wrapper<Group>> find_by_name(const std::string &name);
    std::optional<std::reference_wrapper<Group>> find_by_id(int id);

    // dsl pour le wrapper, mais j'ai besoin d'un truc qui fonctionne
    inline Group* find_group_ptr(const std::string name){
        auto bof = find_by_name(name);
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

    // TODO can move to Registry !
    template <typename T = Layer, typename Pred>
    std::vector<std::reference_wrapper<T>> find_all(Pred &&pred) {
        static_assert(std::is_base_of_v<Layer, T>);

        std::vector<std::reference_wrapper<T>> result;
        for (auto& [name, obj] : items) {
            if (auto match = obj->as_opt<T>()) {
                T& layer = match.value().get();
                if (pred(layer))
                    result.push_back(match.value());
            }
        }

        return result;
    }

    template <typename T = Layer, typename Pred>
    std::optional<std::reference_wrapper<T>> find_first_opt(Pred&& pred) {
        static_assert(std::is_base_of_v<Layer, T>);

        for (auto& [name, obj] : items) {
            if (auto match = obj->template as_opt<T>()) {
                T& layer = match->get();
                if (pred(layer))
                    return *match;
            }
        }

        return std::nullopt;
    }

    template <typename T = Layer, typename Pred>
    T& find_first(Pred&& pred) {
        if (auto match = find_match<T>(std::forward<Pred>(pred)))
            return match->get();

        throw std::runtime_error("Layer not found.");
    }

    template<typename T = Layer> std::optional<std::reference_wrapper<T>> find_by_id(int id) {
        return find_first_opt<T>([id](T &layer) { return layer.id == id; });
    }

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
