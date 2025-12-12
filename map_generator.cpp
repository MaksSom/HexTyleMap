#include <SFML/Graphics.hpp>
#include <random>
#include <vector>
#include <string>
#include <map>
#include <optional>
#include <filesystem>
#include <iostream>
#include <memory>
#include <algorithm>
#include <cctype>
#include <cmath>      

#include "terrain_types.h"
#include "noise_generator.h"
#include "terrain_classifier.h"
#include "island_effect_calculator.h"
#include "terrain_smoother.h"
#include "procedural_generator.h"

using namespace std;
using namespace sf;

enum MapStyle {
    STYLE_STANDARD,
    STYLE_MOUNTAINS,
    STYLE_DRY,
    STYLE_WATER,
    STYLE_FOREST,
    TWO_ISLANDS,
    FOUR_ISLANDS
};

TerrainPreferences getStylePreferences(MapStyle style) {
    TerrainPreferences p;
    p.oceanThreshold = 0.45f;    
    p.mountainThreshold = 0.60f; 
    p.moistureForest = 0.6f;
    p.desertMoisture = 0.3f;
    p.islandEffect = 0.8f;
    p.numIslands = 1;

    switch (style) {
        case STYLE_MOUNTAINS:
            p.mountainThreshold = 0.50f;
            p.oceanThreshold = 0.35f;
            p.islandEffect = 0.3f;
            break;
        case STYLE_DRY:
            p.desertMoisture = 0.55f;    
            p.moistureForest = 0.85f;    
            p.oceanThreshold = 0.35f;   
            p.islandEffect = 0.3f; 
            break;
        case STYLE_WATER:
            p.oceanThreshold = 0.60f;
            p.mountainThreshold = 0.85f;
            p.numIslands = 10;      
            break;
        case STYLE_FOREST:
            p.moistureForest = 0.40f;    
            p.desertMoisture = 0.10f;    
            p.islandEffect = 0.3f;
            break;
        case TWO_ISLANDS:
            p.numIslands = 2;
            p.islandEffect = 0.9f;
            p.oceanThreshold = 0.55f;
            p.mountainThreshold = 0.75f;
            break;
        case FOUR_ISLANDS:
            p.numIslands = 4;
            p.islandEffect = 0.95f;
            p.oceanThreshold = 0.55f;
            p.mountainThreshold = 0.75f;
            break;
        default:
            p.islandEffect = 0.3f;
            p.oceanThreshold = 0.45f;
            break;
    }
    return p;
}


class TextureManager {
private:
    map<TerrainType, vector<Texture>> textures;
    mt19937 rng;
    
    string getTerrainFolderName(TerrainType type) {
        switch (type) {
            case DEEP_OCEAN: return "deep_ocean";
            case SHALLOW_WATER: return "shallow_water";
            case BEACH: return "beach";
            case PLAINS: return "plains";
            case FOREST: return "forest";
            case HILLS: return "hills";
            case MOUNTAINS: return "mountains";
            case DESERT: return "desert";
            default: return "";
        }
    }
    
public:
    TextureManager(unsigned int seed) : rng(seed) {}
    
    bool loadTextures() {
        namespace fs = filesystem;
        
        vector<TerrainType> terrainTypes = {
            DEEP_OCEAN, SHALLOW_WATER, BEACH, PLAINS, 
            FOREST, HILLS, MOUNTAINS, DESERT
        };
        
        for (TerrainType type : terrainTypes) {
            string folderName = getTerrainFolderName(type);
            string folderPath = "images/" + folderName;
            
            if (!fs::exists(folderPath) || !fs::is_directory(folderPath)) {
                cout << "Warning: Folder not found: " << folderPath << endl;
                continue;
            }
            
            int count = 0;
            for (const auto& entry : fs::directory_iterator(folderPath)) {
                if (count >= 3) break;
                
                if (entry.is_regular_file()) {
                    string ext = entry.path().extension().string();
                    transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                    
                    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
                        Texture texture;
                        if (texture.loadFromFile(entry.path().string())) {
                            textures[type].push_back(move(texture));
                            count++;
                            cout << "Loaded: " << entry.path().string() << endl;
                        }
                    }
                }
            }
        }
        
