# CATS damage probe (build 3.36 / 1883)

Probe only. It logs the arguments and return value of the candidate damage function. It changes nothing.

## Build
Requires Xcode command-line tools on macOS.
    make
Expected output: cats_damage_probe.dylib (arm64, iOS 15.0+). Build status: not built here.

## Install with Sideloadly
1. Open the IPA in Sideloadly and enable the dylib injection option (the name varies by version).
2. Add cats_damage_probe.dylib to the injection list.
3. Sign with your own Apple ID and install on the device.

## Check the probe loaded
On the Mac, open Console.app, select the device, and filter on process "CATS" and subsystem "com.ritmada.catsprobe".
- "probe installed at candidate VA ..." means the module check and the prologue check passed and the hook is in place.
- "module or candidate check failed" means it is the wrong build or the bytes differ. Stop here.
- "trampoline mmap failed" means the device refuses executable anonymous memory without the JIT entitlement. Stop here.

## Reading the result
Play a match where damage is dealt. The log will show "damage entry" and "damage return" lines.
Send me those lines. They tell us which argument carries the damage input and whether the return value is a damage number or a factor.

## Known risks, not verified
- Writing to __text with VM_PROT_COPY may be refused on some iOS builds or signing setups.
- The candidate function was found statically. Its arity and return type are assumed, not measured.
- Multiplier logic is deliberately absent. It goes in only after the logs confirm semantics (CFG_PROBE_ONLY).
- If the game server computes damage in multiplayer, a client change will not affect other players.
