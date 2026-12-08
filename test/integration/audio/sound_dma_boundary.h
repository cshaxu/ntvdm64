/* Observe external PCM, scheduler and IRQ boundaries of the real DSP unit. */
#define softpc_sb_pcm_open SoundPcmOpen
#define softpc_sb_pcm_close SoundPcmClose
#define softpc_sb_pcm_write SoundPcmWrite
#define softpc_sb_pcm_progress SoundPcmProgress
#define softpc_sb_pcm_clear SoundPcmClear
#define softpc_sb_pcm_set_gain SoundPcmGain
#define add_q_event_t SoundSchedule
#define delete_q_event SoundCancel
#define ica_hw_interrupt SoundInterrupt
#define host_DelayHwInterrupt SoundDelay
#define ica_clear_int SoundClearInterrupt
#define RegisterEOIHook SoundRegister
#define RemoveEOIHook SoundRemove
#define BufferMidi SoundMidi
