"""Run with Python, PyYAML and Jinja2. Simulates expected coordinator events."""
from pathlib import Path
from types import SimpleNamespace
import yaml
from jinja2.nativetypes import NativeEnvironment

class Loader(yaml.SafeLoader):
    pass

Loader.add_constructor("!input", lambda loader, node: loader.construct_scalar(node))
bp = yaml.load((Path(__file__).parents[1] / "hue-pad-native.yaml").read_bytes(), Loader)
inputs = bp["blueprint"]["input"]
env = NativeEnvironment()
assert len(bp["triggers"]) == 10
for ep in [*range(1, 10), 11]:
    event = dict(device_id="remote", endpoint_id=ep, cluster_id=6,
                 command="off" if ep == 11 else "on")
    trigger, = [t for t in bp["triggers"]
                if t["event_type"] == "zha_event" and t["event_data"] == event]
    for white in [False, True]:
        presets = {key: {k: inputs[v]["default"] for k, v in values.items()}
                   for key, values in bp["variables"]["presets"].items()}
        if ep != 11:
            presets[f"key_{ep}"].update(white=white, kelvin=3000 + ep)
        def render(template):
            return env.from_string(template).render(
                presets=presets, trigger=SimpleNamespace(id=trigger["id"]))
        for choice in bp["actions"][0]["choose"]:
            c, = choice["conditions"]
            if c.get("id") == trigger["id"] or ("value_template" in c and render(c["value_template"])):
                action, = choice["sequence"]
                break
        else:
            raise AssertionError(event)
        assert action["target"]["entity_id"] == "lamp"
        if ep == 11:
            assert action["action"] == "light.turn_off"
        else:
            assert action["action"] == "light.turn_on"
            result = {k: render(v) for k, v in action["data"].items()}
            expected = ({"color_temp_kelvin": 3000 + ep} if white
                        else {"rgb_color": inputs[f"color_{ep}"]["default"]})
            assert result == expected
print("Nine RGB, nine Kelvin and lights-off mappings passed")
