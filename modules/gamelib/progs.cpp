module;

#include <cstddef>

export module gamelib : progs;

import common;
import protocol;

import : progdefs;

namespace tire {

enum showbboxflags_t {
    SHOWBBOX_LINK_NONE = 0,
    SHOWBBOX_LINK_OUTGOING = 1,
    SHOWBBOX_LINK_INCOMING = 2,
    SHOWBBOX_LINK_BOTH = SHOWBBOX_LINK_OUTGOING | SHOWBBOX_LINK_INCOMING,
};

union eval_s {
    string_t string;  // int
    float _float;
    float vector[3];
    func_t function;  // int
    int _int;
    int edict;
};

constexpr auto d_maxEntLeafs = size_t{ 32 };

// Каждая сущность на карте или в мире представлена
// структурой edict_t, содержащей служебные поля
// движка и блок полей QuakeC (entvars_t / массив float в конце структуры).
// В QuakeC указатель на сущность (entity) — это смещение edict_t
// относительно начала массива сущностей (pr_edicts).
export struct edict_s {
    bool free; /* don't modify directly, use ED_AddToFreeList/ED_RemoveFromFreeList */
    link_t freechain;
    link_t area; /* linked to a division node or leaf */

    int num_leafs;
    int leafnums[d_maxEntLeafs];

    EntityStateSct baseline;
    unsigned char alpha; /* johnfitz -- hack to support alpha since it's not part of entvars_t */
    unsigned char scale; /* Quakespasm: added for model scale support. */
    bool forcewater;     /* mod overrides waterlevel */
    bool sendforcewater; /* waterlevel override has changed and needs to be sent over to the client */
    bool sendinterval;   /* johnfitz -- send time until nextthink to client for better lerp timing */
    float oldframe;
    float oldthinktime;

    int showbboxframe;             /* last render frame this entity was highlighted by r_showbboxes & co */
    showbboxflags_t showbboxflags; /* highlighted entity link types */

    float freetime; /* sv.time when the object was freed */
    entvars_t v;    /* C exported fields from progs */

    /* other fields from progs come immediately after */
};

export using edict_t = edict_s;

}  // namespace tire
