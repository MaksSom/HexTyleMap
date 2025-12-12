#ifndef PROCEDURAL_GENERATOR_H
#define PROCEDURAL_GENERATOR_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <cmath>
#include <memory>
#include <iostream>
#include <algorithm>

using namespace std;
using namespace sf;

struct TileAssets {
    vector<Texture> treeTextures;
    vector<Texture> mountainTextures;
    vector<Texture> hillTextures;
};

struct TileLayers {
    shared_ptr<Texture> ground;
    shared_ptr<Texture> object;
};

class ProceduralTileGenerator {
private:
    TileAssets assets;
    float hexSize;
    const float PI = 3.14159265359f;

    ConvexShape createHexShape(float size, Color fillColor, Color outlineColor = Color::Transparent) {
        ConvexShape hex;
        hex.setPointCount(6);
        for (int i = 0; i < 6; i++) {
            float angle_deg = 60.f * i - 30.f;
            float angle_rad = PI / 180.f * angle_deg;
            hex.setPoint(i, Vector2f(
                size + size * cos(angle_rad),
                size + size * sin(angle_rad)
            ));
        }
        hex.setFillColor(fillColor);
        hex.setOutlineThickness(0.0f); 
        hex.setOutlineColor(outlineColor);
        hex.setPosition(Vector2f(0.f, 0.f)); 
        return hex;
    }

    bool isInsideHex(float x, float y, float centerX, float centerY, float radius) {
        float dx = std::abs(x - centerX);
        float dy = std::abs(y - centerY);
        
        float r = radius * 0.95f; 

        if (dx > r * 0.866f) return false;

        if (dx * 0.577f + dy > r) return false;

        return true;
    }

    // Generic pixel drawer for reusing code
    void drawPixelPattern(RenderTarget& target, float x, float y, float size, Color color) {
        RectangleShape pixel(Vector2f(size, size));
        pixel.setFillColor(color);
        pixel.setPosition(Vector2f(x, y));
        target.draw(pixel);
    }

    TileLayers createLayers(sf::RenderTexture& groundTex, sf::RenderTexture& objectTex) {
        groundTex.display();
        objectTex.display();
        
        auto g = std::make_shared<sf::Texture>(groundTex.getTexture());
        auto o = std::make_shared<sf::Texture>(objectTex.getTexture());
        
        g->setSmooth(true);
        o->setSmooth(true);
        
        return {g, o};
    }

public:
    ProceduralTileGenerator(float size) : hexSize(size) {}

    bool loadAssets() {
        bool success = true;
        // 1. Load Trees
        for (int i = 1; i <= 3; i++) {
            Texture tex;
            string path = "image_parts/trees/tree" + to_string(i) + ".png";
            tex.setSmooth(true);
            if (tex.loadFromFile(path)) {
                assets.treeTextures.push_back(move(tex));
            }
        }

        // 2. Load Mountains (NEW)
        // Make sure your folder is named "mountains" (or change this string)
        for (int i = 1; i <= 3; i++) {
            Texture tex;
            string path = "image_parts/mountains/mountain" + to_string(i) + ".png";
            tex.setSmooth(true);
            if (tex.loadFromFile(path)) {
                assets.mountainTextures.push_back(move(tex));
                cout << "Loaded: " << path << endl;
            } else {
                cout << "Warning: Failed to load asset: " << path << endl;
            }
        }

        // 3. Load Hills (NEW)
        for (int i = 1; i <= 4; i++) {
            Texture tex;
            string path = "image_parts/hills/hill" + to_string(i) + ".png";
            tex.setSmooth(true);
            if (tex.loadFromFile(path)) {
                assets.hillTextures.push_back(move(tex));
                cout << "Loaded: " << path << endl;
            } else {
                cout << "Warning: Failed to load asset: " << path << endl;
            }
        }
        
        return success;
    }

