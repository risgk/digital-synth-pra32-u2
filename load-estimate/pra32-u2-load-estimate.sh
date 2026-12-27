#!/bin/sh
# PRA32-U2 Load Estimate: builds PRA32-U2, PRA32-U2/M, PRA32-U2/P, and PRA32-U2/M/P with arduino-cli,
# as the GitHub Actions workflow builds the UF2 files, into "build" here, and estimates the load of
# PRA32-U2 and PRA32-U2/M/P in the cases below with pra32-u2-load-estimate.py, and prints the tables
# of README.md, with the RAM of all 6 (the 4 and the Lite)
#
#   sh load-estimate/pra32-u2-load-estimate.sh
#
# Needs arduino-cli with the Arduino-Pico core and the MIDI Library (see README.md here), python3, and:
# pip install unicorn capstone pyelftools. Tested on Linux
set -e
cd "$(dirname "$0")"
FQBN='rp2040:rp2040:rpipico2:flash=4194304_0,freq=150,arch=arm,opt=Small,os=none,profile=Disabled,rtti=Disabled,stackprotect=Disabled,exceptions=Disabled,dbgport=Disabled,dbglvl=None,usbstack=tinyusb,ipbtstack=ipv4only,uploadmethod=default'

# All 4 are built, for their RAM; the load is estimated for PRA32-U2, the lightest, and PRA32-U2/M/P,
# which has all of them (PRA32-U2/M and /P differ from these little: the panel's I2C is left out),
# and for the Lite of the Customization Examples, PRA32-U2 (Lite) and PRA32-U2/M (Lite), Core 0 Only
# (the synth on one core; the Core 1 Only ones, without MIDI, cannot be played here, and process the same)
VARIANTS='u2 m p mp u2l ml'
ESTIMATED='u2 mp u2l ml'
# The builds run in parallel (all at once), and the estimates too (as many at a time as the CPUs)
JOBS=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)
# The paths of the files of the core in the asserts (e.g. "/home/runner/.arduino15/packages/rp2040/hardware/rp2040/6.5.0/...")
# as "/rp2040/...", so that the build is the same wherever it is built (the length of the path shifts the estimate by about 1%)
MAP='-ffile-prefix-map={runtime.platform.path}=/rp2040'
pids=''
for v in $VARIANTS; do
  src=build/src-$v/Digital-Synth-PRA32-U2
  rm -rf build/src-$v
  mkdir -p $src
  cp ../Digital-Synth-PRA32-U2/* $src/
  case $v in
    m|mp) cp ../Digital-Synth-PRA32-U2-M/Digital-Synth-PRA32-U2-M.ino $src/Digital-Synth-PRA32-U2.ino ;;
    u2l)  cp ../customization-examples/Digital-Synth-PRA32-U2.ino.Lite-Core-0-Only.txt $src/Digital-Synth-PRA32-U2.ino ;;
    ml)   cp ../customization-examples/Digital-Synth-PRA32-U2-M.ino.Lite-Core-0-Only.txt $src/Digital-Synth-PRA32-U2.ino ;;
  esac
  # With Debug Print (USB Serial), as measured on the device; without "sed -i", which differs between GNU and BSD (macOS)
  sed 's|^//#define PRA32_U2_USE_DEBUG_PRINT$|#define PRA32_U2_USE_DEBUG_PRINT|' $src/Digital-Synth-PRA32-U2.ino > $src/ino.tmp
  mv $src/ino.tmp $src/Digital-Synth-PRA32-U2.ino
  case $v in p|mp)  # With all of the keys (SW0-5)
    sed -e 's|^//#define PRA32_U2_USE_CONTROL_PANEL |#define PRA32_U2_USE_CONTROL_PANEL |' \
        -e 's|^//#define PRA32_U2_KEY_INPUT_PROG_MINUS_KEY_PIN |#define PRA32_U2_KEY_INPUT_PROG_MINUS_KEY_PIN |' \
        -e 's|^//#define PRA32_U2_KEY_INPUT_PROG_PLUS_KEY_PIN |#define PRA32_U2_KEY_INPUT_PROG_PLUS_KEY_PIN |' \
        -e 's|^//#define PRA32_U2_KEY_INPUT_SHIFT_KEY_PIN |#define PRA32_U2_KEY_INPUT_SHIFT_KEY_PIN |' \
        $src/Digital-Synth-PRA32-U2.ino > $src/ino.tmp
    mv $src/ino.tmp $src/Digital-Synth-PRA32-U2.ino ;;
  esac
  arduino-cli compile --fqbn "$FQBN" --build-path build/$v \
    --build-property "compiler.c.extra_flags=$MAP" --build-property "compiler.cpp.extra_flags=$MAP" $src > build/$v.log &
  pids="$pids $!"
done
for pid in $pids; do
  wait $pid  # A failed build fails the script (by "set -e")
done

version=$(sed -n 's/^#define PRA32_U2_VERSION *"\(v[0-9.]*\).*/\1/p' ../Digital-Synth-PRA32-U2/Digital-Synth-PRA32-U2.ino)
# The rows are queued as jobs (build/jobs.txt: the output file, the ELF, and the options of each),
# run in parallel, and printed in order (build/rows.txt: the case, and the output file for each variant)
rm -rf build/est
mkdir -p build/est
: > build/jobs.txt
: > build/rows.txt
n=0
MODULES_OF=''  # The variant of the row whose modules are printed too (in the same run)
row() {  # case, variants, options
  name=$1
  vs=$2
  shift 2
  cells=''
  for v in $ESTIMATED; do
    case " $vs " in
      *" $v "*)
        n=$((n + 1))
        opts="--brief $*"
        case $v in u2l|ml)  # The Lite: #30 PWM Lead (Osc 1 Wave Pls) in place of #5 Sync Lead, the heaviest there (Sqr is lighter without its Shape and Morph)
          opts=$(printf '%s' "$opts" | sed -e 's/--program 5 /--program 30 /' -e 's/--program 1:5,2:5,3:5,4:5 /--program 1:30,2:30,3:30,4:30 /') ;;
        esac
        if [ "$v" = "$MODULES_OF" ]; then
          opts="$opts --modules"
          echo build/est/$n.txt > build/modules-$v.src
        fi
        echo "build/est/$n.txt build/$v/Digital-Synth-PRA32-U2.ino.elf $opts" >> build/jobs.txt
        cells="$cells	$v:build/est/$n.txt" ;;
      *) cells="$cells	-" ;;
    esac
  done
  printf '%s%s\n' "$name" "$cells" >> build/rows.txt
}

