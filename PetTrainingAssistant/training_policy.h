#ifndef PET_TRAINING_POLICY_H
#define PET_TRAINING_POLICY_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define PT_DIMENSIONS 6
#define PT_MAX_PETS 8192

typedef struct PtStat {
    uint32_t id, level;
    int32_t value;
} PtStat;
typedef struct PtPet {
    uint64_t guid;
    int32_t config, level;
    uint32_t special;
    int readable, blocked;
    char name[160];
    PtStat stats[PT_DIMENSIONS];
} PtPet;
typedef struct PtSeen { uint64_t guid; int pending; } PtSeen;
typedef struct PtWatch {
    uint64_t target;
    size_t count;
    int seeded;
    PtSeen seen[PT_MAX_PETS];
} PtWatch;

/* The game's HasHigherComprehension compares matching attrId + level, NOT
 * combat totals, pet level, grade, or a sum of the six dimensions. */
static unsigned pt_improvements(const PtPet *target, const PtPet *donor) {
    if (!target || !donor || !target->guid || target->guid == donor->guid ||
        target->config <= 0 || target->config != donor->config ||
        !target->readable || !donor->readable || donor->blocked) return 0;
    unsigned mask = 0;
    for (unsigned i = 0; i < PT_DIMENSIONS; ++i)
        for (unsigned j = 0; j < PT_DIMENSIONS; ++j)
            if (target->stats[i].id && target->stats[i].id == donor->stats[j].id &&
                donor->stats[j].level > target->stats[i].level) mask |= 1u << i;
    return mask;
}
static int pt_seen_index(const PtWatch *w, uint64_t guid) {
    size_t lo = 0, hi = w->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (w->seen[mid].guid < guid) lo = mid + 1; else hi = mid;
    }
    return lo < w->count && w->seen[lo].guid == guid ? (int)lo : -(int)lo - 1;
}
/* Called only after a COMPLETE inventory pass. Missing attributes on a newly
 * obtained pet defer its decision; they never become invented zeroes. */
static int pt_watch_step(PtWatch *w, const PtPet *pets, size_t count,
                         uint64_t target_guid, size_t *alerts, size_t capacity,
                         size_t *alert_count) {
    if (count > PT_MAX_PETS) return 0;
    *alert_count = 0;
    const PtPet *target = NULL;
    for (size_t i = 0; i < count; ++i)
        if (pets[i].guid == target_guid) { target = &pets[i]; break; }
    const int reset = !w->seeded || w->target != target_guid;
    if (reset) {
        w->count = 0;
        w->target = target_guid;
        w->seeded = 1;
    }
    for (size_t i = 0; i < count; ++i) {
        if (!pets[i].guid) continue;
        int found = pt_seen_index(w, pets[i].guid);
        if (found < 0) {
            if (w->count == PT_MAX_PETS) return 0;
            size_t pos = (size_t)(-found - 1);
            memmove(&w->seen[pos + 1], &w->seen[pos], (w->count - pos) * sizeof(PtSeen));
            w->seen[pos].guid = pets[i].guid;
            w->seen[pos].pending = !reset && target_guid != 0;
            ++w->count;
            found = (int)pos;
        }
        PtSeen *seen = &w->seen[found];
        if (!seen->pending || !target || !target->readable || !pets[i].readable) continue;
        if (pt_improvements(target, &pets[i])) {
            if (*alert_count == capacity) return 0;
            alerts[(*alert_count)++] = i;
        }
        seen->pending = 0;
    }
    return 1;
}
#endif
