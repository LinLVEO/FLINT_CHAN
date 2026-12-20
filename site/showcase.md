# Language showcase: JumpJoy

JumpJoy is a playable Windows game written in FLINT_CHAN. It is the language showcase: a complete interactive program, not a syntax demo.

Source: [`apps/jumpjoy/`](https://github.com/LinLVEO/FLINT_CHAN/tree/main/apps/jumpjoy)

## What it exercises

- A Win32 window with a 480×270 software framebuffer scaled to the window
- Mouse and keyboard input
- A fixed-step game loop driven by the Windows performance counter
- Procedural drawing: shapes, gradients, text, panels, effects
- Score, best score, coins, shop items, and achievements
- Save and load
- Built-in logic probes (`-probe`) and smoke mode (`-smoke`)

The game is split across four FLC source files:

```text
apps/jumpjoy/
  core.fl    Win32 window, framebuffer, drawing primitives, input, timer, save format
  game.fl    game state, jump logic, coins, shop, achievements, save/load
  draw.fl    the game's drawing and UI
  main.fl    entry point, probe mode, smoke/shot modes, game loop
```

## Build and run

From the repository root:

```powershell
.\hlc.exe apps\jumpjoy\main.fl -o apps\jumpjoy\jumpjoy.exe
.\apps\jumpjoy\jumpjoy.exe
```

Run the built-in logic checks:

```powershell
.\apps\jumpjoy\jumpjoy.exe -probe
```

`-probe` runs the game logic checks without entering the normal play loop; a full pass returns exit code `42`.

## Why this is the showcase

JumpJoy puts the language under a real workload: source-level standard library, GUI and graphics helpers, state, input, timing, persistent data, and Windows interop all have to work together. If the language changes, this game is one of the first places where the cost becomes visible.
