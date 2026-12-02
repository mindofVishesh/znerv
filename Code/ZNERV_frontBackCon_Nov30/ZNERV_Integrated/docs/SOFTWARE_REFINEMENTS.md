# Final software refinements (unexecuted)
- Connection management uses the configured transport only. Disconnect requires a fresh IDLE report; reconnect constructs a new gateway and never replays commands. Unavailable startup transport leaves the API available for explicit reconnect.
- Full diagnostic JSON export includes all records, not just the selected page. Local synthetic data only; large exports currently use memory.
- Authentication and connection test cases added, not executed. Existing tests may require adjustment after integration.
- BLE link pairing/encryption remains outstanding; no physical output is enabled. Do not connect stimulation hardware to people. ADC and independent shutdown require electrical design and validation.
- Run later: install backend requirements and npm dependencies, configure credentials, run Python unit tests and frontend tests/build, then local mock UI. Only after reviewing results, compile and flash simulation firmware with electrical assembly disconnected; test serial and BLE separately.
- Check keyboard focus, dialog cancellation and focus return, contrast, responsive layout, and screen-reader status announcements manually. No WCAG conformance claim.
