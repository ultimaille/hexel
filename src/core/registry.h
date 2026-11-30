#ifndef __REGISTRY_H__
#define __REGISTRY_H__

#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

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
        return find(name) != -1;
    }

    int find(const std::string& name) const {
        for (int i = 0; i < size(); ++i)
            if (items[i].name == name)
                return i;
        return -1;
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
        return (*this)[find(name)];
    }

    const T& operator[](const std::string& name) const {
        return (*this)[find(name)];
    }

    const std::string& ith_name(int index) const {
        um_assert(index >= 0 && index < size());
        return items[index].name;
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

    template<class... Args>
    T& emplace_back(std::string name, Args&&... args) {
        return emplace_back<T>(std::move(name), std::forward<Args>(args)...);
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
        erase(find(name));
    }
};

#endif //__REGISTRY_H__

