#include <renderer/pathtracing/TileScheduler.h>

namespace PathTracing {

TileScheduler::TileScheduler() = default;

void TileScheduler::initialize(int width, int height, int tile_size) {
    m_width = width;
    m_height = height;
    m_tile_size = tile_size;
    
    create_tiles();
}

void TileScheduler::resize(int width, int height) {
    m_width = width;
    m_height = height;
    create_tiles();
}

void TileScheduler::create_tiles() {
    m_tiles.clear();
    
    m_tiles_x = (m_width + m_tile_size - 1) / m_tile_size;
    m_tiles_y = (m_height + m_tile_size - 1) / m_tile_size;
    
    for (int y = 0; y < m_tiles_y; ++y) {
        for (int x = 0; x < m_tiles_x; ++x) {
            Tile tile;
            tile.x = x * m_tile_size;
            tile.y = y * m_tile_size;
            tile.width = std::min(m_tile_size, m_width - tile.x);
            tile.height = std::min(m_tile_size, m_height - tile.y);
            tile.priority = 1.0f;
            tile.needs_update = true;
            
            m_tiles.push_back(tile);
        }
    }
}

void TileScheduler::reset() {
    for (auto& tile : m_tiles) {
        tile.samples_taken = 0;
        tile.priority = 1.0f;
        tile.needs_update = true;
        tile.avg_variance = 1.0f;
    }
    
    while (!m_active_queue.empty()) {
        m_active_queue.pop();
    }
}

void TileScheduler::update_priorities(const std::vector<float>& variance_map) {
    while (!m_active_queue.empty()) {
        m_active_queue.pop();
    }
    
    for (auto& tile : m_tiles) {
        compute_tile_variance(tile, variance_map);
        
        constexpr float variance_weight = 0.7f;
        constexpr float sample_weight = 0.3f;
        
        float normalized_variance = std::min(tile.avg_variance / 0.1f, 1.0f);
        float sample_factor = tile.samples_taken < 4 ? 1.0f : 
                             tile.samples_taken < 16 ? 0.5f : 0.1f;
        
        tile.priority = normalized_variance * variance_weight + 
                       sample_factor * sample_weight;
        
        tile.needs_update = tile.priority > 0.05f;
        
        if (tile.needs_update) {
            m_active_queue.push(tile);
        }
    }
}

void TileScheduler::compute_tile_variance(Tile& tile, const std::vector<float>& variance_map) {
    if (variance_map.empty()) {
        tile.avg_variance = 1.0f;
        return;
    }
    
    float sum = 0.0f;
    int count = 0;
    
    for (int y = tile.y; y < tile.y + tile.height; ++y) {
        for (int x = tile.x; x < tile.x + tile.width; ++x) {
            int idx = y * m_width + x;
            if (idx >= 0 && idx < static_cast<int>(variance_map.size())) {
                sum += variance_map[idx];
                ++count;
            }
        }
    }
    
    tile.avg_variance = count > 0 ? sum / count : 0.0f;
}

std::vector<Tile> TileScheduler::get_active_tiles(int max_tiles) {
    std::vector<Tile> result;
    result.reserve(max_tiles);
    
    std::priority_queue<Tile, std::vector<Tile>, TileComparator> temp_queue = m_active_queue;
    
    while (!temp_queue.empty() && static_cast<int>(result.size()) < max_tiles) {
        result.push_back(temp_queue.top());
        temp_queue.pop();
    }
    
    return result;
}

void TileScheduler::mark_tile_complete(int tile_id) {
    if (tile_id >= 0 && tile_id < static_cast<int>(m_tiles.size())) {
        m_tiles[tile_id].samples_taken++;
        m_tiles[tile_id].needs_update = false;
    }
}

bool TileScheduler::all_tiles_converged() const {
    for (const auto& tile : m_tiles) {
        if (tile.needs_update) {
            return false;
        }
    }
    return true;
}

float TileScheduler::get_overall_progress() const {
    if (m_tiles.empty()) return 1.0f;
    
    int converged = 0;
    for (const auto& tile : m_tiles) {
        if (!tile.needs_update) {
            ++converged;
        }
    }
    
    return static_cast<float>(converged) / m_tiles.size();
}

} // namespace PathTracing