        return !textures.empty();
    }
    
    int getRandomVariant(TerrainType type) {
        if (textures[type].empty()) return 0;
        uniform_int_distribution<int> dist(0, textures[type].size() - 1);
        return dist(rng);
    }
    
    const Texture* getTexture(TerrainType type, int variant) {
        if (textures[type].empty()) return nullptr;
        if (variant >= textures[type].size()) variant = 0;
        return &textures[type][variant];
    }
    
    bool hasTexture(TerrainType type) {
        return !textures[type].empty();
    }
    
    Color getFallbackColor(TerrainType type) {
        switch (type) {
            case DEEP_OCEAN: return Color(15, 30, 80);
            case SHALLOW_WATER: return Color(30, 80, 150);
            case BEACH: return Color(238, 214, 175);
            case PLAINS: return Color(124, 252, 0);
            case FOREST: return Color(34, 139, 34);
            case HILLS: return Color(139, 90, 43);
            case MOUNTAINS: return Color(105, 105, 105);
            case DESERT: return Color(237, 201, 175);
            default: return Color::White;
        }
    }
};

class BeachGenerator {
private:
    int width;
    int height;
    unsigned int seed;
    float beachProbability;
    
    vector<pair<int, int>> getHexNeighbors(int x, int y) const {
        vector<pair<int, int>> neighbors;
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
    
    bool isWater(TerrainType t) const {
        return t == DEEP_OCEAN || t == SHALLOW_WATER;
    }
    
    bool isConvertibleLand(TerrainType t) const {
        return t == PLAINS || t == FOREST || t == DESERT || t == HILLS;
    }
    
public:
    BeachGenerator(int w, int h, unsigned int s, float probability = 0.7f)
        : width(w), height(h), seed(s), beachProbability(probability) {}
    
    void applyBeaches(vector<vector<HexTile>>& tiles, TextureManager& texManager) {
        mt19937 rng(seed + 4000);
        uniform_real_distribution<float> dist(0.0f, 1.0f);
        
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (isConvertibleLand(tiles[y][x].terrain)) {
                    auto neighbors = getHexNeighbors(x, y);
                    bool touchingWater = false;
                    
                    for (auto& n : neighbors) {
                        if (n.first >= 0 && n.first < width && 
                            n.second >= 0 && n.second < height) {
                            if (isWater(tiles[n.second][n.first].terrain)) {
                                touchingWater = true;
                                break;
                            }
                        }
                    }
                    
                    if (touchingWater && dist(rng) < beachProbability) {
                        tiles[y][x].terrain = BEACH;
                        tiles[y][x].imageVariant = texManager.getRandomVariant(BEACH);
                    }
                }
            }
        }
    }
};

class HexMap {
private:
    int width, height;
    vector<vector<HexTile>> tiles;
    float hexSize;
    unsigned int seed;
    TerrainPreferences prefs;
    TextureManager textureManager;
    map<int, TileLayers> proceduralLayers;
    
    unique_ptr<INoiseGenerator> elevationNoise;
    unique_ptr<INoiseGenerator> moistureNoise;
    unique_ptr<ITerrainClassifier> classifier;
    unique_ptr<IslandEffectCalculator> islandCalculator;
    unique_ptr<TerrainSmoother> terrainSmoother;
    unique_ptr<BeachGenerator> beachGenerator;
    shared_ptr<Texture> uniqueTexture;
    unique_ptr<ProceduralTileGenerator> proceduralGen;
    map<int, shared_ptr<Texture>> proceduralTextures;
    
    
    
public:
    HexMap(int w, int h, float size, unsigned int s, TerrainPreferences p) 
        : width(w), height(h), hexSize(size), seed(s), prefs(p), 
          textureManager(s) {
        
        tiles.resize(height, vector<HexTile>(width));
        
        // Dependency Injection
        elevationNoise = make_unique<PerlinNoise>(seed);
        moistureNoise = make_unique<PerlinNoise>(seed + 1000);
        classifier = make_unique<StandardTerrainClassifier>(prefs);
        terrainSmoother = make_unique<TerrainSmoother>(width, height);
        beachGenerator = make_unique<BeachGenerator>(width, height, seed);
        proceduralGen = make_unique<ProceduralTileGenerator>(hexSize);
        
        // Setup island centers
        vector<Vector2f> islandCenters;
        mt19937 rng(seed + 2000);
        uniform_real_distribution<float> distX(width * 0.2f, width * 0.8f);
        uniform_real_distribution<float> distY(height * 0.2f, height * 0.8f);
        
        if (prefs.numIslands == 1) {
            islandCenters.push_back(Vector2f(width / 2.0f, height / 2.0f));
        } else {
            for (int i = 0; i < prefs.numIslands; i++) {
                islandCenters.push_back(Vector2f(distX(rng), distY(rng)));
            }
        }
        
        islandCalculator = make_unique<IslandEffectCalculator>(
            islandCenters, prefs.islandEffect, width, height
        );

        proceduralGen = make_unique<ProceduralTileGenerator>(hexSize);
    }
    
