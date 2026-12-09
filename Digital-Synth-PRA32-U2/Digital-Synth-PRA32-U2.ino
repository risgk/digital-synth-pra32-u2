/*
 * Digital Synth PRA32-U2
 */

#define PRA32_U2_VERSION                       "v3.28.0   "

//#define PRA32_U2_USE_DEBUG_PRINT

#define PRA32_U2_USE_USB_MIDI                  // Select USB Stack: "Adafruit TinyUSB" in the Arduino IDE "Tools" menu

#define PRA32_U2_USE_UART_MIDI

#define PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL     // Use USB Serial (CDC) instead of UART for debug print

#if defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
#define PRA32_U2_DEBUG_PRINT_SERIAL            g_debug_print_buffer  // Transferred to USB Serial on the primary core
#else  // defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
#define PRA32_U2_DEBUG_PRINT_SERIAL            Serial1
#define PRA32_U2_DEBUG_PRINT_TX_PIN            (0)
#define PRA32_U2_DEBUG_PRINT_RX_PIN            (1)
#endif  // defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)

#define PRA32_U2_UART_MIDI_SPEED               (31250)
//#define PRA32_U2_UART_MIDI_SPEED               (38400)

#define PRA32_U2_UART_MIDI_SERIAL              Serial2
#define PRA32_U2_UART_MIDI_TX_PIN              (4)
#define PRA32_U2_UART_MIDI_RX_PIN              (5)

#define PRA32_U2_MIDI_CH                       (0)  // 0-based

// for Pimoroni Pico Audio Pack (PIM544)
#define PRA32_U2_I2S_DAC_MUTE_OFF_PIN          (22)
#define PRA32_U2_I2S_DATA_PIN                  (9)
#define PRA32_U2_I2S_BCLK_PIN                  (10)  // LRCLK Pin is PRA32_U2_I2S_BCLK_PIN + 1
#define PRA32_U2_I2S_SWAP_BCLK_AND_LRCLK_PINS  (false)
#define PRA32_U2_I2S_SWAP_LEFT_AND_RIGHT       (false)

#define PRA32_U2_I2S_BUFFERS                   (2)   // Output buffer (maximum latency): 2 * 64 = 128 frames (2.7 ms)
#define PRA32_U2_I2S_BUFFER_WORDS              (64)  // Frames per buffer (= frames processed in each loop)

//#define PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S

// for Pimoroni Pico VGA Demo Base (PIM553)
#define PRA32_U2_PWM_AUDIO_L_PIN               (28)
#define PRA32_U2_PWM_AUDIO_R_PIN               (27)

#define PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING
//#define PRA32_U2_ENABLE_POLY_ON_1_CORE

#define PRA32_U2_USE_EMULATED_EEPROM

//#define PRA32_U2_LIMIT_DELAY_TIME_TO_SAVE_MEM

//#define PRA32_U2_USE_LEGACY_OUTPUT_LIMITER     // Use the Output Limiter (until v3.15.0) instead of the Output Compressor

//#define PRA32_U2_DISABLE_DISTORTION_FX         // The Distortion FX passes its input through (Dst as Cho), for the load
//#define PRA32_U2_DISABLE_REVERB                // Delay Mode Rev is the Stereo Delay (Ste), for the load
//#define PRA32_U2_DISABLE_FILTER_DRIVE          // Filter Drive at 0 (x 1.0) always, and the hard clip on the Filter output, for the load

#define PRA32_U2_NUMBER_OF_SYNTHS              (1)

////////////////////////////////////////////////////////////////

//#define PRA32_U2_USE_CONTROL_PANEL               // PRA32-U2/P (PRA32-U2 with Panel)
#define PRA32_U2_USE_PANEL_CHANNEL               // The Panel Channel (the Basic Channel + 14) of PRA32-U2/P (see README-PRA32-U2-P.md)

#define PRA32_U2_USE_CONTROL_PANEL_KEY_INPUT     // Use tactile switches
#define PRA32_U2_KEY_INPUT_ACTIVE_LEVEL          (LOW)
#define PRA32_U2_KEY_INPUT_PIN_MODE              (INPUT_PULLUP)
#define PRA32_U2_KEY_INPUT_PREV_KEY_PIN          (16)
#define PRA32_U2_KEY_INPUT_NEXT_KEY_PIN          (18)
#define PRA32_U2_KEY_INPUT_PLAY_KEY_PIN          (20)
//#define PRA32_U2_KEY_INPUT_PROG_MINUS_KEY_PIN    (17)
//#define PRA32_U2_KEY_INPUT_PROG_PLUS_KEY_PIN     (19)
//#define PRA32_U2_KEY_INPUT_SHIFT_KEY_PIN         (21)
#define PRA32_U2_KEY_PRESS_STABLE_WAIT           (15)
#define PRA32_U2_KEY_RELEASE_STABLE_WAIT         (30)
#define PRA32_U2_KEY_LONG_PRESS_WAIT             (375)

