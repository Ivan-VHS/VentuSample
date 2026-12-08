#include "ventu_autofill.h"
#include <string.h>
static unsigned bit_count(uint64_t value) { unsigned n = 0u; while (value) { value &= value - UINT64_C(1); ++n; } return n; }
static uint64_t score(uint64_t bits, uint16_t quality, uint32_t cost) { return (uint64_t)bit_count(bits) * ((uint64_t)quality + 1u) * 1024u / ((uint64_t)cost + 1u); }
int ventu_autofill_plan(const VentuAutoFillRequest *request, VentuAutoFillPlan *out_plan)
{
    uint8_t chosen[VENTU_AUTOFILL_MAX_CANDIDATES] = {0u};
    uint64_t covered, missing; uint32_t total = 0u;
    if (!request || !out_plan || request->candidate_count > VENTU_AUTOFILL_MAX_CANDIDATES || (request->candidate_count && !request->candidates)) return -1;
    for (size_t i = 0; i < request->candidate_count; ++i) if (request->candidates[i].quality > VENTU_AUTOFILL_MAX_QUALITY || request->candidates[i].available > 1u || request->candidates[i].user_approved > 1u) return -1;
    memset(out_plan, 0, sizeof(*out_plan)); covered = request->available_capabilities; missing = request->required_capabilities & ~covered;
    while (missing && out_plan->selected_count < VENTU_AUTOFILL_MAX_SELECTED) {
        uint64_t needed = missing;
        int expanded = 1;
        size_t best = request->candidate_count; uint64_t best_score = 0u;
        while (expanded) {
            expanded = 0;
            for (size_t i = 0; i < request->candidate_count; ++i) {
                const VentuPluginCandidate *c = &request->candidates[i];
                uint64_t next_needed;
                if (!chosen[i] && c->available && c->user_approved && (c->provides & needed)) {
                    next_needed = needed | (c->requires & ~covered);
                    if (next_needed != needed) { needed = next_needed; expanded = 1; }
                }
            }
        }
        for (size_t i = 0; i < request->candidate_count; ++i) {
            const VentuPluginCandidate *c = &request->candidates[i];
            uint64_t adds = c->provides & needed & ~covered, candidate_score;
            if (chosen[i] || !c->available || !c->user_approved || (c->requires & ~covered) || c->cost > request->budget - total || !adds) continue;
            candidate_score = score(adds, c->quality, c->cost);
            if (best == request->candidate_count || candidate_score > best_score || (candidate_score == best_score && (c->cost < request->candidates[best].cost || (c->cost == request->candidates[best].cost && i < best)))) { best = i; best_score = candidate_score; }
        }
        if (best == request->candidate_count) break;
        chosen[best] = 1u; out_plan->selected_indices[out_plan->selected_count++] = best;
        total += request->candidates[best].cost; covered |= request->candidates[best].provides; missing = request->required_capabilities & ~covered;
    }
    out_plan->covered_capabilities = covered; out_plan->missing_capabilities = missing; out_plan->total_cost = total; return 0;
}