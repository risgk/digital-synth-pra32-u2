#pragma once

#include "pra32-u2-common.h"
#include "pra32-u2-osc.h"
#include "pra32-u2-filter.h"
#include "pra32-u2-amp.h"
#include "pra32-u2-panner.h"
#include "pra32-u2-lfo.h"
#include "pra32-u2-noise-gen.h"
#include "pra32-u2-eg.h"
#include "pra32-u2-distortion-fx.h"
#include "pra32-u2-chorus-fx.h"
#include "pra32-u2-delay-fx.h"
#if defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
#include "pra32-u2-output-limiter.h"
#else  // defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
#include "pra32-u2-output-compressor.h"
#endif  // defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
#include "pra32-u2-program-table.h"

// Set by write_parameters_to_program() (the tables in the RAM are written immediately), and the Output Fader
// writes the flash (PRA32_U2_ProgramFlash_commit() of "pra32-u2-program-flash.h") after fading out the output
static volatile boolean g_eeprom_commit_requested = false;

#include <algorithm>
#include <cstring>
#include <variant>
#include <type_traits>

#if !defined(PRA32_U2_NUMBER_OF_SYNTHS)
#define PRA32_U2_NUMBER_OF_SYNTHS              (1)
#endif

// The same order as PRA32-U2 Editor and the MIDI Implementation Chart
static uint8_t s_program_table_parameters[] = {
  OSC_1_WAVE     ,
  MIXER_SUB_OSC  ,
  OSC_1_SHAPE    ,
  OSC_1_MORPH    ,

  OSC_2_WAVE     ,
  MIXER_OSC_MIX  ,
  OSC_2_COARSE   ,
  OSC_2_PITCH    ,

  FILTER_CUTOFF  ,
  FILTER_RESO    ,
  FILTER_EG_AMT  ,
  FILTER_KEY_TRK ,

  EG_ATTACK      ,
  EG_DECAY       ,
  EG_SUSTAIN     ,
  EG_RELEASE     ,

  EG_OSC_AMT     ,
  EG_OSC_DST     ,
  VOICE_MODE     ,
  PORTAMENTO     ,

  LFO_WAVE       ,
  LFO_FADE_TIME  ,
  LFO_RATE       ,
  LFO_DEPTH      ,

  LFO_OSC_AMT    ,
  LFO_OSC_DST    ,
  LFO_FILTER_AMT ,
  AMP_GAIN       ,

  FILTER_MODE    ,
  FILTER_DRIVE   ,
  EG_AMP_MOD     ,
  REL_EQ_DECAY   ,

  AMP_ATTACK     ,
  AMP_DECAY      ,
  AMP_SUSTAIN    ,
  AMP_RELEASE    ,

  OSC_DRIFT      ,
  P_BEND_RANGE   ,
  COARSE_TUNE    ,
  FINE_TUNE      ,

  A_D_VEL_SENS   ,
  REL_VEL_SENS   ,
  EG_VEL_SENS    ,
  AMP_VEL_SENS   ,

  A_D_KEY_TRK    ,
  VOICE_ASGN_MODE,
  VOICE_GRP_MODE ,
  LFO_TRIG_MODE  ,

  BTH_FILTER_AMT ,
  BTH_AMP_MOD    ,
  AFT_T_LFO_AMT  ,
  PORTA_MODE     ,
  OSC_SAW_W_MODE ,
  STRETCH_TUNE   ,
  PAN            ,

  ASSIGN_16      ,
  ASSIGN_17      ,
  ASSIGN_18      ,
  ASSIGN_19      ,
  ASSIGN_MODE    ,
  ASSIGN_RANGE   ,

  DISTORTION     ,
  FX_ROUTING     ,

  CHORUS_MIX     ,
  CHORUS_RATE    ,
  CHORUS_DEPTH   ,


  DELAY_LEVEL    ,
  DELAY_MODE     ,
  DELAY_TIME     ,
  DELAY_FEEDBACK ,
};

static uint8_t s_program_table_panel_parameters[] = {
  PANEL_SCALE    ,
  PANEL_TRANSPOSE,
  PANEL_PLAY_MODE,
  PANEL_MIDI_CH  ,

  PANEL_PLAY_PIT ,
  PANEL_PLAY_VELO,
  PANEL_PIT_OFST ,
  PANEL_TARGET_CH,


  SEQ_PITCH_0    ,
  SEQ_PITCH_1    ,
  SEQ_PITCH_2    ,
  SEQ_PITCH_3    ,

  SEQ_PITCH_4    ,
  SEQ_PITCH_5    ,
  SEQ_PITCH_6    ,
  SEQ_PITCH_7    ,

  SEQ_VELO_0     ,
  SEQ_VELO_1     ,
  SEQ_VELO_2     ,
  SEQ_VELO_3     ,

  SEQ_VELO_4     ,
  SEQ_VELO_5     ,
  SEQ_VELO_6     ,
  SEQ_VELO_7     ,

  SEQ_TEMPO      ,
  SEQ_CLOCK_SRC  ,
  SEQ_GATE_TIME  ,
  SEQ_NUM_STEPS  ,

  SEQ_DIRECTION  ,
  SEQ_ACT_STEPS  ,
  SEQ_PIT_OFST   ,
  SEQ_STEP_NOTE  ,

  SEQ_ON_STEPS   ,
  SEQ_RX_ST_SP   ,

  PANEL_MIDI_TX  ,
  SEQ_CH_OFST    ,
  SEQ_TRANSPOSE  ,
  SEQ_PATTERN    ,


};

// The program table shared by the synths, and the user programs and the panel parameters in the flash
#include "pra32-u2-program-flash.h"


const uint8_t   DEFAULT_PANEL_SCALE     = 0  ;
const uint8_t   DEFAULT_PANEL_TRANSPOSE = 64 ;
const uint8_t   DEFAULT_PANEL_PLAY_MODE = 0  ;

const uint8_t   DEFAULT_PANEL_PLAY_PIT  = 0  ;
const uint8_t   DEFAULT_PANEL_PLAY_VELO = 64 ;
const uint8_t   DEFAULT_PANEL_PIT_OFST  = 64 ;
const uint8_t   DEFAULT_PANEL_TARGET_CH = 0  ;


const uint8_t   DEFAULT_SEQ_PITCH_0     = 4  ;
const uint8_t   DEFAULT_SEQ_PITCH_1     = 22 ;
const uint8_t   DEFAULT_SEQ_PITCH_2     = 37 ;
const uint8_t   DEFAULT_SEQ_PITCH_3     = 57 ;

const uint8_t   DEFAULT_SEQ_PITCH_4     = 72 ;
const uint8_t   DEFAULT_SEQ_PITCH_5     = 89 ;
const uint8_t   DEFAULT_SEQ_PITCH_6     = 107;
const uint8_t   DEFAULT_SEQ_PITCH_7     = 124;

const uint8_t   DEFAULT_SEQ_VELO_0      = 64 ;
const uint8_t   DEFAULT_SEQ_VELO_1      = 64 ;
const uint8_t   DEFAULT_SEQ_VELO_2      = 64 ;
const uint8_t   DEFAULT_SEQ_VELO_3      = 64 ;

const uint8_t   DEFAULT_SEQ_VELO_4      = 64 ;
const uint8_t   DEFAULT_SEQ_VELO_5      = 64 ;
const uint8_t   DEFAULT_SEQ_VELO_6      = 64 ;
const uint8_t   DEFAULT_SEQ_VELO_7      = 64 ;

const uint8_t   DEFAULT_SEQ_TEMPO       = 64 ;  // 120 BPM
const uint8_t   DEFAULT_SEQ_CLOCK_SRC   = 0  ;  // Aut
const uint8_t   DEFAULT_SEQ_GATE_TIME   = 51 ;  // 3/6, on its marker
const uint8_t   DEFAULT_SEQ_NUM_STEPS   = 32 ;

const uint8_t   DEFAULT_SEQ_DIRECTION   = 0  ;
const uint8_t   DEFAULT_SEQ_ACT_STEPS   = 127;
const uint8_t   DEFAULT_SEQ_PIT_OFST    = 64 ;
const uint8_t   DEFAULT_SEQ_STEP_NOTE   = 64 ;

const uint8_t   DEFAULT_SEQ_ON_STEPS    = 127;
const uint8_t   DEFAULT_SEQ_RX_ST_SP    = 0  ;

const uint8_t   DEFAULT_PANEL_MIDI_TX   = 26 ;  // Clk
const uint8_t   DEFAULT_SEQ_CH_OFST     = 0  ;  // +0
const uint8_t   DEFAULT_SEQ_TRANSPOSE   = 64 ;  // 0
const uint8_t   DEFAULT_SEQ_PATTERN     = 0  ;  // Std




#if defined(PRA32_U2_USE_CONTROL_PANEL)
extern void PRA32_U2_ControlPanel_on_control_change(uint8_t control_number);
extern void PRA32_U2_ControlPanel_on_program_change(uint32_t synth_id, uint8_t program_number);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)


// The secondary core is requested (and waited for) for the Voices 2 and 3 only in Poly, so that it
// can go on with other work when not in Poly (PRA32-U2/M, whose secondary core processes the Sub
// Synths then, defines PRA32_U2_SECONDARY_CORE_IN_POLY_ONLY)
#if defined(PRA32_U2_SECONDARY_CORE_IN_POLY_ONLY)
static const boolean SECONDARY_CORE_IN_POLY_ONLY = true;
#else  // defined(PRA32_U2_SECONDARY_CORE_IN_POLY_ONLY)
static const boolean SECONDARY_CORE_IN_POLY_ONLY = false;
#endif  // defined(PRA32_U2_SECONDARY_CORE_IN_POLY_ONLY)

