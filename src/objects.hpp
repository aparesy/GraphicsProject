// Basic object classes with physics
#include "terrain.hpp"

class object{
    public: 
        const float dt=1./60;
        int x;
        int y;
        int z;
        int vx;
        int vy;
        int vz;

        int g; // gravity constant

        void simulate(float dx, float dy, terrain_structure& terrain); // Simulate one step with basic physics
        
        object() : x(0), y(0), z(0), vx(0), vy(0), vz(0), g(0) {}
};

// There were plans to support a larger variety of entities

class player_object : public object{

};

class mob_object : public object{

};

class npc_object : public object{

};