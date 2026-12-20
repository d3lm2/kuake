module;

#include <cstdint>

export module common : quaketypes;

export using byte = uint8_t;
export using qboolean = int32_t;

export using func_t = int;
export using string_t = int;

export using vec_t = float;
export using vec3_t = vec_t[3];

export struct vrect_s {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
};
export using vrect_t = vrect_s;

export struct link_s {
    struct link_s *prev, *next;
};

export using link_t = link_s;
