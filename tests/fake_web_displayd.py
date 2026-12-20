#!/usr/bin/env python3
"""DisplayD settings and text routes through the signed web page and ESPHome API."""
import json, os, tempfile
from aioesphomeapi import NumberInfo, SwitchInfo
from esphome_common import check, home_assistant, run, until
from webclient import req

PORT, HTTP_PORT, WEB, HTTPS_PORT, SELF_PORT = 17201, 17202, 17203, 17204, 17205
TRACE = tempfile.mktemp()


def trace():
    try: return open(TRACE).read().splitlines()
    except OSError: return []


async def main(e):
    ha = await home_assistant(e)
    c, by = ha.cli, ha.by
    expected = {"matrix_display", "matrix_display_adaptive_brightness", "matrix_display_brightness", "display_text_timeout"}
    check(expected <= set(by) and isinstance(by.get("matrix_display"), SwitchInfo)
          and isinstance(by.get("matrix_display_adaptive_brightness"), SwitchInfo)
          and isinstance(by.get("matrix_display_brightness"), NumberInfo),
          f"DisplayD switches and number entities listed: {sorted(expected & set(by))}")
    services = (await c.list_entities_services())[1]
    svc = next((s for s in services if s.name == "matrix_display_text"), None)
    check(svc is not None and [a.name for a in svc.args] == ["text"], f"the text action lists one text argument: {svc}")

    b = e.page
    for name, value, call in (("display_on", "off", "power 0"),
                              ("display_adaptive_brightness", "off", "adaptive 0"),
                              ("display_brightness", 72, "brightness 72"),
                              ("display_text_timeout", 17, None)):
        result = b.set(**{name: value})
        check(result.get("applied") == 1 and e.conf().get(name) == str(value), f"{name} persisted through the signed page")
        if call: check(call in trace(), f"{name} reached the DisplayD adapter: {trace()}")

    text = "Thanks ☁️"
    st, _, body = b.call("POST", "/api/display/text", json.dumps({"text": text}).encode())
    result = json.loads(body)
    check(st == 200 and result == {"queued": True, "timeout": 17} and f"render 17 {text.encode().hex()}" in trace(),
          f"the signed web action sends Unicode text using the configured timeout: {result}, {trace()}")
    body = json.dumps({"text": "x" * 256}).encode()
    st, _, _ = req(WEB, "POST", "/api/display/text", body, b.headers("POST", "/api/display/text", body))
    check(st == 400, "text over the 255-byte limit is refused")
    body = b'{"text":"before\\u0000after"}'
    st, _, _ = req(WEB, "POST", "/api/display/text", body, b.headers("POST", "/api/display/text", body))
    check(st == 400, "embedded NUL text is refused")

    if svc:
        await c.execute_service(svc, {"text": "Café ☁️"})
        await until(lambda: "render 17 436166c3a920e29881efb88f" in trace())
        check("render 17 436166c3a920e29881efb88f" in trace(), "ESPHome uses the configured default timeout")


run(main, (PORT, HTTP_PORT, WEB, HTTPS_PORT, SELF_PORT), {"HASSMIC_FAKE_DISPLAYD": "1", "HASSMIC_FAKE_DISPLAYD_LOG": TRACE}, log=True)
