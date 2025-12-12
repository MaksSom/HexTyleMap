#ifndef NOISE_GENERATOR_H
#define NOISE_GENERATOR_H

#include <vector>

class INoiseGenerator {
public:
    virtual ~INoiseGenerator() = default;
    virtual double noise(double x, double y) = 0;
    virtual double octaveNoise(double x, double y, int octaves, double persistence) = 0;
};

class PerlinNoise : public INoiseGenerator {
private:
    std::vector<int> p;
    
    double fade(double t) {
        return t * t * t * (t * (t * 6 - 15) + 10);
    }
    
    double lerp(double t, double a, double b) {
        return a + t * (b - a);
    }
    
    double grad(int hash, double x, double y) {
        int h = hash & 15;
        double u = h < 8 ? x : y;
        double v = h < 4 ? y : x;
        return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
    }
    
public:
    PerlinNoise(unsigned int seed);
    double noise(double x, double y) override;
    double octaveNoise(double x, double y, int octaves, double persistence) override;
};

#endif