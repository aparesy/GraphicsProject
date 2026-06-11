#include "objects.hpp"

void object::simulate(float dx, float dy, terrain_structure& terrain){
    // Simulate gravity for one tick
    x+=dx;
    y+=dy;
    z+=dt*vz;

    const float delta = 1.;
    float cur_height = terrain.evaluate_height(x,y);
    if (z>delta+cur_height){
        vz+=dt*g;
    }
    else if (z<cur_height){
        z=cur_height+delta/2.f;
    }
}