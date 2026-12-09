#pragma once
#include <ultimaille/all.h>

using namespace UM;
using namespace UM::Linear;

void construct_T_mesh(Hexahedra& hex, CellAttribute<int>& block_id, PointAttribute<bool>& lock);
