#include "bolusa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *f) {
    fprintf(f,
        "bolusa - IDDSI dysphagia texture safety caregiver handoff (C CLI)\n\n"
        "Usage:\n"
        "  bolusa --help\n"
        "  bolusa sample\n"
        "  bolusa check --food-level <0-7> --drink-level <0-4> --item <text> [--source <text>]\n"
        "               [--caregiver <name>] [--patient <alias>] [--notes <text>]\n"
        "               [--mixed] [--thin-liquid] [--sticky] [--hard] [--crumbly]\n"
        "               [--substitution] [--supervised yes|no]\n"
        "  bolusa incident [--choking] [--breathing-trouble] [--wet-voice]\n"
        "                  [--fever-chest] [--dehydration] [--sudden-change]\n"
        "                  [--repeated-coughing] [--angio-neuro]\n"
        "  bolusa report --food-level <0-7> --drink-level <0-4> [--source <text>]\n"
        "                [--caregiver <name>] [--patient <alias>] [--notes <text>]\n"
        "                [--recent <text>] [--flags <text>] [--questions <text>]\n\n"
        "Important: Bolusa never recommends IDDSI levels; it records clinician/facility orders only.\n");
}

static int streq(const char *a, const char *b) { return strcmp(a, b) == 0; }

static const char *need_value(int *i, int argc, char **argv) {
    if (*i + 1 >= argc) return NULL;
    (*i)++;
    return argv[*i];
}

static void copy_text(char *dst, size_t dst_sz, const char *src) {
    if (!dst || dst_sz == 0) return;
    if (!src) src = "";
    snprintf(dst, dst_sz, "%s", src);
}

static int parse_int_arg(const char *s, int *out) {
    char *end = NULL;
    long v;
    if (!s || !*s) return 0;
    v = strtol(s, &end, 10);
    if (*end != '\0') return 0;
    *out = (int)v;
    return 1;
}

static void defaults(BolusaPlan *plan) {
    memset(plan, 0, sizeof(*plan));
    plan->food_level = -1;
    plan->drink_level = -1;
    copy_text(plan->source, sizeof(plan->source), "CLI-entered clinician/facility order (source detail not provided)");
}

static int parse_plan_flag(BolusaPlan *plan, int *i, int argc, char **argv) {
    const char *arg = argv[*i];
    const char *v;
    if (streq(arg, "--food-level")) {
        v = need_value(i, argc, argv);
        return v && parse_int_arg(v, &plan->food_level);
    }
    if (streq(arg, "--drink-level")) {
        v = need_value(i, argc, argv);
        return v && parse_int_arg(v, &plan->drink_level);
    }
    if (streq(arg, "--source")) {
        v = need_value(i, argc, argv); if (!v) return 0;
        copy_text(plan->source, sizeof(plan->source), v); return 1;
    }
    if (streq(arg, "--caregiver")) {
        v = need_value(i, argc, argv); if (!v) return 0;
        copy_text(plan->caregiver, sizeof(plan->caregiver), v); return 1;
    }
    if (streq(arg, "--patient")) {
        v = need_value(i, argc, argv); if (!v) return 0;
        copy_text(plan->patient_alias, sizeof(plan->patient_alias), v); return 1;
    }
    if (streq(arg, "--notes")) {
        v = need_value(i, argc, argv); if (!v) return 0;
        copy_text(plan->notes, sizeof(plan->notes), v); return 1;
    }
    return -1;
}

static int cmd_sample(void) {
    char out[BOLUSA_TEXT];
    bolusa_sample(out, sizeof(out));
    fputs(out, stdout);
    return 0;
}