    bool loadTextures() {
        bool standardLoaded = textureManager.loadTextures();
        bool proceduralLoaded = proceduralGen->loadAssets();
        return standardLoaded || proceduralLoaded;
    }
    
    void generate() {
        proceduralLayers.clear();
        proceduralTextures.clear();
        float scale = 0.05f;
        
        
        //Base Terrain
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                float xPos = x * hexSize * sqrt(3.0f) + 
                            (y % 2) * hexSize * sqrt(3.0f) / 2.0f;
                float yPos = y * hexSize * 1.5f;
                
                float elevation = elevationNoise->octaveNoise(x * scale, y * scale, 6, 0.5);
                float moisture = moistureNoise->octaveNoise(x * scale + 100, y * scale + 100, 4, 0.5);
                
                elevation = (elevation + 1.0f) / 2.0f;
                moisture = (moisture + 1.0f) / 2.0f;
                
                if (prefs.islandEffect > 0.0f) {
                    elevation = islandCalculator->applyEffect(x, y, elevation);
                }
                
                tiles[y][x].elevation = elevation;
                tiles[y][x].moisture = moisture;
                tiles[y][x].position = Vector2f(xPos, yPos);
                tiles[y][x].terrain = classifier->classify(elevation, moisture);
            }
        }
        
        //Apply Smoothing
        for (int i = 0; i < 2; i++) {
            terrainSmoother->smooth(tiles);
        }
        
        //Generate Beaches
        beachGenerator->applyBeaches(tiles, textureManager);

        
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                unsigned int tileSeed = seed + (x * 7919) + (y * 6367);

                // SWITCH ON TERRAIN TYPE
                switch(tiles[y][x].terrain) {
                    case FOREST:
                        proceduralLayers[y * width + x] = proceduralGen->generateForestTile(tileSeed);
                        break;
                    case DESERT:
                        proceduralLayers[y * width + x] = proceduralGen->generateDesertTile(tileSeed);
                        break;
                    case MOUNTAINS:
                        proceduralLayers[y * width + x] = proceduralGen->generateMountainTile(tileSeed);
                        break;
                    case HILLS:
                        proceduralLayers[y * width + x] = proceduralGen->generateHillsTile(tileSeed);
                        break;
                    case BEACH:
                        proceduralLayers[y * width + x] = proceduralGen->generateBeachTile(tileSeed);
                        break;
                    case PLAINS:
                        proceduralLayers[y * width + x] = proceduralGen->generatePlainsTile(tileSeed);
                        break;
                    default:
                        // Water
                        break;
                }

                tiles[y][x].imageVariant = textureManager.getRandomVariant(tiles[y][x].terrain);
            }
        }
    }
    
    void draw(RenderWindow& window, Vector2f offset, float zoom) {
        Vector2u windowSize = window.getSize();
        float margin = hexSize * 2 * zoom;
        
        // Culling logic
        int minX = max(0, (int)((-offset.x - margin) / (hexSize * sqrt(3.0f) * zoom)));
        int maxX = min(width - 1, (int)((-offset.x + windowSize.x + margin) / (hexSize * sqrt(3.0f) * zoom)));
        int minY = max(0, (int)((-offset.y - margin) / (hexSize * 1.5f * zoom)));
        int maxY = min(height - 1, (int)((-offset.y + windowSize.y + margin) / (hexSize * 1.5f * zoom)));
        
        struct DrawTile {
            int x, y;
            float yPos;
        };
        vector<DrawTile> tilesToDraw;
        
        for (int y = minY; y <= maxY; y++) {
            for (int x = minX; x <= maxX; x++) {
                float screenX = tiles[y][x].position.x * zoom + offset.x;
                float screenY = tiles[y][x].position.y * zoom + offset.y;
                
                if (screenX > -margin && screenX < windowSize.x + margin &&
                    screenY > -margin && screenY < windowSize.y + margin) {
                    tilesToDraw.push_back({x, y, tiles[y][x].position.y});
                }
            }
        }
        
        // Stable Sort (Back-to-Front, Left-to-Right)
        sort(tilesToDraw.begin(), tilesToDraw.end(), 
            [](const DrawTile& a, const DrawTile& b) {
                if (a.y != b.y) {
                    return a.y < b.y;
                }
                return a.x < b.x;
            });
        
        // --- PASS 1: DRAW GROUND LAYERS ---
        for (const auto& dt : tilesToDraw) {
            int x = dt.x;
            int y = dt.y;
            const HexTile& tile = tiles[y][x];
            
            const Texture* texture = nullptr;
            bool isProcedural = false;
            
            if (proceduralLayers.count(y * width + x)) {
                texture = proceduralLayers[y * width + x].ground.get();
                isProcedural = true;
            }
            else {
                texture = textureManager.getTexture(tile.terrain, tile.imageVariant);
            }
            
            if (texture) {
                Sprite sprite(*texture);
                Vector2f screenPos(tile.position.x * zoom + offset.x, 
                                   tile.position.y * zoom + offset.y);
                sprite.setPosition(screenPos);
                
                Vector2u texSize = texture->getSize();
                sprite.setOrigin(Vector2f(texSize.x / 2.0f, texSize.y / 2.0f));
                
                float baseScale = (hexSize * 2.0f * zoom) / max(texSize.x, texSize.y);
                
                if (isProcedural) {
                    float forestScale = baseScale * 1.25f; 
                    sprite.setScale(Vector2f(forestScale, forestScale));
                } else {
                    float standardScale = baseScale * 1.05f; 
                    sprite.setScale(Vector2f(standardScale, standardScale));
                }
                
                window.draw(sprite);
            } else {
                CircleShape hex(hexSize * zoom, 6);
                Vector2f screenPos(tile.position.x * zoom + offset.x, 
                                   tile.position.y * zoom + offset.y);
                hex.setPosition(screenPos);
                hex.setOrigin(Vector2f(hexSize * zoom, hexSize * zoom));
                hex.setFillColor(textureManager.getFallbackColor(tile.terrain));
                hex.setOutlineThickness(1);
                hex.setOutlineColor(Color(50, 50, 50, 100));
                window.draw(hex);
            }
        }

        // --- PASS 2: DRAW OBJECT LAYERS (Mountains/Trees) ---
        for (const auto& dt : tilesToDraw) {
            int x = dt.x;
            int y = dt.y;
            // FIX: Re-declare tile here because scopes don't share variables
            const HexTile& tile = tiles[y][x];

            if (proceduralLayers.count(y * width + x)) {
                const sf::Texture* texture = proceduralLayers[y * width + x].object.get();
                
                if (texture) {
                    Sprite sprite(*texture);
                    Vector2f screenPos(tile.position.x * zoom + offset.x, 
                                       tile.position.y * zoom + offset.y);
                    sprite.setPosition(screenPos);
                    
                    Vector2u texSize = texture->getSize();
                    sprite.setOrigin(Vector2f(texSize.x / 2.0f, texSize.y / 2.0f));
                    
                    float baseScale = (hexSize * 2.0f * zoom) / max(texSize.x, texSize.y);
                    
                    // procedural scale logic here
                    float forestScale = baseScale * 1.25f; 
                    sprite.setScale(Vector2f(forestScale, forestScale));
                    
                    window.draw(sprite);
                }
            }
        }
    }
    
    int getWidth() const { return width; }
    int getHeight() const { return height; }
};

