// gt5_features.h - which of GT5 Recomp's features work with the game version that is loaded (gt5_features.cpp).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum {
    GT5_FEATURE_MISSING = 0,   // not on this version of the game (its search or its build-time hook came up empty)
    GT5_FEATURE_WORKS = 1,     // found: the feature can act here
};

// A feature's state as its own code knows it, for the [features] block and logs\features.txt. id is a short name
// ("ultrawide"); a new id gets a row of its own with id as its name. Before the block is written (at start, once
// every ps3_on_loaded function has run) this only sets the row; after it, a changed state prints one
// "[features] ..." line and writes the file again. reason: a few plain words, or NULL.
void gt5_feature(const char* id, int state, const char* reason);

// GT5_FEATURE_WORKS / GT5_FEATURE_MISSING once the table is made, -1 before that or for an unknown id.
int gt5_feature_state(const char* id);

#ifdef __cplusplus
}
#endif