#define PRA32_U2_USE_CONTROL_PANEL_ANALOG_INPUT  // Use ADC0, ADC1, and ADC2
#define PRA32_U2_ANALOG_INPUT_REVERSED           (true)
#define PRA32_U2_ANALOG_INPUT_CORRECTION         (-2040)
#define PRA32_U2_ANALOG_INPUT_DENOMINATOR        (480)
#define PRA32_U2_ANALOG_INPUT_THRESHOLD          (PRA32_U2_ANALOG_INPUT_DENOMINATOR)

#define PRA32_U2_USE_CONTROL_PANEL_OLED_DISPLAY  // Use SSD1306 monochrome 128x64 OLED
#define PRA32_U2_OLED_DISPLAY_I2C                (i2c1)
#define PRA32_U2_OLED_DISPLAY_I2C_SDA_PIN        (6)
#define PRA32_U2_OLED_DISPLAY_I2C_SCL_PIN        (7)
#define PRA32_U2_OLED_DISPLAY_I2C_ADDRESS        (0x3C)
#define PRA32_U2_OLED_DISPLAY_CONTRAST           (0xFF)
#define PRA32_U2_OLED_DISPLAY_ROTATION           (true)

//#define PRA32_U2_DISABLE_USB_MIDI_TRANSMITTION  // Not to transmit by USB MIDI what Panel MIDI Tx selects (MIDI Clock, Start, Stop, and the notes)

////////////////////////////////////////////////////////////////

uint8_t g_midi_ch = PRA32_U2_MIDI_CH;

#include "hardware/adc.h"

#include "pra32-u2-common.h"
#include "pra32-u2-synth.h"

PRA32_U2_Synth<false, false, true> g_synth;

#include <MIDI.h>
struct MySettings : public midi::DefaultSettings {
  static const long BaudRate = PRA32_U2_UART_MIDI_SPEED;
  static const bool HandleNullVelocityNoteOnAsNoteOff = false;
};
#if defined(PRA32_U2_USE_USB_MIDI)
#include <Adafruit_TinyUSB.h>
#include "pico/mutex.h"
Adafruit_USBD_MIDI usbd_midi;
// NOTE: __usb_mutex is an internal (not public API) variable of the Adafruit TinyUSB Library
// (defined in src/arduino/ports/rp2040/Adafruit_TinyUSB_rp2040.cpp, since v1.0.0).
// The library runs tud_task() in an IRQ on core 0 only when mutex_try_enter(&__usb_mutex) succeeds,
// but Adafruit_USBD_MIDI calls TinyUSB without this mutex. If the IRQ interrupts USB_MIDI.read()
// or USB_MIDI.sendRealTime() while it holds a TinyUSB internal mutex, tud_task() waits for it
// forever (freeze). So hold __usb_mutex while calling USB_MIDI in loop() to let the IRQ skip.
// If a future version of the library renames this variable, the build fails with a link error
extern mutex_t __usb_mutex;
MIDI_CREATE_CUSTOM_INSTANCE(Adafruit_USBD_MIDI, usbd_midi, USB_MIDI, MySettings);
#endif  // defined(PRA32_U2_USE_USB_MIDI)

#if defined(PRA32_U2_USE_UART_MIDI)
MIDI_CREATE_CUSTOM_INSTANCE(HardwareSerial, PRA32_U2_UART_MIDI_SERIAL, UART_MIDI, MySettings);
#endif

#if defined(PRA32_U2_USE_DEBUG_PRINT) && defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
#include "pra32-u2-debug-print-buffer.h"
PRA32_U2_DebugPrintBuffer g_debug_print_buffer;
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT) && defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)

#include "pra32-u2-control-panel.h"

#if defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
#include "pra32-u2-pwm-audio.h"
PRA32_U2_PWMAudioOutput g_pwm_output(PRA32_U2_PWM_AUDIO_L_PIN, PRA32_U2_PWM_AUDIO_R_PIN);
#endif  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)

#include "pra32-u2-i2s.h"
PRA32_U2_I2SOutput g_i2s_output;

#include "pra32-u2-output-fader.h"
#if defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
PRA32_U2_OutputFader g_output_fader(g_pwm_output);
#else  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
PRA32_U2_OutputFader g_output_fader(g_i2s_output);
#endif  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)

static volatile uint32_t s_debug_measurement_min0_us     = UINT32_MAX;
static volatile uint32_t s_debug_measurement_max0_us     = 0;
static volatile uint32_t s_debug_measurement_min1_us     = UINT32_MAX;
static volatile uint32_t s_debug_measurement_max1_us     = 0;
static volatile uint32_t s_debug_measurement_counted     = 0;

#if defined(PRA32_U2_USE_DEBUG_PRINT)
static boolean debug_print_begin(uint32_t loop_counter) {
  // Printing is only done when loop_counter is a multiple of 400
  if ((loop_counter % 400) != 0) {
    return false;
  }

#if defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
  // Skip printing if the buffer is almost full (e.g. the host is not reading) not to print a partial line
  if (PRA32_U2_DEBUG_PRINT_SERIAL.availableForWrite() < 64) {
    return false;
  }
#endif  // defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)

  return true;
}
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT)

