# Gambatte in this build

libgambatte from gambatte-core, https://github.com/pokemon-speedrunning/gambatte-core, commit
5a41a68c25402421fb1983ddadc9faf2418ddb0f (2026-04-16), its `libgambatte/src`, `libgambatte/include` and `common`;
GPL-2.0 (COPYING).  `gambatte.patch` is the exact difference of `src` and `include` from that commit:

- `include/gambatte.h`: `OraclesHooks` (read, write, execute, end of frame) and the `GB` members the launcher's core
  (`engine/core/core_gambatte.cpp`) reads the emulator through: its memory areas, a peek, SP, a savestate without
  the video buffer or the timestamps (`oraclesStateSize`, `oraclesSaveState`, `oraclesLoadState`).
- `src/memory.h`, `src/memory.cpp`: the hooks at every CPU and DMA read and every CPU write; frames ended as SameBoy
  ends them (at the vblank, before the interrupt is taken; a frame of white when the LCD turns on late; a frame at
  the vblank's time while the LCD is off), with LY and STAT current for the hooks; their fields in the savestate.
- `src/cpu.cpp`, `src/cpu.h`: the execute hook after each opcode's fetch.
- `src/video.h`: the raw palettes, read as memory areas.
- `src/gambatte.cpp`: the `GB` members above.
