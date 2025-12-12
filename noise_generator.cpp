#include "noise_generator.h"
#include <numeric>
#include <random>
#include <algorithm>
#include <cmath>

PerlinNoise::PerlinNoise(unsigned int seed) {
    p.resize(512);
    std::vector<int> permutation(256);
    std::iota(permutation.begin(), permutation.end(), 0);
    
    std::mt19937 rng(seed);
    std::shuffle(permutation.begin(), permutation.end(), rng);
    
    for (int i = 0; i < 256; i++) {
        p[i] = p[i + 256] = permutation[i];
    }
}

double PerlinNoise::noise(double x, double y) {
    int X = (int)floor(x) & 255;
    int Y = (int)floor(y) & 255;
    
    x -= floor(x);
    y -= floor(y);
    
    double u = fade(x);
    double v = fade(y);
    
    int a = p[X] + Y;
    int aa = p[a];
    int ab = p[a + 1];
    int b = p[X + 1] + Y;
    int ba = p[b];
    int bb = p[b + 1];
    
    return lerp(v, lerp(u, grad(p[aa], x, y), grad(p[ba], x - 1, y)),
                lerp(u, grad(p[ab], x, y - 1), grad(p[bb], x - 1, y - 1)));
}

double PerlinNoise::octaveNoise(double x, double y, int octaves, double persistence) {
    double total = 0;
    double frequency = 1;
    double amplitude = 1;
    double maxValue = 0;
    
    for (int i = 0; i < octaves; i++) {
        total += noise(x * frequency, y * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= 2;
    }
    
    return total / maxValue;
}