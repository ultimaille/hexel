#include <fstream>

#include <ultimaille/all.h>
#include "xcf.h"
#include "core.h"
#include "events.h"
#include "camera.h"
#include "render_target.h"
#include "window.h"
#include "panels.h"
#include "shaders.h"
#include "mode.h"
#include <utils/tar.h>

#include <filesystem>
#include <ranges>

namespace fs = std::filesystem;

const std::string collection_names[8] = {
"polylines",
"triangles","quads","polygons",
"tetrahedra","hexahedra","wedges","pyramids"
};


template<class T>
void load_mesh(PointSet& pointset, std::string mesh_file, std::string mesh_name, T& collection, bool connect){
    collection.try_emplace(mesh_name);
    auto& [mesh, attributes] = collection[mesh_name];
    attributes = read_by_extension(mesh_file, mesh);
    if (mesh.nverts() == 0)
        attributes.points = {};
    mesh.points = pointset;
    for (auto ptr : std::views::values(attributes.points))
        pointset.attr->push_back(ptr);
    if (connect) mesh.connect();
}

void MultiMesh::load_from_path(std::string filename, bool connect){
    std::filesystem::path path(filename);
    if (!std::filesystem::exists(path / "pointset.geogram")) return;

    pointset_attributes = read_by_extension((path / "pointset.geogram").string(), pointset);


    for (int c = 0; c < 8; c++){
        std::filesystem::path mesh_path = path / collection_names[c];
        if (!std::filesystem::exists(mesh_path)) continue;
        for (const auto& entry : std::filesystem::directory_iterator(mesh_path)){
            if (!entry.is_regular_file()) continue;
            std::string file = entry.path().string();
            std::string name = entry.path().stem().string();
            if (name == entry.path().filename().string()) name = "";
            switch (c){
            case 0: load_mesh(pointset, file, name, polylines, connect); break;
            case 1: load_mesh(pointset, file, name, triangles, connect); break;
            case 2: load_mesh(pointset, file, name, quads, connect); break;
            case 3: load_mesh(pointset, file, name, polygons, connect); break;
            case 4: load_mesh(pointset, file, name, tetrahedra, connect); break;
            case 5: load_mesh(pointset, file, name, hexahedra, connect); break;
            case 6: load_mesh(pointset, file, name, wedges, connect); break;
            case 7: load_mesh(pointset, file, name, pyramids, connect); break;
            }
        }
    }
}


void MultiMesh::load_geogram(std::string filename, bool connect){
    if (!std::filesystem::exists(filename)) return;
    pointset_attributes = read_by_extension(filename, pointset);

    for (int c = 0; c < 8; c++){
        switch (c){
        case 0: load_mesh(pointset, filename, "", polylines, connect); break;
        case 1: load_mesh(pointset, filename, "", triangles, connect); break;
        case 2: load_mesh(pointset, filename, "", quads, connect); break;
        case 3: load_mesh(pointset, filename, "", polygons, connect); break;
        case 4: load_mesh(pointset, filename, "", tetrahedra, connect); break;
        case 5: load_mesh(pointset, filename, "", hexahedra, connect); break;
        case 6: load_mesh(pointset, filename, "", wedges, connect); break;
        case 7: load_mesh(pointset, filename, "", pyramids, connect); break;
        }
    }
    std::string primitives_loaded = "";
    if (polylines[""].mesh.nedges() == 0)                             polylines.erase("");
    else primitives_loaded += "polylines ";

    if (triangles[""].mesh.nfacets() == 0)                            triangles.erase("");
    else primitives_loaded += "triangles ";
    if (quads[""].mesh.nfacets() == 0)                                quads.erase("");
    else primitives_loaded += "quads ";
    if (!triangles.empty() && !polygons.empty() && polygons[""].mesh.nfacets() == triangles[""].mesh.nfacets())  polygons.erase("");
    else
        if (!quads.empty() && !polygons.empty() && polygons[""].mesh.nfacets() == quads[""].mesh.nfacets())  polygons.erase("");
        else primitives_loaded += "Polygons ";

    if (tetrahedra[""].mesh.ncells() == 0)                            tetrahedra.erase("");
    else primitives_loaded += "tetrahedra ";
    if (hexahedra[""].mesh.ncells() == 0)                             hexahedra.erase("");
    else primitives_loaded += "hexahedra ";
    if (wedges[""].mesh.ncells() == 0)                                wedges.erase("");
    else primitives_loaded += "wedges ";
    if (pyramids[""].mesh.ncells() == 0)                              pyramids.erase("");
    else primitives_loaded += "pyramid ";
   

    Log::add("primitives loaded in .geogram: " + primitives_loaded);
}