void handleNoteOn(byte channel, byte pitch, byte velocity);
void handleNoteOff(byte channel, byte pitch, byte velocity);
void handleControlChange(byte channel, byte number, byte value);
void handleProgramChange(byte channel, byte number);
void handlePitchBend(byte channel, int bend);
void handleAfterTouchPoly(byte channel, byte note, byte pressure);
void handleAfterTouchChannel(byte channel, byte pressure);
void handleClock();
void handleStart();
void handleStop();

// The Program Changes that arrive one after another are kept here, and processed after the MIDI
// messages of the loop are read (or before the next message for the synth, so that the order is
// kept), as one at most of each:
// - A program (#0-31) sets all the parameters of a program, so only the last of them is kept, and
//   a Random Control kept before it is dropped
// - #127 Random Control sets some of them (at random) after the program kept, so many of them in a
//   row are kept as one
static int16_t s_pending_program_change = -1;
static boolean s_pending_random_control = false;

static void __not_in_flash_func(processPendingProgramChange)() {
  if (s_pending_program_change >= 0) {
    uint8_t program_number = static_cast<uint8_t>(s_pending_program_change);
    s_pending_program_change = -1;
    g_synth.program_change(program_number);
  }
  if (s_pending_random_control) {
    s_pending_random_control = false;
    g_synth.program_change(127);
  }
}

// The other numbers (#128-129 the panel parameters, which only the panel sends) are processed at
// once, after those kept, so that each takes effect as it did
static void __not_in_flash_func(programChange)(uint8_t program_number) {
  if (program_number <= PROGRAM_NUMBER_MAX) {
    s_pending_program_change = program_number;
    s_pending_random_control = false;
  } else if (program_number == 127) {
    s_pending_random_control = true;
  } else {
    processPendingProgramChange();
    g_synth.program_change(program_number);
  }
}

// Program Change by CC (#112-119: the programs #0-7) and Special Random Control (#111: #127) are
// kept as the Program Changes too, when the value goes up from 63 or below to 64 or above, so that a
// stream of them does not overload a loop either; the synth does not get them
static uint8_t s_special_cc_values[PC_BY_CC_7 - SP_RAND_CTRL + 1];

#if defined(PRA32_U2_USE_CONTROL_PANEL)
// A Write by MIDI (Write Parameters to Program): kept for Undo Write of the control panel (see
// PRA32_U2_ControlPanel_on_write_by_midi()); in the flash, out of line (rare)
static __attribute__((noinline)) void onWriteByMIDI(uint8_t value) {
  PRA32_U2_ControlPanel_on_write_by_midi(g_midi_ch + 1, g_synth.program_written_by(WRITE_P_TO_PROG, value));
}
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

static void __not_in_flash_func(controlChange)(uint8_t number, uint8_t value) {
  if ((number >= SP_RAND_CTRL) && (number <= PC_BY_CC_7)) {
    uint8_t old_value = s_special_cc_values[number - SP_RAND_CTRL];
    s_special_cc_values[number - SP_RAND_CTRL] = value;
    if ((old_value <= 63) && (value >= 64)) {
      programChange((number == SP_RAND_CTRL) ? 127 : (number - PC_BY_CC_0));
    }
    return;
  }
  processPendingProgramChange();
#if defined(PRA32_U2_USE_CONTROL_PANEL)
  if (number == WRITE_P_TO_PROG) {
    onWriteByMIDI(value);
  }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
  g_synth.control_change(number, value);
}

void __not_in_flash_func(setup1)() {
  g_synth.initialize_secondary_core();

#if defined(PRA32_U2_USE_CONTROL_PANEL)
  PRA32_U2_ControlPanel_setup();
#else  // defined(PRA32_U2_USE_CONTROL_PANEL)
  delay(100);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)

#if defined(PRA32_U2_USE_DEBUG_PRINT) && !defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
  pinMode(PRA32_U2_DEBUG_PRINT_RX_PIN, INPUT_PULLUP);
  PRA32_U2_DEBUG_PRINT_SERIAL.setTX(PRA32_U2_DEBUG_PRINT_TX_PIN);
  PRA32_U2_DEBUG_PRINT_SERIAL.setRX(PRA32_U2_DEBUG_PRINT_RX_PIN);
  PRA32_U2_DEBUG_PRINT_SERIAL.begin(115200);
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT) && !defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
}

