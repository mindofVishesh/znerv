# December 2 UI changes
- Regular Stop confirmation explicitly explains 30-second commanded ramp-down; ESTOP description explains immediate zero request, not verified physical shutdown.
- History exports all retained browser-local records as CSV, including optional mood values, timestamps, observed duration, requested current, outcome, reason and provenance. Blank values remain blank. Spreadsheet formula-like text is escaped.
- Connection labels reflect fresh BLE controller telemetry rather than claiming simulation or connection unconditionally. DAC enable state is not exposed by the existing BLE protocol, so actual output remains unverified.
- Newly recorded BLE sessions use device-reported provenance. Old records retain their original simulated provenance; no speculative migration.
- No firmware, backend or communication protocol changes. Existing emergency command priority and electrical safety limitations remain. Keep stimulation assembly disconnected.
