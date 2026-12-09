```
  [Panel Channel]                                                                                        
  Model: Digital Synth PRA32-U2/P   MIDI Implementation Chart                                            
+-------------------------------+---------------+---------------+---------------------------------------+
| Function...                   | Transmitted   | Recognized    | Remarks                               |
+-------------------------------+---------------+---------------+---------------------------------------+
| Basic        Default          | x             | 15            | Basic Channel + 14 $1                 |
| Channel      Changed          | x             | x             | $1                                    |
+-------------------------------+---------------+---------------+---------------------------------------+
| Mode         Default          | x             | x             |                                       |
|              Messages         | x             | x             |                                       |
|              Altered          | ************* |               |                                       |
+-------------------------------+---------------+---------------+---------------------------------------+
| Note                          | x             | 0-127         | Seq Transpose, Seq Pitch Ofst $11     |
| Number       : True Voice     | ************* | x             |                                       |
+-------------------------------+---------------+---------------+---------------------------------------+
| Velocity     Note ON          | x             | x             |                                       |
|              Note OFF         | x             | x             |                                       |
+-------------------------------+---------------+---------------+---------------------------------------+
| After        Key's            | x             | o             | As Ch's (the last value) $12          |
| Touch        Ch's             | x             | o             | Forwarded $12                         |
+-------------------------------+---------------+---------------+---------------------------------------+
| Pitch Bend                    | x             | o             | Forwarded $12                         |
+-------------------------------+---------------+---------------+---------------------------------------+
| Control                     1 | x             | o             | Modulation $12                        |
| Change $9                   2 | x             | o             | Breath Controller $12                 |
|                            11 | x             | o             | Expression $12                        |
|                         16-19 | x             | o             | General Purpose 1-4 $12               |
|                               |               |               |                                       |
|                         41-48 | x             | o             | Seq Pitch 0-7 $13                     |
|                               |               |               |                                       |
|                            51 | x             | o             | Panel Scale [Maj|Min|Mel|MaP|MiP|Chr] |
|                            52 | x             | o             | Panel Transpose [- to +]              |
|                            53 | x             | o             | Panel Play Mode $8                    |
|                            54 | x             | o             | Panel Play Pitch                      |
|                            55 | x             | o             | Panel Play Velo                       |
|                            56 | x             | o             | Panel Pitch Ofst [- to +]             |
|                            57 | x             | o             | MIDI Basic Ch (0-15) $5               |
|                               |               |               |                                       |
|                            58 | x             | o             | Panel Target Ch $2                    |
|                            59 | x             | o             | Panel MIDI Tx $6                      |
|                            60 | x             | o             | Seq Ch Ofst [+0 to +15]               |
|                            61 | x             | o             | Seq Transpose [- to +]                |
|                            62 | x             | o             | Seq Pattern [Std|4x4]                 |
|                            63 | x             | o             | Seq Prm Mode [Vel|-|-|Prb|-|Gat]      |
|                               |               |               |                                       |
|                            64 | x             | o             | Sustain Pedal $12                     |
|                            65 | x             | o             | Portamento Sw $12                     |
|                               |               |               |                                       |
|                         70-77 | x             | o             | Seq Velo/Prm 0-7                      |
|                               |               |               |                                       |
|                            85 | x             | o             | Seq Tempo                             |
|                            86 | x             | o             | Seq Clock Src [Aut|Int|Ext]           |
|                            87 | x             | o             | Seq Gate Time [1/6|...|6/6]           |
|                            88 | x             | o             | Seq Num Steps                         |
|                            89 | x             | o             | Seq Direction [Fwd|Rvs|Bnc]           |
|                            90 | x             | o             | Seq Act Steps                         |
|                            92 | x             | o             | Seq Step Note [4|8|16]                |
|                            93 | x             | o             | Seq On Steps                          |
|                            94 | x             | o             | Seq Rx St/Sp [Off|On]                 |
|                            95 | x             | o             | Seq Pitch Ofst [- to +]               |
|                               |               |               |                                       |
|                           102 | x             | o             | Write Panel Prms $3                   |
|                           103 | x             | o             | Read Panel Prms $3                    |
|                           104 | x             | o             | Init Panel Prms $3                    |
|                           105 | x             | o             | Undo Write $3                         |
|                           106 | x             | o             | Undo Read $3                          |
|                               |               |               |                                       |
|                           110 | x             | o             | Panel Key [Off|On] $7                 |
|                           111 | x             | o             | Panel Play [Off|On] $4                |
|                           112 | x             | o             | Seq Rand Pitch $3                     |
|                           113 | x             | o             | Seq Rand V/P $3                       |
|                           114 | x             | o             | Set Basic Ch $3 $5                    |
|                           115 | x             | o             | Dump Synth $10                        |
|                           116 | x             | o             | Dump Panel $10                        |
+-------------------------------+---------------+---------------+---------------------------------------+
| Program                       | x             | x             |                                       |
| Change       : True #         | ************* | x             |                                       |
+-------------------------------+---------------+---------------+---------------------------------------+
| System Exclusive              | x             | x             |                                       |
+-------------------------------+---------------+---------------+---------------------------------------+
| System       : Song Pos       | x             | x             |                                       |
| Common       : Song Sel       | x             | x             |                                       |
|              : Tune           | x             | x             |                                       |
+-------------------------------+---------------+---------------+---------------------------------------+
| System       : Clock          | x             | x             | See PRA32-U2                          |
| Real Time    : Commands       | x             | x             | See PRA32-U2                          |
+-------------------------------+---------------+---------------+---------------------------------------+
| Aux          : All Sound OFF  | x             | x             |                                       |
| Messages     : Reset All      | x             | x             |                                       |
|                Controllers    |               |               |                                       |
|              : Local ON/OFF   | x             | x             |                                       |
|              : All Notes OFF  | x             | x             |                                       |
|              : Active Sense   | x             | x             |                                       |
|              : Reset          | x             | x             |                                       |
+-------------------------------+-----------------------------------------------------------------------+
| Notes                         | $1 : The Panel Channel is the Basic Channel (of PRA32-U2) + 14, which |
|                               |   PRA32-U2/P has with the panel or without it, enabled by default     |
|                               |   (see "Panel Channel" in README-PRA32-U2-P.md); it follows the Basic |
|                               |   Channel                                                             |
|                               | $2 : PRA32-U2/M/P: the channel that the panel selects, as the Basic   |
|                               |   Channel + the value (0-15, e.g. 1 for Sub Synth 1); a panel         |
|                               |   parameter, kept by Write Panel Prms; a channel that the panel does  |
|                               |   not select keeps the selection (and the value); with Voice Group    |
|                               |   Mode Off, only + 0 (the Basic Channel)                              |
|                               | $3 : Done when changed from 0-31 to 96-127 (as by the panel)          |
|                               | $4 : 64-127: as the Play key pressed (Key Mode) or the Step Sequencer |
|                               |   started (K+S and Seq Mode), or the note retriggered (Drn); 0-63: as |
|                               |   released or stopped                                                 |
|                               | $5 : MIDI Basic Ch is only kept, and set (as 1-16) by Set Basic Ch;   |
|                               |   the Panel Channel moves with it; Write Panel Prms keeps it          |
|                               | $6 : [Off|Clk|All|Nte|C+N|A+N]: MIDI Clock (Clk, C+N, and A+N), Start |
|                               |   and Stop (All and A+N), and the notes that the panel plays (Nte,    |
|                               |   C+N, and A+N); see README-PRA32-U2-P.md                             |
|                               | $7 : 64-127: as the Play key pressed (Key Mode and K+S), or the note  |
|                               |   retriggered (Drn); 0-63: as released; nothing in Seq Mode           |
|                               | $8 : [Key|-|-|K+S|Drn|Seq]: Key 0-38, K+S 39-89, Drn 90-115, and      |
|                               |   Seq 116-127; Drn (Drone Mode): Key Mode with the note always on     |
|                               |   (Panel Play Pitch Off stops it; the Play key retriggers it)         |
|                               | $9 : Transmitted by Dump Panel: the values now of the Panel and Step  |
|                               |   Sequencer Parameters (all but the operations, #102-106 and #110-116,|
|                               |   and the performance controls, $12)                                  |
|                               | $10: The values now as Control Changes, by the port that it came from |
|                               |   (USB MIDI or UART MIDI), at once: Dump Synth: those of the synth of |
|                               |   the Basic Channel + the value (0-3, a synth that the channel goes   |
|                               |   to), on the channel; Dump Panel: those of the Panel and Step        |
|                               |   Sequencer Parameters, on the Panel Channel                          |
|                               | $11: Note On: by the note (60 as 0; -60 to +60: 120 and up as +60),   |
|                               |   the octaves as Seq Transpose (#61, by 12), and within the octave as |
|                               |   Seq Pitch Ofst (#95, 5 a semitone, 0 to +55); kept after the Note   |
|                               |   Off (latched); the velocity is ignored (0 as the Note Off)          |
|                               | $12: Forwarded to the channel that the panel plays: that of the Step  |
|                               |   Sequencer (the channel that the panel selects + Seq Ch Ofst) in Seq |
|                               |   and K+S, and the channel that the panel selects in Key and Drn (not |
|                               |   to the Panel Channel itself), to the synth, and transmitted with    |
|                               |   Panel MIDI Tx Nte, C+N, and A+N; when the channel moves (also by    |
|                               |   Panel Play Mode), those forwarded are reset on the channel before   |
|                               |   (but #16-19, as by Reset All Controllers)                           |
|                               | $13: #16-23 before v3.29.0                                            |
+-------------------------------+-----------------------------------------------------------------------+
  Mode 1: Omni On,  Poly          Mode 2: Omni On,  Mono          o: Yes                                 
  Mode 3: Omni Off, Poly          Mode 4: Omni Off, Mono          x: No                                  
```
