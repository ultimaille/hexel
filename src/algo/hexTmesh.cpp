#include "hexTmesh.h"

#ifndef TEST_INPUT_DIR
#include<algo/drop_attribute.h>
#define HexelDrop Drop
#else
template<class T,class P>
struct FakeDrop{
    FakeDrop(T& a, P& b){};
    template <class Q>  FakeDrop<T, P>& _skip_value(Q v){ return *this; }
    FakeDrop<T, P>& apply(std::string v){ return *this; }
};
#define HexelDrop FakeDrop
#endif


struct TmeshBuilder{
    TmeshBuilder(Hexahedra& hex, CellAttribute<int>& block_id, PointAttribute<bool>& lock) :hex(hex), block_id(block_id), lock(lock){}


    bool singular(Volume::Halfedge h){
        int valence = 0;
        for (auto cir : h.iter_CCW_around_edge()){
            if (!cir.facet().opposite().active())
                valence += 2;
            valence++;
        }
        return valence != 4;
    }

    Volume::Halfedge quad_opp(Volume::Halfedge h){
        Volume::Halfedge res = h.opposite_f().opposite_c();
        if (!res.active()) return hex.halfedge(-1);
        return res.opposite_f();
    }


    bool edge_is_seed(Volume::Halfedge h){
        if (!h.facet().opposite().active()) return false;//dont trace on boundary
        if (lock[h.from()]) return true;
        return singular(h);
    };



    void hex2wall(CellFacetAttribute<int>& wall){

        std::queue<int> Q; // halfedge id
        for (auto f : hex.iter_facets()) wall[f] = 0;

        for (auto h : hex.iter_halfedges())if (edge_is_seed(h))Q.push(h);


        while (!Q.empty()){
            auto h = hex.halfedge(Q.front());
            um_assert(h.facet().opposite().active());
            Q.pop();

            bool alive = true;
            if (edge_is_seed(h))
                alive = true;
            else {
                int nwall = 0;
                for (auto cir : h.iter_CCW_around_edge())if (wall[cir.facet()] == 1) nwall++;
                if (nwall > 2) alive = false;
            }

            if (alive){
                wall[h.facet()] = 1;
                wall[h.opposite_c().facet()] = 1;
                for (auto cir : h.facet().iter_halfedges()){
                    auto  opp = quad_opp(cir);
                    if (!opp.active()) continue;
                    if (!opp.facet().opposite().active()) continue;
                    if (wall[opp.facet()] == 0)
                        Q.push(opp);
                }
            }
        }
        for (auto f : hex.iter_facets()) if (!f.opposite().active()) wall[f] = 1;
    }


    void wall2block(CellFacetAttribute<int>& wall){
        DisjointSet ds(hex.ncells());
        for (auto f : hex.iter_facets())
            if (wall[f] == 0 && f.opposite().active())
                ds.merge(f.cell(), f.opposite().cell());
        ds.get_sets_id(block_id.ptr->data);
    }
    void apply(){
        // test_singular:
        //EdgeGraph eg;EdgeAttribute<int> singu(eg); for (auto e : eg.iter_edges()) singu[e] = singular(eg.halfedge_from_edge(e)) ? 1 : 0; Drop(eg, singu).apply("singu");
        CellFacetAttribute<int> wall(hex);
        hex2wall(wall);
        HexelDrop(hex, wall)._skip_value(0).apply("wall");
        wall2block(wall);
    }

    Hexahedra& hex;
    CellAttribute<int>& block_id;
    PointAttribute<bool>& lock;
    
};



void construct_T_mesh(Hexahedra& hex, CellAttribute<int>& block_id, PointAttribute<bool>& lock){
    if (!hex.connected()) hex.connect();
    TmeshBuilder(hex, block_id, lock).apply();

}
