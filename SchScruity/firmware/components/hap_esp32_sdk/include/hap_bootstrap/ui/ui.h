/* UI Bootstrap -- Composition creation for a declarative Product document. */
#ifndef HAP_BOOTSTRAP_UI_UI_H
#define HAP_BOOTSTRAP_UI_UI_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/output/display/display.h>
#include <hap/ui/ui.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_UI_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_display_t *display;
  const char *document_json;
  size_t document_json_bytes;
  hap_ui_action_handler_fn action_handler;
  void *action_context;
} hap_ui_config_t;

#define HAP_UI_CONFIG_INITIALIZER(display_, json_, json_bytes_)              \
  {(uint32_t)sizeof(hap_ui_config_t), HAP_UI_CONFIG_VERSION, (display_),     \
   (json_), (json_bytes_), NULL, NULL}

/*
 * Parses and validates a JSON 1.1 document once. display is borrowed and must
 * outlive UI. JSON storage may be released after this call returns.
 *
 * Document: version="1.1", pages=[{id, components, layout?}], optional
 * clear_rgb (default 0x090E16) and power ("on"/"off"). Maximum 64 components
 * per document, 16 per page; component id and slot must be unique per page.
 * Component: {id,type,slot,props?,bindings?,layout?,action?,animations?}. Built-ins:
 * hap.text, hap.button, hap.image, hap.expression, hap.surface, hap.progress,
 * hap.gauge, hap.arc, hap.bar, hap.panel, hap.status, hap.icon, hap.heatmap, hap.sparkline.
 * One Scene layer per component, including a complete chart.
 *
 * Default appearance is dark instrumentation, no theme selection required.
 * Text/button props: text, font (slot/caption/body/title/numeric, default
 * body), align (start/center/end, default start for text, center for button), background_enabled.
 * Shared props: foreground_rgb, background_rgb, radius (default 8), padding
 * (default 8 for buttons, 0 otherwise), border_width (default 1 for panels,
 * 0 otherwise), border_rgb (default 0x283648),
 * state (normal/pressed/selected/disabled). Colors are RGB888 decimal JSON
 * integers, dimensions 0..1024 pixels. State overrides colors; disabled dims.
 * Explicit colors override normal defaults. text_scale only applies to
 * font="slot". Other font roles require Composition mappings.
 * Progress/gauge: value (default 0), maximum/max (default 100), show_label
 * (default false); bindings.value refers to a u32 State. start_angle defaults
 * to 135 (0..359), sweep_angle to 270 (1..360), thickness to 6 (1..128).
 * Gauge segments=0 (solid) or 2..72, <= sweep_angle. Gradient stops:
 * gradient_start_rgb=0xFF4A3A, gradient_mid_rgb=0xFFC43D,
 * gradient_end_rgb=0x20D990. Nonzero segments is only valid for hap.gauge.
 * Bar: minimum/min (default 0), maximum/max (default 100), value (defaults to
 * minimum), rounded (boolean, default true). Requires 0 <= minimum < maximum
 * <= 32767 and minimum <= value <= maximum. bindings.value reads u32 State;
 * absent State uses props, wrong type/out-of-range fails present (no clamping).
 * Foreground defaults to 0x329DFF, background to 0x151D29. Fills the resolved
 * rectangle: width >= height is horizontal left-to-right, otherwise vertical
 * bottom-to-top. At minimum empty, maximum full. No text or show_label=true;
 * use a separate text component. Padding is zero; rounded controls fill caps,
 * not shared radius. Supports shared opacity/offset animations, not arc_start.
 * Composition must allow BAR on its Slot; Renderer capability is checked at present.
 * Arc uses foreground_rgb, start_angle (integer degrees 0..359, default 135),
 * sweep_angle (0..360, default 270), thickness (1..128, default 6), and rounded
 * (boolean, default true). No segments or text content. bindings.value optionally
 * supplies sweep_angle from u32 State, not a percentage; absent State uses props.
 * The resolved Arc rectangle must be square and fit its thickness.
 * Shared props.opacity is 0..255, default 255; disabled multiplies it by 100/255.
 * Optional component-level animations is an array of 0..4 objects. Required:
 * property (opacity/offset_x/offset_y/arc_start), from, to, duration_ms (>0).
 * Optional repeat_count defaults to 0 (forever), alternate to false; a repeated
 * cycle includes the return leg when alternate=true. Properties must be unique;
 * duplicate/unknown animation fields and duplicate animations arrays are rejected.
 * Opacity endpoints are 0..255; offsets are integer pixels -32767..32767 relative
 * to resolved layout. arc_start is only valid on hap.arc, integer degrees
 * -360..360; UI converts it to Display tenths. Animated opacity multiplies props
 * opacity and disabled dimming. Renderer capability checks happen at present.
 * Animations do not move Input hit regions. Unchanged component content/layout
 * preserves playback; removing/recreating the component restarts it.
 * Charts require values=[1..24 integers], each 0..maximum (1..65535,
 * default 100). columns defaults to 12 (1..sample count), gap to 4 (0..32),
 * radius to 3 (0..16), thickness to 2 (1..16). Heatmap is row-major;
 * sparkline needs >=2 samples, equal X spacing, 0 at bottom, maximum at top.
 * columns/gap/radius only affect heatmap. Chart colors default to
 * foreground_rgb=0x18B7B6, background_rgb=0x142236. Charts have no bindings;
 * update samples with hap_ui_set_component_values(), then present.
 * Panel needs no text. Status is
 * a dot (default green). Icon props.icon: camera/records/check/settings;
 * custom icons use hap.image and a registered asset_name.
 *
 * Page layout: {x,y,width,height,columns?,padding?,gap?}. width/height are
 * required; columns defaults to 1 (1..16), padding to 12, gap to 8. Values
 * are 0..32767. Components without their own layout fill equal cells in
 * array order (columns=1 is a column; columns=count is a row). Remaining
 * division pixels stay at the end. Composition must map participating Slots
 * to the SAME area; x/y are offsets within it. Individual component layout,
 * including {}, opts out of flow. No nesting, spanning or content auto-size.
 * Component layout: anchor or horizontal_anchor/vertical_anchor
 * (start/center/end), offset_x/offset_y, width/height, optional slot.
 * Renderer resolves bounds and rejects impossible rectangles or padding.
 *
 * bindings has at most one content binding: text/asset_name/expression_id/
 * frame/value. Surface requires frame State before present; other types can
 * use props defaults. action.id is dispatched only by explicit activation.
 * Input owns hit regions and press/release integration; layout does not
 * automatically move touch regions. UI state methods require explicit present.
 * Version 1.0 must be migrated; this release requires rebuilt SDK consumers.
 */
hap_status_t hap_bootstrap_ui_create(const hap_ui_config_t *config,
                                     hap_ui_t **out_ui);
hap_status_t hap_bootstrap_ui_destroy(hap_ui_t *ui);

#ifdef __cplusplus
}
#endif

#endif