#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
// The FX of the frames (the Distortion, the Chorus, the Delay, and the Output Compressor) are processed
// by the secondary core, between the Voices 2 and 3 that it processes for the primary core in Poly,
// where the primary core has less time to spare: the primary core puts the FX input of each frame here,
// with the count of the synth for it, and takes the outputs at the end of the loop, when all of them
// are done. Those of a frame wait for the Voices 2 and 3 of the next one (but the last), which the
// primary core waits for, so that they are not delayed by the FX.
// Not in Poly, where the primary core has all of the synth and the secondary core only the FX, the
// secondary core processes only the front of the FX (the Distortion and the Chorus, into the input of
// the Delay, in s_fx_outputs), and the primary core the back (the Delay and the Output Compressor) of
// a frame whose front is done, one a frame, before the synth, and the rest (a few) at the end of the
// loop (the same as PRA32-U2/M)
static PRA32_U2_FxBusSample  s_fx_inputs [PRA32_U2_I2S_BUFFER_WORDS];
static uint32_t              s_fx_counts [PRA32_U2_I2S_BUFFER_WORDS];
static PRA32_U2_StereoSample s_fx_outputs[PRA32_U2_I2S_BUFFER_WORDS];
static volatile uint32_t     s_fx_frames_put  = 0;
static volatile uint32_t     s_fx_frames_done = 0;
static volatile boolean      s_fx_front_only  = false;
static uint32_t              s_fx_backs_done  = 0;  // Of the primary core

// The back of the FX of the next frame whose front is done, if any, on the primary core
static INLINE void processFxBackOfNextFrame() {
  uint32_t i = s_fx_backs_done;
  if (i < s_fx_frames_done) {
    __compiler_memory_barrier();
    s_fx_outputs[i] = g_synth.process_fx_back(s_fx_outputs[i], s_fx_inputs[i], s_fx_counts[i]);
    s_fx_backs_done = i + 1;
  }
}

// The FX of the frame i can be processed once the next frame is put (after the Voices 2 and 3 of it,
// which the primary core has waited for), or all the frames are
static INLINE boolean isFxOfFrameReady(uint32_t i, uint32_t frames_put) {
  boolean next_frame_put = (i + 1 < frames_put);
  boolean all_frames_put = (frames_put == PRA32_U2_I2S_BUFFER_WORDS) && (i < frames_put);
  return next_frame_put || all_frames_put;
}

// The front and the back of the FX of a frame in two calls, so that a request of the primary core
// in between waits for half of them at most
static void __not_in_flash_func(processFxOfNextFrame)() {
  static boolean s_back_next = false;  // The front of the frame is done, and not the back
  uint32_t i = s_fx_frames_done;
  if (isFxOfFrameReady(i, s_fx_frames_put)) {
    __compiler_memory_barrier();
    if (s_back_next) {
      s_fx_outputs[i] = g_synth.process_fx_back(s_fx_outputs[i], s_fx_inputs[i], s_fx_counts[i]);
      s_back_next = false;
      __compiler_memory_barrier();
      s_fx_frames_done = i + 1;
    } else {
      s_fx_outputs[i] = g_synth.process_fx_front(s_fx_inputs[i], s_fx_counts[i]);
      if (s_fx_front_only) {
        __compiler_memory_barrier();
        s_fx_frames_done = i + 1;
      } else {
        s_back_next = true;
      }
    }
  }
}
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)

static void __not_in_flash_func(loop1_once)() {
  boolean processed = g_synth.secondary_core_process();

#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
  if (processed == false) {
    processFxOfNextFrame();
  }
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
  if (processed) {
    static uint32_t s_loop_counter = 0;
    s_loop_counter++;
    if (s_loop_counter >= 16 * 400) {
      s_loop_counter = 0;
    }

    PRA32_U2_ControlPanel_update_analog_inputs(s_loop_counter);
    PRA32_U2_ControlPanel_update_display_buffer(s_loop_counter);
    PRA32_U2_ControlPanel_update_display(s_loop_counter);

#if defined(PRA32_U2_USE_DEBUG_PRINT)
    if (debug_print_begin(s_loop_counter)) {
      switch (s_loop_counter) {
      case  1 * 400:
        PRA32_U2_DEBUG_PRINT_SERIAL.print("\e[1;1H\e[K");
        PRA32_U2_DEBUG_PRINT_SERIAL.print("min(audio) ");
        PRA32_U2_DEBUG_PRINT_SERIAL.print(s_debug_measurement_min1_us);
        break;
      case  2 * 400:
        PRA32_U2_DEBUG_PRINT_SERIAL.print("\e[2;1H\e[K");
        PRA32_U2_DEBUG_PRINT_SERIAL.print("max(audio) ");
        PRA32_U2_DEBUG_PRINT_SERIAL.print(s_debug_measurement_max1_us);
        break;
      case  3 * 400:
        PRA32_U2_DEBUG_PRINT_SERIAL.print("\e[4;1H\e[K");
        PRA32_U2_DEBUG_PRINT_SERIAL.print("min(loop)  ");
        PRA32_U2_DEBUG_PRINT_SERIAL.print(s_debug_measurement_min0_us);
        break;
      case  4 * 400:
        PRA32_U2_DEBUG_PRINT_SERIAL.print("\e[5;1H\e[K");
        PRA32_U2_DEBUG_PRINT_SERIAL.print("max(loop)  ");
        PRA32_U2_DEBUG_PRINT_SERIAL.print(s_debug_measurement_max0_us);
        s_debug_measurement_min0_us = UINT32_MAX;
        s_debug_measurement_max0_us = 0;
        s_debug_measurement_min1_us = UINT32_MAX;
        s_debug_measurement_max1_us = 0;
        break;
      case  0 * 400:
        PRA32_U2_DEBUG_PRINT_SERIAL.print("\e[6;1H\e[K");
        PRA32_U2_DEBUG_PRINT_SERIAL.print("underruns  ");
#if defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
        PRA32_U2_DEBUG_PRINT_SERIAL.print(g_pwm_output.getUnderruns());
#else  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
        PRA32_U2_DEBUG_PRINT_SERIAL.print(g_i2s_output.getUnderruns());
#endif  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
        break;
      default:
        PRA32_U2_ControlPanel_debug_print(s_loop_counter);
        break;
      }
    }
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT)
  }
}

