/* Build check for borrow.lf and borrow.c: the emulators' static data must lie in one piece, with nothing else in
   between, and be large enough for the largest drawing buffer (288 x 224 bytes) with the heap's own bookkeeping. */
emulators_first = MIN(_emulator_snes_start, _emulator_gb_start);
emulators_last = _emulator_winpin_end;
ASSERT(emulators_last - emulators_first ==
       (_emulator_nes_end - _emulator_nes_start) + (_emulator_gb_end - _emulator_gb_start) +
       (_emulator_pce_end - _emulator_pce_start) + (_emulator_gw_end - _emulator_gw_start) +
       (_emulator_lynx_end - _emulator_lynx_start) + (_emulator_sms_end - _emulator_sms_start) +
       (_emulator_snes_end - _emulator_snes_start) + (_emulator_pinball_end - _emulator_pinball_start) +
       (_emulator_winpin_end - _emulator_winpin_start),
       "borrow.lf: the emulators' static data is no longer in one piece")
ASSERT(emulators_last - emulators_first >= 70000,
       "borrow.lf: the emulators' static data no longer holds an arcade drawing buffer")
