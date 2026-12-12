/* Rules Bootstrap -- dependency composition and owner lifecycle. */
#ifndef HAP_BOOTSTRAP_RULES_H
#define HAP_BOOTSTRAP_RULES_H

#include <hap/rules.h>
#include <hap/time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Strings must be nonempty and at most HAP_INPUT_IDENTIFIER_MAX_BYTES.
 * rule_id is nonzero/unique. group=0 is independent; other IDs are exclusive.
 * required/forbidden bits cannot overlap. Larger priority wins. */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t rule_id;
  const char *input_action_id;
  hap_input_phase_t phase;
  uint64_t required_facts;
  uint64_t forbidden_facts;
  int32_t priority;
  uint32_t mutex_group;
  uint32_t cooldown_ms;
  const char *action_id;
  const char *compensation_action_id; /* NULL disables compensation */
} hap_rule_config_t;

#define HAP_RULE_CONFIG_INITIALIZER \
  {sizeof(hap_rule_config_t), HAP_RULES_VERSION, 0, NULL, 0, 0, 0, 0, 0, 0, \
   NULL, NULL}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_clock_t *clock;
  const hap_rule_config_t *rules;
  uint32_t rule_count;
  uint32_t dedup_capacity;
} hap_rules_config_t;

#define HAP_RULES_CONFIG_INITIALIZER \
  {sizeof(hap_rules_config_t), HAP_RULES_VERSION, NULL, NULL, 0, 0}

/* Config and strings copied; Clock borrowed until destroy. Positive bounded
 * capacities required. No allocation during evaluate/take/complete. */
hap_status_t hap_bootstrap_rules_create(const hap_rules_config_t *config,
                                        hap_rules_t **out_rules);

/* Lifecycle calls require external exclusion from all other calls. start binds
 * a nonzero, caller-assigned Runtime generation; use a new value after every
 * Input Runtime restart. Clear dedup/cooldown on start; tokens never reused. */
hap_status_t hap_bootstrap_rules_start(hap_rules_t *rules, uint64_t generation);

/* Stop Input Runtime first (callback barrier), then drain pending/active rules
 * including compensations. stop returns WOULD_BLOCK until all are completed.
 * No implicit physical cancellation. destroy requires stopped state. */
hap_status_t hap_bootstrap_rules_stop(hap_rules_t *rules);
hap_status_t hap_bootstrap_rules_destroy(hap_rules_t *rules);

#ifdef __cplusplus
}
#endif
#endif
