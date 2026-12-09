#pragma once
#include <vector>
#include <core/basic.h>

template<class T> struct ToolBox{ ToolBox(T& m) {}; };





//struct HexState{
//    enum Validity{ OK, ERROR, IDK };
//    Validity topo = IDK;
//    Validity geom = IDK;
//    bool has_error(){ return topo != ERROR && geom != ERROR; }
//};

struct ToolBoxHexahedra{
    ToolBoxHexahedra(Hexahedra& hex);
    Hexahedra& hex;
    void merge_vertices(int source, int target);
    bool validate_topo(std::vector<int>& conficts, bool accept_3_connected_facets = false);
    bool validate_geom(std::vector<int>& conficts);
};

template<> struct ToolBox<Hexahedra> :public ToolBoxHexahedra{
    ToolBox(Hexahedra& hex) :ToolBoxHexahedra(hex){};
};


template <class T>
struct ToolBoxVector{
    ToolBoxVector(std::vector<T>& data): data(data){}
    void insert_elt(T e){ if( find_elt(e)==-1) data.push_back(e); }
    int find_elt(T e){ FOR(i, data.size()) if (e == data[i]) return i; return -1; }
    bool remove_elt(T e){ int pos = find_elt(e); if (pos == -1) return false; std::swap(data[pos], data.back()); data.pop_back(); return true; }
    std::vector<T>& data;
};

template<class T> struct ToolBox<std::vector<T>> :public ToolBoxVector<T>{
    ToolBox(std::vector<T>& data) :ToolBoxVector<T>(data){};
};





struct ToolBoxTriangles{
    ToolBoxTriangles(Triangles& tri);
    Triangles& tri;
    vec3 next_intersection(vec3 O, vec3 dir);
};

template<> struct ToolBox<Triangles> :public ToolBoxTriangles{
    ToolBox(Triangles& tri) :ToolBoxTriangles(tri){};
};

