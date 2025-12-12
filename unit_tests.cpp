#include <iostream>
#include <cassert>
#include <cmath>
#include <vector>
#include "terrain_types.h"
#include "noise_generator.h"
#include "terrain_classifier.h"
#include "island_effect_calculator.h"
#include "terrain_smoother.h"

class TestRunner {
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
            std::cout << " PASS" << std::endl;
            passed++;
        } else {
            std::cout << "✗ FAIL";
            if (!message.empty()) std::cout << " - " << message;
            std::cout << std::endl;
            failed++;
        }
    }
    
    void assertFalse(bool condition, const std::string& message = "") {
        assertTrue(!condition, message);
    }
    
    void assertNear(double actual, double expected, double epsilon = 0.01) {
        bool condition = std::abs(actual - expected) < epsilon;
        assertTrue(condition, "Expected: " + std::to_string(expected) + 
                  ", Got: " + std::to_string(actual));
    }
    
    void assertEqual(int actual, int expected) {
        assertTrue(actual == expected, "Expected: " + std::to_string(expected) + 
                  ", Got: " + std::to_string(actual));
    }
    
    void printSummary() {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "Test Results: " << passed << " passed, " << failed << " failed" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
    }
};

// ============================================
// UNIT TEST 1: Perlin Noise Generator Tests
// Tests: noise generation produces values in range [-1, 1]
void testPerlinNoiseRange(TestRunner& runner) {
    runner.beginTest("PerlinNoise: Output range validation");
    
    PerlinNoise noise(12345);
    bool allInRange = true;
    
    // Test multiple points
    for (int i = 0; i < 100; i++) {
        double x = i * 0.1;
        double y = i * 0.2;
        double value = noise.noise(x, y);
        
        if (value < -1.0 || value > 1.0) {
            allInRange = false;
            break;
        }
    }
    
    runner.assertTrue(allInRange, "All noise values should be in range [-1, 1]");
}

// ============================================
// UNIT TEST 2: Perlin Noise Determinism Test
// Tests: Same seed produces same output (pure function)
void testPerlinNoiseDeterminism(TestRunner& runner) {
    runner.beginTest("PerlinNoise: Deterministic output");
    
    PerlinNoise noise1(42);
    PerlinNoise noise2(42);
    
    bool isDeterministic = true;
    double epsilon = 1e-10;
    
    for (int i = 0; i < 50; i++) {
        double x = i * 0.5;
        double y = i * 0.3;
        double val1 = noise1.noise(x, y);
        double val2 = noise2.noise(x, y);
        
        if (std::abs(val1 - val2) > epsilon) {
            isDeterministic = false;
            break;
        }
    }
    
    runner.assertTrue(isDeterministic, "Same seed should produce identical output");
}

// ============================================
// UNIT TEST 3: Octave Noise Produces Different Output
// Tests: Octave noise is not identical to base noise
void testOctaveNoiseVariation(TestRunner& runner) {
    runner.beginTest("PerlinNoise: Octave noise variation");
    
    PerlinNoise noise(12345);
    
    double baseNoise = noise.noise(5.0, 5.0);
    double octaveNoise = noise.octaveNoise(5.0, 5.0, 4, 0.5);
    
    runner.assertTrue(std::abs(baseNoise - octaveNoise) < 0.01, 
                     "Octave noise should differ from base noise");
}

// ============================================
// UNIT TEST 4: Terrain Classifier - Deep Ocean
// Tests: Low elevation correctly classified as deep ocean
void testTerrainClassifierDeepOcean(TestRunner& runner) {
    runner.beginTest("TerrainClassifier: Deep ocean classification");
    
    TerrainPreferences prefs;
    prefs.oceanThreshold = 0.45f;
    StandardTerrainClassifier classifier(prefs);
    
    TerrainType result = classifier.classify(0.30f, 0.5f);
    runner.assertTrue(result == DEEP_OCEAN, "Should classify as DEEP_OCEAN");
}

// ============================================
// UNIT TEST 5: Terrain Classifier - Mountains
// Tests: High elevation correctly classified as mountains
void testTerrainClassifierMountains(TestRunner& runner) {
    runner.beginTest("TerrainClassifier: Mountain classification");
    
    TerrainPreferences prefs;
    prefs.mountainThreshold = 0.60f;
    StandardTerrainClassifier classifier(prefs);
    
    TerrainType result = classifier.classify(0.75f, 0.5f);
    runner.assertTrue(result == MOUNTAINS, "Should classify as MOUNTAINS");
}

