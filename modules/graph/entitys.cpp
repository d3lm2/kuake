module;

export module graph : entitys;

import common;

namespace tire {

#define MAXCLIPPLANES 11

#define TOP_RANGE 16  // soldier uniform colors
#define BOTTOM_RANGE 96

//=============================================================================

typedef struct lightcache_s {
    int surfidx;  // < 0: black surface; == 0: no cache; > 0: 1+index of surface
    vec3_t pos;
    short ds;
    short dt;
} lightcache_t;

//johnfitz -- for lerping
#define LERP_MOVESTEP ( 1 << 0 )    //this is a MOVETYPE_STEP entity, enable movement lerp
#define LERP_RESETANIM ( 1 << 1 )   //disable anim lerping until next anim frame
#define LERP_RESETANIM2 ( 1 << 2 )  //set this and previous flag to disable anim lerping for two anim frames
#define LERP_RESETMOVE ( 1 << 3 )   //disable movement lerping until next origin/angles change
#define LERP_FINISH ( 1 << 4 )      //use lerpfinish time from server update instead of assuming interval of 0.1
//johnfitz

typedef struct entity_s {
    qboolean forcelink;  // model changed

    int update_type;

    entity_state_t baseline;  // to fill in defaults in updates

    double msgtime;         // time of last update
    vec3_t msg_origins[2];  // last two updates (0 is newest)
    vec3_t origin;
    vec3_t msg_angles[2];  // last two updates (0 is newest)
    vec3_t angles;
    struct qmodel_s* model;  // NULL = no model
    int frame;
    float syncbase;  // for client-side animations
    byte* colormap;
    int effects;  // light, particles, etc
    int skinnum;  // for Alias models

    int firstleaf;  // for sorting static entities

    // FIXME: could turn these into a union

    byte alpha;  //johnfitz -- alpha
    byte scale;
    byte lerpflags;         //johnfitz -- lerping
    float lerpstart;        //johnfitz -- animation lerping
    float lerptime;         //johnfitz -- animation lerping
    float lerpfinish;       //johnfitz -- lerping -- server sent us a more accurate interval, use it instead of 0.1
    short previouspose;     //johnfitz -- animation lerping
    short currentpose;      //johnfitz -- animation lerping
                            //	short					futurepose;		//johnfitz -- animation lerping
    float movelerpstart;    //johnfitz -- transform lerping
    vec3_t previousorigin;  //johnfitz -- transform lerping
    vec3_t currentorigin;   //johnfitz -- transform lerping
    vec3_t previousangles;  //johnfitz -- transform lerping
    vec3_t currentangles;   //johnfitz -- transform lerping

    lightcache_t lightcache;  // alias light trace cache

    float traildelay;  // time left until next particle trail update
    vec3_t trailorg;   // previous particle trail point
} entity_t;

// !!! if this is changed, it must be changed in asm_draw.h too !!!
typedef struct {
    vrect_t vrect;  // subwindow in video for refresh
                    // FIXME: not need vrect next field here?
    vec3_t vieworg;
    vec3_t viewangles;

    float basefov;
    float fov_x, fov_y;
    int scale;
} refdef_t;
}  // namespace tire