// The Presets copied to the program table (by initialize() of each synth; the shared one again, with the same values); in
// the flash (not while playing), and not inlined, so that the copies are not put in each synth (in the RAM)
static __attribute__((noinline)) void PRA32_U2_copy_presets_to_program_table(uint8_t (&program_table)[128][PROGRAM_NUMBER_MAX + 1]) {
  std::memcpy(program_table[OSC_1_WAVE     ], g_preset_table_OSC_1_WAVE     , sizeof(program_table[0]));
  std::memcpy(program_table[MIXER_SUB_OSC  ], g_preset_table_MIXER_SUB_OSC  , sizeof(program_table[0]));
  std::memcpy(program_table[OSC_1_SHAPE    ], g_preset_table_OSC_1_SHAPE    , sizeof(program_table[0]));
  std::memcpy(program_table[OSC_1_MORPH    ], g_preset_table_OSC_1_MORPH    , sizeof(program_table[0]));

  std::memcpy(program_table[OSC_2_WAVE     ], g_preset_table_OSC_2_WAVE     , sizeof(program_table[0]));
  std::memcpy(program_table[MIXER_OSC_MIX  ], g_preset_table_MIXER_OSC_MIX  , sizeof(program_table[0]));
  std::memcpy(program_table[OSC_2_COARSE   ], g_preset_table_OSC_2_COARSE   , sizeof(program_table[0]));
  std::memcpy(program_table[OSC_2_PITCH    ], g_preset_table_OSC_2_PITCH    , sizeof(program_table[0]));

  std::memcpy(program_table[FILTER_CUTOFF  ], g_preset_table_FILTER_CUTOFF  , sizeof(program_table[0]));
  std::memcpy(program_table[FILTER_RESO    ], g_preset_table_FILTER_RESO    , sizeof(program_table[0]));
  std::memcpy(program_table[FILTER_EG_AMT  ], g_preset_table_FILTER_EG_AMT  , sizeof(program_table[0]));
  std::memcpy(program_table[FILTER_KEY_TRK ], g_preset_table_FILTER_KEY_TRK , sizeof(program_table[0]));

  std::memcpy(program_table[EG_ATTACK      ], g_preset_table_EG_ATTACK      , sizeof(program_table[0]));
  std::memcpy(program_table[EG_DECAY       ], g_preset_table_EG_DECAY       , sizeof(program_table[0]));
  std::memcpy(program_table[EG_SUSTAIN     ], g_preset_table_EG_SUSTAIN     , sizeof(program_table[0]));
  std::memcpy(program_table[EG_RELEASE     ], g_preset_table_EG_RELEASE     , sizeof(program_table[0]));

  std::memcpy(program_table[EG_OSC_AMT     ], g_preset_table_EG_OSC_AMT     , sizeof(program_table[0]));
  std::memcpy(program_table[EG_OSC_DST     ], g_preset_table_EG_OSC_DST     , sizeof(program_table[0]));
  std::memcpy(program_table[VOICE_MODE     ], g_preset_table_VOICE_MODE     , sizeof(program_table[0]));
  std::memcpy(program_table[PORTAMENTO     ], g_preset_table_PORTAMENTO     , sizeof(program_table[0]));

  std::memcpy(program_table[LFO_WAVE       ], g_preset_table_LFO_WAVE       , sizeof(program_table[0]));
  std::memcpy(program_table[LFO_FADE_TIME  ], g_preset_table_LFO_FADE_TIME  , sizeof(program_table[0]));
  std::memcpy(program_table[LFO_RATE       ], g_preset_table_LFO_RATE       , sizeof(program_table[0]));
  std::memcpy(program_table[LFO_DEPTH      ], g_preset_table_LFO_DEPTH      , sizeof(program_table[0]));

  std::memcpy(program_table[LFO_OSC_AMT    ], g_preset_table_LFO_OSC_AMT    , sizeof(program_table[0]));
  std::memcpy(program_table[LFO_OSC_DST    ], g_preset_table_LFO_OSC_DST    , sizeof(program_table[0]));
  std::memcpy(program_table[LFO_FILTER_AMT ], g_preset_table_LFO_FILTER_AMT , sizeof(program_table[0]));
  std::memcpy(program_table[AMP_GAIN       ], g_preset_table_AMP_GAIN       , sizeof(program_table[0]));

  std::memcpy(program_table[FILTER_MODE    ], g_preset_table_FILTER_MODE    , sizeof(program_table[0]));
  std::memcpy(program_table[FILTER_DRIVE   ], g_preset_table_FILTER_DRIVE   , sizeof(program_table[0]));
  std::memcpy(program_table[EG_AMP_MOD     ], g_preset_table_EG_AMP_MOD     , sizeof(program_table[0]));
  std::memcpy(program_table[REL_EQ_DECAY   ], g_preset_table_REL_EQ_DECAY   , sizeof(program_table[0]));

  std::memcpy(program_table[AMP_ATTACK     ], g_preset_table_AMP_ATTACK     , sizeof(program_table[0]));
  std::memcpy(program_table[AMP_DECAY      ], g_preset_table_AMP_DECAY      , sizeof(program_table[0]));
  std::memcpy(program_table[AMP_SUSTAIN    ], g_preset_table_AMP_SUSTAIN    , sizeof(program_table[0]));
  std::memcpy(program_table[AMP_RELEASE    ], g_preset_table_AMP_RELEASE    , sizeof(program_table[0]));

  std::memcpy(program_table[OSC_DRIFT      ], g_preset_table_OSC_DRIFT      , sizeof(program_table[0]));
  std::memcpy(program_table[P_BEND_RANGE   ], g_preset_table_P_BEND_RANGE   , sizeof(program_table[0]));
  std::memcpy(program_table[COARSE_TUNE    ], g_preset_table_COARSE_TUNE    , sizeof(program_table[0]));
  std::memcpy(program_table[FINE_TUNE      ], g_preset_table_FINE_TUNE      , sizeof(program_table[0]));

  std::memcpy(program_table[A_D_VEL_SENS   ], g_preset_table_A_D_VEL_SENS   , sizeof(program_table[0]));
  std::memcpy(program_table[REL_VEL_SENS   ], g_preset_table_REL_VEL_SENS   , sizeof(program_table[0]));
  std::memcpy(program_table[EG_VEL_SENS    ], g_preset_table_EG_VEL_SENS    , sizeof(program_table[0]));
  std::memcpy(program_table[AMP_VEL_SENS   ], g_preset_table_AMP_VEL_SENS   , sizeof(program_table[0]));

  std::memcpy(program_table[A_D_KEY_TRK    ], g_preset_table_A_D_KEY_TRK    , sizeof(program_table[0]));
  std::memcpy(program_table[VOICE_ASGN_MODE], g_preset_table_VOICE_ASGN_MODE, sizeof(program_table[0]));
  std::memcpy(program_table[VOICE_GRP_MODE ], g_preset_table_VOICE_GRP_MODE , sizeof(program_table[0]));
  std::memcpy(program_table[LFO_TRIG_MODE  ], g_preset_table_LFO_TRIG_MODE  , sizeof(program_table[0]));

  std::memcpy(program_table[BTH_FILTER_AMT ], g_preset_table_BTH_FILTER_AMT , sizeof(program_table[0]));
  std::memcpy(program_table[BTH_AMP_MOD    ], g_preset_table_BTH_AMP_MOD    , sizeof(program_table[0]));
  std::memcpy(program_table[AFT_T_LFO_AMT  ], g_preset_table_AFT_T_LFO_AMT  , sizeof(program_table[0]));
  std::memcpy(program_table[PORTA_MODE     ], g_preset_table_PORTA_MODE     , sizeof(program_table[0]));
  std::memcpy(program_table[OSC_SAW_W_MODE ], g_preset_table_OSC_SAW_W_MODE , sizeof(program_table[0]));
  std::memcpy(program_table[STRETCH_TUNE   ], g_preset_table_STRETCH_TUNE   , sizeof(program_table[0]));
  std::memcpy(program_table[PAN            ], g_preset_table_PAN            , sizeof(program_table[0]));

  std::memcpy(program_table[ASSIGN_16      ], g_preset_table_ASSIGN_16      , sizeof(program_table[0]));
  std::memcpy(program_table[ASSIGN_17      ], g_preset_table_ASSIGN_17      , sizeof(program_table[0]));
  std::memcpy(program_table[ASSIGN_18      ], g_preset_table_ASSIGN_18      , sizeof(program_table[0]));
  std::memcpy(program_table[ASSIGN_19      ], g_preset_table_ASSIGN_19      , sizeof(program_table[0]));
  std::memcpy(program_table[ASSIGN_MODE    ], g_preset_table_ASSIGN_MODE    , sizeof(program_table[0]));
  std::memcpy(program_table[ASSIGN_RANGE   ], g_preset_table_ASSIGN_RANGE   , sizeof(program_table[0]));

  std::memcpy(program_table[DISTORTION     ], g_preset_table_DISTORTION     , sizeof(program_table[0]));
  std::memcpy(program_table[FX_ROUTING     ], g_preset_table_FX_ROUTING     , sizeof(program_table[0]));

  std::memcpy(program_table[CHORUS_MIX     ], g_preset_table_CHORUS_MIX     , sizeof(program_table[0]));
  std::memcpy(program_table[CHORUS_RATE    ], g_preset_table_CHORUS_RATE    , sizeof(program_table[0]));
  std::memcpy(program_table[CHORUS_DEPTH   ], g_preset_table_CHORUS_DEPTH   , sizeof(program_table[0]));

  std::memcpy(program_table[DELAY_LEVEL    ], g_preset_table_DELAY_LEVEL   , sizeof(program_table[0]));
  std::memcpy(program_table[DELAY_MODE     ], g_preset_table_DELAY_MODE     , sizeof(program_table[0]));
  std::memcpy(program_table[DELAY_FEEDBACK ], g_preset_table_DELAY_FEEDBACK , sizeof(program_table[0]));
  std::memcpy(program_table[DELAY_TIME     ], g_preset_table_DELAY_TIME     , sizeof(program_table[0]));
}

// General Purpose Controller 1-4 (CC #16-19): the Control Change of the number that Assign #16-#19 set (0, 16-19,
// 48-51: Assign #16-#19, 64: Sustain Pedal, which the groups of PRA32-U2/M take apart, 80: Voice Group Mode, 106: Write
// Parameters to Program, 111-119: Randomize Synth and Program Change by CC, and 120-127: the Channel Mode Messages, are Off)
static INLINE boolean PRA32_U2_assign_dst_off(uint8_t dst) {
  return (dst == 0) || ((dst >= GEN_PURPOSE_1) && (dst <= GEN_PURPOSE_4)) || ((dst >= ASSIGN_16) && (dst <= ASSIGN_19)) ||
         (dst == SUSTAIN_PEDAL) || (dst == VOICE_GRP_MODE) || (dst == WRITE_P_TO_PROG) || (dst >= SP_RAND_CTRL);
}

// Assign Mode [Jmp|Jmp|Cat|Cat|Rl2|Rl1], 6 ways as the other parameters of 6 choices: 0 Jmp (0-38), 1 Cat (39-89),
// 2 Rl2 (90-115), and 3 Rl1 (116-127)
static INLINE uint32_t PRA32_U2_assign_mode(uint8_t controller_value) {
  uint32_t index = ((controller_value * 10) + 128) >> 8;  // 0-5
  return (index < 4) ? (index >> 1) : (index - 2);
}

// Assign Range (0-80, 81-127 as 80): the range of each of General Purpose Controller 1-4, in the base 3 digits
// (GP1 + 3 * GP2 + 9 * GP3 + 27 * GP4): 0 Full (0-127), 1 Low (0-64), and 2 High (64-127). Returns the digit of index (0-3)
static INLINE uint32_t PRA32_U2_assign_range(uint8_t range_value, uint32_t index) {
  uint32_t value = (range_value < 80) ? range_value : 80;
  for (uint32_t i = 0; i < index; ++i) {
    value /= 3;
  }
  return value % 3;
}

// The lower and the upper end of the range (Full 0-127, Low 0-64, and High 64-127)
static INLINE int32_t PRA32_U2_assign_range_low(uint32_t range) {
  return (range == 2) ? 64 : 0;
}

static INLINE int32_t PRA32_U2_assign_range_high(uint32_t range) {
  return (range == 1) ? 64 : 127;
}

// An absolute value (0-127) in the range: Low (v + 1) / 2 (0-64), and High 64 + that (64-128, 127 at most), each at
// the ends at 0 and 127, a step every other value
static INLINE uint8_t PRA32_U2_assign_range_value(uint32_t range, uint8_t controller_value) {
  if (range == 0) {
    return controller_value;
  }
  uint32_t half  = (static_cast<uint32_t>(controller_value) + 1) >> 1;  // 0-64
  uint32_t value = (range == 1) ? half : (64 + half);
  return static_cast<uint8_t>((value < 127) ? value : 127);
}

// Assign Mode Rl2 and Rl1 (2 and 3): the step that the value adds to the parameter, for an endless encoder.
// Rl2, two's complement: 1-63 for +1 to +63, and 64-127 for -64 to -1 (127 for -1); Rl1, the value - 64 (65 for +1, 63 for -1)
static INLINE int32_t PRA32_U2_assign_relative_step(uint32_t mode, uint8_t controller_value) {
  int32_t value = controller_value;
  return (mode == 2) ? ((value < 64) ? value : (value - 128)) : (value - 64);
}

// By Assign Mode: Jmp, the value at once (the parameter jumps to it); Cat, only after the value comes to that of the parameter
// (the same, or across it), so that it does not jump (e.g. after a Program Change, or the parameter changed otherwise), and
// the parameter follows it from there, while the last value of it is that of the parameter; Rl2 and Rl1, a relative value
// added to that of the parameter (for an endless encoder; see PRA32_U2_assign_relative_step()). By Assign Range, Jmp and Cat
// take the value in the range (see PRA32_U2_assign_range_value()), and Rl2 and Rl1 keep the parameter in the range
// (the first step brings it into the range if it is out of it). Returns the number to control now (or 0),
// with the value to set; shared by the synths (not inlined into each of them, in the RAM)
static __attribute__((noinline)) uint8_t __not_in_flash_func(PRA32_U2_general_purpose_dst)(const uint8_t controller_value_table[128 + 128],
                                                                                            uint8_t last_values[4], uint32_t index,
                                                                                            uint8_t& controller_value) {
  uint8_t  dst   = controller_value_table[ASSIGN_16  + index];
  uint32_t mode  = PRA32_U2_assign_mode(controller_value_table[ASSIGN_MODE]);
  uint32_t range = PRA32_U2_assign_range(controller_value_table[ASSIGN_RANGE], index);
  if (mode < 2) {
    controller_value = PRA32_U2_assign_range_value(range, controller_value);
  }
  uint8_t last = last_values[index];
  last_values[index] = controller_value;

  if (PRA32_U2_assign_dst_off(dst)) {
    return 0;
  }

  uint8_t current = controller_value_table[dst];
  if (mode >= 2) {
    int32_t value = static_cast<int32_t>(current) + PRA32_U2_assign_relative_step(mode, controller_value);
    int32_t low   = PRA32_U2_assign_range_low(range);
    int32_t high  = PRA32_U2_assign_range_high(range);
    controller_value = static_cast<uint8_t>((value < low) ? low : ((value > high) ? high : value));
    return dst;
  }

  if ((mode == 0) || (controller_value == current) || (last == current) ||
      ((last < current) && (controller_value > current)) ||
      ((last > current) && (last <= DATA_BYTE_MAX) && (controller_value < current))) {
    return dst;
  }
  return 0;
}

template <boolean NO_FX = false, boolean EXT_INPUT = false, boolean EXT_OUTPUT = false, uint32_t SYNTH_ID = 0, boolean RESTRICT_POLY_AND_CORES = false>
class PRA32_U2_Synth {
  PRA32_U2_Osc      m_osc;
  PRA32_U2_Filter   m_filter[4];
  PRA32_U2_Amp      m_amp[4];
  PRA32_U2_Panner   m_panner;
  PRA32_U2_NoiseGen m_noise_gen;
  PRA32_U2_NoiseGen m_drift_noise_gen;
  PRA32_U2_LFO      m_lfo;
  PRA32_U2_EG       m_eg[2 * 4];

  using DistortionFx = std::conditional_t<NO_FX, std::monostate, PRA32_U2_DistortionFx>;
  using ChorusFx = std::conditional_t<NO_FX, std::monostate, PRA32_U2_ChorusFx>;
  using DelayFx  = std::conditional_t<NO_FX, std::monostate, PRA32_U2_DelayFx>;
#if defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
  using OutputDynamics = std::conditional_t<NO_FX, std::monostate, PRA32_U2_OutputLimiter>;
#else  // defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
  using OutputDynamics = std::conditional_t<NO_FX, std::monostate, PRA32_U2_OutputCompressor>;
#endif  // defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
  DistortionFx      m_distortion_fx;
  ChorusFx          m_chorus_fx;
  DelayFx           m_delay_fx;
  OutputDynamics    m_output_dynamics;

  uint32_t          m_count;

  uint8_t           m_note_queue[4];
  uint8_t           m_note_on_number[4];
  uint8_t           m_note_asgn_number[4];
  uint32_t          m_note_on_count[128];
  uint32_t          m_note_on_total_count;
  uint8_t           m_last_note_on_index;
  boolean           m_sustain_pedal;
  uint8_t           m_voice_mode;
  uint8_t           m_voice_asgn_mode;

  uint8_t           m_output_error;
  uint8_t           m_portamento;
  uint8_t           m_portamento_time;
  boolean           m_portamento_mode_cc;
  boolean           m_portamento_sw;

  uint8_t           m_chorus_mode;
  uint8_t           m_fx_routing;

  uint8_t           m_eg_osc_amt;
  uint8_t           m_eg_osc_dst;
  uint8_t           m_lfo_osc_amt;
  uint8_t           m_lfo_osc_dst;

  uint8_t           m_controller_value_eg_amp_mod;

  uint8_t           m_program_number_to_write;
  boolean           m_ready_to_write_p_to_prog;
  uint8_t           m_sp_prog_chg_cc_values[8];
  uint8_t           m_sp_rand_ctrl_cc_value;
  uint8_t           m_gen_purpose_last_value[4];  // The last values of General Purpose Controller 1-4 (0xFF: none yet), for the pickup
  uint8_t           m_current_controller_value_table[128 + 128];
#if defined(ARDUINO_ARCH_RP2040)
  uint8_t           (&m_program_table)[128][PROGRAM_NUMBER_MAX + 1];  // g_program_table, shared by the synths (as the flash)
#else  // defined(ARDUINO_ARCH_RP2040)
  uint8_t           m_program_table[128][PROGRAM_NUMBER_MAX + 1];     // Each instance has its own (e.g. of PRA32-U2 Native)
#endif  // defined(ARDUINO_ARCH_RP2040)
  uint8_t           m_program_table_panel[2][128 + 128];