// Never returns, so that the secondary core does not go back to main1() of the core
// (in the flash, through a veneer in the flash) between the samples: an XIP cache miss
// there would delay the secondary core, and the primary core waits for it
void __not_in_flash_func(loop1)() {
  for (;;) {
    loop1_once();
  }
}

// Control Changes by USB MIDI and by UART MIDI: Dump Synth (#115) and Dump Panel (#116) on the Panel Channel of PRA32-U2/P
// are answered by the port that they came from (see PRA32_U2_ControlPanel_on_dump_request())
static void handleControlChangeUSB(byte channel, byte number, byte value) {
  if (PRA32_U2_ControlPanel_on_dump_request(channel, number, value, 0x01)) { return; }
  handleControlChange(channel, number, value);
}

static void handleControlChangeUART(byte channel, byte number, byte value) {
  if (PRA32_U2_ControlPanel_on_dump_request(channel, number, value, 0x02)) { return; }
  handleControlChange(channel, number, value);
}

void __not_in_flash_func(setup)() {
#if defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
  g_pwm_output.setSysClk(SAMPLING_RATE);
  pinMode(PRA32_U2_PWM_AUDIO_L_PIN, OUTPUT_12MA);
  pinMode(PRA32_U2_PWM_AUDIO_R_PIN, OUTPUT_12MA);
  g_pwm_output.setBufferFrames(PRA32_U2_I2S_BUFFERS * PRA32_U2_I2S_BUFFER_WORDS);
  g_pwm_output.begin(SAMPLING_RATE);
#else  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
  g_i2s_output.setSysClk(SAMPLING_RATE);
  g_i2s_output.setFrequency(SAMPLING_RATE);
  g_i2s_output.setDATA(PRA32_U2_I2S_DATA_PIN);
  g_i2s_output.setBCLK(PRA32_U2_I2S_BCLK_PIN);
  if (PRA32_U2_I2S_SWAP_BCLK_AND_LRCLK_PINS) {
    g_i2s_output.swapClocks();
  }
  g_i2s_output.setBufferFrames(PRA32_U2_I2S_BUFFERS * PRA32_U2_I2S_BUFFER_WORDS);
  g_i2s_output.begin();
#endif  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)

#if defined(PRA32_U2_USE_USB_MIDI)
  TinyUSB_Device_Init(0);
#if defined(PRA32_U2_USE_DEBUG_PRINT) && defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
  TinyUSBDevice.addInterface(Serial);  // TinyUSB_Device_Init() clears the configuration including Serial
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT) && defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
  USBDevice.setManufacturerDescriptor("ISGK Instruments");
#if defined(PRA32_U2_USE_CONTROL_PANEL)
  USBDevice.setProductDescriptor("PRA32-U2/P");
#else  // defined(PRA32_U2_USE_CONTROL_PANEL)
  USBDevice.setProductDescriptor("PRA32-U2");
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
  USB_MIDI.setHandleNoteOn(handleNoteOn);
  USB_MIDI.setHandleNoteOff(handleNoteOff);
  USB_MIDI.setHandleControlChange(handleControlChangeUSB);
  USB_MIDI.setHandleProgramChange(handleProgramChange);
  USB_MIDI.setHandlePitchBend(handlePitchBend);
  USB_MIDI.setHandleAfterTouchPoly(handleAfterTouchPoly);
  USB_MIDI.setHandleAfterTouchChannel(handleAfterTouchChannel);
  USB_MIDI.setHandleClock(handleClock);
  USB_MIDI.setHandleStart(handleStart);
  USB_MIDI.setHandleStop(handleStop);
  USB_MIDI.begin(MIDI_CHANNEL_OMNI);
  USB_MIDI.turnThruOff();
#endif  // defined(PRA32_U2_USE_USB_MIDI)

