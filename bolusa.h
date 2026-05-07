#ifndef BOLUSA_H
#define BOLUSA_H

#include <stddef.h>

#define BOLUSA_TEXT 4096
#define BOLUSA_SMALL 256

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int food_level;
    int drink_level;
    char patient_alias[80];
    char caregiver[80];
    char source[120];
    char notes[240];
} BolusaPlan;

typedef struct {
    const BolusaPlan *plan;
    char item[160];
    int mixed;
    int thin_liquid;
    int sticky;
    int hard;
    int crumbly;
    int unsafe_substitution;
    int supervised; /* 1 yes, 0 no, -1 unknown */
} BolusaCheck;

typedef struct {
    int choking;
    int breathing_trouble;
    int wet_voice;
    int fever_chest;
    int dehydration;
    int sudden_swallow_change;
    int repeated_coughing;
    int angio_neuro;
} BolusaIncident;

int bolusa_validate_food_level(int level);
int bolusa_validate_drink_level(int level);
int bolusa_validate_plan(const BolusaPlan *plan, char *out, size_t out_sz);
void bolusa_format_plan_card(const BolusaPlan *plan, char *out, size_t out_sz);
void bolusa_check_texture(const BolusaCheck *check, char *out, size_t out_sz);
int bolusa_incident_route_away(const BolusaIncident *incident);
void bolusa_incident_report(const BolusaIncident *incident, char *out, size_t out_sz);
void bolusa_handoff_report(const BolusaPlan *plan, const char *recent_checks,
                           const char *route_flags, const char *questions,
                           char *out, size_t out_sz);
void bolusa_sample(char *out, size_t out_sz);
const char *bolusa_disclaimer(void);

#ifdef __cplusplus
}
#endif

#endif