// Input Window - UI logic separated
class InputWindow {
private:
    RenderWindow window;
    Font font;
    bool fontLoaded = false;
    
    int mapWidth = 50;
    int mapHeight = 50;
    unsigned int seed = 12345;
    MapStyle currentStyle = STYLE_STANDARD;
    
    int selectedField = 0;
    bool isEditing = false;
    bool ignoreNextEnter = false;
    string inputBuffer = "";
    
    vector<string> fieldNames = {
        "Map Width", 
        "Map Height", 
        "Seed (Press 'R' to Randomize)", 
        "Prioritization",
        "GENERATE"
    };
    
    string getStyleName(MapStyle s) {
        switch(s) {
            case STYLE_STANDARD: return "Standard";
            case STYLE_MOUNTAINS: return "Mountains Land";
            case STYLE_DRY: return "Dry Land";
            case STYLE_WATER: return "Water Land";
            case STYLE_FOREST: return "Big Forests";
            case TWO_ISLANDS: return "Two islands";
            case FOUR_ISLANDS: return "Four islands";
            default: return "Unknown";
        }
    }

    string getDisplayValue(int index) {
        if (isEditing && index == selectedField) {
            return inputBuffer + "_";
        }

        switch(index) {
            case 0: return to_string(mapWidth);
            case 1: return to_string(mapHeight);
            case 2: return to_string(seed);
            case 3: return getStyleName(currentStyle);
            case 4: return "Press ENTER";
            default: return "";
        }
    }
    
public:
    InputWindow() {
        window.create(VideoMode({400, 450}), "Map Generator", 
                     Style::Titlebar | Style::Close);
        window.setFramerateLimit(30);
        
        vector<string> fontPaths = {
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/calibri.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/System/Library/Fonts/Helvetica.ttc"
        };
        
        for (const auto& path : fontPaths) {
            if (font.openFromFile(path)) {
                fontLoaded = true;
                break;
            }
        }
    }
    