#if defined(PRA32_U2_USE_UART_MIDI)
  pinMode(PRA32_U2_UART_MIDI_RX_PIN, INPUT_PULLUP);
  PRA32_U2_UART_MIDI_SERIAL.setTX(PRA32_U2_UART_MIDI_TX_PIN);
  PRA32_U2_UART_MIDI_SERIAL.setRX(PRA32_U2_UART_MIDI_RX_PIN);
  PRA32_U2_UART_MIDI_SERIAL.setFIFOSize(256);  // To absorb bursts (default: 32 bytes)
  UART_MIDI.setHandleNoteOn(handleNoteOn);
  UART_MIDI.setHandleNoteOff(handleNoteOff);
  UART_MIDI.setHandleControlChange(handleControlChangeUART);
  UART_MIDI.setHandleProgramChange(handleProgramChange);
  UART_MIDI.setHandlePitchBend(handlePitchBend);
  UART_MIDI.setHandleAfterTouchPoly(handleAfterTouchPoly);
  UART_MIDI.setHandleAfterTouchChannel(handleAfterTouchChannel);
  UART_MIDI.setHandleClock(handleClock);
  UART_MIDI.setHandleStart(handleStart);
  UART_MIDI.setHandleStop(handleStop);
  UART_MIDI.begin(MIDI_CHANNEL_OMNI);
  UART_MIDI.turnThruOff();
#endif  // defined(PRA32_U2_USE_UART_MIDI)

#if defined(ARDUINO_RASPBERRY_PI_PICO) || defined(ARDUINO_RASPBERRY_PI_PICO_2)
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  pinMode(23, OUTPUT);  // RT6150 (PMIC) Power Save Pin
  digitalWrite(23, HIGH);
#endif  // defined(ARDUINO_RASPBERRY_PI_PICO) || defined(ARDUINO_RASPBERRY_PI_PICO_2)

#if defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
#else  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
#if defined(PRA32_U2_I2S_DAC_MUTE_OFF_PIN)
  pinMode(PRA32_U2_I2S_DAC_MUTE_OFF_PIN, OUTPUT);
  digitalWrite(PRA32_U2_I2S_DAC_MUTE_OFF_PIN, HIGH);
#endif  // defined(PRA32_U2_I2S_DAC_MUTE_OFF_PIN)
#endif  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)

  g_synth.initialize();

  PRA32_U2_ControlPanel_initialize_parameters();

  delay(100);
}

void __not_in_flash_func(loop)() {

#if defined(PRA32_U2_USE_DEBUG_PRINT)
  uint32_t debug_measurement_start0_us = micros();
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT)

#if defined(PRA32_U2_USE_USB_MIDI)
  mutex_enter_blocking(&__usb_mutex);
#endif  // defined(PRA32_U2_USE_USB_MIDI)

  // The MIDI Library parses 1 byte per read(): 5 bytes per 64 frames in all, more than about 4.2 bytes that arrive
  // per 64 frames at 31250 bps, UART MIDI first (so that the receive FIFO does not overflow), and then USB MIDI in
  // the rest (all 5 without UART MIDI, to be at least as fast as UART MIDI), as its sender waits while it is not read
  // (the flow control of USB), so that both together cost a loop about as much as UART MIDI alone
  const uint32_t midi_bytes_max = ((PRA32_U2_I2S_BUFFER_WORDS + 15) / 16) + 1;
  uint32_t midi_bytes = 0;
  static_cast<void>(midi_bytes_max);
  static_cast<void>(midi_bytes);

#if defined(PRA32_U2_USE_UART_MIDI)
  while ((midi_bytes < midi_bytes_max) && (PRA32_U2_UART_MIDI_SERIAL.available() > 0)) {
    UART_MIDI.read();
    ++midi_bytes;
  }
#endif  // defined(PRA32_U2_USE_UART_MIDI)

#if defined(PRA32_U2_USE_USB_MIDI)
  for (; midi_bytes < midi_bytes_max; ++midi_bytes) {
    USB_MIDI.read();
  }
#endif  // defined(PRA32_U2_USE_USB_MIDI)

  processPendingProgramChange();

  PRA32_U2_ControlPanel_update_control();
  processPendingProgramChange();  // Those of the panel (PRA32-U2/P) too

#if defined(PRA32_U2_USE_USB_MIDI)
  mutex_exit(&__usb_mutex);
#endif  // defined(PRA32_U2_USE_USB_MIDI)

  g_output_fader.begin_block();

#if defined(PRA32_U2_USE_DEBUG_PRINT)
  uint32_t debug_measurement_start1_us = micros();
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT)

  int32_t left_buffer[PRA32_U2_I2S_BUFFER_WORDS];
  int32_t right_buffer[PRA32_U2_I2S_BUFFER_WORDS];
