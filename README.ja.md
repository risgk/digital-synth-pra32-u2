# Digital Synth PRA32-U2 v3.29.2

- 2026-12-25 ISGK Instruments
- <https://github.com/risgk/digital-synth-pra32-u2>
- [English README](./README.md) の抄訳です (英語版が正です)。詳しい仕様は英語版を参照してください
    - 英語のドキュメントは、必要に応じて Web ブラウザーなどの自動翻訳を使ってお読みください


## 概要

- **PRA32-U2** は、Raspberry Pi Pico 2/RP2350 用の 4 ボイス・ポリフォニック・シンセサイザーです
    - Distortion FX、Chorus FX、Delay/Reverb FX を内蔵し、その後に Output Compressor (リミッターを兼ねる) があります
    - MIDI で制御します -- PRA32-U2 は MIDI 音源モジュールです
    - パラメーターをユーザー・プログラムとフラッシュに書き込む機能があります
    - PRA32-U2 は PRA32-U (Raspberry Pi Pico/RP2040 用) の後継として始まりましたが、今では別のシンセサイザーです
- **I2S DAC** ハードウェア (例えば Pimoroni Pico Audio Pack) が必要です
    - Pico Audio Pack 用のケース (3D プリンター用データ): [Pico Audio Pack Case by YuuichiAkagawa](https://www.thingiverse.com/thing:6404203) (Thingiverse)
    - Adafruit PCM510x I2S DAC や GY-PCM5102 も使えます ([I2S DAC ボードの接続](#i2s-dac-ボードの接続) を参照)
    - I2S の代わりに PWM Audio も使えます (英語版の [PWM Audio](./docs/modification-guide.md#pwm-audio-optional) を参照)
- ビルド済みの UF2 ファイル ("bin" フォルダー内): 改造せずに使うだけなら、Arduino IDE は不要です
    - BOOTSEL ボタンを押しながら Raspberry Pi Pico 2 を PC につなぎ、UF2 ファイルを "RP2350" ドライブにコピーしてください
    - PRA32-U2/M (推奨): "Digital-Synth-PRA32-U2-M-Pimoroni-Pico-Audio-Pack.uf2" は Raspberry Pi Pico 2 と Pimoroni Pico Audio Pack 用です
        - PRA32-U2 の上位互換です: Main Synth は PRA32-U2 と同じように動き、Sub Synth、Layering、Round Robin (Voice Group Mode による) が加わります ([PRA32-U2/M](#pra32-u2m-pra32-u2-multi-timbre-edition) を参照)
        - 注意: MIDI チャンネル 2-5 と 16 にも反応します (初期設定。プリセットの Voice Group Mode RR3 による。Ly2 と RR2 では 6 にも)。Voice Group Mode (Main Synth のプログラムのパラメーター) が Off なら、Ch 1 だけです (下記)。これらのチャンネルを他の機器に使う場合は、PRA32-U2 を使ってください
    - PRA32-U2/M/P Headless: "Digital-Synth-PRA32-U2-M-P-Headless-Pimoroni-Pico-Audio-Pack.uf2" は、PRA32-U2/M にステップ・シーケンサーとパネルのパラメーターを加えたものです
      ([PRA32-U2/P Headless](./README-PRA32-U2-P.md#pra32-u2p-headless)、英語)。PRA32-U2 Editor の "Panel & Step Sequencer" などから使います
        - 注意: MIDI チャンネル 15 (Panel Channel、初期設定) のコントロール・チェンジ、ノート・オン (Seq Transpose、Seq Pitch Ofst)、ピッチ・ベンド、プレッシャーにも反応します
    - PRA32-U2: "Digital-Synth-PRA32-U2-Pimoroni-Pico-Audio-Pack.uf2" は Raspberry Pi Pico 2 と Pimoroni Pico Audio Pack 用です
- Arduino IDE と Arduino-Pico (Earle F. Philhower, III 氏による) で改造できます: [改造の準備](#改造の準備) を参照してください (例えば他の I2S DAC、PWM Audio、パネルを使う場合)
- オプション: 部品を追加することで、**[PRA32-U2/P](./README-PRA32-U2-P.md)** (PRA32-U2 with Panel、英語) と **PRA32-U2/M/P** も構成できます
    - パネルなしの **[PRA32-U2/P Headless](./README-PRA32-U2-P.md#pra32-u2p-headless)** (英語) も作れます。部品の追加なしで、ステップ・シーケンサーを MIDI (PRA32-U2 Editor など) から使えます
- **[PRA32-U2 Native](./PRA32-U2-Native/README.md)** (英語): PC 用のソフトウェア・シンセサイザー版 PRA32-U2 (VST3 プラグインとスタンドアロン・アプリケーション)
- **[PRA32-U2 Web](./PRA32-U2-Web/README.md)** (英語): Web ブラウザーで動くソフトウェア・シンセサイザー版 PRA32-U2 (PRA32-U2 Editor に内蔵)

![PRA32-U2 (Pico Audio Pack)](./docs/images/pico-audio-pack.jpg)


## はじめかた

1. Raspberry Pi Pico 2 H を Pico Audio Pack に差し込み、Pico Audio Pack のライン出力をアンプかアクティブ・スピーカーにつなぎます
2. UF2 ファイルを Raspberry Pi Pico 2 にコピーします (上記のビルド済みの UF2 ファイルを参照)
3. USB で PC につなぐと、USB MIDI デバイス "PRA32-U2" (PRA32-U2/M では "PRA32-U2/M"、PRA32-U2/M/P Headless では "PRA32-U2/M/P") として見えます
4. Google Chrome か Microsoft Edge で [PRA32-U2 Editor](#pra32-u2-editor) を開き、"MIDI Out" で "PRA32-U2" を選んで、ソフトウェア・キーボードを弾きます (MIDI チャンネル 1)


## I2S DAC ボードの接続

- Pimoroni Pico Audio Pack は、Raspberry Pi Pico 2 H を差し込むだけなので、配線は不要です
- Adafruit PCM510x I2S DAC と GY-PCM5102 は、次のようにつなぎます (ビルド済みの UF2 ファイルをそのまま使えます)

    | Raspberry Pi Pico 2                       | Adafruit PCM510x I2S DAC | GY-PCM5102 |
    | :---------------------------------------- | :----------------------- | :--------- |
    | GP22 (Pin 29) (オプション、ミュート・オフ) | MU                       | XSMT       |
    | GP9 (Pin 12)                              | DIN                      | DIN        |
    | GP10 (Pin 14)                             | BCK                      | BCK        |
    | GP11 (Pin 15)                             | WSEL                     | LCK        |
    | VBUS (Pin 40) または 3V3(OUT) (Pin 36)    | VIN                      | VIN        |
    | GND                                       | GND                      | GND、SCK   |

- GY-PCM5102 の裏面のはんだジャンパーの推奨設定 (はんだ付けされていない場合): H1L: L、H2L: L、H3L: H、H4L: L
- 他の I2S DAC を使う場合は、英語版の [I2S (Default)](./docs/modification-guide.md#i2s-default) を参照してください


## ドキュメント (英語)

- [Changelog](./CHANGELOG.md) (変更履歴)
- [Parameter Guide](./docs/parameter-guide.md) (パラメーター・ガイド)
    - パラメーター名は、PRA32-U2 Editor とパネルの表示に合わせて英語のままです
    - まず冒頭の [Main Parameters](./docs/parameter-guide.md#main-parameters) をご覧ください: 主なパラメーター (Editor の最初の 32 個と、FX の Distortion Drive とレベル 2 個) の一覧です
    - 音作りは、"#23 Initial" よりも、FX が有効な "#19 Plain Poly" から始めるのがお勧めです
- [MIDI Implementation Chart](./docs/midi-implementation-chart.md) (MIDI インプリメンテーション・チャート)
- [Block Diagrams](./docs/block-diagrams.md) (ブロック図)
    - Osc、Filter、Distortion FX、Chorus FX、Delay FX、Reverb、Output Compressor、PRA32-U2/M のブロック図と、Wave Table のグラフです
- [Modification Guide](./docs/modification-guide.md) (改造ガイド)
    - USB MIDI、UART MIDI、I2S、オーディオ・バッファー、PWM Audio の設定と、PWM Audio の簡易回路です
- [Development](./docs/development.md) (開発ノート)
    - コードを変更する人向けです。デバッグプリント、2 つのコアでの動き、処理時間を一定に保つ方針 (ブランチレスなど)、負荷の推定、フラッシュへの書き込み、ツールの説明です
- README の次の節は英語版のみです
    - [Synthesizer Block Diagram](./README.md#synthesizer-block-diagram)
    - [Files](./README.md#files)


## 改造の準備

- **Arduino IDE** をインストールしてください
    - 注意: Update Method: "Default (UF2)" 以外を使うと、スケッチの書き込み中に大きなノイズが出ます
- Arduino-Pico = **Raspberry Pi Pico/RP2040/RP2350** (Earle F. Philhower, III 氏による) コアをインストールしてください
    - 動作確認したバージョンは英語版の [Preparation for Modification](./docs/modification-guide.md#preparation-for-modification) を参照してください
- Arduino **MIDI Library** (Francois Best 氏、lathoub 氏による) をインストールしてください
- Arduino IDE の "ツール" メニューで USB Stack: "Adafruit TinyUSB" を選んでください (USB MIDI 用)
- MIDI チャンネルを変えるには、"Digital-Synth-PRA32-U2.ino" の `PRA32_U2_MIDI_CH` を変更してください (0 始まりで、0 が MIDI チャンネル 1 です)


## PRA32-U2 Editor

- "pra32-u2-editor.html": PRA32-U2 用のエディター (MIDI コントローラー) アプリケーション、HTML アプリ (Web アプリ)
    - MIDI チャンネルは "MIDI Ch" で選んでください (初期値は 1)
- Web MIDI API に対応した Google Chrome か Microsoft Edge をお勧めします
    - その他の Web ブラウザー (例えば Safari) については、[PRA32-U2 Web](./PRA32-U2-Web/README.md) の "Web browsers" (英語) を参照してください
    - Safari (Mac、iPhone、iPad) と iPhone・iPad のすべての Web ブラウザーは Web MIDI API に対応していないため、
      PRA32-U2 Editor は PRA32-U2 Web (Built-in) でだけ使えます (PRA32-U2 や他の MIDI 機器とはつながりません)
- "MIDI Out" のリストで "PRA32-U2" (PRA32-U2/M の場合は "PRA32-U2/M" など) を選んでください
    - PRA32-U2 なしで [PRA32-U2 Web](./PRA32-U2-Web/README.md) を使うには、"PRA32-U2 Web (Built-in)" を選んでください
        - "PRA32-U2 Web (Built-in, +6 dB)": 6 dB 大きく、他の音源に近い音量です (-2 dBFS を超えるピークは丸めます)
            - "+6 dB" なしは PRA32-U2 と同じ音です (実機と比べるときなど)
            - Amp Gain が高いと、丸めたピークが少し歪んで聞こえることがあります
    - PRA32-U2 Web で PRA32-U2/M (4 台のシンセ) を使うには、"PRA32-U2/M/P Web (Built-in)" (または "+6 dB" 付き) を選んでください
        - Basic Channel は最初は 1 です。編集するシンセは "MIDI Ch" で選んでください (チャンネルは PRA32-U2/M の説明を参照。2-4 は Voice Group Mode が Off 以外のとき。プリセットは RR3)
        - PRA32-U2/M と同じく、Main Synth はプログラム #0、Sub Synth 1-3 は #1-3 で始まります。Sub Synth は Main Synth が Poly でないときだけ鳴ります
    - 出力を選んでも何も送りません (PRA32-U2 Web も同じ)。"MIDI" の見出しの "Send Current" で PRA32-U2 Editor のパラメーター (1 組) を "MIDI Ch" のシンセに送ります
    - "Get Current" で、PRA32-U2/P と PRA32-U2/M/P から "MIDI Ch" のシンセの今のパラメーターを MIDI In で取り込みます ([README-PRA32-U2-P.md](./README-PRA32-U2-P.md) の Dump Synth を参照)


### プログラムとプリセット

- PRA32-U2 Editor は、パラメーターをコントロール・チェンジで PRA32-U2 に送ります。Editor のプリセットは Editor のもので、PRA32-U2 は自身のプログラム (#0-31) を持っています
- PRA32-U2 Editor を経由すると、プログラム・チェンジの扱いが変わります
    - "MIDI In" から (Editor の MIDI Ch で) 届いたプログラム・チェンジは PRA32-U2 に送らず、Editor がプリセットを読み込んで、そのパラメーターをコントロール・チェンジで送ります
    - #0-15 は Editor のユーザー・プリセット (ブラウザーに保存) で、PRA32-U2 のプログラム #0-15 (Write で書き込んだもの) ではありません
    - #16-31 はファクトリー・プリセットです (PRA32-U2 のプログラム #16-31 と同じ)
    - PRA32-U2 自身のプログラムを選ぶには、Editor を経由せずにプログラム・チェンジを送るか、"Write & Program Change" の Program Change ボタンを使ってください
- Editor で作った音を PRA32-U2 に書き込んでおけば、後で Editor なしで呼び出せます
    1. Write: Editor の "Write & Program Change" にある Write ボタン (#0-15) で、現在のパラメーターを PRA32-U2 のプログラムに書き込みます
       (フラッシュにも書き込まれるので、電源を切っても残ります)。書き込みの前に、Editor に表示されているパラメーターを送り直します。
       "Write (to Device)" の横の "Undo Write" で、最後の Write で置き換えた内容に戻せます (パネル・パラメーターのある PRA32-U2/P、PRA32-U2/M/P、Headless)
    2. Editor を経由せずに、PRA32-U2 にプログラム・チェンジ #0-15 を直接送ると、そのプログラムを呼び出せます
- Randomize Synth: シンセのパラメーターをランダムに設定します (プログラム・チェンジ #127、またはコントロール・チェンジ #111 を Off (63 以下) から On (64 以上) に)
    - 変えるのは、Editor の最初の 32 個のうち、Voice Mode と Amp Gain を除くパラメーターです
    - PRA32-U2 に直接送れば、PRA32-U2 自身でも実行できます


### Editor を使わない場合

- PRA32-U2 は、PRA32-U2 Editor を使わずに MIDI で制御することもできます (例えば DAW や MIDI キーボードから)
- 電源を入れたときのプログラムは #0 です。Write で書き込んだプログラムは、プログラム・チェンジ #0-15 で呼び出せます (上記)
- 対応している機能は [MIDI Implementation Chart](./docs/midi-implementation-chart.md) (英語) を参照してください
- General Purpose Controller 1-4 (CC #16-19) で、Assign #16-#19 (CC #48-51) で選んだパラメーターを操作できます (MIDI キーボードのつまみなど)
    - 選ぶパラメーターはプログラムごとです (プリセットでは Filter Cutoff、Filter Resonance、Osc 1 Shape、Osc 1 Morph)
    - すぐに効きます (Assign Mode Jmp)。Assign Mode (CC #42) を Cat にすると、パラメーターの今の値に届いてから効くので値が飛ばず (ライブなどに)、Rl2 (2 の補数: 1 で +1、127 で -1) か Rl1 (64 中心: 65 で +1、63 で -1) にするとエンドレス・エンコーダー向けの相対値として効きます (英語版の [Parameter Guide](./docs/parameter-guide.md#performance-controllers) を参照)
    - Assign Range (CC #41) で、それぞれをパラメーターの全範囲、下半分 (0-64)、上半分 (64-127) のどれかにできます
    - v3.22.0 から、EG Att/Dec Key Track、LFO Depth、Voice Mode、Osc 1 Shape は CC #44-47 (以前は CC #16-19)、EG Att/Dec Velo Sens は CC #43 (以前は #51) です
- プログラム #0-31 は "pra32-u2-program-table.h" を編集して変更できます


### 主な機能

- ファクトリー・プリセット (#16-31) とユーザー・プリセット (#0-15) の読み込み
- ユーザー・プリセットはブラウザーに保存され、Store で 10 文字までの名前 (ASCII の英数字と記号) を付けられます (User Preset と Store のボタンに表示)
- JSON ファイルへのエクスポートと、JSON ファイルからのインポート
- Randomize Synth と Randomize FX: シンセや FX のパラメーターをランダムに設定します
- Undo: 直前の変更 (プリセット、Randomize、Import、スライダーの操作) の前のパラメーターに戻します (200 段階まで)。Redo で進めます (Ctrl+Z と、Ctrl+Y または Ctrl+Shift+Z でも。Mac では Command)
- "MIDI"、"Actions & Presets"、"Store & File"、"Write & Program Change" はそれぞれ隠せるので、パラメーターに画面を広く使えます ("MIDI" の見出しの Send Current は、隠している間も使えます)
- "Synth Parameters" (最初の 32 個)、"More Synth Parameters" (残り)、"FX Parameters" も、それぞれ隠せます
- Assign #16-#19 は、パラメーターの名前でも選べます (それぞれの横のリスト)
- PRA32-U2/P 向けの "Panel & Step Sequencer" (英語版の [Panel Channel](./README-PRA32-U2-P.md#panel-channel) を参照)
- ボタンやスライダーなどは、どのブラウザーや OS でも同じ見た目 (Chrome 相当) です。タッチ画面では、スライダーのつまみが大きく、ボタンが高くなります
- Software Keyboard: マウス、タッチ、PC のキーボード (A - K が C - C、W - U が黒鍵、Z / X がオクターブ) で弾けます。PC のキーボードは隠している間も弾けて、"PC Keys" に A の音 (例: "A = C4") が出ます
    - パラメーターの下にあり、パラメーターをスクロールしても画面の下に残るので、弾きながらパラメーターを変えられます。隠すこともできます (バーのオクターブボタン、ベロシティ、Hold、Panic は表示されたまま。隠しても Hold はオフになりません)
    - ノートオンとノートオフのベロシティを入力できます (1-127、初期値はどちらも 64)
    - Hold がオンの間は、離した鍵盤のノートが鳴り続けます (その鍵盤をもう一度押すか、Hold をオフにするか、Panic で止まります)
    - 鍵盤の下のスライダーで、Pitch Bend (離すと中央に戻ります)、Modulation Wheel、Breath Controller、Expression、Sustain Pedal、Portamento Switch、Channel Pressure、General Purpose Controller 1-4 を送れます (Performance Controls。スマホなどでは、鍵盤とは別に隠せます)


## PRA32-U2/M (PRA32-U2 Multi-Timbre Edition)

- Basic Channel は PRA32-U2 の MIDI チャンネル (初期値 1、`PRA32_U2_MIDI_CH`) で、各シンセのチャンネルはそれを基準に決まります
- Basic Channel + 0 (初期値 1) が Main Synth、+ 1 から + 3 (初期値 2-4) が Sub Synth 1-3 (Mono) です (+ 1 から + 3 は Voice Group Mode が Off 以外のとき)
    - Sub Synth は、Main Synth が Mono 系のモードのときだけ処理されます
- Layering: Basic Channel + 15 (初期値 16) で、4 台のシンセを同時に制御します (Voice Group Mode が Off 以外のとき)
    - プログラム・チェンジ #n で、4 台に #n から #n+3 を読み込みます。4 台の音色を連続したユーザー・プログラム (例: #4-7) に保存しておけば、まとめて呼び出せます
    - Main Synth にも #n が入るので、Voice Group Mode も #n の値になります (以後も使うなら #n を Off 以外に)。Main Synth が Poly の間も同じです
- Voice Group Mode (CC #80): Basic Channel + 4、+ 5 (初期値 5、6) で、Round Robin や 2 台ずつの Layering を使えます (Main Synth のプログラムのパラメーター。プリセットは RR3)
    - Off では、Basic Channel だけに反応します (PRA32-U2 と同じ。+ 1 から + 3 も使いません)。シーケンサーなどで他のチャンネルを使えます (PRA32-U2/M/P では、Headless も、Panel Channel、+ 14 も使います)
    - Off 以外では、Sub Synth は + 1 から + 3 で鳴り、Basic Channel + 15 の Layering も使えます
    - Sub Synth が鳴るのは Main Synth が Mono 系のときだけです。Poly のときは、グループのノートは Main Synth だけに届きます (例: + 15 や RR4 は Poly の Main Synth を鳴らし、RR3 は鳴りません)。CC などノート以外はグループ全体に届くので、Poly の間も Sub Synth を設定できます
    - 例: RR3 (プリセット) で Main Synth が Mono 系なら、Ch 1 でリード、Ch 5 で 3 音 (Sub Synth の Round Robin) を弾けます
    - 例: RR4 では、Ch 5 で 4 音の Round Robin、Ch 16 で 4 台重ねのリードを弾けます
    - PRA32-U2 Editor のスライダーは、"MIDI Ch" に関係なく Basic Channel (Panel & Step Sequencer の Basic Ch、初期値 1) で送ります
- プログラム・チェンジは、1 台につき 2 ループ (約 2.7 ms) かけて処理され、その後のメッセージは処理を待ちます (4 台に読み込む Layering で最大約 11 ms)。64 個を超えて待つと (大量に送られたとき)、一番古いものを途中のプログラムのまま処理します
- 改造するには、"Digital-Synth-PRA32-U2" フォルダーの "Digital-Synth-PRA32-U2.ino" 以外のすべてのファイルを "Digital-Synth-PRA32-U2-M" フォルダーにコピーし、"Digital-Synth-PRA32-U2-M.ino" をスケッチとして使います
- 詳しくは英語版の [PRA32-U2/M](./README.md#pra32-u2m-pra32-u2-multi-timbre-edition) を参照してください


## 改造サンプル

- "customization-examples" フォルダーのファイルです。それぞれがスケッチで、"Digital-Synth-PRA32-U2.ino" (PRA32-U2/M では "Digital-Synth-PRA32-U2-M.ino") の代わりに使います
- **Digital Synth PRA32-U2 (Lite)** と **Digital Synth PRA32-U2/M (Lite)**: Saw、Sqr、Tri、WT で Osc 1 Shape と Morph が効かず、Distortion FX は入力をそのまま通し (Dst は Cho と同じ)、Delay Mode の Rev は Stereo Delay (Ste) になり、Filter Drive は常に 0 (x 1.0) でフィルター出力はハードクリップになる (M Saw Pad のように倍音の多い大きな和音は、Resonance 80 くらいから割れることがあります) 代わりに、シンセを 1 つのコア (コア 0) で処理します
    - "...Lite-Core-0-Only.txt": 通常のスケッチと同じく、MIDI (USB MIDI と UART MIDI)、パネル、デバッグプリントがあります。コア 1 はパネルの更新とデバッグプリントだけを行います
    - "...Lite-Core-1-Only.txt": シンセと音声出力だけで、MIDI、パネル、デバッグプリントはありません (このままでは音が出ません)。`loop()` の `// TODO` に自分のコードを書いて、シンセを鳴らすための雛形です
    - PRA32-U2/M (Lite): 4 つのシンセとも重い音色だと、負荷が限界に近くなります (#30 PWM Lead で、実機で和音を速く弾いて最大 98%、MIDI メッセージの連打で推定最大 95%)
    - PWM Audio は I2S より負荷が大きいので、これらでの使用はおすすめしません
- 詳しくは英語版の [Customization Examples](./README.md#customization-examples) を参照してください


## うまく動かない場合

- "RP2350" ドライブが出てこない
    - データ通信に対応した USB ケーブルを使ってください (充電専用のケーブルでは認識されません)
    - BOOTSEL ボタンを押したまま USB ケーブルをつなぎ、つないでからボタンを離してください
- PRA32-U2 Editor の "MIDI Out" のリストに "PRA32-U2" (または "PRA32-U2/M" など) が出てこない
    - Google Chrome か Microsoft Edge を使い、MIDI デバイスへのアクセスを許可してください
    - PRA32-U2 Editor は、開いたときに MIDI ポートの一覧を作ります。Editor を開いた後に PRA32-U2 をつないだ場合は、ページを再読み込みしてください
- 音が出ない
    - I2S DAC の配線を確認してください (GY-PCM5102 の場合は、SCK を GND につないでいるかと、裏面のはんだジャンパーも確認してください)
    - PRA32-U2 Editor の "MIDI Ch" が、PRA32-U2 の MIDI チャンネル (初期値 1) と合っているか確認してください
- ノイズが気になる
    - USB 通信のノイズの影響を受けることがあります。英語版の [UART MIDI](./docs/modification-guide.md#uart-midi) を試してください
    - RC フィルターなしの PWM Audio では、レベルを下げてください (英語版の [PWM Audio](./docs/modification-guide.md#pwm-audio-optional) を参照)
- 音が歪む
    - Distortion Drive が 0 になっているか確認してください (または FX Routing を Dst 以外にしてください)
    - Amp Gain を下げてください (Filter Resonance や Osc 1 Shape/Morph が高いと、音が大きくなります)
    - FX Routing が Dry の場合は Output Compressor を通らないため、大きな音はソフトクリップで歪みます。Cmp などを選んでください
- ポルタメントが掛からない
    - Portamento Time が 0 になっていないか確認してください
    - Portamento Mode が EAu か LAu か、ESw か LSw の場合は Portamento Switch (コントロール・チェンジ #65) が On か確認してください
    - Legato Portamento (Voice Mode: LP) では、レガートで弾いたときだけポルタメントが掛かります
    - Polyphonic のときは、Voice Assign Mode が 2 か 4 のときだけポルタメントが掛かります


## ライセンス

- CC0 1.0 です。正式な文面は英語版の [License](./README.md#license) を参照してください
- ビルド済みのファイル (UF2 ファイル、PRA32-U2 Web、PRA32-U2 Native) には、それぞれのライセンスの他のソフトウェアが含まれています。
  英語版の [Software in the Prebuilt Files](./README.md#software-in-the-prebuilt-files) を参照してください