template<class T>
void save_meshes(PointSet& pointset, std::filesystem::path mesh_path, T& collection, bool geogram_compatible = false){
    if (collection.empty()) return;
    std::filesystem::create_directory(mesh_path);
    for (auto& [name, obj] : collection) {
        PointSet empty;
        if (obj.attributes.points.empty() && !geogram_compatible)
            obj.mesh.points = empty;

        auto path = (mesh_path.string() + std::string("/") + name + std::string(".geogram"));
        write_by_extension(path, obj.mesh, obj.attributes);
        if (obj.attributes.points.empty() && !geogram_compatible)
            obj.mesh.points = pointset;
    }
}
void MultiMesh::save_to_path(std::string filename, bool geogram_compatible){
    std::filesystem::path path(filename);
    if (std::filesystem::exists(path)){
        std::filesystem::remove_all(path);
    }
    std::ofstream file(path.string() + ".mm");
    std::filesystem::create_directory(path);
    write_by_extension((path / "pointset.geogram").string(), pointset, pointset_attributes);

    save_meshes(pointset, path / "polylines", polylines, geogram_compatible);

    save_meshes(pointset, path / "triangles", triangles, geogram_compatible);
    save_meshes(pointset, path / "quads", quads, geogram_compatible);
    save_meshes(pointset, path / "polygons", polygons, geogram_compatible);

    save_meshes(pointset, path / "tetrahedra", tetrahedra, geogram_compatible);
    save_meshes(pointset, path / "hexahedra", hexahedra, geogram_compatible);
    save_meshes(pointset, path / "wedges", wedges, geogram_compatible);
    save_meshes(pointset, path / "pyramids", pyramids, geogram_compatible);
}


void XCF::kill_mesh(MeshPath obj) {
    um_assert(obj.valid()); 

    auto mmpath = obj.parent();
    MultiMesh& mm = (*this)[mmpath.name()];

    if (obj.has_prefix(mmpath.polylines)) {
        mm.polylines.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.triangles)) {
        mm.triangles.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.quads)) {
        mm.quads.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.polygons)) {
        mm.polygons.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.tetrahedra)) {
        mm.tetrahedra.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.hexahedra)) {
        mm.hexahedra.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.wedges)) {
        mm.wedges.erase(obj.name());
    }  else if (obj.has_prefix(mmpath.pyramids)) {
        mm.pyramids.erase(obj.name());
    }  else {
        um_assert(!"Something is missing");
    }
    obj.broadcast(Event::KILLED);
}

void XCF::kill_multimesh(const std::string& mm_name) {
    MultiMesh& mm = (*this)[mm_name];
    auto mmpath = root.xcf[mm_name];

    std::vector<std::string> to_kill;
    for (auto& [name, obj] : mm.polylines)  to_kill.push_back(name);
    for (auto name : to_kill) kill_mesh(mmpath.polylines[name]);
    to_kill.clear();

    for (auto& [name, obj] : mm.triangles)  to_kill.push_back(name);
    for (auto name : to_kill) kill_mesh(mmpath.triangles[name]);
    to_kill.clear();

    for (auto& [name, obj] : mm.hexahedra)  to_kill.push_back(name);
    for (auto name : to_kill) kill_mesh(mmpath.hexahedra[name]);
    to_kill.clear();

    erase(mm_name);
    mmpath.broadcast(Event::KILLED);
    mmpath.pointset.broadcast(Event::KILLED);
}



MultiMesh& XCF::add(const std::string& name) {
    MultiMesh& mm = emplace(name);
    root.xcf[name].broadcast(Event::CREATED);
    return mm;
}

MultiMeshPath XCF::load_multimesh(std::string filename, bool connect){
    std::string mm_name = std::filesystem::path(filename).stem().string();
    while (contains(mm_name)) mm_name += "_";
    MultiMesh& multimesh = add(mm_name);
    if (std::filesystem::is_directory(filename))
        multimesh.load_from_path(filename, connect);
    else
        multimesh.load_geogram(filename, connect);
    return root.xcf[mm_name];
}


MeshPath XCF::add_polylines(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].polylines[mesh_name];

    if (!mm.polylines.contains(mesh_name))
        mm.polylines.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_triangles(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].triangles[mesh_name];

    if (!mm.triangles.contains(mesh_name))
        mm.triangles.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_quads(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].quads[mesh_name];

    if (!mm.quads.contains(mesh_name))
        mm.quads.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_polygons(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].polygons[mesh_name];

    if (!mm.polygons.contains(mesh_name))
        mm.polygons.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_tetrahedra(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].tetrahedra[mesh_name];

    if (!mm.tetrahedra.contains(mesh_name))
        mm.tetrahedra.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_hexahedra(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].hexahedra[mesh_name];

    if (!mm.hexahedra.contains(mesh_name))
        mm.hexahedra.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_wedges(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].wedges[mesh_name];

    if (!mm.wedges.contains(mesh_name))
        mm.wedges.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}

