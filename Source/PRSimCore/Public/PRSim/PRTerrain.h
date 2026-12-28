// Kontrak medan. LevelMap mengimplementasikannya; tes memakai medan datar atau miring.
#pragma once

#include "PRSim/PRMath.h"

namespace PRSim
{
enum class Surface : unsigned char { DryDirt, WetDirt, Mud, WoodBridge, RiverBed, Stone, Sand, Gravel, Count };

struct TerrainSample
{
    double Height = 0.0;     // m
    double Traction = 1.0;   // pengali gaya dorong horizontal kaki, 0..1
    double SpeedScale = 1.0; // pengali kecepatan jalan
    double WaterDepth = 0.0; // m
    Vec3 Current;            // dorongan pada kaki: arus sungai, atau lumpur yang meluncur di lereng
    double Hold = 0.0;       // bagian dorongan itu yang ditahan kuda-kuda; arus sungai tidak bisa ditahan
    double Snag = 0.0;       // m; tiang yang lebih rendah dari ini di atas tanah tersangkut (akar)
    Surface Type = Surface::DryDirt;
};

class ITerrain
{
public:
    virtual ~ITerrain() = default;
    virtual TerrainSample Sample(double X, double Y) const = 0;
};

enum class ObstacleKind : unsigned char { Palm, Tree, Rock, Fence, Well, Cart, Buffalo, Bamboo, Boat };

// Rintangan vertikal berbentuk silinder. Kind hanya untuk tampilan.
struct Obstacle
{
    Vec3 Base;
    double Radius = 0.3;
    double Height = 2.0;
    ObstacleKind Kind = ObstacleKind::Rock;
};
} // namespace PRSim