  volatile int32_t  m_secondary_core_processing_argument;
  volatile uint32_t m_secondary_core_processing_request;
  volatile int32_t  m_secondary_core_processing_result;

public:
  PRA32_U2_Synth()

  : m_osc()
  , m_filter()
  , m_amp()
  , m_panner()
  , m_noise_gen(SYNTH_ID)
  , m_drift_noise_gen(84 + SYNTH_ID)
  , m_lfo()
  , m_eg()
  , m_distortion_fx()
  , m_chorus_fx()
  , m_delay_fx()
  , m_output_dynamics()

  , m_count(0xFFFFFFFFu + SYNTH_ID)

  , m_note_queue()
  , m_note_on_number()
  , m_note_asgn_number()
  , m_note_on_count()
  , m_note_on_total_count()
  , m_last_note_on_index(3)
  , m_sustain_pedal()
  , m_voice_mode(0xFF)
  , m_voice_asgn_mode(1)

  , m_output_error()
  , m_portamento()
  , m_portamento_time()
  , m_portamento_mode_cc()
  , m_portamento_sw()

  , m_chorus_mode()
  , m_fx_routing()

  , m_eg_osc_amt()
  , m_eg_osc_dst()
  , m_lfo_osc_amt()
  , m_lfo_osc_dst()

  , m_controller_value_eg_amp_mod(0)

  , m_program_number_to_write(8)
  , m_ready_to_write_p_to_prog(false)
  , m_sp_prog_chg_cc_values()
  , m_sp_rand_ctrl_cc_value()
  , m_gen_purpose_last_value{0xFF, 0xFF, 0xFF, 0xFF}
  , m_current_controller_value_table()
#if defined(ARDUINO_ARCH_RP2040)
  , m_program_table(g_program_table)
#else  // defined(ARDUINO_ARCH_RP2040)
  , m_program_table()
#endif  // defined(ARDUINO_ARCH_RP2040)
  , m_program_table_panel()

  , m_secondary_core_processing_argument()
  , m_secondary_core_processing_request()
  , m_secondary_core_processing_result()
  {
    m_note_queue[0] = 0;
    m_note_queue[1] = 1;
    m_note_queue[2] = 2;
    m_note_queue[3] = 3;
    m_note_on_number[0] = NOTE_NUMBER_INVALID;
    m_note_on_number[1] = NOTE_NUMBER_INVALID;
    m_note_on_number[2] = NOTE_NUMBER_INVALID;
    m_note_on_number[3] = NOTE_NUMBER_INVALID;
    m_note_asgn_number[0] = m_note_on_number[0];
    m_note_asgn_number[1] = m_note_on_number[1];
    m_note_asgn_number[2] = m_note_on_number[2];
    m_note_asgn_number[3] = m_note_on_number[3];

    set_voice_mode(VOICE_MONOPHONIC);

    m_amp[0].set_gain(127);
    m_amp[1].set_gain(127);
    m_amp[2].set_gain(127);
    m_amp[3].set_gain(127);

    m_panner.set_pan(64);

    m_eg_osc_amt = 64;
    m_lfo_osc_amt = 64;
  }

  // Not in RAM, as it runs only at the start and at All Sound Off (initialize() is in RAM)
  __attribute__((noinline)) void start_drifts() {
    // The drifts start from random values (see PRA32_U2_Osc::start_drift()) and go on by a generator
    // of their own (not the noise of the synth), which goes back to the same state at every start and
    // at All Sound Off, so that the drifts go the same way from there, whenever the synth was started.
    // The seed is apart from those of the synths: 84 + SYNTH_ID, with which the start values of the
    // 4 synths are as spread as the drift (about 1.3 cent RMS at 32) and none of them far out (within
    // 2.6 cent at 32), those of the 1st voice within 0.7 cent (the voice of the Mono modes)
    m_drift_noise_gen = PRA32_U2_NoiseGen(84 + SYNTH_ID);
    m_osc.start_drift(m_drift_noise_gen);
    m_filter[0].start_drift(PRA32_U2_Osc::random_drift_noise(m_drift_noise_gen));
    m_filter[1].start_drift(PRA32_U2_Osc::random_drift_noise(m_drift_noise_gen));
    m_filter[2].start_drift(PRA32_U2_Osc::random_drift_noise(m_drift_noise_gen));
    m_filter[3].start_drift(PRA32_U2_Osc::random_drift_noise(m_drift_noise_gen));
  }

  // The phases of the Osc from random values, the same at every start and at All Sound Off (see
  // PRA32_U2_Osc::start_phases()), by a generator of their own (apart from that of the drifts)
  __attribute__((noinline)) void start_osc_phases() {
    PRA32_U2_NoiseGen phase_noise_gen(92 + SYNTH_ID);
    m_osc.start_phases(phase_noise_gen);
  }

  /* INLINE */ void __not_in_flash_func(initialize)() {
    m_lfo.set_synth_id<SYNTH_ID>();
    start_drifts();
    start_osc_phases();

    PRA32_U2_copy_presets_to_program_table(m_program_table);

    for (uint32_t i = 0; i < sizeof(m_program_table_panel) / sizeof(m_program_table_panel[0]); ++i) {
      m_program_table_panel[i][PANEL_SCALE    ] = DEFAULT_PANEL_SCALE    ;
      m_program_table_panel[i][PANEL_TRANSPOSE] = DEFAULT_PANEL_TRANSPOSE;
      m_program_table_panel[i][PANEL_PLAY_MODE] = DEFAULT_PANEL_PLAY_MODE;
      m_program_table_panel[i][PANEL_MIDI_CH  ] = g_midi_ch << 3         ;  // as the panel sets it (the value >> 3)

      m_program_table_panel[i][PANEL_PLAY_PIT ] = DEFAULT_PANEL_PLAY_PIT ;
      m_program_table_panel[i][PANEL_PLAY_VELO] = DEFAULT_PANEL_PLAY_VELO;
      m_program_table_panel[i][PANEL_PIT_OFST ] = DEFAULT_PANEL_PIT_OFST ;
      m_program_table_panel[i][PANEL_TARGET_CH] = DEFAULT_PANEL_TARGET_CH;


      m_program_table_panel[i][SEQ_PITCH_0    ] = DEFAULT_SEQ_PITCH_0    ;
      m_program_table_panel[i][SEQ_PITCH_1    ] = DEFAULT_SEQ_PITCH_1    ;
      m_program_table_panel[i][SEQ_PITCH_2    ] = DEFAULT_SEQ_PITCH_2    ;
      m_program_table_panel[i][SEQ_PITCH_3    ] = DEFAULT_SEQ_PITCH_3    ;

      m_program_table_panel[i][SEQ_PITCH_4    ] = DEFAULT_SEQ_PITCH_4    ;
      m_program_table_panel[i][SEQ_PITCH_5    ] = DEFAULT_SEQ_PITCH_5    ;
      m_program_table_panel[i][SEQ_PITCH_6    ] = DEFAULT_SEQ_PITCH_6    ;
      m_program_table_panel[i][SEQ_PITCH_7    ] = DEFAULT_SEQ_PITCH_7    ;

      m_program_table_panel[i][SEQ_VELO_0     ] = DEFAULT_SEQ_VELO_0     ;
      m_program_table_panel[i][SEQ_VELO_1     ] = DEFAULT_SEQ_VELO_1     ;
      m_program_table_panel[i][SEQ_VELO_2     ] = DEFAULT_SEQ_VELO_2     ;
      m_program_table_panel[i][SEQ_VELO_3     ] = DEFAULT_SEQ_VELO_3     ;

      m_program_table_panel[i][SEQ_VELO_4     ] = DEFAULT_SEQ_VELO_4     ;
      m_program_table_panel[i][SEQ_VELO_5     ] = DEFAULT_SEQ_VELO_5     ;
      m_program_table_panel[i][SEQ_VELO_6     ] = DEFAULT_SEQ_VELO_6     ;
      m_program_table_panel[i][SEQ_VELO_7     ] = DEFAULT_SEQ_VELO_7     ;

      m_program_table_panel[i][SEQ_TEMPO      ] = DEFAULT_SEQ_TEMPO      ;
      m_program_table_panel[i][SEQ_CLOCK_SRC  ] = DEFAULT_SEQ_CLOCK_SRC  ;
      m_program_table_panel[i][SEQ_GATE_TIME  ] = DEFAULT_SEQ_GATE_TIME  ;
      m_program_table_panel[i][SEQ_NUM_STEPS  ] = DEFAULT_SEQ_NUM_STEPS  ;

      m_program_table_panel[i][SEQ_DIRECTION  ] = DEFAULT_SEQ_DIRECTION  ;
      m_program_table_panel[i][SEQ_ACT_STEPS  ] = DEFAULT_SEQ_ACT_STEPS  ;
      m_program_table_panel[i][SEQ_PIT_OFST   ] = DEFAULT_SEQ_PIT_OFST   ;
      m_program_table_panel[i][SEQ_STEP_NOTE  ] = DEFAULT_SEQ_STEP_NOTE  ;

      m_program_table_panel[i][SEQ_ON_STEPS   ] = DEFAULT_SEQ_ON_STEPS   ;
      m_program_table_panel[i][SEQ_RX_ST_SP   ] = DEFAULT_SEQ_RX_ST_SP   ;

      m_program_table_panel[i][PANEL_MIDI_TX  ] = DEFAULT_PANEL_MIDI_TX  ;
      m_program_table_panel[i][SEQ_CH_OFST    ] = DEFAULT_SEQ_CH_OFST    ;
      m_program_table_panel[i][SEQ_TRANSPOSE  ] = DEFAULT_SEQ_TRANSPOSE  ;
      m_program_table_panel[i][SEQ_PATTERN    ] = DEFAULT_SEQ_PATTERN    ;


    }

#if defined(ARDUINO_ARCH_RP2040)
#if defined(PRA32_U2_USE_EMULATED_EEPROM)
    // Read directly from the flash (the shared program table again by each synth, with the same values)
    PRA32_U2_ProgramFlash_load(m_program_table, m_program_table_panel[0], SYNTH_ID == 0);
#endif  // defined(PRA32_U2_USE_EMULATED_EEPROM)
#endif  // defined(ARDUINO_ARCH_RP2040)

    program_change((PROGRAM_NUMBER_DEFAULT + SYNTH_ID) & USER_PROGRAM_NUMBER_MAX);

    reset_all_controllers();

#if defined(PRA32_U2_USE_CONTROL_PANEL)
    for (uint32_t i = 0; i < sizeof(s_program_table_panel_parameters) / sizeof(s_program_table_panel_parameters[0]); ++i) {
      uint32_t control_number = s_program_table_panel_parameters[i];
      control_change(control_number, m_program_table_panel[0][control_number]);
    }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

    setup_interp();
  }

  /* INLINE */ void __not_in_flash_func(initialize_secondary_core)() {
    setup_interp();
  }

  /* INLINE */ void __not_in_flash_func(setup_interp)() {
#if defined(ARDUINO_ARCH_RP2040)
    interp_config config0_0 = interp_default_config();
    interp_config_set_blend(&config0_0, true);
    interp_config_set_signed(&config0_0, true);  // BASE0 sign-extended by a write to BASE_1AND0 (get_wave_level() of the Osc)
    interp_set_config(interp0, 0, &config0_0);

    interp_config config0_1 = interp_default_config();
    interp_config_set_signed(&config0_1, true);
    interp_set_config(interp0, 1, &config0_1);
#endif  // defined(ARDUINO_ARCH_RP2040)
  }

  // 1-4 (see the Parameter Guide), for the Round Robin of PRA32-U2/M too
  INLINE uint8_t voice_asgn_mode() {
    return m_voice_asgn_mode;
  }

  INLINE uint8_t current_controller_value(uint8_t control_number) {
    return m_current_controller_value_table[control_number];
  }

