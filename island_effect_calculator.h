#ifndef ISLAND_EFFECT_CALCULATOR_H
#define ISLAND_EFFECT_CALCULATOR_H

#include <vector>
#include <cmath>
#include <SFML/Graphics.hpp>

class IslandEffectCalculator {
private:
    std::vector<sf::Vector2f> islandCenters;
    float effectStrength;
    float worldWidth;
    float worldHeight;
    
public:
    IslandEffectCalculator(const std::vector<sf::Vector2f>& centers, 
                          float strength, float width, float height)
        : islandCenters(centers), effectStrength(strength), 
          worldWidth(width), worldHeight(height) {}
    
    float applyEffect(float x, float y, float baseElevation) const {
        if (effectStrength <= 0.0f) return baseElevation;
        
        float maxDistFactor = 0.0f;
        
        for (const auto& center : islandCenters) {
            float distToCenter = std::sqrt(std::pow(x - center.x, 2) + 
                                          std::pow(y - center.y, 2));
            float maxDist = std::sqrt(std::pow(worldWidth / 2.0f, 2) + 
                                     std::pow(worldHeight / 2.0f, 2));
            float distFactor = 1.0f - (distToCenter / maxDist);
            
            if (distFactor > maxDistFactor) {
                maxDistFactor = distFactor;
            }
        }
        
        float islandFactor = 1.0f - (1.0f - maxDistFactor) * effectStrength;
        return baseElevation * islandFactor;
    }
};

#endif