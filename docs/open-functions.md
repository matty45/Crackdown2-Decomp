# Open functions: what was tried

One entry per open function whose attempt was removed from its source file: what is reproduced, what differs, what was
tried and ruled out. `cd2.py show <address>` prints every entry that names the address, so read it there; nobody needs
to read this file from the top. A function whose source stays in its file is tracked instead as a work-in-progress
entry in `config/matched_functions.json` (`"matching": false` with a `"note"`), which `show` prints too.

Add an entry when you remove an attempt that taught something, under the file that owns the address. Lead with the
function's name and address (`0x82773E90`, or a range `0x82489C08..0x82489C30`), then one short paragraph. Name the
callees and globals that block it by address too, so `show` on them finds the entry. Remove the entry when the function
matches. Reusable mechanisms (a source shape and the code it produces, shown with an A/B test) go in
`docs/matching-notes.md`, not here.

## src/Prop/cProp.cpp

- `cProp::InitAttachedLights` (0x8272C058, RuffKing's name; slot 14's else arm calls it at 0x8272C268): a five-entry loop
  over the prototype's light words (16-bit, compared with 0xFFFF, 12 bytes apart) that finds the `_PROPLIGHT_%d` frames,
  sets a light up for each through `VFX::cGlobalLightManager` and stores it in `m_apAttachedLights`, then `SetMode(1)`.