  /* INLINE */ void __not_in_flash_func(note_on)(uint8_t note_number, uint8_t velocity) {
    if (velocity == 0) {
      note_off(note_number, 64);
      return;
    }

    if (m_note_on_total_count == 255) {
      return;
    }

    if ((m_voice_mode == VOICE_MONOPHONIC) ||
        (m_voice_mode == VOICE_LEGATO) || (m_voice_mode == VOICE_LEGATO_PORTA)) {
      boolean note_on_again = (m_note_on_count[note_number] > 0);
      if (note_on_again) {
        // The note on again (e.g. by two keyboards): taken out of the notes on, so that it comes back on the top once;
        // it is counted, and turned off by as many note offs (see note_off())
        if        (m_note_on_number[0] == note_number) {
          m_note_on_number[0] = m_note_on_number[1];
          m_note_on_number[1] = m_note_on_number[2];
          m_note_on_number[2] = m_note_on_number[3];
          m_note_on_number[3] = NOTE_NUMBER_INVALID;
        } else if (m_note_on_number[1] == note_number) {
          m_note_on_number[1] = m_note_on_number[2];
          m_note_on_number[2] = m_note_on_number[3];
          m_note_on_number[3] = NOTE_NUMBER_INVALID;
        } else if (m_note_on_number[2] == note_number) {
          m_note_on_number[2] = m_note_on_number[3];
          m_note_on_number[3] = NOTE_NUMBER_INVALID;
        } else if (m_note_on_number[3] == note_number) {
          m_note_on_number[3] = NOTE_NUMBER_INVALID;
        }
      }

      if ((m_voice_mode == VOICE_LEGATO) || (m_voice_mode == VOICE_LEGATO_PORTA)) {
        ++m_note_on_total_count;
        ++m_note_on_count[note_number];

        if ((m_note_on_number[0] == NOTE_NUMBER_INVALID) && !note_on_again) {
          m_note_on_number[0] = note_number;

          if (m_voice_mode == VOICE_LEGATO_PORTA) {
            m_osc.set_portamento<0>(PRA32_U2_Osc::PORTAMENTO_NONE);
          } else {
            m_osc.set_portamento<0>(m_portamento);
          }
          m_osc.note_on<0>(note_number);
          m_lfo.note_on_monophonic(true);
          int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
          m_eg[0].note_on(velocity, osc_pitch_0);
          m_eg[1].note_on(velocity, osc_pitch_0);
        } else {
          m_note_on_number[3] = m_note_on_number[2];
          m_note_on_number[2] = m_note_on_number[1];
          m_note_on_number[1] = m_note_on_number[0];
          m_note_on_number[0] = note_number;

          m_note_asgn_number[3] = m_note_on_number[3];
          m_note_asgn_number[2] = m_note_on_number[2];
          m_note_asgn_number[1] = m_note_on_number[1];
          m_note_asgn_number[0] = m_note_on_number[0];

          m_osc.set_portamento<0>(m_portamento);
          m_osc.note_on<0>(note_number);
          m_lfo.note_on_monophonic(false);
        }
      } else {
        ++m_note_on_total_count;
        ++m_note_on_count[note_number];

        m_note_on_number[3] = m_note_on_number[2];
        m_note_on_number[2] = m_note_on_number[1];
        m_note_on_number[1] = m_note_on_number[0];
        m_note_on_number[0] = note_number;

        m_note_asgn_number[3] = m_note_on_number[3];
        m_note_asgn_number[2] = m_note_on_number[2];
        m_note_asgn_number[1] = m_note_on_number[1];
        m_note_asgn_number[0] = m_note_on_number[0];

        m_osc.set_portamento<0>(m_portamento);
        m_osc.note_on<0>(note_number);
        m_lfo.note_on_monophonic(true);
        int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
        m_eg[0].note_on(velocity, osc_pitch_0);
        m_eg[1].note_on(velocity, osc_pitch_0);
      }
    } else if (m_note_on_number[0] == note_number) {
      ++m_note_on_total_count;
      ++m_note_on_count[note_number];

      m_osc.set_portamento<0>(m_portamento);
      m_osc.note_on<0>(note_number);
      m_lfo.note_on_polyphonic(0, false);
      m_last_note_on_index = 0;

      int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
      m_eg[0].note_on(velocity, osc_pitch_0);
      m_eg[1].note_on(velocity, osc_pitch_0);
    } else if (m_note_on_number[1] == note_number) {
      ++m_note_on_total_count;
      ++m_note_on_count[note_number];

      m_osc.set_portamento<1>(m_portamento);
      m_osc.note_on<1>(note_number);
      m_lfo.note_on_polyphonic(1, false);
      m_last_note_on_index = 1;

      if (m_voice_mode == VOICE_POLYPHONIC) {
        int32_t osc_pitch_1 = m_osc.get_osc_pitch(1);
        m_eg[2].note_on(velocity, osc_pitch_1);
        m_eg[3].note_on(velocity, osc_pitch_1);
      } else {
        int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
        m_eg[0].note_on(velocity, osc_pitch_0);
        m_eg[1].note_on(velocity, osc_pitch_0);
      }
    } else if (m_note_on_number[2] == note_number) {
      ++m_note_on_total_count;
      ++m_note_on_count[note_number];

      m_osc.set_portamento<2>(m_portamento);
      m_osc.note_on<2>(note_number);
      m_lfo.note_on_polyphonic(2, false);
      m_last_note_on_index = 2;

      if (m_voice_mode == VOICE_POLYPHONIC) {
        int32_t osc_pitch_2 = m_osc.get_osc_pitch(2);
        m_eg[4].note_on(velocity, osc_pitch_2);
        m_eg[5].note_on(velocity, osc_pitch_2);
      } else {
        int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
        m_eg[0].note_on(velocity, osc_pitch_0);
        m_eg[1].note_on(velocity, osc_pitch_0);
      }
    } else if (m_note_on_number[3] == note_number) {
      ++m_note_on_total_count;
      ++m_note_on_count[note_number];

      m_osc.set_portamento<3>(m_portamento);
      m_osc.note_on<3>(note_number);
      m_lfo.note_on_polyphonic(3, false);
      m_last_note_on_index = 3;

      if (m_voice_mode == VOICE_POLYPHONIC) {
        int32_t osc_pitch_3 = m_osc.get_osc_pitch(3);
        m_eg[6].note_on(velocity, osc_pitch_3);
        m_eg[7].note_on(velocity, osc_pitch_3);
      } else {
        int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
        m_eg[0].note_on(velocity, osc_pitch_0);
        m_eg[1].note_on(velocity, osc_pitch_0);
      }
    } else {
      uint8_t note_on_osc_index = 0xFF;

      if ((m_voice_asgn_mode == 3) || (m_voice_asgn_mode == 4)) {
        // Reuse note-off voices
        if        (m_note_asgn_number[0] == note_number) {
          note_on_osc_index = 0;
        } else if (m_note_asgn_number[1] == note_number) {
          note_on_osc_index = 1;
        } else if (m_note_asgn_number[2] == note_number) {
          note_on_osc_index = 2;
        } else if (m_note_asgn_number[3] == note_number) {
          note_on_osc_index = 3;
        }
      }

      if (note_on_osc_index >= 4) {
        if ((m_voice_asgn_mode == 1) || (m_voice_asgn_mode == 3)) {
          switch (m_last_note_on_index) {
          default:
            if        (m_note_on_number[1] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 1;
            } else if (m_note_on_number[2] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 2;
            } else if (m_note_on_number[3] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 3;
            } else if (m_note_on_number[0] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 0;
            } else {
              note_on_osc_index = m_note_queue[0];
            }
            break;
          case 1:
            if        (m_note_on_number[2] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 2;
            } else if (m_note_on_number[3] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 3;
            } else if (m_note_on_number[0] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 0;
            } else if (m_note_on_number[1] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 1;
            } else {
              note_on_osc_index = m_note_queue[0];
            }
            break;
          case 2:
            if        (m_note_on_number[3] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 3;
            } else if (m_note_on_number[0] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 0;
            } else if (m_note_on_number[1] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 1;
            } else if (m_note_on_number[2] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 2;
            } else {
              note_on_osc_index = m_note_queue[0];
            }
            break;
          case 3:
            if        (m_note_on_number[0] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 0;
            } else if (m_note_on_number[1] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 1;
            } else if (m_note_on_number[2] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 2;
            } else if (m_note_on_number[3] == NOTE_NUMBER_INVALID) {
              note_on_osc_index = 3;
            } else {
              note_on_osc_index = m_note_queue[0];
            }
            break;
          }
        } else /* if ((m_voice_asgn_mode == 2) || (m_voice_asgn_mode == 4)) */ {
          if        (m_note_on_number[0] == NOTE_NUMBER_INVALID) {
            note_on_osc_index = 0;
          } else if (m_note_on_number[1] == NOTE_NUMBER_INVALID) {
            note_on_osc_index = 1;
          } else if (m_note_on_number[2] == NOTE_NUMBER_INVALID) {
            note_on_osc_index = 2;
          } else if (m_note_on_number[3] == NOTE_NUMBER_INVALID) {
            note_on_osc_index = 3;
          } else {
            note_on_osc_index = m_note_queue[0];
          }
        }
      }

      note_queue_on(note_on_osc_index);

      uint8_t prev_note_on_total_count = m_note_on_total_count;
      ++m_note_on_total_count;
      ++m_note_on_count[note_number];

      m_note_on_number[note_on_osc_index] = note_number;

      m_note_asgn_number[note_on_osc_index] = m_note_on_number[note_on_osc_index];

      switch (note_on_osc_index) {
      default:
        m_osc.set_portamento<0>(m_portamento);
        m_osc.note_on<0>(note_number);
        m_last_note_on_index = 0;
        break;
      case 1:
        m_osc.set_portamento<1>(m_portamento);
        m_osc.note_on<1>(note_number);
        m_last_note_on_index = 1;
        break;
      case 2:
        m_osc.set_portamento<2>(m_portamento);
        m_osc.note_on<2>(note_number);
        m_last_note_on_index = 2;
        break;
      case 3:
        m_osc.set_portamento<3>(m_portamento);
        m_osc.note_on<3>(note_number);
        m_last_note_on_index = 3;
        break;
      }

      m_lfo.note_on_polyphonic(note_on_osc_index, (prev_note_on_total_count == 0));

      if (m_voice_mode == VOICE_POLYPHONIC) {
        int32_t osc_pitch = m_osc.get_osc_pitch(note_on_osc_index);
        m_eg[(note_on_osc_index << 1) + 0].note_on(velocity, osc_pitch);
        m_eg[(note_on_osc_index << 1) + 1].note_on(velocity, osc_pitch);
      } else {
        int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
        m_eg[0].note_on(velocity, osc_pitch_0);
        m_eg[1].note_on(velocity, osc_pitch_0);
      }
    }
  }

  /* INLINE */ void __not_in_flash_func(note_off)(uint8_t note_number, uint8_t velocity) {
    if (m_note_on_total_count == 0) {
      return;
    }

    if (m_note_on_count[note_number] == 0) {
      return;
    }

    --m_note_on_total_count;
    --m_note_on_count[note_number];

    if (m_sustain_pedal) {
      return;
    }

    if ((m_voice_mode == VOICE_MONOPHONIC) ||
        (m_voice_mode == VOICE_LEGATO) || (m_voice_mode == VOICE_LEGATO_PORTA)) {
      if (m_note_on_total_count == 0) {
        m_note_on_number[0] = NOTE_NUMBER_INVALID;
        m_note_on_number[1] = NOTE_NUMBER_INVALID;
        m_note_on_number[2] = NOTE_NUMBER_INVALID;
        m_note_on_number[3] = NOTE_NUMBER_INVALID;
        m_note_queue[0] = 0;
        m_note_queue[1] = 1;
        m_note_queue[2] = 2;
        m_note_queue[3] = 3;
        m_osc.note_off<0>();
        m_osc.note_off<1>();
        m_osc.note_off<2>();
        m_osc.note_off<3>();
      } else if (m_note_on_count[note_number] > 0) {
        // Still on (a note on again, as many note offs to turn it off)
      } else if (m_note_on_number[0] == note_number) {
        m_note_on_number[0] = m_note_on_number[1];
        m_note_on_number[1] = m_note_on_number[2];
        m_note_on_number[2] = m_note_on_number[3];
        m_note_on_number[3] = NOTE_NUMBER_INVALID;

        if (m_note_on_number[0] != NOTE_NUMBER_INVALID) {
          m_osc.set_portamento<0>(m_portamento);
          m_osc.note_on<0>(m_note_on_number[0]);

          if (m_voice_mode == VOICE_MONOPHONIC) {
            m_lfo.note_on_monophonic(true);
            int32_t osc_pitch_0 = m_osc.get_osc_pitch(0);
            m_eg[0].note_on(255, osc_pitch_0);
            m_eg[1].note_on(255, osc_pitch_0);
          }
        }
      } else if (m_note_on_number[1] == note_number) {
        m_note_on_number[1] = m_note_on_number[2];
        m_note_on_number[2] = m_note_on_number[3];
        m_note_on_number[3] = NOTE_NUMBER_INVALID;
      } else if (m_note_on_number[2] == note_number) {
        m_note_on_number[2] = m_note_on_number[3];
        m_note_on_number[3] = NOTE_NUMBER_INVALID;
      } else if (m_note_on_number[3] == note_number) {
        m_note_on_number[3] = NOTE_NUMBER_INVALID;
      }
    } else if (m_note_on_number[0] == note_number) {
      if (m_note_on_count[note_number] == 0) {
        m_note_on_number[0] = NOTE_NUMBER_INVALID;
        note_queue_off(0);
        m_osc.note_off<0>();

        if (m_voice_mode == VOICE_POLYPHONIC) {
          m_eg[0].note_off(velocity);
          m_eg[1].note_off(velocity);
        }
      }
    } else if (m_note_on_number[1] == note_number) {
      if (m_note_on_count[note_number] == 0) {
        m_note_on_number[1] = NOTE_NUMBER_INVALID;
        note_queue_off(1);
        m_osc.note_off<1>();

        if (m_voice_mode == VOICE_POLYPHONIC) {
          m_eg[2].note_off(velocity);
          m_eg[3].note_off(velocity);
        }
      }
    } else if (m_note_on_number[2] == note_number) {
      if (m_note_on_count[note_number] == 0) {
        m_note_on_number[2] = NOTE_NUMBER_INVALID;
        note_queue_off(2);
        m_osc.note_off<2>();

        if (m_voice_mode == VOICE_POLYPHONIC) {
          m_eg[4].note_off(velocity);
          m_eg[5].note_off(velocity);
        }
      }
    } else if (m_note_on_number[3] == note_number) {
      if (m_note_on_count[note_number] == 0) {
        m_note_on_number[3] = NOTE_NUMBER_INVALID;
        note_queue_off(3);
        m_osc.note_off<3>();

        if (m_voice_mode == VOICE_POLYPHONIC) {
          m_eg[6].note_off(velocity);
          m_eg[7].note_off(velocity);
        }
      }
    }

    if (m_note_on_total_count == 0) {
      if (m_voice_mode != VOICE_POLYPHONIC) {
        m_eg[0].note_off(velocity);
        m_eg[1].note_off(velocity);
      }
    }
  }

  void all_notes_off(boolean all_sound_off = false) {
    // In the Open modes of the Breath Amp Mode, the sound does not stop, so the
    // reset (of the Osc, the Filter, the Amp, the LFO, and the EG) is not done,
    // as it would only click
    all_sound_off = all_sound_off && !m_amp[0].is_amp_open();

    m_sustain_pedal = false;
    m_note_on_number[0] = NOTE_NUMBER_INVALID;
    m_note_on_number[1] = NOTE_NUMBER_INVALID;
    m_note_on_number[2] = NOTE_NUMBER_INVALID;
    m_note_on_number[3] = NOTE_NUMBER_INVALID;
    m_note_asgn_number[0] = NOTE_NUMBER_INVALID;
    m_note_asgn_number[1] = NOTE_NUMBER_INVALID;
    m_note_asgn_number[2] = NOTE_NUMBER_INVALID;
    m_note_asgn_number[3] = NOTE_NUMBER_INVALID;
    for (uint8_t i = 0; i < (sizeof(m_note_on_count) / sizeof(m_note_on_count[0])); ++i) {
      m_note_on_count[i] = 0;
    }
    m_note_on_total_count = 0;
    m_note_queue[0] = 0;
    m_note_queue[1] = 1;
    m_note_queue[2] = 2;
    m_note_queue[3] = 3;
    m_osc.note_off<0>();
    m_osc.note_off<1>();
    m_osc.note_off<2>();
    m_osc.note_off<3>();

    m_last_note_on_index = 3;

    if (all_sound_off) {
      m_lfo.reset();

      start_drifts();
      start_osc_phases();

      m_filter[0].reset();
      m_filter[1].reset();
      m_filter[2].reset();
      m_filter[3].reset();

      m_amp[0].reset();
      m_amp[1].reset();
      m_amp[2].reset();
      m_amp[3].reset();
    }

    m_eg[0].note_off(64, all_sound_off);
    m_eg[1].note_off(64, all_sound_off);
    m_eg[2].note_off(64, all_sound_off);
    m_eg[3].note_off(64, all_sound_off);
    m_eg[4].note_off(64, all_sound_off);
    m_eg[5].note_off(64, all_sound_off);
    m_eg[6].note_off(64, all_sound_off);
    m_eg[7].note_off(64, all_sound_off);

    control_change(SUSTAIN_PEDAL   , 0  );
  }

