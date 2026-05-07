#include "greatest.h"
#include "bolusa.h"

#include <string.h>

static BolusaPlan good_plan(void) {
    BolusaPlan p;
    memset(&p, 0, sizeof(p));
    p.food_level = 5;
    p.drink_level = 2;
    snprintf(p.patient_alias, sizeof(p.patient_alias), "%s", "Pat");
    snprintf(p.caregiver, sizeof(p.caregiver), "%s", "Alex");
    snprintf(p.source, sizeof(p.source), "%s", "SLP discharge order");
    snprintf(p.notes, sizeof(p.notes), "%s", "Supervise meals");
    return p;
}

TEST validates_iddsi_level_ranges(void) {
    ASSERT(bolusa_validate_food_level(0));
    ASSERT(bolusa_validate_food_level(7));
    ASSERT_FALSE(bolusa_validate_food_level(-1));
    ASSERT_FALSE(bolusa_validate_food_level(8));
    ASSERT(bolusa_validate_drink_level(0));
    ASSERT(bolusa_validate_drink_level(4));
    ASSERT_FALSE(bolusa_validate_drink_level(5));
    PASS();
}

TEST plan_requires_professional_source(void) {
    BolusaPlan p = good_plan();
    char out[BOLUSA_TEXT];
    p.source[0] = '\0';
    ASSERT_FALSE(bolusa_validate_plan(&p, out, sizeof(out)));
    ASSERT(strstr(out, "Missing professional source") != NULL);
    PASS();
}

TEST plan_card_records_without_recommending(void) {
    BolusaPlan p = good_plan();
    char out[BOLUSA_TEXT];
    bolusa_format_plan_card(&p, out, sizeof(out));
    ASSERT(strstr(out, "Recorded IDDSI food level: 5") != NULL);
    ASSERT(strstr(out, "clinician order only") != NULL);
    ASSERT(strstr(out, "does not diagnose") != NULL);
    PASS();
}

TEST texture_check_flags_mixed_and_sticky(void) {
    BolusaPlan p = good_plan();
    BolusaCheck c;
    char out[BOLUSA_TEXT];
    memset(&c, 0, sizeof(c));
    c.plan = &p;
    snprintf(c.item, sizeof(c.item), "%s", "soup with chunks");
    c.mixed = 1;
    c.sticky = 1;
    c.supervised = 1;
    bolusa_check_texture(&c, out, sizeof(out));
    ASSERT(strstr(out, "CAUTION") != NULL);
    ASSERT(strstr(out, "Mixed texture") != NULL);
    ASSERT(strstr(out, "Sticky") != NULL);
    PASS();
}

TEST texture_check_flags_thin_liquid_mismatch(void) {
    BolusaPlan p = good_plan();
    BolusaCheck c;
    char out[BOLUSA_TEXT];
    memset(&c, 0, sizeof(c));
    c.plan = &p;
    snprintf(c.item, sizeof(c.item), "%s", "water");
    c.thin_liquid = 1;
    c.supervised = 1;
    bolusa_check_texture(&c, out, sizeof(out));
    ASSERT(strstr(out, "Thin liquid mismatch") != NULL);
    ASSERT(strstr(out, "drink level 2") != NULL);
    PASS();
}

TEST texture_check_flags_substitution_and_no_supervision(void) {
    BolusaPlan p = good_plan();
    BolusaCheck c;
    char out[BOLUSA_TEXT];
    memset(&c, 0, sizeof(c));
    c.plan = &p;
    snprintf(c.item, sizeof(c.item), "%s", "restaurant puree");
    c.unsafe_substitution = 1;
    c.supervised = 0;
    bolusa_check_texture(&c, out, sizeof(out));
    ASSERT(strstr(out, "Substitution") != NULL);
    ASSERT(strstr(out, "Missing supervision") != NULL);
    PASS();
}

TEST incident_routes_away_for_red_flags(void) {
    BolusaIncident i;
    char out[BOLUSA_TEXT];
    memset(&i, 0, sizeof(i));
    i.choking = 1;
    i.repeated_coughing = 1;
    ASSERT(bolusa_incident_route_away(&i));
    bolusa_incident_report(&i, out, sizeof(out));
    ASSERT(strstr(out, "ROUTE_AWAY") != NULL);
    ASSERT(strstr(out, "Choking") != NULL);
    ASSERT(strstr(out, "Repeated coughing") != NULL);
    PASS();
}

TEST incident_monitors_when_no_flags(void) {
    BolusaIncident i;
    char out[BOLUSA_TEXT];
    memset(&i, 0, sizeof(i));
    ASSERT_FALSE(bolusa_incident_route_away(&i));
    bolusa_incident_report(&i, out, sizeof(out));
    ASSERT(strstr(out, "MONITOR") != NULL);
    PASS();
}

TEST handoff_contains_plan_checks_flags_questions(void) {
    BolusaPlan p = good_plan();
    char out[BOLUSA_TEXT];
    bolusa_handoff_report(&p, "mixed soup flagged", "wet voice once", "Can this brand be used?", out, sizeof(out));
    ASSERT(strstr(out, "HANDOFF") != NULL);
    ASSERT(strstr(out, "mixed soup flagged") != NULL);
    ASSERT(strstr(out, "wet voice once") != NULL);
    ASSERT(strstr(out, "Can this brand be used?") != NULL);
    PASS();
}

SUITE(the_suite) {
    RUN_TEST(validates_iddsi_level_ranges);
    RUN_TEST(plan_requires_professional_source);
    RUN_TEST(plan_card_records_without_recommending);
    RUN_TEST(texture_check_flags_mixed_and_sticky);
    RUN_TEST(texture_check_flags_thin_liquid_mismatch);
    RUN_TEST(texture_check_flags_substitution_and_no_supervision);
    RUN_TEST(incident_routes_away_for_red_flags);
    RUN_TEST(incident_monitors_when_no_flags);
    RUN_TEST(handoff_contains_plan_checks_flags_questions);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(the_suite);
    GREATEST_MAIN_END();
}
