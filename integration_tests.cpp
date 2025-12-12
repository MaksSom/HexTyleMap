#include <iostream>
#include <vector>
#include <map>
#include <memory>
#include "terrain_types.h"
#include "noise_generator.h"
#include "terrain_classifier.h"
#include "island_effect_calculator.h"
#include "terrain_smoother.h"

// Simple test framework
class IntegrationTestRunner {
private:
    int passed = 0;
    int failed = 0;
    std::string currentTest;
    
public:
    void beginTest(const std::string& name) {
        currentTest = name;
        std::cout << "Running: " << name << "... ";
    }
    
    void assertTrue(bool condition, const std::string& message = "") {
        if (condition) {
            std::cout << "PASS" << std::endl;
            passed++;
        } else {
            std::cout << "✗ FAIL";
            if (!message.empty()) std::cout << " - " << message;
            std::cout << std::endl;
            failed++;
        }
    }
    
    void printSummary() {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "Integration Test Results: " << passed << " passed, " 
                  << failed << " failed" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
    }
};

// Simplified map generator for integration testing
class MapGeneratorIntegration {
private:
    int width;
    int height;
    std::vector<std::vector<HexTile>> tiles;
    std::unique_ptr<INoiseGenerator> elevationNoise;
    std::unique_ptr<INoiseGenerator> moistureNoise;
    std::unique_ptr<ITerrainClassifier> classifier;
    
public:
    MapGeneratorIntegration(int w, int h, unsigned int seed, 
                           const TerrainPreferences& prefs)
        : width(w), height(h) {
        
        tiles.resize(height, std::vector<HexTile>(width));
        elevationNoise = std::make_unique<PerlinNoise>(seed);
        moistureNoise = std::make_unique<PerlinNoise>(seed + 1000);
        classifier = std::make_unique<StandardTerrainClassifier>(prefs);
    }
    
    void generate(bool applyIslandEffect = true, bool applySmoothing = true) {
        float scale = 0.05f;
        
        // Island effect setup
        std::vector<sf::Vector2f> centers = {{width / 2.0f, height / 2.0f}};
        IslandEffectCalculator islandCalc(centers, 0.8f, width, height);
        
        // Generate base terrain
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                float elevation = elevationNoise->octaveNoise(x * scale, y * scale, 6, 0.5);
                float moisture = moistureNoise->octaveNoise(x * scale + 100, y * scale + 100, 4, 0.5);
                
                elevation = (elevation + 1.0f) / 2.0f;
                moisture = (moisture + 1.0f) / 2.0f;
                
                if (applyIslandEffect) {
                    elevation = islandCalc.applyEffect(x, y, elevation);
                }
                
                tiles[y][x].elevation = elevation;
                tiles[y][x].moisture = moisture;
                tiles[y][x].terrain = classifier->classify(elevation, moisture);
            }
        }
        
        // Apply smoothing
        if (applySmoothing) {
            TerrainSmoother smoother(width, height);
            for (int i = 0; i < 2; i++) {
                smoother.smooth(tiles);
            }
        }
    }
    
    std::map<TerrainType, int> getTerrainDistribution() const {
        std::map<TerrainType, int> distribution;
        
        for (const auto& row : tiles) {
            for (const auto& tile : row) {
                distribution[tile.terrain]++;
            }
        }
        
        return distribution;
    }
    
    const std::vector<std::vector<HexTile>>& getTiles() const {
        return tiles;
    }
    
    int getWidth() const { return width; }
    int getHeight() const { return height; }
};

// ============================================
// INTEGRATION TEST 1: Complete Pipeline - Standard Map
// Tests: Full generation pipeline produces diverse terrain
void testCompletePipelineStandardMap(IntegrationTestRunner& runner) {
    runner.beginTest("Integration: Complete standard map generation");
    
    TerrainPreferences prefs;
    prefs.oceanThreshold = 0.45f;
    prefs.mountainThreshold = 0.60f;
    
    MapGeneratorIntegration map(50, 50, 12345, prefs);
    map.generate();
    
    auto distribution = map.getTerrainDistribution();
    
    // Check that we have multiple terrain types
    int uniqueTerrainTypes = 0;
    for (const auto& pair : distribution) {
        if (pair.second > 0) uniqueTerrainTypes++;
    }
    
    runner.assertTrue(uniqueTerrainTypes >= 5, 
                     "Map should have at least 5 different terrain types");
}

// ============================================
// INTEGRATION TEST 2: Island Effect Integration
// Tests: Island effect creates more ocean at edges
void testIslandEffectIntegration(IntegrationTestRunner& runner) {
    runner.beginTest("Integration: Island effect creates oceanic edges");
    
    TerrainPreferences prefs;
    prefs.oceanThreshold = 0.45f;
    
    MapGeneratorIntegration map(40, 40, 12345, prefs);
    map.generate(true, false); // Island effect ON, smoothing OFF
    
    const auto& tiles = map.getTiles();
    
    // Count water tiles at edges vs center
    int edgeWaterCount = 0;
    int edgeTotalCount = 0;
    int centerWaterCount = 0;
    int centerTotalCount = 0;
    
    for (int y = 0; y < map.getHeight(); y++) {
        for (int x = 0; x < map.getWidth(); x++) {
            bool isEdge = (x < 5 || x >= 35 || y < 5 || y >= 35);
            bool isWater = (tiles[y][x].terrain == DEEP_OCEAN || 
                           tiles[y][x].terrain == SHALLOW_WATER);
            
            if (isEdge) {
                edgeTotalCount++;
                if (isWater) edgeWaterCount++;
            } else if (x >= 15 && x < 25 && y >= 15 && y < 25) {
                centerTotalCount++;
                if (isWater) centerWaterCount++;
            }
        }
    }
    
    float edgeWaterRatio = (float)edgeWaterCount / edgeTotalCount;
    float centerWaterRatio = (float)centerWaterCount / centerTotalCount;
    
    runner.assertTrue(edgeWaterRatio > centerWaterRatio, 
                     "Edges should have more water than center");
}

