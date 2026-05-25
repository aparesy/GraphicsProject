// Basic object classes with physics


class object{
    public: 
        int x;
        int y;
        int z;
        int vx;
        int vy;
        int vz;

        int g; // gravity constant

        void simulate(); // Simulate one step with basic physics 
};

class player_object : object{

};

class mob_object : object{

};

class npc_object : object{

};