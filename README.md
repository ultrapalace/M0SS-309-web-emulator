# M0SS-309 web edition

This browser instrument uses the firmware at
[c26e7ed](https://github.com/marchingband/M0SS-309/tree/c26e7ed3ec9d1cd50a2afc4353b1ca854884d7b2).
Its three Faust voice groups are rendered sequentially at the original 44.1 kHz
rate, with nine total voices. The stereo master effects, MIDI parser and voice
allocation, panel logic, LED renderer and preset serialization come from the
firmware. The browser supplies a clock, button events and an in-memory file
system backed by local storage. The physical output stage and board services
are outside this port.

Build from this directory with Python 3 and an activated Emscripten SDK:

```sh
sh port/build.sh
node port/verify.mjs
```

Serve `dist/` over localhost or HTTPS. Web MIDI depends on browser support.

## GitHub Pages

The checked-in site is in `dist/`. Publish its contents (not the directory itself) to the root of a `gh-pages` branch with a `.nojekyll` file. In Settings → Pages, select **Deploy from a branch**, **gh-pages**, **/(root)**.
