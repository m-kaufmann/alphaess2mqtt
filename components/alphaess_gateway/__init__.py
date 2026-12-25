"""Read-only AlphaESS / AC-THOR Modbus TCP foundation."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, sensor, socket, text_sensor
from esphome.components.http_request.update import HttpRequestUpdate
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32", "wifi", "web_server"]
AUTO_LOAD = ["binary_sensor", "sensor", "text_sensor", "json", "web_server_base"]
ns = cg.esphome_ns.namespace("alphaess_gateway")
Gateway = ns.class_("Gateway", cg.PollingComponent)


def endpoint_schema(unit, fields):
    values = {
        cv.Optional("host", default="0.0.0.0"): cv.ipv4address,
        cv.Optional("port", default=502): cv.port,
        cv.Optional("unit_id", default=unit): cv.int_range(min=1, max=247),
        cv.Optional("connected"): binary_sensor.binary_sensor_schema(),
        cv.Optional("diagnostic"): text_sensor.text_sensor_schema(),
    }
    for key, watts in fields.items():
        options = {"accuracy_decimals": 0}
        if watts:
            options.update(unit_of_measurement="W", device_class="power", state_class="measurement")
        values[cv.Optional(key)] = sensor.sensor_schema(**options)
    return cv.Schema(values)


ALPHA_FIELDS = {"grid_register_raw": False}
ACTHOR_FIELDS = {"status_code": False, "relay_state": False, "load_state": False,
                 "power": True, "solar_share": True, "grid_share": True}

CONFIG_SCHEMA = cv.All(
    cv.Schema({
        cv.GenerateID(): cv.declare_id(Gateway),
        cv.Optional("firmware_update"): cv.use_id(HttpRequestUpdate),
        cv.Optional("alphaess", default={}): endpoint_schema(85, ALPHA_FIELDS),
        cv.Optional("acthor", default={}): endpoint_schema(1, ACTHOR_FIELDS),
    }).extend(cv.polling_component_schema("5s")),
    socket.consume_sockets(2, "alphaess_gateway"),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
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
