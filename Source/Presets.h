#pragma once
// 25 géneros x 8 categorías = 200 presets. Son puntos de partida calculados, no afinados de oído.
struct Genre { const char* name; float low, lowMid, presence, air, thr, att, rel, width, drive; };
struct Category { const char* name; float ratio, thr, makeup, drive, exciter, low, presence, air, ceiling; };

static const Genre genres[] = {
 {"Phonk",2.5f,-1,0.5f,0.5f,-2,15,90,1.05f,2}, {"Brazilian Phonk",3,-1.5f,1,0.5f,-3,10,70,1.05f,2.5f},
 {"Drift Phonk",2.5f,-1.5f,1,1,-2,18,110,1.15f,2}, {"House",1.5f,-1,0.5f,1,0,30,120,1.1f,1},
 {"Deep House",2,-0.5f,-0.5f,0.5f,1,35,180,1.15f,0}, {"Tech House",2,-1.5f,0.5f,1,-1,25,100,1.05f,1.5f},
 {"EDM",2,-1,1,1.5f,-2,20,90,1.15f,2}, {"Big Room",2.5f,-2,1.5f,1.5f,-3,15,80,1.1f,2.5f},
 {"Dubstep",2.5f,-2,0.5f,1,-3,12,70,1.15f,2.5f}, {"Drum and Bass",1.5f,-1.5f,1,1.5f,-2,8,60,1.1f,2},
 {"Trap",3,-1,0.5f,1,-1,28,130,1.1f,1.5f}, {"Trap Mexicano",2.5f,-1,1,1,-1,26,125,1.08f,1.5f},
 {"Rap Mexicano",2,-1,1.5f,0.5f,0,24,140,1.05f,1}, {"Hip Hop",2.5f,-0.5f,0.5f,0.5f,0,32,160,1.05f,1},
 {"Reggaeton",2.5f,-1,1,1,-1,22,100,1.08f,1.5f}, {"Dembow",2.5f,-1.5f,1.5f,1,-2,16,85,1.05f,2},
 {"Cumbia",1.5f,-0.5f,1,1,1,28,150,1.05f,0.5f}, {"Cumbia Belica",2,-1,1,0.5f,0,24,130,1.05f,1},
 {"Corridos Tumbados",1,-0.5f,1.2f,1,2,35,200,1.08f,0}, {"Regional Mexicano",1,-1,1,0.8f,1,30,170,1.05f,0.5f},
 {"Pop",1,-1,1.5f,1.5f,0,22,140,1.1f,1}, {"Rock",0.5f,-0.5f,1,0.5f,0,30,150,1.08f,1},
 {"Metal",0.5f,-2,1.5f,0.5f,-1,18,90,1.05f,1.5f}, {"Electronica",1.5f,-1,0.5f,1.2f,0,25,130,1.2f,1},
 {"Cinematica",1,0,0,1,4,50,350,1.2f,-1}
};
static const Category categories[] = {
 {"Clean Mastering",1.5f,-18,0.5f,1,0,0,0,0,-1}, {"Punch & Power",3,-20,1.5f,3,0.05f,0.5f,0.3f,0,-0.8f},
 {"Warm & Analog",2,-20,1,2,0.15f,0.8f,-0.5f,-0.8f,-1}, {"Loud & Modern",3.5f,-22,2,5,0.08f,0,0.5f,0.5f,-0.5f},
 {"Bass Heavy",2.5f,-20,1,2.5f,0.05f,2,-0.3f,0,-0.8f}, {"Vocal Clarity",2,-19,1,2,0.05f,-0.5f,1.2f,0.4f,-1},
 {"Electronic Mastering",2.5f,-20,1.2f,3.5f,0.1f,0.5f,0.3f,1,-0.6f}, {"Streaming Ready",1.8f,-18,0.8f,2,0,0,0,0,-1}
};
constexpr int numGenres = 25, numCategories = 8, numPresets = numGenres * numCategories;