    // ==========================================================
    // 1. FOREST GENERATOR (Your existing code)
    // ==========================================================
    TileLayers generateForestTile(unsigned int tileSeed) {
        int canvasSize = static_cast<int>(hexSize * 2.5f);
        float centerX = canvasSize / 2.0f;
        float centerY = canvasSize / 2.0f;
        
        // 1. Setup Two Layers
        RenderTexture groundTex;
        groundTex.resize(Vector2u(canvasSize, canvasSize));
        groundTex.clear(Color::Transparent);

        RenderTexture objectTex;
        objectTex.resize(Vector2u(canvasSize, canvasSize));
        objectTex.clear(Color::Transparent);

        mt19937 rng(tileSeed);
        
        Color forestColor(26, 48, 36);      
        Color grassColor(45, 79, 56);       
        Color borderColor(13, 24, 18); // Added border color back to match style

        // --- DRAW GROUND LAYER ---
        
        // 1. Background Hex
        ConvexShape hex = createHexShape(hexSize, forestColor, borderColor);
        hex.setPosition(Vector2f(centerX - hexSize, centerY - hexSize));
        groundTex.draw(hex);

        float s = 1.5f; 
        RectangleShape pixel(Vector2f(s, s));

        // 2. Grass (V-Shape) - Draws on Ground
        uniform_int_distribution<int> grassCountDist(50, 80); 
        uniform_real_distribution<float> posDist(-hexSize, hexSize);
        uniform_int_distribution<int> grassVariant(3, 5); 

        int grassCount = grassCountDist(rng);
        pixel.setFillColor(grassColor);

        for (int i = 0; i < grassCount; i++) {
            float x = centerX + posDist(rng);
            float y = centerY + posDist(rng);
            
            if (isInsideHex(x, y, centerX, centerY, hexSize)) {
                int variant = grassVariant(rng);
                
                // Base
                pixel.setPosition(Vector2f(x, y)); groundTex.draw(pixel);
                // V-Shape
                pixel.setPosition(Vector2f(x - s, y - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x + s, y - s)); groundTex.draw(pixel);
                // Extensions
                if (variant >= 4) { pixel.setPosition(Vector2f(x - 2*s, y - 2*s)); groundTex.draw(pixel); }
                if (variant == 5) { pixel.setPosition(Vector2f(x + 2*s, y - 2*s)); groundTex.draw(pixel); }
            }
        }

        // 3. Flowers - Draws on Ground
        uniform_int_distribution<int> flowerCountDist(0, 3); 
        uniform_int_distribution<int> colorPicker(0, 3);
        vector<Color> flowerColors = {
            Color(240, 240, 240), Color(255, 215, 0),   
            Color(255, 100, 100), Color(200, 180, 255)
        };

        int flowerCount = flowerCountDist(rng);
        for (int i = 0; i < flowerCount; i++) {
            float x = centerX + posDist(rng);
            float y = centerY + posDist(rng);
            
            if (isInsideHex(x, y, centerX, centerY, hexSize)) {
                pixel.setFillColor(flowerColors[colorPicker(rng)]);
                // Cross Shape
                pixel.setPosition(Vector2f(x, y)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x, y - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x, y + s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x - s, y)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x + s, y)); groundTex.draw(pixel);
            }
        }

        // --- DRAW OBJECT LAYER ---

        if (!assets.treeTextures.empty()) {
            uniform_int_distribution<int> countDist(8, 15);
            uniform_int_distribution<int> texDist(0, assets.treeTextures.size() - 1);
            uniform_real_distribution<float> sizeVariationDist(0.85f, 1.15f); 
            uniform_real_distribution<float> angleDist(0, 2 * PI);
            uniform_real_distribution<float> distDist(0, hexSize * 0.8f);

            int treeCount = countDist(rng);
            vector<Sprite> trees;
            float minSeparation = hexSize * 0.35f; 

            for (int i = 0; i < treeCount; i++) {
                Sprite sprite(assets.treeTextures[texDist(rng)]);
                Vector2u texSize = sprite.getTexture().getSize();
                
                float targetPixelSize = hexSize * 0.5f; 
                float baseScale = targetPixelSize / static_cast<float>(max(texSize.x, texSize.y));
                float finalScale = baseScale * sizeVariationDist(rng);
                
                sprite.setScale(Vector2f(finalScale, finalScale));
                sprite.setOrigin(Vector2f(texSize.x / 2.0f, static_cast<float>(texSize.y))); 

                bool validPosition = false;
                float x = 0, y = 0;
                
                for (int attempt = 0; attempt < 10; attempt++) {
                    float angle = angleDist(rng);
                    float dist = distDist(rng);
                    x = centerX + dist * cos(angle);
                    y = centerY + dist * sin(angle);
                    
                    bool tooClose = false;
                    for (const auto& existing : trees) {
                        float dx = existing.getPosition().x - x;
                        float dy = existing.getPosition().y - y;
                        if (sqrt(dx*dx + dy*dy) < minSeparation) { tooClose = true; break; }
                    }
                    if (!tooClose) { validPosition = true; break; }
                }
                
                if (validPosition) { 
                    sprite.setPosition(Vector2f(x, y)); 
                    trees.push_back(sprite); 
                }
            }
            
            // Sort trees by Y for depth within the tile
            sort(trees.begin(), trees.end(), [](const Sprite& a, const Sprite& b) {
                return a.getPosition().y < b.getPosition().y;
            });
            
            for (const auto& tree : trees) {
                objectTex.draw(tree); // Draw to Object Layer
            }
        }

        // Return combined layers
        return createLayers(groundTex, objectTex);
    }

    // ==========================================================
    // 2. DESERT GENERATOR
    // ==========================================================
    TileLayers generateDesertTile(unsigned int tileSeed) {
        int canvasSize = static_cast<int>(hexSize * 2.5f);
        float centerX = canvasSize / 2.0f;
        float centerY = canvasSize / 2.0f;
        
        // 1. Setup Layers
        RenderTexture groundTex;
        groundTex.resize(Vector2u(canvasSize, canvasSize));
        groundTex.clear(Color::Transparent);

        RenderTexture objectTex;
        objectTex.resize(Vector2u(canvasSize, canvasSize));
        objectTex.clear(Color::Transparent);

        mt19937 rng(tileSeed);

        // Colors
        Color goldenSand(245, 200, 100);
        Color gritColor(180, 140, 60); 
        Color borderColor(200, 160, 60);

        // --- DRAW GROUND LAYER ---
        
        // 1. Base Hexagon
        ConvexShape hex = createHexShape(hexSize, goldenSand, borderColor);
        hex.setPosition(Vector2f(centerX - hexSize, centerY - hexSize));
        groundTex.draw(hex);
        
        // 2. HEAVY NOISE
        uniform_int_distribution<int> noiseCountDist(1200, 1800);
        uniform_real_distribution<float> posDist(-hexSize, hexSize);
        
        int noiseCount = noiseCountDist(rng);
        
        float s = 1.5f; // Pixel size
        RectangleShape pixel(Vector2f(s, s));
        pixel.setFillColor(gritColor);
        
        for(int i = 0; i < noiseCount; i++) {
             float x = centerX + posDist(rng);
             float y = centerY + posDist(rng);
             
             if(isInsideHex(x, y, centerX, centerY, hexSize)) {
                 pixel.setPosition(Vector2f(x, y));
                 groundTex.draw(pixel);
             }
        }
        
        // --- DRAW OBJECT LAYER ---
        // (Empty)

        return createLayers(groundTex, objectTex);
    }

    // ==========================================================
    // 3. MOUNTAIN GENERATOR
    // ==========================================================
    TileLayers generateMountainTile(unsigned int tileSeed) {
        int canvasSize = static_cast<int>(hexSize * 2.5f);
        float centerX = canvasSize / 2.0f;
        float centerY = canvasSize / 2.0f;
        
        // 1. Create TWO render textures
        RenderTexture groundTex;
        groundTex.resize(Vector2u(canvasSize, canvasSize));
        groundTex.clear(Color::Transparent);

        RenderTexture objectTex;
        objectTex.resize(Vector2u(canvasSize, canvasSize));
        objectTex.clear(Color::Transparent);

        mt19937 rng(tileSeed);
        
        Color baseColor(105, 105, 105); 
        Color borderColor(80, 80, 80);

        ConvexShape hex = createHexShape(hexSize, baseColor, borderColor);
        hex.setPosition(Vector2f(centerX - hexSize, centerY - hexSize));
        
        // DRAW GROUND ON GROUND TEXTURE
        groundTex.draw(hex);

        if (!assets.mountainTextures.empty()) {
            uniform_int_distribution<int> countDist(100, 101); 
            uniform_int_distribution<int> texDist(0, assets.mountainTextures.size() - 1);
            uniform_real_distribution<float> randomScaleVar(0.95f, 1.05f); 
            uniform_real_distribution<float> angleDist(0, 2 * PI);
            uniform_real_distribution<float> distDist(0, hexSize * 1.0f); 

            int mountCount = countDist(rng);
            vector<Sprite> mountains;
            
            float minSeparation = hexSize * 0.24f; 
            int maxAttempts = 30;

            for (int i = 0; i < mountCount; i++) {
                Sprite sprite(assets.mountainTextures[texDist(rng)]);
                Vector2u texSize = sprite.getTexture().getSize();
                
                bool validPosition = false;
                float x = 0, y = 0;
                float distFromCenter = 0;

                for (int attempt = 0; attempt < maxAttempts; attempt++) {
                    float angle = angleDist(rng);
                    float dist = distDist(rng);
                    
                    float testX = centerX + dist * cos(angle);
                    float testY = centerY + dist * sin(angle) + (hexSize * 0.35f);
                    
                    float dx = testX - centerX;
                    float dy = testY - centerY; 

                    if (abs(dx) > hexSize * 0.75f) continue;

                    if (dy > 0) {
                        if ((abs(dx) * 0.577f + dy) > (hexSize * 0.95f)) continue;
                    }

                    if (dy < -hexSize * 0.9f) continue;

                    bool tooClose = false;
                    for (const auto& existing : mountains) {
                        float ex = existing.getPosition().x;
                        float ey = existing.getPosition().y;
                        if ((pow(ex - testX, 2) + pow(ey - testY, 2)) < (minSeparation * minSeparation)) {
                            tooClose = true;
                            break;
                        }
                    }

                    if (!tooClose) {
                        validPosition = true;
                        x = testX;
                        y = testY;
                        float dy_center = y - centerY;
                        distFromCenter = sqrt(dx*dx + dy_center*dy_center);
                        break;
                    }
                }

                if (validPosition) {
                    float normalizedDist = min(1.0f, distFromCenter / (hexSize * 0.95f));
                    float positionFactor = 1.0f - (normalizedDist * 0.15f); 

                    float targetPixelSize = hexSize * 0.9f; 
                    float baseScale = targetPixelSize / static_cast<float>(max(texSize.x, texSize.y));
                    
                    float finalScale = baseScale * randomScaleVar(rng) * positionFactor * 0.7f;
                    
                    sprite.setScale(Vector2f(finalScale, finalScale));
                    sprite.setOrigin(Vector2f(texSize.x / 2.0f, static_cast<float>(texSize.y))); 
                    sprite.setPosition(Vector2f(x, y));
                    
                    mountains.push_back(sprite);
                }
            }

            sort(mountains.begin(), mountains.end(), [](const Sprite& a, const Sprite& b) {
                return a.getPosition().y < b.getPosition().y;
            });

            // DRAW MOUNTAINS ON OBJECT TEXTURE
            for (const auto& m : mountains) {
                objectTex.draw(m);
            }
        }

        // Return the pair of layers
        return createLayers(groundTex, objectTex);
    }
    
    // ==========================================================
    // 4. HILLS GENERATOR (Constrained / No Edge Spawning)
    // ==========================================================
    TileLayers generateHillsTile(unsigned int tileSeed) {
        int canvasSize = static_cast<int>(hexSize * 2.5f);
        float centerX = canvasSize / 2.0f;
        float centerY = canvasSize / 2.0f;
        
        // 1. Setup Layers
        RenderTexture groundTex;
        groundTex.resize(Vector2u(canvasSize, canvasSize));
        groundTex.clear(Color::Transparent);

        RenderTexture objectTex;
        objectTex.resize(Vector2u(canvasSize, canvasSize));
        objectTex.clear(Color::Transparent);

        mt19937 rng(tileSeed);
        
        Color hillsColor(81, 160, 43);      
        Color grassColor(101, 180, 63);
        Color borderColor(60, 130, 30); 

        // --- DRAW GROUND LAYER ---
        ConvexShape hex = createHexShape(hexSize, hillsColor, borderColor);
        hex.setPosition(Vector2f(centerX - hexSize, centerY - hexSize));
        groundTex.draw(hex);

        float s = 1.5f; 
        RectangleShape pixel(Vector2f(s, s));

        // Ground Texture (Grass Tufts)
        uniform_int_distribution<int> grassCountDist(60, 90); 
        uniform_real_distribution<float> posDist(-hexSize, hexSize);
        uniform_int_distribution<int> grassVariant(3, 5); 

        int grassCount = grassCountDist(rng);
        pixel.setFillColor(grassColor);

        for (int i = 0; i < grassCount; i++) {
            float x = centerX + posDist(rng);
            float y = centerY + posDist(rng);
            
            if (isInsideHex(x, y, centerX, centerY, hexSize)) {
                int variant = grassVariant(rng);
                pixel.setPosition(Vector2f(x, y)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x - s, y - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x + s, y - s)); groundTex.draw(pixel);
                if (variant >= 4) { pixel.setPosition(Vector2f(x - 2*s, y - 2*s)); groundTex.draw(pixel); }
                if (variant == 5) { pixel.setPosition(Vector2f(x + 2*s, y - 2*s)); groundTex.draw(pixel); }
            }
        }
        
        // Rare Flowers
        if (rng() % 3 == 0) {
            pixel.setFillColor(Color(255, 255, 200)); 
            float fx = centerX + posDist(rng);
            float fy = centerY + posDist(rng);
            if (isInsideHex(fx, fy, centerX, centerY, hexSize)) {
                pixel.setPosition(Vector2f(fx, fy)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(fx - s, fy - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(fx + s, fy - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(fx - s, fy + s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(fx + s, fy + s)); groundTex.draw(pixel);
            }
        }

        // --- DRAW OBJECT LAYER ---

        if (!assets.hillTextures.empty()) {
            uniform_int_distribution<int> countDist(10, 15);
            uniform_int_distribution<int> texDist(0, assets.hillTextures.size() - 1);
            uniform_real_distribution<float> sizeVariationDist(0.9f, 1.2f); 
            
            uniform_real_distribution<float> angleDist(0, 2 * PI);
            //spawn radius 0.55f 
            uniform_real_distribution<float> distDist(0, hexSize * 0.55f);

            int hillCount = countDist(rng);
            vector<Sprite> hills;
            
            float minSeparation = hexSize * 0.4f; 

            for (int i = 0; i < hillCount; i++) {
                Sprite sprite(assets.hillTextures[texDist(rng)]);
                Vector2u texSize = sprite.getTexture().getSize();
                
                float targetPixelSize = hexSize * 0.6f; 
                float baseScale = targetPixelSize / static_cast<float>(max(texSize.x, texSize.y));
                float finalScale = baseScale * sizeVariationDist(rng);
                
                sprite.setScale(Vector2f(finalScale, finalScale));
                sprite.setOrigin(Vector2f(texSize.x / 2.0f, static_cast<float>(texSize.y))); 

                bool validPosition = false;
                float x = 0, y = 0;
                
                for (int attempt = 0; attempt < 15; attempt++) {
                    float angle = angleDist(rng);
                    float dist = distDist(rng);
                    x = centerX + dist * cos(angle);
                    y = centerY + dist * sin(angle) + (hexSize * 0.1f);
                    
                    // Must be inside inner 60% of hex
                    if (!isInsideHex(x, y, centerX, centerY, hexSize * 0.6f)) {
                        continue;
                    }

                    bool tooClose = false;
                    for (const auto& existing : hills) {
                        float dx = existing.getPosition().x - x;
                        float dy = existing.getPosition().y - y;
                        if (sqrt(dx*dx + dy*dy) < minSeparation) { tooClose = true; break; }
                    }
                    if (!tooClose) { validPosition = true; break; }
                }
                
                if (validPosition) { 
                    sprite.setPosition(Vector2f(x, y)); 
                    hills.push_back(sprite); 
                }
            }
            
            sort(hills.begin(), hills.end(), [](const Sprite& a, const Sprite& b) {
                return a.getPosition().y < b.getPosition().y;
            });
            
            for (const auto& hill : hills) {
                objectTex.draw(hill);
            }
        }

        return createLayers(groundTex, objectTex);
    }
    
    // ==========================================================
    // 5. BEACH GENERATOR
    // ==========================================================
    TileLayers generateBeachTile(unsigned int tileSeed) {
        int canvasSize = static_cast<int>(hexSize * 2.5f);
        float centerX = canvasSize / 2.0f;
        float centerY = canvasSize / 2.0f;
        
        // 1. Setup Layers
        RenderTexture groundTex;
        groundTex.resize(Vector2u(canvasSize, canvasSize));
        groundTex.clear(Color::Transparent);

        RenderTexture objectTex;
        objectTex.resize(Vector2u(canvasSize, canvasSize));
        objectTex.clear(Color::Transparent);

        mt19937 rng(tileSeed);

        // Colors
        Color sandColor(238, 214, 175);
        Color noiseColor(210, 180, 140);
        Color borderColor(200, 180, 150);

        ConvexShape hex = createHexShape(hexSize, sandColor, borderColor);
        hex.setPosition(Vector2f(centerX - hexSize, centerY - hexSize));
        groundTex.draw(hex);
        
        float s = 1.5f;
        RectangleShape pixel(Vector2f(s, s));
        pixel.setFillColor(noiseColor);
        
        // High count for fine texture (200-300 grains)
        uniform_int_distribution<int> noiseCountDist(500, 600);
        uniform_real_distribution<float> posDist(-hexSize, hexSize);
        
        int noiseCount = noiseCountDist(rng);
        
        for(int i = 0; i < noiseCount; i++) {
             float x = centerX + posDist(rng);
             float y = centerY + posDist(rng);
             
             // Simple check: Is it inside the hex?
             if(isInsideHex(x, y, centerX, centerY, hexSize)) {
                 pixel.setPosition(Vector2f(x, y));
                 groundTex.draw(pixel);
             }
        }
        

        return createLayers(groundTex, objectTex);
    }

    // ==========================================================
    // 6. PLAINS GENERATOR
    // ==========================================================
    TileLayers generatePlainsTile(unsigned int tileSeed) {
        int canvasSize = static_cast<int>(hexSize * 2.5f);
        float centerX = canvasSize / 2.0f;
        float centerY = canvasSize / 2.0f;
        
        RenderTexture groundTex;
        groundTex.resize(Vector2u(canvasSize, canvasSize));
        groundTex.clear(Color::Transparent);

        RenderTexture objectTex;
        objectTex.resize(Vector2u(canvasSize, canvasSize));
        objectTex.clear(Color::Transparent);

        mt19937 rng(tileSeed);
        
        Color plainsColor(60, 126, 38);      
        Color grassColor(80, 160, 60); 
        Color borderColor(45, 100, 30); 

        ConvexShape hex = createHexShape(hexSize, plainsColor, borderColor);
        hex.setPosition(Vector2f(centerX - hexSize, centerY - hexSize));
        groundTex.draw(hex);

        float s = 1.5f; 
        RectangleShape pixel(Vector2f(s, s));

        // Grass (100-150 patches)
        uniform_int_distribution<int> grassCountDist(100, 150); 
        uniform_real_distribution<float> posDist(-hexSize, hexSize);
        uniform_int_distribution<int> grassVariant(3, 5); 

        int grassCount = grassCountDist(rng);
        pixel.setFillColor(grassColor);

        for (int i = 0; i < grassCount; i++) {
            float x = centerX + posDist(rng);
            float y = centerY + posDist(rng);
            
            if (isInsideHex(x, y, centerX, centerY, hexSize)) {
                int variant = grassVariant(rng);
                pixel.setPosition(Vector2f(x, y)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x - s, y - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x + s, y - s)); groundTex.draw(pixel);
                if (variant >= 4) { pixel.setPosition(Vector2f(x - 2*s, y - 2*s)); groundTex.draw(pixel); }
                if (variant == 5) { pixel.setPosition(Vector2f(x + 2*s, y - 2*s)); groundTex.draw(pixel); }
            }
        }

        // Flowers (10-25 patches)
        uniform_int_distribution<int> flowerCountDist(10, 25); 
        uniform_int_distribution<int> colorPicker(0, 4); 
        vector<Color> flowerColors = {
            Color(255, 255, 240), Color(255, 220, 0),   
            Color(255, 150, 150), Color(200, 160, 255), 
            Color(255, 100, 50)
        };

        int flowerCount = flowerCountDist(rng);
        for (int i = 0; i < flowerCount; i++) {
            float x = centerX + posDist(rng);
            float y = centerY + posDist(rng);
            
            if (isInsideHex(x, y, centerX, centerY, hexSize)) {
                pixel.setFillColor(flowerColors[colorPicker(rng)]);
                pixel.setPosition(Vector2f(x, y)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x, y - s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x, y + s)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x - s, y)); groundTex.draw(pixel);
                pixel.setPosition(Vector2f(x + s, y)); groundTex.draw(pixel);
            }
        }

        // --- OBJECT LAYER ---

        if (!assets.treeTextures.empty()) {
            uniform_int_distribution<int> probDist(0, 99);
            int roll = probDist(rng);
            int treeCount = 0;

            if (roll < 70) {
                treeCount = 0;
            } else if (roll < 95) {
                treeCount = 1;
            } else {
                treeCount = 2;
            }

            uniform_int_distribution<int> texDist(0, assets.treeTextures.size() - 1);
            uniform_real_distribution<float> sizeVariationDist(0.8f, 1.0f); 
            uniform_real_distribution<float> angleDist(0, 2 * PI);
            uniform_real_distribution<float> distDist(0, hexSize * 0.8f);
            
            vector<Sprite> trees;
            float minSeparation = hexSize * 0.2f; 

            for (int i = 0; i < treeCount; i++) {
                Sprite sprite(assets.treeTextures[texDist(rng)]);
                Vector2u texSize = sprite.getTexture().getSize();
                
                float targetPixelSize = hexSize * 0.3f; 
                float baseScale = targetPixelSize / static_cast<float>(max(texSize.x, texSize.y));
                float finalScale = baseScale * sizeVariationDist(rng);
                
                sprite.setScale(Vector2f(finalScale, finalScale));
                sprite.setOrigin(Vector2f(texSize.x / 2.0f, static_cast<float>(texSize.y))); 

                bool validPosition = false;
                float x = 0, y = 0;
                
                for (int attempt = 0; attempt < 10; attempt++) {
                    float angle = angleDist(rng);
                    float dist = distDist(rng);
                    x = centerX + dist * cos(angle);
                    y = centerY + dist * sin(angle);
                    
                    bool tooClose = false;
                    for (const auto& existing : trees) {
                        float dx = existing.getPosition().x - x;
                        float dy = existing.getPosition().y - y;
                        if (sqrt(dx*dx + dy*dy) < minSeparation) { tooClose = true; break; }
                    }
                    if (!tooClose) { validPosition = true; break; }
                }
                
                if (validPosition) { 
                    sprite.setPosition(Vector2f(x, y)); 
                    trees.push_back(sprite); 
                }
            }
            
            sort(trees.begin(), trees.end(), [](const Sprite& a, const Sprite& b) {
                return a.getPosition().y < b.getPosition().y;
            });
            
            for (const auto& tree : trees) {
                objectTex.draw(tree);
            }
        }

        return createLayers(groundTex, objectTex);
    }

};

#endif