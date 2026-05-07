#include "bolusa.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static void appendf(char *out, size_t out_sz, const char *fmt, ...) {
    if (!out || out_sz == 0) return;
    size_t len = strlen(out);
    if (len >= out_sz - 1) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(out + len, out_sz - len, fmt, ap);
    va_end(ap);
}

const char *bolusa_disclaimer(void) {
    return "Safety note: Bolusa only records an existing clinician/facility IDDSI plan. "
           "It does not diagnose, choose diet levels, calculate thickener dose, alter medications, "
           "teach swallow techniques, or replace emergency/clinical care.";
}

int bolusa_validate_food_level(int level) {
    return level >= 0 && level <= 7;
}

int bolusa_validate_drink_level(int level) {
    return level >= 0 && level <= 4;
}

int bolusa_validate_plan(const BolusaPlan *plan, char *out, size_t out_sz) {
    int ok = 1;
    if (out && out_sz) out[0] = '\0';
    if (!plan) {
        appendf(out, out_sz, "Invalid plan: missing plan.\n");
        return 0;
    }
    if (!bolusa_validate_food_level(plan->food_level)) {
        appendf(out, out_sz, "Invalid food level: must be clinician-prescribed IDDSI 0-7.\n");
        ok = 0;
    }
    if (!bolusa_validate_drink_level(plan->drink_level)) {
        appendf(out, out_sz, "Invalid drink level: must be clinician-prescribed IDDSI 0-4.\n");
        ok = 0;
    }
    if (plan->source[0] == '\0') {
        appendf(out, out_sz, "Missing professional source: record clinician/facility/order source before relying on the plan.\n");
        ok = 0;
    }
    if (ok) appendf(out, out_sz, "Plan validated as recorded external order; no level recommendation was generated.\n");
    return ok;
}

void bolusa_format_plan_card(const BolusaPlan *plan, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    if (!plan) {
        appendf(out, out_sz, "No plan supplied.\n%s\n", bolusa_disclaimer());
        return;
    }
    char validation[BOLUSA_SMALL];
    bolusa_validate_plan(plan, validation, sizeof(validation));
    appendf(out, out_sz,
            "BOLUSA LOCKED PLAN CARD\n"
            "Patient alias: %s\n"
            "Caregiver: %s\n"
            "Clinician/facility source: %s\n"
            "Recorded IDDSI food level: %d (clinician order only)\n"
            "Recorded IDDSI drink level: %d (clinician order only)\n"
            "Notes/exceptions: %s\n"
            "Validation: %s"
            "%s\n",
            plan->patient_alias[0] ? plan->patient_alias : "(not recorded)",
            plan->caregiver[0] ? plan->caregiver : "(not recorded)",
            plan->source[0] ? plan->source : "(missing)",
            plan->food_level,
            plan->drink_level,
            plan->notes[0] ? plan->notes : "(none recorded)",
            validation,
            bolusa_disclaimer());
}

void bolusa_check_texture(const BolusaCheck *check, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    if (!check || !check->plan) {
        appendf(out, out_sz, "CHECK BLOCKED: missing locked clinician plan. Ask the clinician/facility; Bolusa will not choose a level.\n%s\n", bolusa_disclaimer());
        return;
    }

    char validation[BOLUSA_SMALL];
    int valid_plan = bolusa_validate_plan(check->plan, validation, sizeof(validation));
    int warnings = 0;
    appendf(out, out_sz,
            "BOLUSA TEXTURE SAFETY CHECK\n"
            "Item: %s\n"
            "Locked plan: IDDSI food %d, drink %d\n"
            "Decision: ",
            check->item[0] ? check->item : "(unnamed item)",
            check->plan->food_level, check->plan->drink_level);
    if (!valid_plan) {
        appendf(out, out_sz, "HOLD / CONFIRM PLAN\nFindings:\n- %s", validation);
        appendf(out, out_sz, "%s\n", bolusa_disclaimer());
        return;
    }

    if (check->mixed || check->thin_liquid || check->sticky || check->hard ||
        check->crumbly || check->unsafe_substitution || check->supervised == 0) {
        appendf(out, out_sz, "CAUTION / CONFIRM BEFORE SERVING\nFindings:\n");
    } else {
        appendf(out, out_sz, "NO AUTOMATIC RED FLAGS FROM ENTERED CHECKBOXES\nFindings:\n");
    }

    if (check->mixed) {
        appendf(out, out_sz, "- Mixed texture flagged: liquid + solids (e.g., soup chunks/cereal/juicy fruit/melting foods) may not match the locked plan.\n");
        warnings++;
    }
    if (check->thin_liquid) {
        if (check->plan->drink_level > 0) {
            appendf(out, out_sz, "- Thin liquid mismatch: plan records drink level %d, but a thin liquid was entered. Do not assume it is allowed.\n", check->plan->drink_level);
        } else {
            appendf(out, out_sz, "- Thin liquid noted: plan records drink level 0; still follow clinician-specific limits and serving instructions.\n");
        }
        warnings++;
    }
    if (check->hard) {
        appendf(out, out_sz, "- Hard food flag: hardness/mashability may be unsafe for many texture-modified plans.\n");
        warnings++;
    }
    if (check->sticky) {
        appendf(out, out_sz, "- Sticky/adhesive food flag: residue or difficult clearance risk; confirm with SLP/dietitian/clinician.\n");
        warnings++;
    }
    if (check->crumbly) {
        appendf(out, out_sz, "- Crumbly/dry food flag: loose particles may scatter and be hard to control.\n");
        warnings++;
    }
    if (check->unsafe_substitution) {
        appendf(out, out_sz, "- Substitution/unverified product flag: brand, recipe, temperature, standing time, or restaurant prep may change texture.\n");
        warnings++;
    }
    if (check->supervised == 0) {
        appendf(out, out_sz, "- Missing supervision: the entered meal is marked unsupervised; follow the care plan supervision requirement.\n");
        warnings++;
    } else if (check->supervised < 0) {
        appendf(out, out_sz, "- Supervision not recorded: document whether required supervision was present.\n");
    }
    if (warnings == 0) {
        appendf(out, out_sz, "- No mixed/thin-mismatch/hard/sticky/crumbly/substitution/missing-supervision flags were entered.\n");
    }
    appendf(out, out_sz, "Action: record what was served and ask the clinician/SLP/dietitian about any uncertainty. Bolusa does not declare an item safe or prescribe levels.\n%s\n", bolusa_disclaimer());
}