  INLINE void reset_all_controllers() {
    pitch_bend(0, 64);
    control_change(MODULATION      , 0  );
    control_change(EXPRESSION      , 127);
    control_change(BTH_CONTROLLER  , 0  );
    control_change(SUSTAIN_PEDAL   , 0  );
    control_change(PORTAMENTO_SW   , 0  );
    after_touch_channel(0);
  }

  /* INLINE */ void __not_in_flash_func(control_change)(uint8_t control_number, uint8_t controller_value) {
    m_current_controller_value_table[control_number] = controller_value;  // (General Purpose Controller 1-4 too, for the panel)

#if defined(PRA32_U2_USE_CONTROL_PANEL)
    PRA32_U2_ControlPanel_on_control_change(control_number);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

    switch (control_number) {
    case GEN_PURPOSE_1  :
    case GEN_PURPOSE_2  :
    case GEN_PURPOSE_3  :
    case GEN_PURPOSE_4  :
      {
        uint8_t value = controller_value;
        uint8_t dst   = PRA32_U2_general_purpose_dst(m_current_controller_value_table, m_gen_purpose_last_value,
                                                     control_number - GEN_PURPOSE_1, value);
        if (dst != 0) {
          control_change(dst, value);
        }
      }
      break;

    case MODULATION     :
      m_lfo.set_lfo_depth<1>(controller_value);
      break;

    case PITCH_BEND_MSB :
      // The LSB is 0, except for 127 (the max, +8191), so that both ends can be reached
      pitch_bend((controller_value == 127) ? 127 : 0, controller_value);
      break;

    case CH_PRESSURE    :
      after_touch_channel(controller_value);
      break;

    case FILTER_CUTOFF  :
      m_filter[0].set_cutoff(controller_value);
      m_filter[1].set_cutoff(controller_value);
      m_filter[2].set_cutoff(controller_value);
      m_filter[3].set_cutoff(controller_value);
      break;
    case FILTER_RESO    :
      m_filter[0].set_resonance(controller_value);
      m_filter[1].set_resonance(controller_value);
      m_filter[2].set_resonance(controller_value);
      m_filter[3].set_resonance(controller_value);
      break;
    case FILTER_EG_AMT  :
      m_filter[0].set_cutoff_eg_amt(0, controller_value);
      m_filter[1].set_cutoff_eg_amt(0, controller_value);
      m_filter[2].set_cutoff_eg_amt(0, controller_value);
      m_filter[3].set_cutoff_eg_amt(0, controller_value);
      break;

    case OSC_1_WAVE     :
      m_osc.set_osc_waveform<0>(controller_value);
      break;
    case OSC_2_WAVE     :
      m_osc.set_osc_waveform<1>(controller_value);
      break;
    case OSC_1_SHAPE    :
      m_osc.set_osc1_shape(controller_value);
      break;
    case OSC_1_MORPH    :
      m_osc.set_osc1_morph(controller_value);
      break;
    case MIXER_SUB_OSC  :
      m_osc.set_mixer_sub_osc(controller_value);
      break;

    case LFO_RATE       :
      m_lfo.set_lfo_rate<SYNTH_ID>(controller_value);
      break;
    case LFO_DEPTH      :
      m_lfo.set_lfo_depth<0>(controller_value);
      break;
    case LFO_OSC_AMT    :
      m_lfo_osc_amt = controller_value;
      update_lfo_osc_mod();
      break;
    case LFO_FILTER_AMT :
      m_filter[0].set_cutoff_lfo_amt(0, controller_value);
      m_filter[1].set_cutoff_lfo_amt(0, controller_value);
      m_filter[2].set_cutoff_lfo_amt(0, controller_value);
      m_filter[3].set_cutoff_lfo_amt(0, controller_value);
      break;

    case SUSTAIN_PEDAL   :
      set_sustain_pedal(controller_value);
      break;

    case PORTAMENTO_SW   :
      m_portamento_sw = (controller_value >= 64);
      update_portamento();
      break;

    case EG_ATTACK      :
      m_eg[0].set_attack  (controller_value);
      m_eg[2].set_attack  (controller_value);
      m_eg[4].set_attack  (controller_value);
      m_eg[6].set_attack  (controller_value);
      break;

    case EG_DECAY       :
      m_eg[0].set_decay   (controller_value);
      m_eg[2].set_decay   (controller_value);
      m_eg[4].set_decay   (controller_value);
      m_eg[6].set_decay   (controller_value);
      break;

    case EG_SUSTAIN     :
      m_eg[0].set_sustain (controller_value);
      m_eg[2].set_sustain (controller_value);
      m_eg[4].set_sustain (controller_value);
      m_eg[6].set_sustain (controller_value);
      break;

    case EG_RELEASE     :
      m_eg[0].set_release (controller_value);
      m_eg[2].set_release (controller_value);
      m_eg[4].set_release (controller_value);
      m_eg[6].set_release (controller_value);
      break;

    case AMP_ATTACK     :
      m_eg[1].set_attack  (controller_value);
      m_eg[3].set_attack  (controller_value);
      m_eg[5].set_attack  (controller_value);
      m_eg[7].set_attack  (controller_value);
      break;

    case AMP_DECAY      :
      m_eg[1].set_decay   (controller_value);
      m_eg[3].set_decay   (controller_value);
      m_eg[5].set_decay   (controller_value);
      m_eg[7].set_decay   (controller_value);
      break;

    case AMP_SUSTAIN    :
      m_eg[1].set_sustain (controller_value);
      m_eg[3].set_sustain (controller_value);
      m_eg[5].set_sustain (controller_value);
      m_eg[7].set_sustain (controller_value);
      break;

    case AMP_RELEASE    :
      m_eg[1].set_release (controller_value);
      m_eg[3].set_release (controller_value);
      m_eg[5].set_release (controller_value);
      m_eg[7].set_release (controller_value);
      break;

    case CHORUS_DEPTH   :
if constexpr (NO_FX == false) {
      m_chorus_fx.set_chorus_depth(controller_value);
}
      break;
    case CHORUS_RATE    :
if constexpr (NO_FX == false) {
      m_chorus_fx.set_chorus_rate(controller_value);
}
      break;
    case DISTORTION     :
if constexpr (NO_FX == false) {
      m_distortion_fx.set_distortion(controller_value);
}
      break;

    case CHORUS_MIX     :
if constexpr (NO_FX == false) {
      m_chorus_fx.set_chorus_level(controller_value);
}
      break;
    case FX_ROUTING     :
      // Every synth has its own FX Routing, as the FX input that its output is added to
      // (PRA32-U2/M); [Dst|Cho|Dly|Dly|Cmp|Dry] (Dst was Cho until v3.17.5, Cmp was Byp until v3.15.0)
      {
        static const uint8_t fx_routing_table[6] PRA32_U2_TABLE_IN_RAM(fx_routing_table) =
          { FX_BUS_DIST, FX_BUS_CHORUS, FX_BUS_DELAY, FX_BUS_DELAY, FX_BUS_COMP, FX_BUS_DRY };
        m_fx_routing = fx_routing_table[((controller_value * 10) + 128) >> 8];
      }
      break;

#if 0
    case OSC_LEVEL      :
      m_osc.set_osc_level(controller_value);
      break;
#endif
    case AMP_GAIN       :
      m_amp[0].set_gain(controller_value);
      m_amp[1].set_gain(controller_value);
      m_amp[2].set_gain(controller_value);
      m_amp[3].set_gain(controller_value);
      break;

    case PORTAMENTO     :
      m_portamento_time = controller_value;
      update_portamento();
      break;
    case PORTA_MODE     :
      // [ESw|ESw|LSw|LSw|LAu|EAu]: ESw (0-38) and LSw (39-89) by Portamento Switch, LAu (90-115) and EAu (116-127)
      // always; LSw and LAu linear (as GM2), ESw and EAu exponential
      m_portamento_mode_cc = (controller_value < 90);
      m_osc.set_portamento_linear((controller_value >= 39) && (controller_value < 116));
      update_portamento();
      break;

    case LFO_TRIG_MODE  :
      m_lfo.set_lfo_trig_mode(controller_value);
      break;

    case MIXER_OSC_MIX  :
      m_osc.set_mixer_osc_mix(controller_value);
      break;

    case OSC_2_COARSE   :
      m_osc.set_osc2_coarse(controller_value);
      break;

    case OSC_2_PITCH    :
      m_osc.set_osc2_pitch(controller_value);
      break;

    case EG_OSC_AMT     :
      m_eg_osc_amt = controller_value;
      update_eg_osc_mod();
      break;
    case EG_OSC_DST     :
      m_eg_osc_dst = controller_value;
      update_eg_osc_mod();
      break;
    case LFO_OSC_DST    :
      m_lfo_osc_dst = controller_value;
      update_lfo_osc_mod();
      break;

    case LFO_WAVE       :
      m_lfo.set_lfo_waveform(controller_value);
      break;

    case LFO_FADE_TIME  :
      m_lfo.set_lfo_fade_time(controller_value);
      break;

    case P_BEND_RANGE   :
      m_osc.set_pitch_bend_range(controller_value);
      break;

    case EG_AMP_MOD     :
      m_controller_value_eg_amp_mod   = controller_value;
      break;

    case REL_EQ_DECAY   :
      // EG
      m_eg[0].set_release_eq_decay(controller_value);
      m_eg[2].set_release_eq_decay(controller_value);
      m_eg[4].set_release_eq_decay(controller_value);
      m_eg[6].set_release_eq_decay(controller_value);
      // Amp EG
      m_eg[1].set_release_eq_decay(controller_value);
      m_eg[3].set_release_eq_decay(controller_value);
      m_eg[5].set_release_eq_decay(controller_value);
      m_eg[7].set_release_eq_decay(controller_value);
      break;

    case FILTER_MODE    :
      m_filter[0].set_filter_mode(controller_value);
      m_filter[1].set_filter_mode(controller_value);
      m_filter[2].set_filter_mode(controller_value);
      m_filter[3].set_filter_mode(controller_value);
      break;

    case FILTER_DRIVE   :
      m_filter[0].set_drive(controller_value);
      m_filter[1].set_drive(controller_value);
      m_filter[2].set_drive(controller_value);
      m_filter[3].set_drive(controller_value);
      break;

    case FILTER_KEY_TRK :
      m_filter[0].set_cutoff_pitch_amt(controller_value);
      m_filter[1].set_cutoff_pitch_amt(controller_value);
      m_filter[2].set_cutoff_pitch_amt(controller_value);
      m_filter[3].set_cutoff_pitch_amt(controller_value);
      break;

    case VOICE_MODE     :
      set_voice_mode(controller_value);
      break;

    case VOICE_ASGN_MODE:
      {
        static uint8_t voice_asgn_mode_table[6] = { 1, 1, 3, 3, 4, 2, };

        int32_t index = ((controller_value * 10) + 128) >> 8;

        uint8_t new_voice_asgn_mode = voice_asgn_mode_table[index];
        if (m_voice_asgn_mode != new_voice_asgn_mode) {
          m_voice_asgn_mode = new_voice_asgn_mode;
          all_notes_off(true);
        }
      }
      break;

    case PAN            :
      m_panner.set_pan(controller_value);
      break;

    case A_D_KEY_TRK    :
      // EG
      m_eg[0].set_attack_decay_pitch_amt(controller_value);
      m_eg[2].set_attack_decay_pitch_amt(controller_value);
      m_eg[4].set_attack_decay_pitch_amt(controller_value);
      m_eg[6].set_attack_decay_pitch_amt(controller_value);
#if 0
      // Amp EG
      m_eg[1].set_attack_decay_pitch_amt(controller_value);
      m_eg[3].set_attack_decay_pitch_amt(controller_value);
      m_eg[5].set_attack_decay_pitch_amt(controller_value);
      m_eg[7].set_attack_decay_pitch_amt(controller_value);
#endif
      break;

    case A_D_VEL_SENS   :
      // EG
      m_eg[0].set_attack_decay_note_on_velocity_sensitivity(controller_value);
      m_eg[2].set_attack_decay_note_on_velocity_sensitivity(controller_value);
      m_eg[4].set_attack_decay_note_on_velocity_sensitivity(controller_value);
      m_eg[6].set_attack_decay_note_on_velocity_sensitivity(controller_value);
#if 0
      // Amp EG
      m_eg[1].set_attack_decay_note_on_velocity_sensitivity(controller_value);
      m_eg[3].set_attack_decay_note_on_velocity_sensitivity(controller_value);
      m_eg[5].set_attack_decay_note_on_velocity_sensitivity(controller_value);
      m_eg[7].set_attack_decay_note_on_velocity_sensitivity(controller_value);
#endif
      break;

    case REL_VEL_SENS   :
      // EG
      m_eg[0].set_release_note_off_velocity_sensitivity(controller_value);
      m_eg[2].set_release_note_off_velocity_sensitivity(controller_value);
      m_eg[4].set_release_note_off_velocity_sensitivity(controller_value);
      m_eg[6].set_release_note_off_velocity_sensitivity(controller_value);
#if 0
      // Amp EG
      m_eg[1].set_release_note_off_velocity_sensitivity(controller_value);
      m_eg[3].set_release_note_off_velocity_sensitivity(controller_value);
      m_eg[5].set_release_note_off_velocity_sensitivity(controller_value);
      m_eg[7].set_release_note_off_velocity_sensitivity(controller_value);
#endif
      break;

    case OSC_DRIFT      :
      m_osc.set_drift(controller_value);
      m_filter[0].set_drift(controller_value);
      m_filter[1].set_drift(controller_value);
      m_filter[2].set_drift(controller_value);
      m_filter[3].set_drift(controller_value);
      break;

    case OSC_SAW_W_MODE :
      m_osc.set_saw_wave_mode(controller_value);
      break;

    case AFT_T_LFO_AMT  :
      m_lfo.set_pressure_amt(controller_value);
      break;

    case DELAY_LEVEL    :
if constexpr (NO_FX == false) {
      m_delay_fx.set_delay_level(controller_value);
}
      break;
    case DELAY_TIME     :
if constexpr (NO_FX == false) {
      m_delay_fx.set_delay_time(controller_value);
}
      break;
    case DELAY_FEEDBACK :
if constexpr (NO_FX == false) {
      m_delay_fx.set_delay_feedback(controller_value);
}
      break;
    case DELAY_MODE     :
if constexpr (NO_FX == false) {
      m_delay_fx.set_delay_mode(controller_value);
}
      break;

    case BTH_FILTER_AMT    :
      m_filter[0].set_cutoff_breath_amt(controller_value);
      m_filter[1].set_cutoff_breath_amt(controller_value);
      m_filter[2].set_cutoff_breath_amt(controller_value);
      m_filter[3].set_cutoff_breath_amt(controller_value);
      break;
    case BTH_AMP_MOD    :
      m_amp[0].set_breath_amp_mode(controller_value);
      m_amp[1].set_breath_amp_mode(controller_value);
      m_amp[2].set_breath_amp_mode(controller_value);
      m_amp[3].set_breath_amp_mode(controller_value);
      break;
    case EG_VEL_SENS    :
      m_eg[0].set_level_note_on_velocity_sensitivity(controller_value);
      m_eg[2].set_level_note_on_velocity_sensitivity(controller_value);
      m_eg[4].set_level_note_on_velocity_sensitivity(controller_value);
      m_eg[6].set_level_note_on_velocity_sensitivity(controller_value);
      break;
    case AMP_VEL_SENS   :
      m_eg[1].set_level_note_on_velocity_sensitivity(controller_value);
      m_eg[3].set_level_note_on_velocity_sensitivity(controller_value);
      m_eg[5].set_level_note_on_velocity_sensitivity(controller_value);
      m_eg[7].set_level_note_on_velocity_sensitivity(controller_value);
      break;

    case EXPRESSION     :
      m_amp[0].set_expression(controller_value);
      m_amp[1].set_expression(controller_value);
      m_amp[2].set_expression(controller_value);
      m_amp[3].set_expression(controller_value);
      break;

    case BTH_CONTROLLER :
      set_breath_controller(controller_value);
      break;

    case STRETCH_TUNE   :
      m_osc.set_stretch_tune(controller_value);
      break;

    case COARSE_TUNE    :
      m_osc.set_coarse_tune(controller_value);
      break;

    case FINE_TUNE      :
      m_osc.set_fine_tune(controller_value);
      break;

    case ALL_NOTES_OFF  :
    case OMNI_MODE_OFF  :
    case OMNI_MODE_ON   :
    case MONO_MODE_ON   :
    case POLY_MODE_ON   :
      all_notes_off();  // Strictly speaking, this is a violation of MIDI 1.0 Specification...
      break;

    case ALL_SOUND_OFF  :
      all_notes_off(true);
      break;

    case RESET_ALL_CTRLS:
      reset_all_controllers();
      break;

    // Write Program
    case PROG_N_TO_W_TO :
      m_program_number_to_write = controller_value % (PROGRAM_NUMBER_MAX + 1);
      break;
    case WRITE_P_TO_PROG:
      // Written when changed from 0-31 to 96-127 (as "Write Program" of the control panel), for safety
      if (controller_value <= 31) {
        m_ready_to_write_p_to_prog = true;
      } else if (m_ready_to_write_p_to_prog && (controller_value >= 96)) {
        write_parameters_to_program(m_program_number_to_write);
        m_ready_to_write_p_to_prog = false;
      }
      break;

    // Program Change by CC
    case PC_BY_CC_0     :
    case PC_BY_CC_1     :
    case PC_BY_CC_2     :
    case PC_BY_CC_3     :
    case PC_BY_CC_4     :
    case PC_BY_CC_5     :
    case PC_BY_CC_6     :
    case PC_BY_CC_7     :
      {
        uint8_t program_index = control_number - PC_BY_CC_0;
        uint8_t old_value = m_sp_prog_chg_cc_values[program_index];
        m_sp_prog_chg_cc_values[program_index] = controller_value;
        if ((old_value < 64) && (controller_value >= 64)) {
          program_change(program_index);
        }
      }
      break;

    // Special Random Control
    case SP_RAND_CTRL   :
      {
        uint8_t old_value = m_sp_rand_ctrl_cc_value;
        m_sp_rand_ctrl_cc_value = controller_value;
        if ((old_value <= 63) && (controller_value >= 64)) {
          set_random();
        }
      }
      break;
    }
  }

