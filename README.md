# Bolusa

Bolusa is a dependency-light C command-line tool for caregiver IDDSI dysphagia texture safety handoff. It records an existing clinician/facility plan, runs conservative texture/incident checklists, and prints handoff text for caregivers, SLPs, dietitians, or clinicians.

Bolusa **does not** diagnose dysphagia, choose or recommend diet levels, calculate thickener doses, alter medications, teach swallowing maneuvers, or replace emergency/clinical care. It only records clinician-prescribed IDDSI food and drink levels and flags uncertainty.

## Build

```sh
make
make test
```

Clean generated files:

```sh
make clean
```

## CLI

```sh
./bolusa --help
./bolusa sample
```

### Texture safety check

```sh
./bolusa check --food-level 5 --drink-level 2 --item "chicken noodle soup" \
  --source "SLP discharge note" --mixed --thin-liquid --supervised yes
```

Supported plan fields:

- `--food-level <0-7>`: recorded clinician-prescribed IDDSI food level
- `--drink-level <0-4>`: recorded clinician-prescribed IDDSI drink level
- `--source <text>`: clinician/facility/order source
- `--caregiver <name>`
- `--patient <alias>`
- `--notes <text>`

Supported check flags:

- `--mixed`: mixed liquid/solid texture such as soup with chunks, cereal in milk, juicy fruit, melting foods
- `--thin-liquid`: thin liquid present; flagged as mismatch when locked drink level is above 0
- `--sticky`
- `--hard`
- `--crumbly`
- `--substitution` or `--unsafe-substitution`: unverified brand/recipe/restaurant/product substitution
- `--supervised yes|no`

Output is intentionally conservative: warnings say to hold/confirm uncertainty rather than declaring an item safe.

### Incident gate

```sh
./bolusa incident --choking --breathing-trouble
./bolusa incident --wet-voice --repeated-coughing
./bolusa incident
```

Red symptom flags route to `ROUTE_AWAY`:

- `--choking`
- `--breathing-trouble` / `--airway`
- `--wet-voice` / `--gurgly-voice`
- `--fever-chest` / `--chest-symptoms`
- `--dehydration`
- `--sudden-change` / `--sudden-swallow-change`
- `--repeated-coughing` / `--coughing`
- `--angio-neuro` / `--neurologic` / `--swelling`

With no red flags, the tool prints `MONITOR` plus the same conservative disclaimer.

### Handoff report

```sh
./bolusa report --food-level 5 --drink-level 2 \
  --patient "Pat" --caregiver "Alex" --source "SLP discharge note" \
  --notes "Supervise meals; no mixed textures unless cleared" \
  --recent "Soup with chunks and thin broth flagged; cracker substitution held" \
  --flags "wet/gurgly voice after lunch on Tuesday" \
  --questions "Is this thickened drink brand acceptable at serving temperature?"
```

The report includes the recorded plan, recent checks, route-away flags/incidents, and questions for the care team.

## Files

- `main.c` — thin CLI parsing and dispatch
- `bolusa.c` — core validation, checker, incident gate, sample, and report logic
- `bolusa.h` — public structs and functions
- `test_bolusa.c` — unit tests using `greatest.h`
- `Makefile` — build/test/clean targets

## Safety framing

Bolusa is for local documentation and conservative handoff support under an existing professional recommendation. For choking, breathing trouble, sudden neurologic/allergic signs, fever/chest symptoms after meals, dehydration, sudden swallow change, repeated coughing, or wet/gurgly voice, follow local emergency procedures and contact the appropriate clinician/SLP/dietitian rather than trying to optimize food preparation in the tool.
