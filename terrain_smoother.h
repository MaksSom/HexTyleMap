#ifndef TERRAIN_SMOOTHER_H
#define TERRAIN_SMOOTHER_H

#include <vector>
#include <map>
#include "terrain_types.h"

struct HexTile {
    TerrainType terrain;
    float elevation;
    float moisture;
    sf::Vector2f position;
    int imageVariant;
};

class TerrainSmoother {
private:
    int width;
    int height;
    
    std::vector<std::pair<int, int>> getHexNeighbors(int x, int y) const {
        std::vector<std::pair<int, int>> neighbors;
        bool evenRow = (y % 2 == 0);
        
        if (evenRow) {
            neighbors = {{x, y-1}, {x+1, y-1}, {x+1, y}, 
                        {x, y+1}, {x-1, y}, {x-1, y-1}};
        } else {
            neighbors = {{x, y-1}, {x+1, y}, {x+1, y+1}, 
                        {x, y+1}, {x-1, y+1}, {x-1, y}};
        }
        
        return neighbors;
    }
    
public:
    TerrainSmoother(int w, int h) : width(w), height(h) {}
    
    void smooth(std::vector<std::vector<HexTile>>& tiles) const {
        auto oldTiles = tiles;
        
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                auto neighbors = getHexNeighbors(x, y);
                std::map<TerrainType, int> terrainCount;
                
                for (auto& n : neighbors) {
                    if (n.first >= 0 && n.first < width && 
                        n.second >= 0 && n.second < height) {
                        terrainCount[oldTiles[n.second][n.first].terrain]++;
                    }
                }
                
                TerrainType mostCommon = tiles[y][x].terrain;
                int maxCount = 0;
                for (auto& pair : terrainCount) {
                    if (pair.second > maxCount) {
                        maxCount = pair.second;
                        mostCommon = pair.first;
                    }
                }
                
                if (maxCount >= 4 && tiles[y][x].terrain != DEEP_OCEAN && 
                    tiles[y][x].terrain != MOUNTAINS) {
                    tiles[y][x].terrain = mostCommon;
                }
            }
        }
    }
};

#endif