  /* INLINE */ void __not_in_flash_func(pitch_bend)(uint8_t lsb, uint8_t msb) {
    int16_t pitch_bend = ((static_cast<uint16_t>(msb) << 8) >> 1) + lsb - 8192;
    m_osc.set_pitch_bend(pitch_bend);

    // The current value for the control panel (e.g. after Pitch Bend from MIDI or Reset All Controllers)
    m_current_controller_value_table[PITCH_BEND_MSB] = msb;
#if defined(PRA32_U2_USE_CONTROL_PANEL)
    PRA32_U2_ControlPanel_on_control_change(PITCH_BEND_MSB);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
  }

  /* INLINE */ void __not_in_flash_func(after_touch_poly)(uint8_t note_number, uint8_t pressure) {
    if (m_note_on_number[0] == note_number) {
      m_lfo.set_pressure<0>(pressure);
    }

    if (m_note_on_number[1] == note_number) {
      m_lfo.set_pressure<1>(pressure);
    }

    if (m_note_on_number[2] == note_number) {
      m_lfo.set_pressure<2>(pressure);
    }

    if (m_note_on_number[3] == note_number) {
      m_lfo.set_pressure<3>(pressure);
    }
  }

  /* INLINE */ void __not_in_flash_func(after_touch_channel)(uint8_t pressure) {
    m_lfo.set_pressure<0>(pressure);
    m_lfo.set_pressure<1>(pressure);
    m_lfo.set_pressure<2>(pressure);
    m_lfo.set_pressure<3>(pressure);

    // The current value for the control panel (e.g. after Channel Pressure from MIDI or Reset All Controllers)
    m_current_controller_value_table[CH_PRESSURE] = pressure;
#if defined(PRA32_U2_USE_CONTROL_PANEL)
    PRA32_U2_ControlPanel_on_control_change(CH_PRESSURE);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
  }

  // A program (#0-31) in 2 parts, the first and the second half of the parameters, so that the parts can be
  // processed in 2 loops (see "pra32-u2-m-midi.h"), each with about half the load of the whole; Voice Mode at the
  // end of the last part, so that the synth does not go into the mode of the program with the parameters half of it
  // (e.g. the Main Synth of PRA32-U2/M into Poly, which stops the Sub Synths); a whole program (program_change())
  // in the same order
  static const uint32_t PROGRAM_CHANGE_PARTS = 2;

  /* INLINE */ void __not_in_flash_func(program_change_part)(uint8_t program_number, uint32_t part) {
    const uint32_t number_of_parameters = sizeof(s_program_table_parameters) / sizeof(s_program_table_parameters[0]);
    const uint32_t begin = (number_of_parameters * part) / PROGRAM_CHANGE_PARTS;
    const uint32_t end   = (number_of_parameters * (part + 1)) / PROGRAM_CHANGE_PARTS;

#if defined(PRA32_U2_USE_CONTROL_PANEL)
    if (part == 0) {
      PRA32_U2_ControlPanel_on_program_change(SYNTH_ID, program_number);
    }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

    for (uint32_t i = begin; i < end; ++i) {
      uint32_t control_number = s_program_table_parameters[i];
      if (control_number != VOICE_MODE) {
        control_change(control_number, m_program_table[control_number][program_number]);
      }
    }
    if (part == PROGRAM_CHANGE_PARTS - 1) {
      control_change(VOICE_MODE, m_program_table[VOICE_MODE][program_number]);
    }
  }

  /* INLINE */ void __not_in_flash_func(program_change)(uint8_t program_number) {
    if (program_number > PROGRAM_NUMBER_MAX) {
      if ((program_number == 128) || (program_number == 129)) {
        for (uint32_t i = 0; i < sizeof(s_program_table_panel_parameters) / sizeof(s_program_table_panel_parameters[0]); ++i) {
          uint32_t control_number = s_program_table_panel_parameters[i];
          control_change(control_number, m_program_table_panel[program_number - 128][control_number]);
        }
      } else if (program_number == 127) {
        // Program #127: Random Control
        set_random();
      }
      return;
    }

    // #0-31 (not #127, Randomize Synth, nor 128 and 129, the panel parameters)
    for (uint32_t part = 0; part < PROGRAM_CHANGE_PARTS; ++part) {
      program_change_part(program_number, part);
    }
  }

  /* INLINE */ void __not_in_flash_func(set_random)() {
    uint32_t rand_state = m_noise_gen.get_state();

    for (uint32_t i = 0; i < sizeof(s_program_table_parameters) / sizeof(s_program_table_parameters[0]); ++i) {
      uint32_t control_number = s_program_table_parameters[i];
      if ((control_number != VOICE_MODE     ) &&
          (control_number != AMP_GAIN       ) &&
          (control_number != P_BEND_RANGE   ) &&
          (control_number != DISTORTION     ) &&
          (control_number != CHORUS_MIX     ) &&
          (control_number != FX_ROUTING     ) &&
          (control_number != CHORUS_RATE    ) &&
          (control_number != CHORUS_DEPTH   ) &&
          (control_number != DELAY_LEVEL    ) &&
          (control_number != DELAY_TIME     ) &&
          (control_number != DELAY_FEEDBACK ) &&
          (control_number != DELAY_MODE     ) &&
          (control_number != A_D_VEL_SENS   ) &&
          (control_number != REL_VEL_SENS   ) &&
          (control_number != EG_VEL_SENS    ) &&
          (control_number != AMP_VEL_SENS   ) &&
          (control_number != VOICE_ASGN_MODE) &&
          (control_number != A_D_KEY_TRK    ) &&
          (control_number != PAN            ) &&
          (control_number != VOICE_GRP_MODE ) &&
          (control_number != STRETCH_TUNE   ) &&
          (control_number != OSC_DRIFT      ) &&
          (control_number != OSC_SAW_W_MODE ) &&
          (control_number != COARSE_TUNE    ) &&
          (control_number != FINE_TUNE      ) &&
          (control_number != BTH_FILTER_AMT ) &&
          (control_number != BTH_AMP_MOD    ) &&
          (control_number != AFT_T_LFO_AMT  ) &&
          (control_number != PORTA_MODE     ) &&
          (control_number != LFO_TRIG_MODE  ) &&
          (control_number != AMP_ATTACK     ) &&
          (control_number != AMP_DECAY      ) &&
          (control_number != AMP_SUSTAIN    ) &&
          (control_number != AMP_RELEASE    ) &&
          (control_number != ASSIGN_MODE    ) &&
          (control_number != ASSIGN_RANGE   ) &&
          (control_number != ASSIGN_16      ) &&
          (control_number != ASSIGN_17      ) &&
          (control_number != ASSIGN_18      ) &&
          (control_number != ASSIGN_19      )) {
        rand_state = PRA32_U2_NoiseGen::next_state(rand_state);
        control_change(control_number, rand_state >> 25);
      }
    }
  }

  // The program that a Control Change writes the parameters to (Write Parameters to Program, from 0-31 to 96-127), or 255:
  // for Undo Write of the control panel (a Write by MIDI, e.g. by PRA32-U2 Editor), which keeps the program before it
  INLINE uint8_t program_written_by(uint8_t control_number, uint8_t controller_value) {
    return ((control_number == WRITE_P_TO_PROG) && m_ready_to_write_p_to_prog && (controller_value >= 96)) ?
           m_program_number_to_write : 255;
  }

  /* INLINE */ void __not_in_flash_func(write_parameters_to_program)(uint8_t program_number_to_write) {
    write_values_to_program(program_number_to_write, m_current_controller_value_table);
  }

  // For Undo Read and Undo Write of the control panel: the current values of the parameters and
  // of the panel parameters, indexed by the control number (128 + 128 of them)
  INLINE void get_current_values(uint8_t values[128 + 128]) {
    std::memcpy(values, m_current_controller_value_table, sizeof(m_current_controller_value_table));
  }

  // Sets the parameters (or the panel parameters) to the values, as Control Changes
  void set_values(boolean panel, const uint8_t values[128 + 128]) {
    if (panel) {
      for (uint32_t i = 0; i < sizeof(s_program_table_panel_parameters) / sizeof(s_program_table_panel_parameters[0]); ++i) {
        uint32_t control_number = s_program_table_panel_parameters[i];
        control_change(control_number, values[control_number]);
      }
    } else {
      for (uint32_t i = 0; i < sizeof(s_program_table_parameters) / sizeof(s_program_table_parameters[0]); ++i) {
        uint32_t control_number = s_program_table_parameters[i];
        control_change(control_number, values[control_number]);
      }
    }
  }

  // The values of a user program (#0-15), or of the panel parameters written (128)
  void get_program_values(uint8_t program_number, uint8_t values[128 + 128]) {
    if (program_number <= USER_PROGRAM_NUMBER_MAX) {
      for (uint32_t i = 0; i < sizeof(s_program_table_parameters) / sizeof(s_program_table_parameters[0]); ++i) {
        uint32_t control_number = s_program_table_parameters[i];
        values[control_number] = m_program_table[control_number][program_number];
      }
    }

#if defined(PRA32_U2_USE_CONTROL_PANEL)
    if (program_number == 128) {
      for (uint32_t i = 0; i < sizeof(s_program_table_panel_parameters) / sizeof(s_program_table_panel_parameters[0]); ++i) {
        uint32_t control_number = s_program_table_panel_parameters[i];
        values[control_number] = m_program_table_panel[0][control_number];
      }
    }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
  }