# The heaviest: #5 Sync Lead (Osc 1 Wave Sqr) with Delay Mode Rev, in Poly (PRA32-U2), and as the
# 4 Synths in Mono by MIDI Channel 16 (Layering, with Voice Group Mode Ly2 of the Main Synth, PRA32-U2/M/P);
# for the Program Changes, written to the user programs #0 (and #1-3 for the Sub Synths) for the time of the estimate
POLY='--program 5 --cc 46=0,35=127 --write 0'
SYNTHS='--program 1:5,2:5,3:5,4:5 --cc 1:35=127,1:80=26 --write 1:0,2:1,3:2,4:3 --notes 16:60,16:64,16:67,16:71'
# By UART MIDI with Running Status, the fastest (the status byte once, then the data bytes over and over,
# a Note Off as a Note On of velocity 0); USB MIDI has the status byte in every packet
NOTE_ON_OFF='904864804840'  # Note On and Off of the note 72
NOTE_ON_OFF_RS="90$(printf '48644800%.0s' $(seq 64))"
PROGRAM_CHANGES_RS="C0$(printf '00%.0s' $(seq 255))"
NOTE_ON_OFF_16='9F48648F4840'
NOTE_ON_OFF_16_RS="9F$(printf '48644800%.0s' $(seq 64))"
PROGRAM_CHANGES_16_RS="CF$(printf '00%.0s' $(seq 255))"
PC_BY_CC_RS="B0$(printf '707F7000%.0s' $(seq 64))"  # Program Change by CC #112 (#0), the value 127 and 0 by turns
PC_BY_CC_16_RS="BF$(printf '707F7000%.0s' $(seq 64))"
# Program Change #0 and #16 (another program, #16 Synth Pad) by turns, each with a Note On and Off right after it, so that
# the program is set in the loop of the note (a program kept is processed before the next message of the synth);
# measured longer (64 loops after the warm-up), so that the messages waiting on PRA32-U2/M/P fill the space (after about
# 20 loops) and are processed one by one as more arrive
PC_NOTE_LOOPS='--loops 72'
PC_NOTE="$(printf 'C000904864804840C010904864804840%.0s' $(seq 16))"
PC_NOTE_16="$(printf 'CF009F48648F4840CF109F48648F4840%.0s' $(seq 16))"
row '#0 Synth Pad, 4 notes' "$ESTIMATED" --program 0
MODULES_OF=u2
row 'Poly: #5 Sync Lead (Osc 1 Wave Sqr) in Poly with Delay Mode Rev, 4 notes' "$ESTIMATED" $POLY
MODULES_OF=''
row 'Poly, with Note On and Off of another note by UART MIDI (Running Status) and USB MIDI' "$ESTIMATED" $POLY \
  --uart-midi $NOTE_ON_OFF_RS --usb-midi $NOTE_ON_OFF
row 'Poly, with Program Change #0 (Poly itself) back to back by UART MIDI (Running Status) and USB MIDI' "$ESTIMATED" $POLY \
  --uart-midi $PROGRAM_CHANGES_RS --usb-midi C000
row 'Poly, with Program Change by CC #112 (#0) back to back by UART MIDI (Running Status) and USB MIDI' "$ESTIMATED" $POLY \
  --uart-midi $PC_BY_CC_RS --usb-midi B0707FB07000
