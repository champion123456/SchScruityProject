/* Event rules: bounded decisions and explicit asynchronous completion. */
#ifndef HAP_RULES_H
#define HAP_RULES_H

#include <stdbool.h>

#include <hap/input/action.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_RULES_VERSION UINT32_C(1)

typedef struct hap_rules hap_rules_t;

/* All calls are ordinary-task-only and use a bounded try-lock. WOULD_BLOCK
 * changes nothing. No callback or physical action runs inside this service. */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t token;
  uint32_t rule_id;
  hap_input_event_id_t event_id;
  const char *action_id; /* borrowed immutable string until destroy */
  bool compensation;
} hap_rules_delivery_t;

#define HAP_RULES_DELIVERY_INITIALIZER \
  {sizeof(hap_rules_delivery_t), HAP_RULES_VERSION, 0, 0, 0, NULL, false}

/* Called by the existing Input Action handler. facts is a product-defined
 * bitset snapshot, not a payload transport. Generation must equal start's
 * value. Duplicate event IDs in the configured ring return ALREADY_EXISTS.
 * HAP_OK consumes the event even when no rule matches. selected is optional.
 * Conditions: exact action/phase, all required bits, no forbidden bits.
 * Higher priority wins within a group, ties use declaration order. Occupied
 * groups/rules are skipped, never preempted. At most one pending run per rule.
 * Cooldown starts when selected, even if output later fails; it uses Clock,
 * not event timestamps. Events skipped while busy/cooling are not replayed. */
hap_status_t hap_rules_evaluate(
    hap_rules_t *rules, uint64_t generation,
    const hap_input_action_event_t *event, uint64_t facts, uint32_t *selected);

/* Product owner polls take and dispatches to an existing output executor.
 * Taking reserves a receipt; it does not claim output has completed. No work
 * returns NOT_FOUND. Highest pending priority first, declaration order ties.
 */
hap_status_t hap_rules_take(hap_rules_t *rules, hap_rules_delivery_t *out);

/* Call only after physical output ended/drained (including failures). Failure
 * queues the declared compensation once, retaining the mutex group throughout.
 * Compensation failure releases the group; no recursive compensation/retry.
 * Unknown/already completed tokens return NOT_FOUND. Completion is not inferred
 * from Input Ingress acceptance. result is the actual output HAP status. */
hap_status_t hap_rules_complete(hap_rules_t *rules, uint64_t token,
                                hap_status_t result);

#ifdef __cplusplus
}
#endif
#endif