  // Writes the values to a user program (#0-15), or to the panel parameters (128), in the flash too
  /* INLINE */ void __not_in_flash_func(write_values_to_program)(uint8_t program_number_to_write, const uint8_t values[128 + 128]) {
    if ((program_number_to_write > USER_PROGRAM_NUMBER_MAX) && (program_number_to_write != 128)) {
      return;
    }

    if (program_number_to_write <= USER_PROGRAM_NUMBER_MAX) {
        for (uint32_t i = 0; i < sizeof(s_program_table_parameters) / sizeof(s_program_table_parameters[0]); ++i) {
          uint32_t control_number = s_program_table_parameters[i];
          m_program_table[control_number][program_number_to_write] = values[control_number];
        }
    }

#if defined(PRA32_U2_USE_CONTROL_PANEL)
    if (program_number_to_write == 128) {
      for (uint32_t i = 0; i < sizeof(s_program_table_panel_parameters) / sizeof(s_program_table_panel_parameters[0]); ++i) {
        uint32_t control_number = s_program_table_panel_parameters[i];
        m_program_table_panel[0][control_number] = values[control_number];
      }
    }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

#if defined(ARDUINO_ARCH_RP2040)

#if defined(PRA32_U2_USE_EMULATED_EEPROM)
    // The values are in the tables above (the program table is shared by the synths); the flash is written from them
    if (program_number_to_write <= USER_PROGRAM_NUMBER_MAX) {
      g_program_flash_user_programs |= (1u << program_number_to_write);
    }

#if defined(PRA32_U2_USE_CONTROL_PANEL)
    if (program_number_to_write == 128) {
      g_program_flash_panel        = true;
      g_program_flash_panel_values = m_program_table_panel[0];  // Of this synth (the last to write them)
    }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

    g_eeprom_commit_requested = true;  // The flash is written later, by the Output Fader (see loop())

#endif  // defined(PRA32_U2_USE_EMULATED_EEPROM)

#endif  // defined(ARDUINO_ARCH_RP2040)
  }

  // noclone: every instantiation shares the section ".time_critical.process";
  // a local clone (e.g. .isra) of one instantiation next to a COMDAT one causes
  // a section type conflict when several synths are used (PRA32-U2/M)
template <boolean BYPASS_SYNTH = false, boolean BYPASS_FX = false, boolean RESTRICT_SAW = false, boolean RESTRICT_SQR_WT = false>
  __attribute__((noclone)) PRA32_U2_StereoSample __not_in_flash_func(process)(int32_t audio_input_l_int32, int32_t audio_input_r_int32) {
    int32_t noise_int23;
    PRA32_U2_StereoSample panner_output;

if constexpr (BYPASS_SYNTH == false) {

    ++m_count;

    noise_int23 = m_noise_gen.process();

    switch (m_count & (0x04 - 1)) {
    case 0x00:
      {
        m_lfo.process_at_low_rate<RESTRICT_POLY_AND_CORES>(m_count >> 2, noise_int23);

        m_eg[0].process_at_low_rate();
        m_eg[1].process_at_low_rate();
        int32_t lfo_output = m_lfo.get_output<0>();
        int32_t drift_noise_int23 = m_drift_noise_gen.process();
        m_osc.process_at_low_rate<0, RESTRICT_SQR_WT>(m_count >> 2, lfo_output, m_eg[0].get_output(), drift_noise_int23);
        // The smoothing of the Filter and Amp parameters is the same for all voices,
        // so it is done once by m_filter[0] and m_amp[0], and read by all voices
        if (is_slow_smoothing_period(m_count >> 2)) {
          m_filter[0].update_smoothing();
          m_amp[0].update_smoothing();
        }
        m_filter[0].template process_at_low_rate<0>(m_count >> 2, m_eg[0].get_output(), lfo_output, m_osc.get_osc_pitch(0), noise_int23, drift_noise_int23, m_filter[0]);
        m_amp[0].process_at_low_rate(branchless_conditional(m_controller_value_eg_amp_mod >= 64, m_eg[0].get_output(), m_eg[1].get_output()), m_amp[0]);
      }
      break;
    case 0x01:
      {
        m_osc.process_at_low_rate_global(m_count >> 2);

#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if (m_voice_mode == VOICE_POLYPHONIC) {
        m_eg[2].process_at_low_rate();
        m_eg[3].process_at_low_rate();
        m_lfo.process_voice_at_low_rate(1);
        int32_t lfo_output = m_lfo.get_output<1>();
        int32_t drift_noise_int23 = m_drift_noise_gen.process();
        m_osc.process_at_low_rate<1, RESTRICT_SQR_WT>(m_count >> 2, lfo_output, m_eg[2].get_output(), drift_noise_int23);
        m_filter[1].template process_at_low_rate<1>(m_count >> 2, m_eg[2].get_output(), lfo_output, m_osc.get_osc_pitch(1), noise_int23, drift_noise_int23, m_filter[0]);
        m_amp[1].process_at_low_rate(branchless_conditional(m_controller_value_eg_amp_mod >= 64, m_eg[2].get_output(), m_eg[3].get_output()), m_amp[0]);
}
}
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

        m_panner.process_at_low_rate(m_count >> 2);
      }
      break;
    case 0x02:
      {
#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if (m_voice_mode == VOICE_POLYPHONIC) {
        m_eg[4].process_at_low_rate();
        m_eg[5].process_at_low_rate();
        m_lfo.process_voice_at_low_rate(2);
        int32_t lfo_output = m_lfo.get_output<2>();
        int32_t drift_noise_int23 = m_drift_noise_gen.process();
        m_osc.process_at_low_rate<2, RESTRICT_SQR_WT>(m_count >> 2, lfo_output, m_eg[4].get_output(), drift_noise_int23);
        m_filter[2].template process_at_low_rate<2>(m_count >> 2, m_eg[4].get_output(), lfo_output, m_osc.get_osc_pitch(2), noise_int23, drift_noise_int23, m_filter[0]);
        m_amp[2].process_at_low_rate(branchless_conditional(m_controller_value_eg_amp_mod >= 64, m_eg[4].get_output(), m_eg[5].get_output()), m_amp[0]);
}
}
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

      }
      break;
    case 0x03:
      {
#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if (m_voice_mode == VOICE_POLYPHONIC) {
        m_eg[6].process_at_low_rate();
        m_eg[7].process_at_low_rate();
        m_lfo.process_voice_at_low_rate(3);
        int32_t lfo_output = m_lfo.get_output<3>();
        int32_t drift_noise_int23 = m_drift_noise_gen.process();
        m_osc.process_at_low_rate<3, RESTRICT_SQR_WT>(m_count >> 2, lfo_output, m_eg[6].get_output(), drift_noise_int23);
        m_filter[3].template process_at_low_rate<3>(m_count >> 2, m_eg[6].get_output(), lfo_output, m_osc.get_osc_pitch(3), noise_int23, drift_noise_int23, m_filter[0]);
        m_amp[3].process_at_low_rate(branchless_conditional(m_controller_value_eg_amp_mod >= 64, m_eg[6].get_output(), m_eg[7].get_output()), m_amp[0]);
}
}
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

      }
      break;
    }

    int32_t osc_output   [4];
    int32_t filter_output[4];
    int32_t amp_output   [4];

#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if ((SECONDARY_CORE_IN_POLY_ONLY == false) || (m_voice_mode == VOICE_POLYPHONIC)) {
    m_secondary_core_processing_argument = noise_int23;
    PRA32_U2_COMPILER_MEMORY_BARRIER();  // What the Voices 2 and 3 read is written before the request
    m_secondary_core_processing_request = 1;
}
}
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

    osc_output   [0] = m_osc      .process<0, SYNTH_ID, RESTRICT_SAW, RESTRICT_SQR_WT>(noise_int23);
    filter_output[0] = m_filter[0].process(osc_output   [0]);
    amp_output   [0] = m_amp   [0].process(filter_output[0]);

#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if (m_voice_mode == VOICE_POLYPHONIC) {
    osc_output   [1] = m_osc      .process<1, SYNTH_ID, RESTRICT_SAW, RESTRICT_SQR_WT>(noise_int23);
    filter_output[1] = m_filter[1].process(osc_output   [1]);
    amp_output   [1] = m_amp   [1].process(filter_output[1]);
} else {
    amp_output   [1] = 0;
}
} else {
    amp_output   [1] = 0;
}
#else  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
    amp_output   [1] = 0;
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

#if defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if (m_voice_mode == VOICE_POLYPHONIC) {
    secondary_core_process<RESTRICT_SAW, RESTRICT_SQR_WT>();
}
}
#else  // defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
if constexpr (RESTRICT_POLY_AND_CORES == false) {
if ((SECONDARY_CORE_IN_POLY_ONLY == false) || (m_voice_mode == VOICE_POLYPHONIC)) {
    while (m_secondary_core_processing_request) {
      ;
    }
    PRA32_U2_COMPILER_MEMORY_BARRIER();  // What the secondary core wrote is read after it is done
} else {
    m_secondary_core_processing_result = 0;
}
} else {
    m_secondary_core_processing_result = 0;
}
#else  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
    m_secondary_core_processing_result = 0;
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)

#endif  // defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

    int32_t voice_mixer_output;

    if (m_voice_mode == VOICE_POLYPHONIC) {
      voice_mixer_output = amp_output[0] + amp_output[1] + m_secondary_core_processing_result;
    } else {
      voice_mixer_output = amp_output[0];
    }

    panner_output = m_panner.process(voice_mixer_output);

} else {

    noise_int23 = m_noise_gen.get();
    panner_output = { 0, 0 };

}

    PRA32_U2_StereoSample mixed_output;

if constexpr (EXT_INPUT == false) {
    mixed_output = panner_output;
} else {
    mixed_output.left  = panner_output.left  + audio_input_l_int32;
    mixed_output.right = panner_output.right + audio_input_r_int32;
}

    PRA32_U2_StereoSample delay_fx_output;

if constexpr ((NO_FX == false) && (BYPASS_FX == false)) {
    PRA32_U2_FxBusSample fx_bus;
    clear_fx_bus(fx_bus);
    add_to_fx_bus(mixed_output, fx_bus);
    delay_fx_output = process_fx(fx_bus, m_count, BYPASS_SYNTH == false);
} else {
    delay_fx_output = mixed_output;
}

    // The output of process_fx() is compressed (or limited) and clipped, and can be output to a DAC.
    // Without the FX, the output is not clipped, to be mixed with other synths
    return delay_fx_output;
  }

  // Adds the output of this synth to the FX input selected by the FX Routing
  // (indexed, so that the processing time stays the same)
  INLINE void add_to_fx_bus(PRA32_U2_StereoSample synth_output, PRA32_U2_FxBusSample& fx_bus) {
    fx_bus.input[m_fx_routing].left  += synth_output.left;
    fx_bus.input[m_fx_routing].right += synth_output.right;
  }

  // Processes the FX in series: the Distortion input goes through the Distortion, and then on with
  // the Chorus input, which goes through the Chorus, the Delay, and the Output Compressor, the Delay input through the Delay and the Output Compressor, the Comp
  // input through the Output Compressor only, and the Dry input through none of them.
  // The count is that of process() for the sample (get_count() after it), so that the FX
  // update their controls at the low rate in step with it, also when the FX of a sample are
  // processed later or on the other core
  INLINE PRA32_U2_StereoSample process_fx(const PRA32_U2_FxBusSample& fx_bus) {
    return process_fx(fx_bus, m_count);
  }

  // noclone: see process()
  __attribute__((noclone)) PRA32_U2_StereoSample __not_in_flash_func(process_fx)(const PRA32_U2_FxBusSample& fx_bus, uint32_t count, boolean low_rate = true) {
    PRA32_U2_StereoSample delay_fx_input = process_fx_front_inline(fx_bus, count, low_rate);
    return process_fx_back_inline(delay_fx_input, fx_bus, count, low_rate);
  }

  // The FX in two halves, which can be processed on different cores (PRA32-U2/M): the front
  // (the Distortion and the Chorus) gives the input of the Delay, and the back (the Delay and
  // the Output Compressor) takes it, with the same FX bus and count; one after the other, the
  // same as process_fx()
  __attribute__((noclone)) PRA32_U2_StereoSample __not_in_flash_func(process_fx_front)(const PRA32_U2_FxBusSample& fx_bus, uint32_t count) {
    return process_fx_front_inline(fx_bus, count, true);
  }

  __attribute__((noclone)) PRA32_U2_StereoSample __not_in_flash_func(process_fx_back)(PRA32_U2_StereoSample delay_fx_input, const PRA32_U2_FxBusSample& fx_bus, uint32_t count) {
    return process_fx_back_inline(delay_fx_input, fx_bus, count, true);
  }

private:
  INLINE PRA32_U2_StereoSample process_fx_front_inline(const PRA32_U2_FxBusSample& fx_bus, uint32_t count, boolean low_rate) {
    if (low_rate) {
      switch (count & (0x04 - 1)) {
#if !defined(PRA32_U2_DISABLE_DISTORTION_FX)
      case 0x01:
        m_distortion_fx.process_at_low_rate(count >> 2);
        break;
#endif  // !defined(PRA32_U2_DISABLE_DISTORTION_FX)
      case 0x02:
        m_chorus_fx.process_at_low_rate(count >> 2);
        break;
      }
    }

#if !defined(PRA32_U2_DISABLE_DISTORTION_FX)
    PRA32_U2_StereoSample distortion_fx_output = m_distortion_fx.process(fx_bus.input[FX_BUS_DIST]);
#else  // !defined(PRA32_U2_DISABLE_DISTORTION_FX)
    PRA32_U2_StereoSample distortion_fx_output = fx_bus.input[FX_BUS_DIST];
#endif  // !defined(PRA32_U2_DISABLE_DISTORTION_FX)

    PRA32_U2_StereoSample chorus_fx_input;
    chorus_fx_input.left  = distortion_fx_output.left  + fx_bus.input[FX_BUS_CHORUS].left;
    chorus_fx_input.right = distortion_fx_output.right + fx_bus.input[FX_BUS_CHORUS].right;

    PRA32_U2_StereoSample chorus_fx_output = m_chorus_fx.process(chorus_fx_input);

    PRA32_U2_StereoSample delay_fx_input;
    delay_fx_input.left  = chorus_fx_output.left  + fx_bus.input[FX_BUS_DELAY].left;
    delay_fx_input.right = chorus_fx_output.right + fx_bus.input[FX_BUS_DELAY].right;
    return delay_fx_input;
  }

  INLINE PRA32_U2_StereoSample process_fx_back_inline(PRA32_U2_StereoSample delay_fx_input, const PRA32_U2_FxBusSample& fx_bus, uint32_t count, boolean low_rate) {
    if (low_rate) {
      if ((count & (0x04 - 1)) == 0x03) {
        m_delay_fx.process_at_low_rate(count >> 2);
      }
    }

    PRA32_U2_StereoSample delay_fx_output = m_delay_fx.process(delay_fx_input);
    delay_fx_output.left  += fx_bus.input[FX_BUS_COMP].left;
    delay_fx_output.right += fx_bus.input[FX_BUS_COMP].right;

    // The synth that processes the FX also compresses (or limits) and clips the output,
    // after mixing in the other synths through the FX bus (PRA32-U2/M); the Dry input
    // is only delayed (as the look-ahead), lowered (x 0.75), and clipped with it
    return m_output_dynamics.process(delay_fx_output, fx_bus.input[FX_BUS_DRY]);
  }

