#ifndef __QUAKETYPES_H
#define __QUAKETYPES_H

// pr_comp.c
using func_t = int;
using string_t = int;

// common.h
using vec_t = float;
using vec3_t = vec_t[3];

struct link_s {
    struct link_s *prev, *next;
};

using link_t = link_s;

#endif /* __QUAKETYPES_H */