// ============================================
// INTEGRATION TEST 3: Terrain Smoothing Integration
// Tests: Smoothing reduces isolated terrain tiles
void testTerrainSmoothingIntegration(IntegrationTestRunner& runner) {
    runner.beginTest("Integration: Smoothing reduces terrain fragmentation");
    
    TerrainPreferences prefs;
    
    // Generate two maps: one with smoothing, one without
    MapGeneratorIntegration unsmoothedMap(30, 30, 54321, prefs);
    unsmoothedMap.generate(false, false); // No island, no smoothing
    
    MapGeneratorIntegration smoothedMap(30, 30, 54321, prefs);
    smoothedMap.generate(false, true); // No island, with smoothing
    
    // Count terrain transitions (neighbors with different terrain)
    auto countTransitions = [](const MapGeneratorIntegration& map) {
        int transitions = 0;
        const auto& tiles = map.getTiles();
        
        for (int y = 1; y < map.getHeight() - 1; y++) {
            for (int x = 1; x < map.getWidth() - 1; x++) {
                TerrainType current = tiles[y][x].terrain;
                
                // Check 4 cardinal neighbors
                if (tiles[y-1][x].terrain != current) transitions++;
                if (tiles[y+1][x].terrain != current) transitions++;
                if (tiles[y][x-1].terrain != current) transitions++;
                if (tiles[y][x+1].terrain != current) transitions++;
            }
        }
        
        return transitions;
    };
    
    int unsmoothedTransitions = countTransitions(unsmoothedMap);
    int smoothedTransitions = countTransitions(smoothedMap);
    
    runner.assertTrue(smoothedTransitions < unsmoothedTransitions, 
                     "Smoothing should reduce terrain transitions");
}

// ============================================
// INTEGRATION TEST 4: Deterministic Generation
// Tests: Same seed produces identical results
void testDeterministicGeneration(IntegrationTestRunner& runner) {
    runner.beginTest("Integration: Deterministic map generation");
    
    TerrainPreferences prefs;
    
    MapGeneratorIntegration map1(25, 25, 99999, prefs);
    map1.generate();
    
    MapGeneratorIntegration map2(25, 25, 99999, prefs);
    map2.generate();
    
    const auto& tiles1 = map1.getTiles();
    const auto& tiles2 = map2.getTiles();
    
    bool identical = true;
    for (int y = 0; y < 25 && identical; y++) {
        for (int x = 0; x < 25 && identical; x++) {
            if (tiles1[y][x].terrain != tiles2[y][x].terrain ||
                std::abs(tiles1[y][x].elevation - tiles2[y][x].elevation) > 1e-6 ||
                std::abs(tiles1[y][x].moisture - tiles2[y][x].moisture) > 1e-6) {
                identical = false;
            }
        }
    }
    
    runner.assertTrue(identical, "Same seed should produce identical maps");
}

// ============================================
// INTEGRATION TEST 5: Preference Customization
// Tests: Different preferences create different map characteristics
void testPreferenceCustomization(IntegrationTestRunner& runner) {
    runner.beginTest("Integration: Preference customization affects output");
    
    // Dry land preferences (more desert)
    TerrainPreferences dryPrefs;
    dryPrefs.desertMoisture = 0.7f;
    dryPrefs.moistureForest = 0.9f;
    dryPrefs.oceanThreshold = 0.35f;
    
    // Standard preferences
    TerrainPreferences standardPrefs;
    
    MapGeneratorIntegration dryMap(40, 40, 11111, dryPrefs);
    dryMap.generate();
    
    MapGeneratorIntegration standardMap(40, 40, 11111, standardPrefs);
    standardMap.generate();
    
    auto dryDist = dryMap.getTerrainDistribution();
    auto standardDist = standardMap.getTerrainDistribution();
    
    // Dry map should have more desert
    runner.assertTrue(dryDist[DESERT] > standardDist[DESERT], 
                     "Dry preferences should create more desert");
}

int main() {
    IntegrationTestRunner runner;
    
    std::cout << "\n" << std::string(50, '=') << std::endl;
    std::cout << "INTEGRATION TESTS - Complete Map Generation" << std::endl;
    std::cout << std::string(50, '=') << std::endl << std::endl;
    
    testCompletePipelineStandardMap(runner);
    testIslandEffectIntegration(runner);
    testTerrainSmoothingIntegration(runner);
    testDeterministicGeneration(runner);
    testPreferenceCustomization(runner);
    
    runner.printSummary();
    
    return 0;
}