    bool isOpen() {
        return window.isOpen();
    }
    
    void processEvents(bool& generate) {
        while (optional<Event> event = window.pollEvent()) {
            if (event->is<Event::Closed>()) {
                window.close();
            }
            
            if (isEditing) {
                if (const auto* textEvent = event->getIf<Event::TextEntered>()) {
                    if (textEvent->unicode == 13) {
                        if (ignoreNextEnter) {
                            ignoreNextEnter = false;
                        } else {
                            if (!inputBuffer.empty()) {
                                try {
                                    int val = stoi(inputBuffer);
                                    if (selectedField == 0) mapWidth = max(10, min(500, val));
                                    if (selectedField == 1) mapHeight = max(10, min(500, val));
                                    if (selectedField == 2) seed = val;
                                } catch (...) {}
                            }
                            isEditing = false;
                            inputBuffer = "";
                        }
                    }
                    else if (textEvent->unicode == 8) {
                        if (!inputBuffer.empty()) inputBuffer.pop_back();
                    }
                    else if (textEvent->unicode >= 48 && textEvent->unicode <= 57) {
                        if (inputBuffer.size() < 9) 
                            inputBuffer += static_cast<char>(textEvent->unicode);
                    }
                }
                
                if (const auto* keyEvent = event->getIf<Event::KeyPressed>()) {
                     if (keyEvent->code == Keyboard::Key::Escape) {
                         isEditing = false;
                         inputBuffer = "";
                     }
                }
            } 
            else {
                if (const auto* keyPressed = event->getIf<Event::KeyPressed>()) {
                    if (keyPressed->code == Keyboard::Key::Up) {
                        selectedField = (selectedField - 1 + fieldNames.size()) % fieldNames.size();
                    }
                    else if (keyPressed->code == Keyboard::Key::Down) {
                        selectedField = (selectedField + 1) % fieldNames.size();
                    }
                    else if (keyPressed->code == Keyboard::Key::R) {
                        if (selectedField == 2) {
                            random_device rd;
                            seed = rd();
                        }
                    }
                    else if (keyPressed->code == Keyboard::Key::Enter) {
                        if (selectedField >= 0 && selectedField <= 2) {
                            isEditing = true;
                            inputBuffer = "";
                            ignoreNextEnter = true;
                        }
                        else if (selectedField == 3) {
                            int nextStyle = (int)currentStyle + 1;
                            if (nextStyle > 6) nextStyle = 0;
                            currentStyle = (MapStyle)nextStyle;
                        }
                        else if (selectedField == 4) {
                            generate = true;
                        }
                    }
                }
            }
        }
    }
    