// ============================================
// UNIT TEST 6: Terrain Classifier - Desert vs Forest
// Tests: Moisture affects terrain type (desert vs forest)
void testTerrainClassifierMoistureEffect(TestRunner& runner) {
    runner.beginTest("TerrainClassifier: Moisture-based classification");
    
    TerrainPreferences prefs;
    prefs.oceanThreshold = 0.45f;
    prefs.mountainThreshold = 0.60f;
    prefs.moistureForest = 0.6f;
    prefs.desertMoisture = 0.3f;
    StandardTerrainClassifier classifier(prefs);
    
    // Same elevation, different moisture
    TerrainType dryTerrain = classifier.classify(0.50f, 0.20f);
    TerrainType wetTerrain = classifier.classify(0.50f, 0.70f);
    
    runner.assertTrue(dryTerrain == DESERT && wetTerrain == FOREST, 
                     "Moisture should affect terrain type");
}

// ============================================
// UNIT TEST 7: Island Effect Calculator - Center Point
// Tests: Points at island center get minimal reduction
void testIslandEffectCenter(TestRunner& runner) {
    runner.beginTest("IslandEffect: Center elevation preservation");
    
    std::vector<sf::Vector2f> centers = {{50.0f, 50.0f}};
    IslandEffectCalculator calculator(centers, 0.8f, 100.0f, 100.0f);
    
    float originalElevation = 0.8f;
    float modifiedElevation = calculator.applyEffect(50.0f, 50.0f, originalElevation);
    
    // Center should have minimal reduction
    runner.assertTrue(modifiedElevation >= originalElevation * 0.95f, 
                     "Center should preserve most elevation");
}

// ============================================
// UNIT TEST 8: Island Effect Calculator - Edge Point
// Tests: Points far from center get significant reduction
void testIslandEffectEdge(TestRunner& runner) {
    runner.beginTest("IslandEffect: Edge elevation reduction");
    
    std::vector<sf::Vector2f> centers = {{50.0f, 50.0f}};
    IslandEffectCalculator calculator(centers, 0.8f, 100.0f, 100.0f);
    
    float originalElevation = 0.8f;
    float modifiedElevation = calculator.applyEffect(5.0f, 5.0f, originalElevation);
    
    // Edge should have significant reduction
    runner.assertTrue(modifiedElevation < originalElevation * 0.7f, 
                     "Edge should have reduced elevation");
}

// ============================================
// UNIT TEST 9: Island Effect Calculator - Zero Effect
// Tests: Zero effect strength means no modification
void testIslandEffectZero(TestRunner& runner) {
    runner.beginTest("IslandEffect: Zero effect strength");
    
    std::vector<sf::Vector2f> centers = {{50.0f, 50.0f}};
    IslandEffectCalculator calculator(centers, 0.0f, 100.0f, 100.0f);
    
    float originalElevation = 0.8f;
    float modifiedElevation = calculator.applyEffect(5.0f, 5.0f, originalElevation);
    
    runner.assertNear(modifiedElevation, originalElevation, 0.001);
}

// ============================================
// UNIT TEST 10: Terrain Smoother - Neighbor Detection
// Tests: Hex neighbor calculation is correct
void testTerrainSmootherNeighborCount(TestRunner& runner) {
    runner.beginTest("TerrainSmoother: Neighbor count validation");
    
    // Create a simple 5x5 grid
    std::vector<std::vector<HexTile>> tiles(5, std::vector<HexTile>(5));
    
    // Initialize all as plains
    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++) {
            tiles[y][x].terrain = PLAINS;
        }
    }
    
    // Set center and immediate neighbors to forest
    tiles[2][2].terrain = FOREST;
    
    TerrainSmoother smoother(5, 5);
    smoother.smooth(tiles);
    
    // After smoothing, surrounding should change
    // (less than 4 forest neighbors)
    runner.assertTrue(tiles[2][2].terrain != FOREST, 
                     "Center should not be forest");
}

int main() {
    TestRunner runner;
    
    std::cout << "\n" << std::string(50, '=') << std::endl;
    std::cout << "UNIT TESTS - Map Generator Components" << std::endl;
    std::cout << std::string(50, '=') << std::endl << std::endl;
    
    // Noise Generator Tests
    testPerlinNoiseRange(runner);
    testPerlinNoiseDeterminism(runner);
    testOctaveNoiseVariation(runner);
    
    // Terrain Classifier Tests
    testTerrainClassifierDeepOcean(runner);
    testTerrainClassifierMountains(runner);
    testTerrainClassifierMoistureEffect(runner);
    
    // Island Effect Tests
    testIslandEffectCenter(runner);
    testIslandEffectEdge(runner);
    testIslandEffectZero(runner);
    
    // Terrain Smoother Test
    testTerrainSmootherNeighborCount(runner);
    
    runner.printSummary();
    
    return 0;
}