#if defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
  // The FX of the frames are processed by the secondary core (see processFxOfNextFrame()),
  // which has done all of those of the last loop, but the back by the primary core (processFxBackOfNextFrame())
  // not in Poly
  s_fx_frames_put = 0;
  s_fx_front_only = (g_synth.is_in_polyphonic_mode() == false);
  s_fx_backs_done = s_fx_front_only ? 0 : PRA32_U2_I2S_BUFFER_WORDS;
  __compiler_memory_barrier();
  s_fx_frames_done = 0;
  for (uint32_t i = 0; i < PRA32_U2_I2S_BUFFER_WORDS; i++) {
    processFxBackOfNextFrame();
    PRA32_U2_StereoSample synth_output = g_synth.process<false, true>(0, 0);
    clear_fx_bus(s_fx_inputs[i]);
    g_synth.add_to_fx_bus(synth_output, s_fx_inputs[i]);
    s_fx_counts[i] = g_synth.get_count();
    __compiler_memory_barrier();
    s_fx_frames_put = i + 1;
  }

  while (s_fx_frames_done < PRA32_U2_I2S_BUFFER_WORDS) {
    ;
  }
  __compiler_memory_barrier();

  while (s_fx_backs_done < PRA32_U2_I2S_BUFFER_WORDS) {
    processFxBackOfNextFrame();
  }

  for (uint32_t i = 0; i < PRA32_U2_I2S_BUFFER_WORDS; i++) {
    int32_t gain = g_output_fader.next_gain_q8();
    left_buffer[i] = s_fx_outputs[i].left * gain;
    right_buffer[i] = s_fx_outputs[i].right * gain;
  }
#else  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)
  for (uint32_t i = 0; i < PRA32_U2_I2S_BUFFER_WORDS; i++) {
    PRA32_U2_StereoSample synth_output = g_synth.process(0, 0);
    int32_t gain = g_output_fader.next_gain_q8();
    left_buffer[i] = synth_output.left * gain;
    right_buffer[i] = synth_output.right * gain;
  }
#endif  // defined(PRA32_U2_USE_2_CORES_FOR_SIGNAL_PROCESSING)

#if defined(PRA32_U2_USE_DEBUG_PRINT)
  uint32_t debug_measurement_end_us = micros();
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT)

#if defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
  for (uint32_t i = 0; i < PRA32_U2_I2S_BUFFER_WORDS; i++) {
    g_pwm_output.write24(left_buffer[i], right_buffer[i]);
  }
#else  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)
  for (uint32_t i = 0; i < PRA32_U2_I2S_BUFFER_WORDS; i++) {
    if (PRA32_U2_I2S_SWAP_LEFT_AND_RIGHT) {
      g_i2s_output.write24(right_buffer[i], left_buffer[i]);
    } else {
      g_i2s_output.write24(left_buffer[i], right_buffer[i]);
    }
  }
#endif  // defined(PRA32_U2_USE_PWM_AUDIO_INSTEAD_OF_I2S)

#if defined(PRA32_U2_USE_DEBUG_PRINT)
#if defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)
#if defined(PRA32_U2_USE_USB_MIDI)
  mutex_enter_blocking(&__usb_mutex);  // Serial also calls TinyUSB (see the NOTE on __usb_mutex)
#endif  // defined(PRA32_U2_USE_USB_MIDI)
  g_debug_print_buffer.transfer_to(Serial);  // Non-blocking
#if defined(PRA32_U2_USE_USB_MIDI)
  mutex_exit(&__usb_mutex);
#endif  // defined(PRA32_U2_USE_USB_MIDI)
#endif  // defined(PRA32_U2_DEBUG_PRINT_USE_USB_SERIAL)

  uint32_t debug_measurement_elapsed0_us = debug_measurement_end_us - debug_measurement_start0_us;
  s_debug_measurement_min0_us -= s_debug_measurement_counted *
                                 (debug_measurement_elapsed0_us < s_debug_measurement_min0_us) *
                                 (s_debug_measurement_min0_us - debug_measurement_elapsed0_us);
  s_debug_measurement_max0_us += s_debug_measurement_counted *
                                 (debug_measurement_elapsed0_us > s_debug_measurement_max0_us) *
                                 (debug_measurement_elapsed0_us - s_debug_measurement_max0_us);

  uint32_t debug_measurement_elapsed1_us = debug_measurement_end_us - debug_measurement_start1_us;
  s_debug_measurement_min1_us -= s_debug_measurement_counted *
                                 (debug_measurement_elapsed1_us < s_debug_measurement_min1_us) *
                                 (s_debug_measurement_min1_us - debug_measurement_elapsed1_us);
  s_debug_measurement_max1_us += s_debug_measurement_counted *
                                 (debug_measurement_elapsed1_us > s_debug_measurement_max1_us) *
                                 (debug_measurement_elapsed1_us - s_debug_measurement_max1_us);

  s_debug_measurement_counted = 1;
#endif  // defined(PRA32_U2_USE_DEBUG_PRINT)
}