static int cmd_check(int argc, char **argv) {
    BolusaPlan plan;
    BolusaCheck check;
    char out[BOLUSA_TEXT];
    int i;
    defaults(&plan);
    memset(&check, 0, sizeof(check));
    check.plan = &plan;
    check.supervised = -1;

    for (i = 2; i < argc; i++) {
        int p = parse_plan_flag(&plan, &i, argc, argv);
        const char *v;
        if (p == 1) continue;
        if (p == 0) { fprintf(stderr, "Missing or invalid value for %s\n", argv[i]); return 2; }
        if (streq(argv[i], "--item")) {
            v = need_value(&i, argc, argv); if (!v) { fprintf(stderr, "--item requires text\n"); return 2; }
            copy_text(check.item, sizeof(check.item), v);
        } else if (streq(argv[i], "--mixed")) check.mixed = 1;
        else if (streq(argv[i], "--thin-liquid")) check.thin_liquid = 1;
        else if (streq(argv[i], "--sticky")) check.sticky = 1;
        else if (streq(argv[i], "--hard")) check.hard = 1;
        else if (streq(argv[i], "--crumbly")) check.crumbly = 1;
        else if (streq(argv[i], "--substitution") || streq(argv[i], "--unsafe-substitution")) check.unsafe_substitution = 1;
        else if (streq(argv[i], "--supervised")) {
            v = need_value(&i, argc, argv); if (!v) { fprintf(stderr, "--supervised requires yes or no\n"); return 2; }
            if (streq(v, "yes") || streq(v, "y")) check.supervised = 1;
            else if (streq(v, "no") || streq(v, "n")) check.supervised = 0;
            else { fprintf(stderr, "--supervised must be yes or no\n"); return 2; }
        } else {
            fprintf(stderr, "Unknown check option: %s\n", argv[i]);
            return 2;
        }
    }
    bolusa_check_texture(&check, out, sizeof(out));
    fputs(out, stdout);
    return (bolusa_validate_food_level(plan.food_level) && bolusa_validate_drink_level(plan.drink_level)) ? 0 : 2;
}

static int cmd_incident(int argc, char **argv) {
    BolusaIncident incident;
    char out[BOLUSA_TEXT];
    int i;
    memset(&incident, 0, sizeof(incident));
    for (i = 2; i < argc; i++) {
        if (streq(argv[i], "--choking")) incident.choking = 1;
        else if (streq(argv[i], "--breathing-trouble") || streq(argv[i], "--airway")) incident.breathing_trouble = 1;
        else if (streq(argv[i], "--wet-voice") || streq(argv[i], "--gurgly-voice")) incident.wet_voice = 1;
        else if (streq(argv[i], "--fever-chest") || streq(argv[i], "--chest-symptoms")) incident.fever_chest = 1;
        else if (streq(argv[i], "--dehydration")) incident.dehydration = 1;
        else if (streq(argv[i], "--sudden-change") || streq(argv[i], "--sudden-swallow-change")) incident.sudden_swallow_change = 1;
        else if (streq(argv[i], "--repeated-coughing") || streq(argv[i], "--coughing")) incident.repeated_coughing = 1;
        else if (streq(argv[i], "--angio-neuro") || streq(argv[i], "--neurologic") || streq(argv[i], "--swelling")) incident.angio_neuro = 1;
        else { fprintf(stderr, "Unknown incident option: %s\n", argv[i]); return 2; }
    }
    bolusa_incident_report(&incident, out, sizeof(out));
    fputs(out, stdout);
    return 0;
}

static int cmd_report(int argc, char **argv) {
    BolusaPlan plan;
    char out[BOLUSA_TEXT];
    char recent[512] = "";
    char flags[512] = "";
    char questions[512] = "";
    int i;
    defaults(&plan);
    for (i = 2; i < argc; i++) {
        int p = parse_plan_flag(&plan, &i, argc, argv);
        const char *v;
        if (p == 1) continue;
        if (p == 0) { fprintf(stderr, "Missing or invalid value for %s\n", argv[i]); return 2; }
        if (streq(argv[i], "--recent")) { v = need_value(&i, argc, argv); if (!v) return 2; copy_text(recent, sizeof(recent), v); }
        else if (streq(argv[i], "--flags")) { v = need_value(&i, argc, argv); if (!v) return 2; copy_text(flags, sizeof(flags), v); }
        else if (streq(argv[i], "--questions")) { v = need_value(&i, argc, argv); if (!v) return 2; copy_text(questions, sizeof(questions), v); }
        else { fprintf(stderr, "Unknown report option: %s\n", argv[i]); return 2; }
    }
    bolusa_handoff_report(&plan, recent, flags, questions, out, sizeof(out));
    fputs(out, stdout);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2 || streq(argv[1], "--help") || streq(argv[1], "-h") || streq(argv[1], "help")) {
        usage(stdout);
        return 0;
    }
    if (streq(argv[1], "sample")) return cmd_sample();
    if (streq(argv[1], "check")) return cmd_check(argc, argv);
    if (streq(argv[1], "incident")) return cmd_incident(argc, argv);
    if (streq(argv[1], "report")) return cmd_report(argc, argv);
    fprintf(stderr, "Unknown subcommand: %s\n", argv[1]);
    usage(stderr);
    return 2;
}
