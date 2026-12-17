from pathlib import Path

vendor = Path("vendor")
out = Path("port/generated")
out.mkdir(exist_ok=True)
for filename in ["dsp.cpp", "buttons.cpp", "led.cpp", "midi.cpp", "mono_mode.cpp", "preset_store.cpp", "preset_json.cpp", "midi_config.cpp"]:
    code = (vendor / filename).read_text()
    # Use the target libc's formatting implementation on the web.
    code = code.replace('#include "strings.h"', '#include <cstdio>\n#include <cstring>')
    code = __import__("re").sub(r"strtol\(([^,]+), ([^,()]+)\)", r"strtol(\1, \2, 10)", code)
    if filename == "dsp.cpp":
        # The web bridge registers the shared master FX after the three voice groups.
        # Panel, MIDI and preset handlers expect these global controls in slot zero.
        last_voice_ui = "    buildUserInterfacemydsp(dsp3, &ui_glue);"
        if code.count(last_voice_ui) != 1:
            raise ValueError("Could not locate the last M0SS-309 voice UI registration")
        code = code.replace(last_voice_ui, last_voice_ui + "\n    cur_core_init = 0;")
    (out / filename).write_text(code)

# The target code includes the parser as a separate C translation unit.
parser = (vendor / "midiXparser.c").read_text()
(out / "midiXparser.cpp").write_text('#include "midiXparser.h"\n' + parser)
(out / "dsp_glue.cpp").write_text('#include "dsp_glue.h"\n' + (vendor / "dsp_glue.c").read_text())