int bolusa_incident_route_away(const BolusaIncident *incident) {
    if (!incident) return 0;
    return incident->choking || incident->breathing_trouble || incident->wet_voice ||
           incident->fever_chest || incident->dehydration || incident->sudden_swallow_change ||
           incident->repeated_coughing || incident->angio_neuro;
}

void bolusa_incident_report(const BolusaIncident *incident, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    int route = bolusa_incident_route_away(incident);
    appendf(out, out_sz, "BOLUSA INCIDENT GATE\nResult: %s\n", route ? "ROUTE_AWAY" : "MONITOR");
    if (!incident) {
        appendf(out, out_sz, "No symptom flags supplied.\n%s\n", bolusa_disclaimer());
        return;
    }
    if (route) appendf(out, out_sz, "Triggered route-away flags:\n");
    if (incident->choking) appendf(out, out_sz, "- Choking/airway event: seek emergency help according to local protocol.\n");
    if (incident->breathing_trouble) appendf(out, out_sz, "- Breathing trouble, severe distress, or color change: emergency/urgent care.\n");
    if (incident->wet_voice) appendf(out, out_sz, "- Wet/gurgly voice or voice change after swallowing: contact clinician/SLP promptly.\n");
    if (incident->fever_chest) appendf(out, out_sz, "- Fever, chest symptoms, or suspected aspiration after meals: clinical review.\n");
    if (incident->dehydration) appendf(out, out_sz, "- Dehydration/nutrition concern: prompt medical/clinical review.\n");
    if (incident->sudden_swallow_change) appendf(out, out_sz, "- Sudden swallowing change: urgent clinician review.\n");
    if (incident->repeated_coughing) appendf(out, out_sz, "- Repeated coughing/throat clearing with meals: clinician/SLP review.\n");
    if (incident->angio_neuro) appendf(out, out_sz, "- Swelling/allergic or neurologic emergency signs: emergency care.\n");
    if (!route) appendf(out, out_sz, "No red symptom flags were entered. Continue observation only within the existing professional plan; document concerns.\n");
    appendf(out, out_sz, "%s\n", bolusa_disclaimer());
}

void bolusa_handoff_report(const BolusaPlan *plan, const char *recent_checks,
                           const char *route_flags, const char *questions,
                           char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    appendf(out, out_sz, "BOLUSA CAREGIVER / CLINICIAN HANDOFF\n");
    if (plan) {
        appendf(out, out_sz,
                "Patient alias: %s\nCaregiver: %s\nClinician/facility source: %s\nRecorded IDDSI food level: %d\nRecorded IDDSI drink level: %d\nNotes/exceptions: %s\n",
                plan->patient_alias[0] ? plan->patient_alias : "(not recorded)",
                plan->caregiver[0] ? plan->caregiver : "(not recorded)",
                plan->source[0] ? plan->source : "(missing)",
                plan->food_level, plan->drink_level,
                plan->notes[0] ? plan->notes : "(none recorded)");
    } else {
        appendf(out, out_sz, "Plan: (not supplied — confirm professional order before use)\n");
    }
    appendf(out, out_sz,
            "\nRecent checks / prep uncertainty:\n%s\n\nRoute-away flags / incidents:\n%s\n\nQuestions for SLP/dietitian/clinician:\n%s\n\n%s\n",
            recent_checks && recent_checks[0] ? recent_checks : "(none recorded)",
            route_flags && route_flags[0] ? route_flags : "(none recorded)",
            questions && questions[0] ? questions : "(none recorded)",
            bolusa_disclaimer());
}

void bolusa_sample(char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    appendf(out, out_sz,
            "BOLUSA SAMPLE (plain JSON-ish text)\n"
            "plan: { patient_alias: \"Pat\", caregiver: \"Alex\", source: \"SLP discharge note 2026-05-01\", food_level: 5, drink_level: 2, notes: \"No mixed textures unless specifically cleared. Supervise meals.\" }\n"
            "meal_items: [\n"
            "  { item: \"minced turkey with thick sauce\", mixed: false, thin_liquid: false, hard: false, sticky: false, crumbly: false, supervised: yes },\n"
            "  { item: \"chicken noodle soup with thin broth\", mixed: true, thin_liquid: true, supervised: yes },\n"
            "  { item: \"crumbly cracker substitution\", crumbly: true, substitution: true, supervised: no }\n"
            "]\n"
            "incident_flags: choking, breathing-trouble, wet-voice, fever-chest, dehydration, sudden-change, repeated-coughing, angio-neuro\n"
            "%s\n",
            bolusa_disclaimer());
}