row 'Poly, with Program Change #0 and #16 by turns, each with Note On and Off right after it, by UART MIDI and USB MIDI' "$ESTIMATED" $POLY \
  $PC_NOTE_LOOPS --uart-midi $PC_NOTE --usb-midi C000904864804840C010904864804840
MODULES_OF=mp
row '4 Synths: #5 Sync Lead (Mono, and Delay Mode Rev) by MIDI Channel 16 (Layering), 4 notes' 'mp ml' $SYNTHS
MODULES_OF=''
row '4 Synths, with Note On and Off of another note by MIDI Channel 16 by UART MIDI (Running Status) and USB MIDI' 'mp ml' $SYNTHS \
  --uart-midi $NOTE_ON_OFF_16_RS --usb-midi $NOTE_ON_OFF_16
row '4 Synths, with Program Change #0 (4 Synths itself) by MIDI Channel 16 back to back by UART MIDI (Running Status) and USB MIDI' 'mp ml' $SYNTHS \
  --uart-midi $PROGRAM_CHANGES_16_RS --usb-midi CF00
row '4 Synths, with Program Change by CC #112 (#0) by MIDI Channel 16 back to back by UART MIDI (Running Status) and USB MIDI' 'mp ml' $SYNTHS \
  --uart-midi $PC_BY_CC_16_RS --usb-midi BF707FBF7000
row '4 Synths, with Program Change #0 and #16 by MIDI Channel 16 by turns, each with Note On and Off right after it, by UART MIDI and USB MIDI' 'mp ml' $SYNTHS \
  $PC_NOTE_LOOPS --uart-midi $PC_NOTE_16 --usb-midi CF009F48648F4840CF109F48648F4840

# The jobs, the longest first: those of PRA32-U2/M/P (the 4 Synths, queued last, first of them), then the others
awk '{ a[NR] = $0 } END { for (i = NR; i >= 1; i--) if (a[i] ~ / build\/mp\//) print a[i]
                          for (i = NR; i >= 1; i--) if (a[i] !~ / build\/mp\//) print a[i] }' build/jobs.txt |
  xargs -P "$JOBS" -L 1 sh -c 'out=$1; shift; python3 pra32-u2-load-estimate.py "$@" > "$out"' sh

# A maximum over 100% (1333 us) is marked with "⚠", and one over 95% with "△"; each is also written to
# build/warnings.txt, which the workflow shows as a warning
: > build/warnings.txt
echo "#### $version"
echo
echo "| Case (core 0 / core 1, max) | PRA32-U2 | PRA32-U2/M/P | PRA32-U2 (Lite) | PRA32-U2/M (Lite) |"
echo "| :-- | --: | --: | --: | --: |"
while IFS='	' read -r name c1 c2 c3 c4; do
  line="| $name |"
  for c in "$c1" "$c2" "$c3" "$c4"; do
    case $c in
      -) line="$line - |" ;;
      *)  # "core 0 avg%, max%, core 1 avg%, max%" in the first line
        v=${c%%:*}
        line="$line $(awk -v v="$v" -v name="$name" -v warnings=build/warnings.txt '
          function mark(p, core) {
            if (p > 100) { printf "%s, %s: core %d %.1f%%, over 1333 us\n", v, name, core, p >> warnings; return " ⚠" }
            if (p > 95) { printf "%s, %s: core %d %.1f%%, little margin\n", v, name, core, p >> warnings; return " △" }
            return ""
          }
          NR == 1 { printf "%.0f%%%s / %.0f%%%s", $2, mark($2, 0), $4, mark($4, 1) }' "${c#*:}") |" ;;
    esac
  done
  echo "$line"
done < build/rows.txt
echo
echo "⚠: over 100% (1333 us), △: over 95%"
echo
# The load of each module (class), the average of core 0 / core 1, in the heaviest of each (above)
for v in u2 mp; do
  awk '/^modules,/ { m = 1; next } m { print $1, $2, $4 }' "$(cat build/modules-$v.src)" > build/modules-$v.txt
done
echo "| Module (core 0 / core 1, avg) | PRA32-U2, Poly | PRA32-U2/M/P, 4 Synths |"
echo "| :-- | --: | --: |"
awk 'NR == FNR { a[$1] = $2 " / " $3; order[++n] = $1; next }
     { b[$1] = $2 " / " $3; if (!($1 in a)) order[++n] = $1 }
     END { for (i = 1; i <= n; i++) { k = order[i]; printf "| %s | %s | %s |\n", k, (k in a) ? a[k] : "-", (k in b) ? b[k] : "-" } }' \
  build/modules-u2.txt build/modules-mp.txt
echo
echo "| RAM (global variables) | PRA32-U2 | PRA32-U2/M | PRA32-U2/P | PRA32-U2/M/P | PRA32-U2 (Lite) | PRA32-U2/M (Lite) |"
echo "| :-- | --: | --: | --: | --: | --: | --: |"
line='| |'
for v in $VARIANTS; do
  line="$line $(sed -n 's/^Global variables use \([0-9]*\) bytes (\([0-9]*%\)).*/\1 (\2)/p' build/$v.log) |"
done
echo "$line"