public:

  template <boolean RESTRICT_SAW = false, boolean RESTRICT_SQR_WT = false>
  /* INLINE */ boolean __not_in_flash_func(secondary_core_process)() {
    boolean processed = false;

    if (m_secondary_core_processing_request == 1) {
      PRA32_U2_COMPILER_MEMORY_BARRIER();  // What the primary core wrote is read after the request
      int32_t noise_int23 = m_secondary_core_processing_argument;

      int32_t osc_output   [4];
      int32_t filter_output[4];
      int32_t amp_output   [4];

if (m_voice_mode == VOICE_POLYPHONIC) {
      osc_output   [2] = m_osc      .process<2, SYNTH_ID, RESTRICT_SAW, RESTRICT_SQR_WT>(noise_int23);
      filter_output[2] = m_filter[2].process(osc_output   [2]);
      amp_output   [2] = m_amp   [2].process(filter_output[2]);

      osc_output   [3] = m_osc      .process<3, SYNTH_ID, RESTRICT_SAW, RESTRICT_SQR_WT>(noise_int23);
      filter_output[3] = m_filter[3].process(osc_output   [3]);
      amp_output   [3] = m_amp   [3].process(filter_output[3]);
} else {
      amp_output   [2] = 0;
      amp_output   [3] = 0;
}

      m_secondary_core_processing_result = amp_output[2] + amp_output[3];

      PRA32_U2_COMPILER_MEMORY_BARRIER();  // What the Voices 2 and 3 wrote is written before it is done
      m_secondary_core_processing_request = 0;
      processed = true;
    }

    return processed;
  }

  INLINE void get_rand_uint8_array(uint8_t array[8]) {
    m_noise_gen.get_rand_uint8_array(array);
  }

  // The count of the last process(), for process_fx()
  INLINE uint32_t get_count() {
    return m_count;
  }

  INLINE boolean is_in_polyphonic_mode() {
    return (m_voice_mode == VOICE_POLYPHONIC);
  }

#if defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)
  // Not assigned to a Control Change; 0: Off, 127: full limiting (default)
  INLINE void set_output_limiter_depth(uint8_t controller_value) {
if constexpr (NO_FX == false) {
    m_output_dynamics.set_depth(controller_value);
}
  }
#endif  // defined(PRA32_U2_USE_LEGACY_OUTPUT_LIMITER)

private:

  INLINE void note_queue_on(uint8_t note_on_osc_index) {
    if        (m_note_queue[3] == note_on_osc_index) {
      m_note_queue[3] = note_on_osc_index;
    } else if (m_note_queue[2] == note_on_osc_index) {
      m_note_queue[2] = m_note_queue[3];
      m_note_queue[3] = note_on_osc_index;
    } else if (m_note_queue[1] == note_on_osc_index) {
      m_note_queue[1] = m_note_queue[2];
      m_note_queue[2] = m_note_queue[3];
      m_note_queue[3] = note_on_osc_index;
    } else {
      m_note_queue[0] = m_note_queue[1];
      m_note_queue[1] = m_note_queue[2];
      m_note_queue[2] = m_note_queue[3];
      m_note_queue[3] = note_on_osc_index;
    }
  }

  INLINE void note_queue_off(uint8_t note_off_osc_index) {
    if        (m_note_queue[1] == note_off_osc_index) {
      m_note_queue[1] = m_note_queue[0];
      m_note_queue[0] = note_off_osc_index;
    } else if (m_note_queue[2] == note_off_osc_index) {
      m_note_queue[2] = m_note_queue[1];
      m_note_queue[1] = m_note_queue[0];
      m_note_queue[0] = note_off_osc_index;
    } else if (m_note_queue[3] == note_off_osc_index) {
      m_note_queue[3] = m_note_queue[2];
      m_note_queue[2] = m_note_queue[1];
      m_note_queue[1] = m_note_queue[0];
      m_note_queue[0] = note_off_osc_index;
    }
  }

  INLINE void set_voice_mode(uint8_t controller_value) {
#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
    static uint8_t voice_mode_table[6] = {
      VOICE_POLYPHONIC,
      VOICE_POLYPHONIC,
      VOICE_MONOPHONIC,
      VOICE_MONOPHONIC,
      VOICE_LEGATO_PORTA,
      VOICE_LEGATO,
    };
if constexpr (RESTRICT_POLY_AND_CORES == false) {
} else {
    voice_mode_table[0] = VOICE_MONOPHONIC;
    voice_mode_table[1] = VOICE_MONOPHONIC;
}
#else  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)
    static uint8_t voice_mode_table[6] = {
      VOICE_MONOPHONIC,
      VOICE_MONOPHONIC,
      VOICE_MONOPHONIC,
      VOICE_MONOPHONIC,
      VOICE_LEGATO_PORTA,
      VOICE_LEGATO,
    };
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING) || defined(PRA32_U2_ENABLE_POLY_ON_1_CORE)

    int32_t index = ((controller_value * 10) + 128) >> 8;

    uint8_t new_voice_mode = voice_mode_table[index];
    if (m_voice_mode != new_voice_mode) {
      m_voice_mode = new_voice_mode;
      all_notes_off(true);
    }
  }

  INLINE void update_portamento() {
    // ESw and LSw: Portamento is effective only while Portamento Switch (CC #65) is on (in LP, only for the legato notes)
    // LAu and EAu: Portamento is always effective (in LP, only for the legato notes)
    if (m_portamento_mode_cc && (m_portamento_sw == false)) {
      m_portamento = PRA32_U2_Osc::PORTAMENTO_NONE;
    } else {
      m_portamento = m_portamento_time;
    }
  }

  INLINE void set_modulation(uint8_t controller_value) {
    m_lfo.set_lfo_depth<1>(controller_value);
  }

  INLINE void set_breath_controller(uint8_t controller_value) {
    m_filter[0].set_breath_controller(controller_value);
    m_filter[1].set_breath_controller(controller_value);
    m_filter[2].set_breath_controller(controller_value);
    m_filter[3].set_breath_controller(controller_value);
    m_amp[0].set_breath_controller(controller_value);
    m_amp[1].set_breath_controller(controller_value);
    m_amp[2].set_breath_controller(controller_value);
    m_amp[3].set_breath_controller(controller_value);
  }

  INLINE void set_sustain_pedal(uint8_t controller_value) {
    if ((m_sustain_pedal == false) && (controller_value >= 64)) {
      m_sustain_pedal = true;
    } else if (m_sustain_pedal && (controller_value < 64)) {
      m_sustain_pedal = false;

      if (m_note_on_number[0] != NOTE_NUMBER_INVALID) {
        if (m_note_on_count[m_note_on_number[0]] == 0) {
          m_note_on_number[0] = NOTE_NUMBER_INVALID;
          note_queue_off(0);
          m_osc.note_off<0>();

          if (m_voice_mode == VOICE_POLYPHONIC) {
            m_eg[0].note_off(64);
            m_eg[1].note_off(64);
          }
        }
      }

      if (m_note_on_number[1] != NOTE_NUMBER_INVALID) {
        if (m_note_on_count[m_note_on_number[1]] == 0) {
          m_note_on_number[1] = NOTE_NUMBER_INVALID;
          note_queue_off(1);
          m_osc.note_off<1>();

          if (m_voice_mode == VOICE_POLYPHONIC) {
            m_eg[2].note_off(64);
            m_eg[3].note_off(64);
          }
        }
      }

      if (m_note_on_number[2] != NOTE_NUMBER_INVALID) {
        if (m_note_on_count[m_note_on_number[2]] == 0) {
          m_note_on_number[2] = NOTE_NUMBER_INVALID;
          note_queue_off(2);
          m_osc.note_off<2>();

          if (m_voice_mode == VOICE_POLYPHONIC) {
            m_eg[4].note_off(64);
            m_eg[5].note_off(64);
          }
        }
      }

      if (m_note_on_number[3] != NOTE_NUMBER_INVALID) {
        if (m_note_on_count[m_note_on_number[3]] == 0) {
          m_note_on_number[3] = NOTE_NUMBER_INVALID;
          note_queue_off(3);
          m_osc.note_off<3>();

          if (m_voice_mode == VOICE_POLYPHONIC) {
            m_eg[6].note_off(64);
            m_eg[7].note_off(64);
          }
        }
      }

      if (m_note_on_total_count == 0) {
        if (m_voice_mode != VOICE_POLYPHONIC) {
          m_eg[0].note_off(64);
          m_eg[1].note_off(64);
        }
      }
    }
  }

  INLINE void update_eg_osc_mod() {
    const int32_t index = ((m_eg_osc_dst * 10) + 128) >> 8;  // [P|P|2P|2P|F|1S], as the other 6-way parameters
    if        (index >= 5) {  /* MOD_DST_SHAPE_1 */
      m_osc.set_pitch_eg_amt<0>(64);
      m_osc.set_pitch_eg_amt<1>(64);
      m_osc.set_shape_eg_amt(m_eg_osc_amt);
      m_filter[0].set_cutoff_eg_amt(1, 64);
      m_filter[1].set_cutoff_eg_amt(1, 64);
      m_filter[2].set_cutoff_eg_amt(1, 64);
      m_filter[3].set_cutoff_eg_amt(1, 64);
    } else if (index >= 4) {  /* MOD_DST_CUTOFF */
      m_osc.set_pitch_eg_amt<0>(64);
      m_osc.set_pitch_eg_amt<1>(64);
      m_osc.set_shape_eg_amt(64);
      m_filter[0].set_cutoff_eg_amt(1, m_eg_osc_amt);
      m_filter[1].set_cutoff_eg_amt(1, m_eg_osc_amt);
      m_filter[2].set_cutoff_eg_amt(1, m_eg_osc_amt);
      m_filter[3].set_cutoff_eg_amt(1, m_eg_osc_amt);
    } else if (index >= 2) {  /* MOD_DST_PITCH_2 */
      m_osc.set_pitch_eg_amt<0>(64);
      m_osc.set_pitch_eg_amt<1>(m_eg_osc_amt);
      m_osc.set_shape_eg_amt(64);
      m_filter[0].set_cutoff_eg_amt(1, 64);
      m_filter[1].set_cutoff_eg_amt(1, 64);
      m_filter[2].set_cutoff_eg_amt(1, 64);
      m_filter[3].set_cutoff_eg_amt(1, 64);
    } else {                          /* MOD_DST_PITCH */
      m_osc.set_pitch_eg_amt<0>(m_eg_osc_amt);
      m_osc.set_pitch_eg_amt<1>(m_eg_osc_amt);
      m_osc.set_shape_eg_amt(64);
      m_filter[0].set_cutoff_eg_amt(1, 64);
      m_filter[1].set_cutoff_eg_amt(1, 64);
      m_filter[2].set_cutoff_eg_amt(1, 64);
      m_filter[3].set_cutoff_eg_amt(1, 64);
    }
  }

  INLINE void update_lfo_osc_mod() {
    const int32_t index = ((m_lfo_osc_dst * 10) + 128) >> 8;  // [P|P|2P|2P|F|1S], as the other 6-way parameters
    if        (index >= 5) {  /* MOD_DST_SHAPE_1 */
      m_osc.set_pitch_lfo_amt<0>(64);
      m_osc.set_pitch_lfo_amt<1>(64);
      m_osc.set_shape_lfo_amt(m_lfo_osc_amt);
      m_filter[0].set_cutoff_lfo_amt(1, 64);
      m_filter[1].set_cutoff_lfo_amt(1, 64);
      m_filter[2].set_cutoff_lfo_amt(1, 64);
      m_filter[3].set_cutoff_lfo_amt(1, 64);
    } else if (index >= 4) {  /* MOD_DST_CUTOFF */
      m_osc.set_pitch_lfo_amt<0>(64);
      m_osc.set_pitch_lfo_amt<1>(64);
      m_osc.set_shape_lfo_amt(64);
      m_filter[0].set_cutoff_lfo_amt(1, m_lfo_osc_amt);
      m_filter[1].set_cutoff_lfo_amt(1, m_lfo_osc_amt);
      m_filter[2].set_cutoff_lfo_amt(1, m_lfo_osc_amt);
      m_filter[3].set_cutoff_lfo_amt(1, m_lfo_osc_amt);
    } else if (index >= 2) {  /* MOD_DST_PITCH_2 */
      m_osc.set_pitch_lfo_amt<0>(64);
      m_osc.set_pitch_lfo_amt<1>(m_lfo_osc_amt);
      m_osc.set_shape_lfo_amt(64);
      m_filter[0].set_cutoff_lfo_amt(1, 64);
      m_filter[1].set_cutoff_lfo_amt(1, 64);
      m_filter[2].set_cutoff_lfo_amt(1, 64);
      m_filter[3].set_cutoff_lfo_amt(1, 64);
    } else {                           /* MOD_DST_PITCH */
      m_osc.set_pitch_lfo_amt<0>(m_lfo_osc_amt);
      m_osc.set_pitch_lfo_amt<1>(m_lfo_osc_amt);
      m_osc.set_shape_lfo_amt(64);
      m_filter[0].set_cutoff_lfo_amt(1, 64);
      m_filter[1].set_cutoff_lfo_amt(1, 64);
      m_filter[2].set_cutoff_lfo_amt(1, 64);
      m_filter[3].set_cutoff_lfo_amt(1, 64);
    }
  }
};
