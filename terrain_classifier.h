#ifndef TERRAIN_CLASSIFIER_H
#define TERRAIN_CLASSIFIER_H

#include "terrain_types.h"

class ITerrainClassifier {
public:
    virtual ~ITerrainClassifier() = default;
    virtual TerrainType classify(float elevation, float moisture) const = 0;
};

class StandardTerrainClassifier : public ITerrainClassifier {
private:
    TerrainPreferences prefs;
    
public:
    StandardTerrainClassifier(const TerrainPreferences& preferences) 
        : prefs(preferences) {}
    
    TerrainType classify(float elevation, float moisture) const override {
        if (elevation < prefs.oceanThreshold - 0.1f) {
            return DEEP_OCEAN;
        }
        if (elevation < prefs.oceanThreshold) {
            return SHALLOW_WATER;
        }
        if (elevation > prefs.mountainThreshold) {
            return MOUNTAINS;
        }
        if (elevation > prefs.mountainThreshold - 0.06f) {
            return HILLS;
        }
        if (moisture < prefs.desertMoisture) {
            return DESERT;
        }
        if (moisture > prefs.moistureForest) {
            return FOREST;
        }
        return PLAINS;
    }
};

#endif