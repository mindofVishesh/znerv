"""Host diagnostics. Codes describe observations, never electrical verification."""
CATALOG = {
    "DEVICE_DISCONNECTED": ("info", "host-observed"),
    "DEVICE_RECONNECTED": ("info", "host-observed"),
    "RECONNECT_FAILED": ("error", "host-observed"),
    'HEARTBEAT_TIMEOUT': ('error', 'device-reported'),
    'USER_ESTOP': ('warning', 'device-reported'),
    'STATUS_STALE': ('error', 'host-observed'),
    'STATUS_RECOVERED': ('info', 'host-observed'),
    'TRANSPORT_READ_ERROR': ('error', 'host-observed'),
    'INVALID_MESSAGE': ('warning', 'host-observed'),
    'COMMAND_OUTCOME_UNKNOWN': ('error', 'host-observed'),
    'COMMAND_REJECTED': ('warning', 'host-observed'),
    'BACKEND_STARTED': ('info', 'host-observed'),
    'BACKEND_STOPPED': ('info', 'host-observed'),
    'DEVICE_FAULT_REPORTED': ('error', 'device-reported'),
    'DEVICE_FAULT_CLEARED': ('info', 'device-reported'),
}
# Reserved, not detected by current hardware or simulator.
UNAVAILABLE = ['CURRENT_OUT_OF_RANGE','VOLTAGE_OUT_OF_RANGE','ELECTRODE_FAULT','BATTERY_FAULT','BMS_FAULT','HARDWARE_SHUTDOWN_FAILURE']
