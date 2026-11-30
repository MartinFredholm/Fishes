#include "simulation.h"

Grid::Grid(World world, float cell_size)
    : cell_size(cell_size), gx((int)(world.width / cell_size) + 1),
      gy((int)(world.height / cell_size) + 1), cell_start(gx * gy + 1),
      fill(gx * gy) {}

void Grid::build(const std::vector<Fish> &fish) {
    std::fill(cell_start.begin(), cell_start.end(), 0);
    fish_by_cell.resize(fish.size());
    for (const Fish &f : fish)
        cell_start[cy(f.kin.pos.y) * gx + cx(f.kin.pos.x) + 1]++;
    for (int c = 0; c < gx * gy; ++c)
        cell_start[c + 1] += cell_start[c];
    std::copy(cell_start.begin(), cell_start.end() - 1, fill.begin());
    for (int i = 0; i < (int)fish.size(); ++i) {
        const Vector2 &p = fish[i].kin.pos;
        fish_by_cell[fill[cy(p.y) * gx + cx(p.x)]++] = i;
    }
}
