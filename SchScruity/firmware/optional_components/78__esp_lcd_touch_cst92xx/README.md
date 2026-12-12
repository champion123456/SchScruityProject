# CST92xx touch component

HAP-maintained patch of `78/esp_lcd_touch_cst92xx` 0.1.0 for CST9217/CST9220.
The patched version is recorded in `idf_component.yml`. The upstream input
driver SHA-256 is `629230e920c73ad1b1c077168339e34dda463af86db1d80420b60fd05163b52a`.
Source: [ESP Component Registry](https://components.espressif.com/components/78/esp_lcd_touch_cst92xx/versions/0.1.0).
Copyright 2026 MicroPixel contributors; the original [MIT license](LICENSE) is
retained. Protocol behavior was cross-checked against SensorLib's MIT-licensed
TouchDrvCST92xx; no SensorLib source is vendored.

## Local changes

- An ACK echo requires bytes 0 and 6 to both equal `0xAB`. It returns `ESP_OK`,
  retains the contact cache and sends no ACK. A later real report updates the
  cache; no timeout fabricates a release or reconstructs a previously lost one.
- Fresh reports retain the ACK and decoding path. Transport and malformed-frame
  errors remain errors. Rate-limited `CST92XX_DIAG` records distinguish errors
  from `no_new_report` (`errors=0`).
- Invalid chip IDs retry only D204, at most three reads separated by 10 ms.
  CST9217/CST9220 are still the only accepted IDs. Transport failures retain
  their register retry bound and error result.
- The shared `espressif/esp_lcd_touch` dependency is pinned to 1.2.0, matching
  the HAP SDK build dependency.

## Select in a Firmware Scaffold

Keep this directory at `optional_components/78__esp_lcd_touch_cst92xx`. In
`main/idf_component.yml`, declare the original component identity:

```yaml
dependencies:
  78/esp_lcd_touch_cst92xx:
    version: "==0.1.0"
    override_path: "../optional_components/78__esp_lcd_touch_cst92xx"
```

The local override supplies the patched version, without downloading another
copy of the registry driver. Component Manager adds the dependency to `main`;
an explicit CMake dependency must use `78__esp_lcd_touch_cst92xx`. Do not rename
the component or add `optional_components/` to `EXTRA_COMPONENT_DIRS`. Projects
that do not select it do not resolve or compile the touch dependency.

Remove old CST92xx copies from `components/` or `EXTRA_COMPONENT_DIRS`, then run
`idf.py reconfigure` to update dependency resolution. The scaffold rejects a
selected CST92xx from any other location. Check that `dependencies.lock` resolves
`78/esp_lcd_touch_cst92xx` to this local directory and that the build includes
only `78__esp_lcd_touch_cst92xx` for this controller.

In Composition, include `esp_lcd_touch_cst92xx.h` and create the controller with
`esp_lcd_touch_new_i2c_cst92xx`. Use the standard `esp_lcd_touch` API. Configure
`CONFIG_ESP_LCD_TOUCH_MAX_POINTS` to at least 2; I2C address is `0x5A`. Board
wiring, reset/interrupt GPIO, coordinate mapping and bus ownership belong to the
product. Keep exactly one report reader per controller; the driver owns ACKs.
The component never initializes hardware merely by being selected.
