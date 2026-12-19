export module common : quaketypes;

export using func_t = int;
export using string_t = int;

export using vec_t = float;
export using vec3_t = vec_t[3];

export struct link_s {
    struct link_s *prev, *nextж
};

export using link_t = link_s;