    void draw() {
        window.clear(Color(40, 40, 60));
        
        float yPos = 50;
        for (size_t i = 0; i < fieldNames.size(); i++) {
            bool isSelected = (i == selectedField);
            bool isGenButton = (i == 4);
            
            RectangleShape rect(Vector2f(350, 50));
            rect.setPosition(Vector2f(25, yPos));
            
            if (isGenButton) {
                rect.setFillColor(isSelected ? Color(50, 150, 50) : Color(30, 100, 30));
            } else {
                if (isSelected) {
                    rect.setFillColor(isEditing ? Color(100, 100, 150) : Color(80, 80, 120));
                } else {
                    rect.setFillColor(Color(60, 60, 80));
                }
            }
            
            rect.setOutlineThickness(2);
            rect.setOutlineColor(isSelected ? Color::White : Color(100, 100, 140));
            window.draw(rect);
            
            if (fontLoaded) {
                Text label(font, fieldNames[i], 16);
                label.setPosition(Vector2f(35, yPos + 5));
                label.setFillColor(isGenButton ? Color::White : Color(180, 180, 180));
                window.draw(label);
                
                if (!isGenButton) {
                    Text value(font, getDisplayValue(i), 18);
                    value.setPosition(Vector2f(35, yPos + 25));
                    value.setFillColor((isSelected && isEditing) ? Color::Yellow : Color::White);
                    window.draw(value);
                }
            }
            
            yPos += 60;
        }
        
        if (fontLoaded) {
            Text instruct(font, "UP/DOWN: Navigate   ENTER: Edit/Generate   R: Random Seed", 14);
            instruct.setPosition(Vector2f(30, 410));
            instruct.setFillColor(Color(150, 150, 150));
            window.draw(instruct);
        }
        
        window.display();
    }
    
    int getMapWidth() const { return mapWidth; }
    int getMapHeight() const { return mapHeight; }
    unsigned int getSeed() const { return seed; }
    TerrainPreferences getPreferences() const { return getStylePreferences(currentStyle); }
};

int main() {
    InputWindow inputWindow;
    RenderWindow* mapWindow = nullptr;
    HexMap* hexMap = nullptr;
    
    bool generateRequested = false;
    Vector2f cameraOffset(50, 50);
    float zoomLevel = 1.0f;
    const float MIN_ZOOM = 0.1f; // Adjusted for big map
    const float MAX_ZOOM = 5.0f;
    const float ZOOM_STEP = 0.1f;
    
    while (inputWindow.isOpen()) {
        inputWindow.processEvents(generateRequested);
        
        if (generateRequested) {
            generateRequested = false;
            
            if (mapWindow) {
                mapWindow->close();
                delete mapWindow;
                delete hexMap;
            }
            
            hexMap = new HexMap(
                inputWindow.getMapWidth(),
                inputWindow.getMapHeight(),
                150.0f, 
                inputWindow.getSeed(),
                inputWindow.getPreferences()
            );
            
            hexMap->loadTextures();
            hexMap->generate();
            
            mapWindow = new RenderWindow(VideoMode({1200, 800}), "Generated Hex Map");
            
            cameraOffset = Vector2f(50, 50);
            zoomLevel = 0.2f; // Start zoom
        }
        
        inputWindow.draw();
        
        if (mapWindow && mapWindow->isOpen()) {
            while (optional<Event> event = mapWindow->pollEvent()) {
                if (event->is<Event::Closed>())
                    mapWindow->close();
                
                if (const auto* scroll = event->getIf<Event::MouseWheelScrolled>()) {
                    float oldZoom = zoomLevel;
                    float newZoom = zoomLevel;

                    if (scroll->delta > 0) {
                        newZoom = min(MAX_ZOOM, zoomLevel + ZOOM_STEP);
                    } else if (scroll->delta < 0) {
                        newZoom = max(MIN_ZOOM, zoomLevel - ZOOM_STEP);
                    }

                    if (newZoom != oldZoom) {
                        Vector2u windowSize = mapWindow->getSize();
                        Vector2f screenCenter(windowSize.x / 2.0f, windowSize.y / 2.0f);
                        cameraOffset = screenCenter - (screenCenter - cameraOffset) * (newZoom / oldZoom);
                        zoomLevel = newZoom;
                    }
                }
            }
            
            // Camera speed
            float cameraSpeed = 50.0f; 
            if (Keyboard::isKeyPressed(Keyboard::Key::W))
                cameraOffset.y += cameraSpeed;
            if (Keyboard::isKeyPressed(Keyboard::Key::S))
                cameraOffset.y -= cameraSpeed;
            if (Keyboard::isKeyPressed(Keyboard::Key::A))
                cameraOffset.x += cameraSpeed;
            if (Keyboard::isKeyPressed(Keyboard::Key::D))
                cameraOffset.x -= cameraSpeed;
            
            mapWindow->clear(Color(20, 20, 40));
            hexMap->draw(*mapWindow, cameraOffset, zoomLevel);
            mapWindow->display();
        }
    }
    
    if (mapWindow) {
        delete mapWindow;
        delete hexMap;
    }
    
    return 0;
}