MeshPath XCF::add_pyramids(const std::string& mm_name, const std::string& mesh_name) {
    MultiMesh& mm = (*this)[mm_name];

    MeshPath path = root.xcf[mm_name].pyramids[mesh_name];

    if (!mm.pyramids.contains(mesh_name))
        mm.pyramids.try_emplace(mesh_name); 

    path.broadcast(Event::CREATED); 
    return path;
}


// Directory clean up guard
struct TempDirCleanup {
    fs::path path;

    ~TempDirCleanup() {
        std::error_code ec;
        fs::remove_all(path, ec);
        if (ec)
            Log::error("XCF::load: failed to remove temporary directory '" + path.string() + "': " + ec.message());
    }
};

bool XCF::save(std::string fullpath, bool geogram_compatible) {
    fs::path archive = fullpath;
    if (archive.extension() != ".tar")
        archive += ".tar";

    // Overwrite
    if (fs::exists(archive)) {
        if (!fs::remove(archive)) {
            return false;
        }
    }

    fs::path temp = fs::temp_directory_path() / (archive.filename().string() + "_xcf_save");
    
    // Remove if a previous temp directory already exists
    TempDirCleanup{temp};

    if (!fs::create_directory(temp)) {
        Log::error("Unable to create temporary directory at " + temp.string() + " on XCF::save_to_path");
        return false;
    }

    // clean up guard, remove temp on destroy
    // so it remove on exception, return...
    TempDirCleanup cleanup{temp}; 

    fs::path temp_root = temp / "xcf";
    if (!fs::create_directory(temp_root)) {
        Log::error("Unable to create temporary directory at " + temp_root.string() + " on XCF::save_to_path");
        return false;
    }

    for (auto &[mm_name, mm] : *this) {
        auto mm_temp_path = temp_root / mm_name;
        mm.save_to_path(mm_temp_path.string(), geogram_compatible);
    }

    if (!create_tar(archive.string(), temp_root.string())) {
        return false;
    }

    return true;
}

bool XCF::load(std::string fullpath) {
    fs::path archive = fullpath;

    if (archive.extension() != ".tar") {
        Log::error("XCF::load: expected a .tar file: " + fullpath);
        return false;
    }

    if (!fs::is_regular_file(archive)) {
        Log::error("XCF::load: archive not found: " + fullpath);
        return false;
    }

    fs::path temp = fs::temp_directory_path() / (archive.filename().string() + "_xcf_load");

    // Remove if a previous temp directory already exists
    TempDirCleanup{temp};

    if (!fs::create_directories(temp)) {
        Log::error("Unable to create temporary directory at " + temp.string() + " on XCF::save_to_path");
        return false;
    }

    // clean up guard, remove temp on destroy
    // so it remove on exception, return...
    TempDirCleanup cleanup{temp}; 

    if (!extract_tar(archive.string(), temp.string())) {
        Log::error("XCF::load: failed to extract archive: " + fullpath);
        return false;
    }

    fs::path saved_dir = temp / "xcf";
    if (!fs::is_directory(saved_dir)) {
        Log::error("XCF::load: expected directory not found in archive: " + saved_dir.string());
        return false;
    }

    std::vector<std::string> to_kill;
    for (auto& [name, mm] : items) to_kill.push_back(name);
    for (auto& name : to_kill) kill_multimesh(name);

    for (const auto& entry : fs::directory_iterator(saved_dir)) {
        if (!entry.is_directory()) continue;
        auto mm_path = load_multimesh(entry.path().string(), true);
        const auto group_name = mm_path.name();
        // Create new group
        God::layers.groups.add_group(group_name);
        // Add default registered layers
        auto &ps_layer = God::layers.add_default<PointSet>(mm_path.name() + "Pts", group_name);
        ps_layer.init(mm_path.pointset);
        ps_layer.set_default_values();

        for (auto& elt : God::xcf[mm_path.name()].polylines) {
            auto &mesh_layer = God::layers.add_default<PolyLine>(mm_path.name() + "Edges", group_name);
            mesh_layer.init(mm_path.polylines[elt.first]);
            mesh_layer.set_default_values();
        }

        for (auto& elt : God::xcf[mm_path.name()].triangles) {
            auto &mesh_layer = God::layers.add_default<Triangles>(mm_path.name() + "Tri", group_name);
            mesh_layer.init(mm_path.triangles[elt.first]);
            mesh_layer.set_default_values();
        }

        for (auto& elt : God::xcf[mm_path.name()].hexahedra) {
            auto &mesh_layer = God::layers.add_default<Hexahedra>(mm_path.name() + "Hex", group_name);
            mesh_layer.init(mm_path.hexahedra[elt.first]);
            mesh_layer.set_default_values();
        }

    }

    return true;
}