void __not_in_flash_func(handleNoteOn)(byte channel, byte pitch, byte velocity)
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.note_on(pitch, velocity);
#if defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  } else if ((channel - 1) == ((g_midi_ch + 14) & 0x0F)) {  // the Panel Channel (see PRA32_U2_ControlPanel_on_panel_ch_note_on())
    processPendingProgramChange();
    PRA32_U2_ControlPanel_on_panel_ch_note_on(pitch, velocity);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  }
}

void __not_in_flash_func(handleNoteOff)(byte channel, byte pitch, byte velocity)
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.note_off(pitch, velocity);
  }
}

void __not_in_flash_func(handleControlChange)(byte channel, byte number, byte value)
{
  if ((channel - 1) == g_midi_ch) {
    controlChange(number, value);
#if defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  } else if ((channel - 1) == ((g_midi_ch + 14) & 0x0F)) {  // the Panel Channel (see PRA32_U2_ControlPanel_on_panel_ch_control_change())
    processPendingProgramChange();
    PRA32_U2_ControlPanel_on_panel_ch_control_change(number, value);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  }
}

void __not_in_flash_func(handleProgramChange)(byte channel, byte number)
{
  if ((channel - 1) == g_midi_ch) {
    programChange(number);  // A program is processed later (see processPendingProgramChange())
  }
}

void __not_in_flash_func(handlePitchBend)(byte channel, int bend)
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.pitch_bend((bend + 8192) & 0x7F, (bend + 8192) >> 7);
#if defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  } else if ((channel - 1) == ((g_midi_ch + 14) & 0x0F)) {  // the Panel Channel (forwarded to the channel that the panel plays)
    processPendingProgramChange();
    PRA32_U2_ControlPanel_on_panel_ch_pitch_bend(bend);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  }
}

void __not_in_flash_func(handleAfterTouchPoly)(byte channel, byte note, byte pressure)
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.after_touch_poly(note, pressure);
#if defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  } else if ((channel - 1) == ((g_midi_ch + 14) & 0x0F)) {  // the Panel Channel (as Channel Pressure, forwarded to the channel that the panel plays)
    processPendingProgramChange();
    PRA32_U2_ControlPanel_on_panel_ch_after_touch_channel(pressure);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  }
}

void __not_in_flash_func(handleAfterTouchChannel)(byte channel, byte pressure)
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.after_touch_channel(pressure);
#if defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  } else if ((channel - 1) == ((g_midi_ch + 14) & 0x0F)) {  // the Panel Channel (forwarded to the channel that the panel plays)
    processPendingProgramChange();
    PRA32_U2_ControlPanel_on_panel_ch_after_touch_channel(pressure);
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL) && defined(PRA32_U2_USE_PANEL_CHANNEL)
  }
}

void __not_in_flash_func(handleClock)()
{
#if defined(PRA32_U2_USE_CONTROL_PANEL)
  PRA32_U2_ControlPanel_on_clock();
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
}

void __not_in_flash_func(handleStart)()
{
#if defined(PRA32_U2_USE_CONTROL_PANEL)
  if (g_synth.current_controller_value(SEQ_RX_ST_SP   ) >= 64) {
    PRA32_U2_ControlPanel_on_start();
  }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
}

void __not_in_flash_func(handleStop)()
{
#if defined(PRA32_U2_USE_CONTROL_PANEL)
  if (g_synth.current_controller_value(SEQ_RX_ST_SP   ) >= 64) {
    PRA32_U2_ControlPanel_on_stop();
  }
#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
}


#if defined(PRA32_U2_USE_CONTROL_PANEL)

uint8_t __not_in_flash_func(getCurrentControllerValue)(byte channel, byte number)
{
  if ((channel - 1) == g_midi_ch) {
    return g_synth.current_controller_value(number);
  }

  return 0;
}

void __not_in_flash_func(getRandUint8Rrray)(byte channel, uint8_t array[8])
{
  if ((channel - 1) == g_midi_ch) {
    g_synth.get_rand_uint8_array(array);
  }
}

void __not_in_flash_func(writeParametersToProgram)(byte channel, byte number)
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.write_parameters_to_program(number);
  }
}

byte __not_in_flash_func(getTargetMIDICh)(byte synth)
{
  return (((g_midi_ch + synth) & 0x0F) + 1);
}

// For Undo Read and Undo Write of the control panel
void getCurrentValues(byte channel, uint8_t values[128 + 128])
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.get_current_values(values);
  }
}

void setValues(byte channel, boolean panel, const uint8_t values[128 + 128])
{
  if ((channel - 1) == g_midi_ch) {
    processPendingProgramChange();
    g_synth.set_values(panel, values);
  }
}

void getProgramValues(byte channel, byte number, uint8_t values[128 + 128])
{
  if ((channel - 1) == g_midi_ch) {
    g_synth.get_program_values(number, values);
  }
}

void writeValuesToProgram(byte channel, byte number, const uint8_t values[128 + 128])
{
  if ((channel - 1) == g_midi_ch) {
    g_synth.write_values_to_program(number, values);
  }
}

#endif  // defined(PRA32_U2_USE_CONTROL_PANEL)
