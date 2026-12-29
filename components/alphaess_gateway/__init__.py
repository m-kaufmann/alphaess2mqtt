"""Read-only AlphaESS / AC-THOR Modbus TCP foundation."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, sensor, socket, text_sensor
from esphome.components import esp32, wifi
from esphome.components.http_request.update import HttpRequestUpdate
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32", "wifi", "web_server"]
AUTO_LOAD = ["binary_sensor", "sensor", "text_sensor", "json", "web_server_base"]
ns = cg.esphome_ns.namespace("alphaess_gateway")
Gateway = ns.class_("Gateway", cg.PollingComponent)


def endpoint_schema(unit, fields, port=502):
    values = {
        cv.Optional("host", default="0.0.0.0"): cv.ipv4address,
        cv.Optional("port", default=port): cv.port,
        cv.Optional("unit_id", default=unit): cv.int_range(min=1, max=247),
        cv.Optional("connected"): binary_sensor.binary_sensor_schema(),
        cv.Optional("diagnostic"): text_sensor.text_sensor_schema(),
    }
    for key, watts in fields.items():
        options = {"accuracy_decimals": 0}
        if watts:
            options.update(unit_of_measurement="W", device_class="power", state_class="measurement")
        elif key.endswith("_energy") or key.endswith("_energy_today"):
            options.update(unit_of_measurement="kWh", device_class="energy", state_class="total_increasing", accuracy_decimals=3)
        elif key == "battery_soc":
            options.update(unit_of_measurement="%", device_class="battery", state_class="measurement", accuracy_decimals=1)
        values[cv.Optional(key)] = sensor.sensor_schema(**options)
    return cv.Schema(values)


ALPHA_FIELDS = {
    'grid_register_raw': False,
    'grid_power': True,
    'grid_import_energy': False,
    'grid_export_energy': False,
    'battery_soc': False,
    'battery_status': False,
    'battery_power': True,
    'battery_charge_energy': False,
    'battery_discharge_energy': False,
    'inverter_power': True,
    'pv1_power': True,
    'pv2_power': True,
    'pv3_power': True,
    'pv_meter_power': True,
    'inverter_pv_energy': False,
    'inverter_mode': False,
    'system_pv_energy': False,
    'system_fault': False,
    'pv_dc_power': True,
    'pv_total_power': True,
    'house_power': True,
    'pv4_power': True,
    'grid_import_power': True,
    'grid_export_power': True,
    'battery_charge_power': True,
    'battery_discharge_power': True,
    'pv_energy_today': False,
    'grid_import_energy_today': False,
    'grid_export_energy_today': False,
    'battery_charge_energy_today': False,
    'battery_discharge_energy_today': False,
    'house_energy_today': False,
}
ACTHOR_FIELDS = {"status_code": False, "relay_state": False, "load_state": False,
                 "power": True, "solar_share": True, "grid_share": True}

CONFIG_SCHEMA = cv.All(
    cv.Schema({
        cv.GenerateID(): cv.declare_id(Gateway),
        cv.Optional("firmware_update"): cv.use_id(HttpRequestUpdate),
        cv.Optional("alphaess", default={}): endpoint_schema(85, ALPHA_FIELDS),
        cv.Optional("acthor", default={}): endpoint_schema(1, ACTHOR_FIELDS, 80),
    }).extend(cv.polling_component_schema("5s")),
    socket.consume_sockets(5, "alphaess_gateway"),
    socket.consume_sockets(1, "alphaess_proxy", socket.SocketType.TCP_LISTEN),
    socket.consume_sockets(1, "alphaess_time", socket.SocketType.UDP),
)


async def to_code(config):
    wifi.request_wifi_scan_results_listener()
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    esp32.include_builtin_idf_component("mqtt")
    esp32.add_idf_sdkconfig_option("CONFIG_MBEDTLS_CERTIFICATE_BUNDLE", True)
    esp32.add_idf_sdkconfig_option("CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_FULL", True)
    esp32.add_idf_sdkconfig_option("CONFIG_MQTT_OUTBOX_EXPIRED_TIMEOUT_MS", 1000)
    if "firmware_update" in config:
        cg.add_define("USE_ALPHAESS2MQTT_UPDATE")
        updater = await cg.get_variable(config["firmware_update"])
        cg.add(var.set_firmware_update(updater))
    for index, name in enumerate(("alphaess", "acthor")):
        endpoint = config[name]
        cg.add(var.set_endpoint(index, str(endpoint["host"]), endpoint["port"], endpoint["unit_id"]))
        if "connected" in endpoint:
            value = await binary_sensor.new_binary_sensor(endpoint["connected"])
            cg.add(var.set_connected(index, value))
        if "diagnostic" in endpoint:
            value = await text_sensor.new_text_sensor(endpoint["diagnostic"])
            cg.add(var.set_diagnostic(index, value))
        fields = ALPHA_FIELDS if index == 0 else ACTHOR_FIELDS
        for field_index, field in enumerate(fields):
            if field in endpoint:
                value = await sensor.new_sensor(endpoint[field])
                cg.add(var.set_value(index, field_index, value))
