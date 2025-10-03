#pragma once

#include "math/Vec2.h"
#include <vector>
#include <queue>

namespace PathTracing {

struct Tile {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    
    float priority = 0.0f;
    float avg_variance = 0.0f;
    int samples_taken = 0;
    bool needs_update = true;
};

class TileScheduler {
public:
    TileScheduler();
    ~TileScheduler() = default;
    
    void initialize(int width, int height, int tile_size = 64);
    void resize(int width, int height);
    
    void reset();
    void update_priorities(const std::vector<float>& variance_map);
    
    std::vector<Tile> get_active_tiles(int max_tiles = 16);
    
    void mark_tile_complete(int tile_id);
    
    bool all_tiles_converged() const;
    float get_overall_progress() const;
    
    int get_tile_count() const { return static_cast<int>(m_tiles.size()); }
    const std::vector<Tile>& get_tiles() const { return m_tiles; }
    
private:
    void create_tiles();
    void compute_tile_variance(Tile& tile, const std::vector<float>& variance_map);
    
    struct TileComparator {
        bool operator()(const Tile& a, const Tile& b) const {
            return a.priority < b.priority;
        }
    };
    
    std::vector<Tile> m_tiles;
    std::priority_queue<Tile, std::vector<Tile>, TileComparator> m_active_queue;
    
    int m_width = 0;
    int m_height = 0;
    int m_tile_size = 64;
    int m_tiles_x = 0;
    int m_tiles_y = 0;
};

} // namespace PathTracing