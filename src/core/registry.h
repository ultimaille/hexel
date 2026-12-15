#ifndef __REGISTRY_H__
#define __REGISTRY_H__
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <ranges>

#include <ultimaille/syntactic-sugar/assert.h>

// Registry<T> is a lightweight named container for polymorphic objects (=> all stored types must inherit from T).
//
// The registry owns instances through std::unique_ptr<T>, so callers can
// manipulate them through the base interface without dealing with ownership.
// Each object is associated with a unique string name, which makes lookup by
// name convenient while preserving insertion order for iteration.
//
// Registry is meant to be inherited publicly by a manager class:
//  - the public interface (lookup, size, reordering) is safe for any caller;
//  - insertion and removal are protected, so that every creation/destruction goes through the manager

template<class T>
struct Registry {

    bool contains(const std::string& name) const {
        return index_of(name) != -1;
    }

    template <typename SubT = T, typename Pred>
    std::vector<std::reference_wrapper<SubT>> find_all(Pred&& pred) {
        static_assert(std::is_base_of_v<T, SubT>);

        std::vector<std::reference_wrapper<SubT>> result;
        for (auto& [name, obj] : items) {
            if (auto* ptr = dynamic_cast<SubT*>(obj.get())) {
                if (pred(*ptr))
                    result.emplace_back(*ptr);
            }
        }

        return result;
    }

    template <typename SubT = T, typename Pred>
    std::optional<std::reference_wrapper<SubT>> find_first_opt(Pred&& pred) {
        static_assert(std::is_base_of_v<T, SubT>);

        for (auto& [name, obj] : items) {
            if (auto* ptr = dynamic_cast<SubT*>(obj.get())) {
                if (pred(*ptr))
                    return *ptr;
            }
        }

        return std::nullopt;
    }

    template <typename SubT = T, typename Pred>
    T& find_first(Pred&& pred) {
        if (auto match = find_first_opt<T>(std::forward<Pred>(pred)))
            return match->get();

        throw std::runtime_error("Not found.");
    }

    template <typename SubT = T>
    std::optional<std::reference_wrapper<SubT>> find_by_name(const std::string &name) {
        static_assert(std::is_base_of_v<T, SubT>);

        for (auto& [n, obj] : items) {
            if (auto* ptr = dynamic_cast<SubT*>(obj.get())) {
                if (n == name)
                    return *ptr;
            }
        }

        return std::nullopt;
    }

    T& operator[](int index) {
        um_assert(index >= 0 && index < size());
        return *items[index].object;
    }

    const T& operator[](int index) const {
        um_assert(index >= 0 && index < size());
        return *items[index].object;
    }

    T& operator[](const std::string& name) {
        return operator[](index_of(name));
    }

    const T& operator[](const std::string& name) const {
        return operator[](index_of(name));
    }

    const std::string& ith_name(int index) const {
        um_assert(index >= 0 && index < size());
        return items[index].name;
    }

    int index_of(const std::string& name) const {
        for (int i = 0; i < size(); ++i)
            if (items[i].name == name)
                return i;
        return -1;
    }

    void swap(int i, int j) {
        um_assert(i >= 0 && i < size() && j >= 0 && j < size());
        std::swap(items[i], items[j]);
    }

    int size() const {
        return static_cast<int>(items.size());
    }

    bool empty() const {
        return items.empty();
    }

    auto begin() {
        return items.begin();
    }

    auto end() {
        return items.end();
    }

    auto begin() const {
        return items.begin();
    }

    auto end() const {
        return items.end();
    }

    auto objects() {
        return items | std::views::transform(
            [](Element& element) { return std::tie(element.name, *element.object); }
        );
    }

protected:
    struct Element {
        std::string name;
        std::unique_ptr<T> object;
    };
    std::vector<Element> items;

    template<class P, class... Args>
    P& emplace_back(std::string name, Args&&... args) {
        static_assert(std::is_base_of_v<T, P>);
        um_assert(!contains(name));
        items.push_back({
            std::move(name),
            std::make_unique<P>(std::forward<Args>(args)...)
        });
        return static_cast<P&>(*items.back().object);
    }

    T& emplace_back(std::string name, std::unique_ptr<T> object) {
        um_assert(!contains(name));
        items.push_back({std::move(name), std::move(object)});
        return *items.back().object;
    }

    void pop_back() {
        um_assert(!empty());
        items.pop_back();
    }

    void erase(int index) {
        um_assert(index >= 0 && index < size());
        items.erase(items.begin() + index);
    }

    void erase(const std::string& name) {
        erase(index_of(name));
    }
};


// Same philosophy as Registry<T>: value container (sorted by name) meant to be inherited publicly by a manager class.

template<class T>
struct Catalog {
    bool contains(const std::string& name) const {
        return items.contains(name);
    }

    T& operator[](const std::string& name) {
        auto it = items.find(name);
        um_assert(it != items.end());
        return it->second;
    }

    const T& operator[](const std::string& name) const {
        auto it = items.find(name);
        um_assert(it != items.end());
        return it->second;
    }

    int size() const {
        return static_cast<int>(items.size());
    }

    bool empty() const {
        return items.empty();
    }

    // iterators give access to (const name, T&) pairs: elements can be modified, but not added nor removed
    auto begin()       { return items.begin();  }
    auto end()         { return items.end();    }
    auto begin() const { return items.cbegin(); }
    auto end()   const { return items.cend();   }

protected:
    std::map<std::string, T> items;

    template<class... Args>
    T& emplace(const std::string& name, Args&&... args) {
        auto [it, inserted] = items.try_emplace(name, std::forward<Args>(args)...);
        um_assert(inserted);
        return it->second;
    }

    void erase(const std::string& name) {
        auto erased = items.erase(name);
        um_assert(erased == 1);
    }
};

#endif //__REGISTRY_H__

