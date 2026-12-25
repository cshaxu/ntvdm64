/* Observe the real DSP IRQ and MIDI boundaries. */
#define ica_hw_interrupt SoundInterrupt
#define host_DelayHwInterrupt SoundDelay
#define ica_clear_int SoundClearInterrupt
#define RegisterEOIHook SoundRegister
#define RemoveEOIHook SoundRemove
#define BufferDspMidi SoundMidi
