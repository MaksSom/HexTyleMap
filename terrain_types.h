#ifndef TERRAIN_TYPES_H
#define TERRAIN_TYPES_H

enum TerrainType {
    DEEP_OCEAN,
    SHALLOW_WATER,
    BEACH,
    PLAINS,
    FOREST,
    HILLS,
    MOUNTAINS,
    DESERT
};

struct TerrainPreferences {
    float oceanThreshold = 0.45f;
    float landThreshold = 0.50f;
    float mountainThreshold = 0.60f;
    float moistureForest = 0.6f;
    float desertMoisture = 0.3f;
    float islandEffect = 0.8f;
    int numIslands = 1;
};

#endif