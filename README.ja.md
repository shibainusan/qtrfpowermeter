[English](README.md) | **日本語**

[<img src="https://github.com/coozoo/qtrfpowermeter/workflows/Release_Version/badge.svg"></img>](https://github.com/coozoo/qtrfpowermeter/releases/latest)
[<img src="https://copr.fedorainfracloud.org/coprs/yura/qtrfpowermeter/package/qtrfpowermeter/status_image/last_build.png"></img>](https://copr.fedorainfracloud.org/coprs/yura/qtrfpowermeter/)

# QT RF Power Meter
このアプリケーションは、中国製RFパワーメーターを使いやすくするために作られた、数時間で作るはずだった小さなプロジェクトです(現在は数週間かかっています)。付属の純正アプリは出来が悪く不安定で、機能も乏しく、よくクラッシュします。

## 対応デバイス

### RF8000
本アプリが最初に対応したデバイスです。周波数範囲の低いバージョンも存在し、互換性がある可能性があります。その場合の制限は、ソフトウェア上で高い周波数を設定できないことくらいです。

![RF8000](images/devices/rf8000.png)

*   **プロトコル:** dBm と Vpp の値を報告するシンプルなシリアルプロトコル。
*   **既知の問題:** 文字化けが発生することがあります。多くの場合、プログラム内で周波数とオフセットを設定すると直ります。デバイス画面に測定値が出ず文字化けしている場合は、本アプリから周波数を設定してみてください。
*   **識別:** このデバイスはアプリが自動識別できません。複数のシリアルデバイスを接続している場合は、正しいものを手動で選択する必要があります。

### RF Power Meter v5
RF8000 とほぼ同様のプロトコル(やや拡張)で、フォーマットが異なる新しいバージョンです。

![RF Power Meter v5](images/devices/rf_pm_v5.png)

*   **プロトコル:** RF8000 に似ていますが、異なる部分も多くあります。
*   **識別:** アプリはこのデバイスの識別を試み、少なくとも接続したものが対象デバイスでない場合はそれを通知します。

### ConceptRF RPM シリーズ (RPM-20GS / RPM-9G / RPM-6GH / RPM-3GS)
しっかり作られた USB RF パワーメーターです。デバイス内の不揮発性メモリに優れた工場校正データが書き込まれているため、通常の使用では手動校正は不要です。4機種すべてを同じドライバで扱い、具体的なモデルは接続時に自動検出されます。

![ConceptRF RPM](images/devices/conceptrfrpm.png)

| モデル    | 周波数          | パワー           | センサー |
|-----------|-----------------|------------------|----------|
| RPM-3GS   | 50 Hz - 3 GHz   | -50 … +10 dBm    | AD8362   |
| RPM-9G    | 10 MHz - 9 GHz  | -40 … +10 dBm    | ARW22347 |
| RPM-6GH   | 10 MHz - 6 GHz  | -80 … +20 dBm    | ARW22283 |
| RPM-20GS  | 10 MHz - 20 GHz | -40 … +10 dBm    | ARW28340 |

*   **プロトコル:** バイナリ、460 800 baud。フレーム形式は `0x55 0xAA <cmd> <len> <~len> <data…> <checksum>`。詳細な仕様は [`docs/protocol/rpm-series.md`](../docs/protocol/rpm-series.md) にあります。
*   **識別:** 接続時にデバイスがモデルID、ファームウェアバージョン、シリアル番号を報告し、ステータスバーに `RPM-20GS | fw 1.10 | S/N 52852392` のように表示されます。サンプルレートは、リファレンスの Windows アプリの挙動に合わせて接続のたびに 10 Hz にリセットされ、動作中に変更できます(10 / 40 / 640 / 1280 Hz)。ホストはデバイスから周波数ごとの校正テーブル全体をダウンロードし、双線形補間によって生の ADC 値から dBm を算出します。
*   **USB ID の衝突:** 4機種はすべて、RF8000 系と同じ CH340 の USB ID `0x1a86:0x7523` を使用します。あるポートに対して初めてデバイスタイプを選ぶと、アプリはその選択を記憶し、以降同じ VID:PID が接続されたときは前回の選択を自動で適用します。ステータス行に "No identify response — not a compatible Concept RF RPM" と表示された場合、そのポートのデバイスはおそらく RF8000 です。デバイスタイプを切り替えて再試行してください。
*   **Fast view:** メインウィンドウ下部の "Fast view…" ボタンで、オシロスコープ風のローリングチャートが開きます。すべての生サンプルを、リファレンスアプリと同様に均一なサンプル領域の間隔でプロットします。ウィンドウ長、左右の流れ方向、Y軸の自動/手動スケール、一時停止、および min/max/avg 付きの PNG / CSV へのサイレント保存を調整・利用できます。

## 機能

接続するには connect を押します。その後、デバイスから取得した生データがログタブに表示されます。

データタブには、パース・計算済みのデータが表示されます。ステータスタブで CSV 出力を選択した場合、CSV に書き込まれる内容と全く同じものです。

ステータスタブには、リアルタイムの測定値表示、デバイスのオフセットと周波数を設定するボックス、画像として保存できるチャートがあります。

https://github.com/coozoo/digiattcontrol の同種の固定アッテネータおよびデジタルアッテネータを追加できます。これにより、測定可能な範囲は手持ちのアッテネータだけで決まります。ケーブルの種類と長さも設定でき、総減衰量に含められます。

安全な測定のために、機器の混同や破損を防ぐ減衰量計算機があります。ただし、取り扱いには十分注意してください。

### リモート制御 (SCPI over TCP)

本アプリは、素の TCP ソケット上の簡易 SCPI サブセットで、スクリプトや他のテストソフトウェアから制御できます。**Settings → SCPI Server (TCP)** で有効にします。

*   **Enable** – サーバーの開始/停止(デフォルトポートは `5025`、**Port…** で変更可能)。
*   **Allow connections from other hosts** – デフォルトでは `127.0.0.1` のみで待ち受けます。チェックするとすべてのインターフェースで待ち受けます。**認証はありません**ので、信頼できるネットワークでのみ有効にしてください。

まず GUI でデバイスを接続してください。サーバーはデバイス接続中のみ測定値を返します。コマンドは改行終端で、大文字小文字を区別せず、短い形式と長い形式の両方(`MEAS?` / `MEASure?`)を受け付けます。複数のコマンドを `;` で連結できます。

| コマンド | 説明 |
|---|---|
| `*IDN?` | 識別文字列 |
| `*OPC?` / `*CLS` / `*RST` | `1` / エラーキューのクリア / 無視 |
| `MEASure?`, `READ?`, `FETCh?` | dBm でのパワー。画面上の LCD と同じ減衰・校正補正が適用されます |
| `MEASure:POWer:WATT?` | ワット単位のパワー |
| `[SENSe:]FREQuency <n> [Hz\|kHz\|MHz\|GHz]` / `FREQuency?` | 周波数を Hz で設定/問い合わせ。デバイスは 1 MHz ステップで動作するため、値は最も近い MHz に丸められます |
| `[SENSe:]CORRection:OFFSet <dB>` / `OFFSet?` | オフセットの設定/問い合わせ(対応デバイスのみ) |
| `SYSTem:ERRor?` | 最も古いエラーを `<code>,"<message>"` の形式で取り出す(空のときは `0,"No error"`) |
| `SYSTem:VERSion?` | SCPI バージョン |

デバイスが未接続の場合や、新しいサンプルがまだ届いていない場合(周波数やオフセットを変更した直後など)、測定クエリは `nan` を返し、エラー `-230` をキューに積みます。少し待ってから再度ポーリングしてください。

```
$ nc localhost 5025
*IDN?
QtRfPowerMeter,SCPI,0,1.0
FREQ 2.4GHZ
MEAS?
-36.614
```

少なくとも1つのクライアントが接続している間、ウィンドウ右上にオレンジ色の **REMOTE CONTROL (SCPI)** バナーが表示されます。サーバーが待ち受けのみの場合は、グレーの `SCPI :5025 waiting` が表示されます。

### 減衰チェーンの安全性

減衰パネルは、チェーン全体を上から下(上が信号源、下がメーター)の順にモデル化し、各段で破損リスクを警告します。

*   **段ごとの定格。** デジタルアッテネータは接続時にチップレベルの最大入力を報告します(PE43712 / PE43508 / HMC624 は保守的なデフォルト値)。固定アッテネータには、W / mW / dBm 単位でユーザーが定格を設定します。ケーブルは安全とみなされ、デバイス自身のフロントエンドは宣言された最大入力を使用します。
*   **周波数を考慮した挿入損失。** デジタルアッテネータのウィジェットには帯域ごとの IL テーブルが表示され、現在の帯域がハイライトされます。総減衰量は、現在の動作周波数での `公称値 + IL` を反映します。
*   **段ごとの過負荷表示。** 入力電力が定格を超えた段は赤(枠線と LCD)になり、ツールチップに何 dB 超過しているかが表示されます。計算機の安全性の行には最初に問題となる段が示され、ツールチップには過負荷のすべての段が一覧されます。
*   **順序が重要です。** プレートをドラッグして、実際のケーブルの接続順に合わせます。デバイス自身の内部段は最下部に固定されます。チェーンは、値の変更、並べ替え、周波数変更、プローブ入力の変更のたびに再評価されます。

このチェックの精度は、各プレートに設定した定格に依存します。ケーブル、コネクタ、アダプタの損失はモデル化されていません。

### 校正

3つの校正モードに加え、工場校正テーブルを持つデバイス向けの内蔵ビューアがあります。

**Simple(手動)。** 従来のモード。テーブルに周波数のリストを生成し、行を選択し、基準信号源をその行の周波数と基準パワー(RefPower スピンボックス)に設定して、*Calibrate Selected* をクリックします。保存される補正値は `refPower - 測定平均値` で、実行時は値が入っているすべての行にわたるスプライン補間を使います。設定が手早く、周波数ごとに1つの補正値を持ちます。

**Advanced(2Dテーブル)。** 考え方は同じですが、補正値は周波数ごとではなく `(周波数, パワーレベル)` のセルごとに保存されます。グリッドのセルをクリックすると、RefPower スピンボックスがそのセルの列のレベルに合わせられ、メーターは行の周波数に再設定されるため、*Calibrate Selected* はまさにその点を対象にします。実行時は `(周波数, 測定 dBm)` の双線形補間を使います。周波数だけでなくレベルによる信号源の挙動の違いも捉えられますが、手作業ははるかに長くなります。パワー軸が21列なら、各行に21個のセルを埋める必要があります。

**TinySa による自動校正。** [TinySa](https://www.tinysa.org/)(または TinySa Ultra)を2つ目の USB ポートに接続し、その RF OUT をメーター入力にケーブルで接続した状態で、*Auto* ボックスをチェックし、校正パネルから TinySa を接続します。すると *Calibrate Selected* は、TinySa を目標の周波数/レベルに自動で駆動し、信号の安定を待ってサンプリングし、保存します。*Calibrate All* は、Simple では全行、Advanced では全 `(行, 列)` セルを掃引します。実行中は同じボタンが *Cancel calibration* に切り替わり、中止できます。TinySa がその周波数で出力できないセルは、達成可能な帯域(最大値 − 5 dB)にクランプされ、同じクランプ後の値が補正式にも使われるため、メーターと式は実際に出力された値について一致します。DUT はセルごとに再設定され、Advanced グリッドでは校正済みセルが緑になるため、進捗が一目でわかります。

**ConceptRF 工場校正ビュー。** ConceptRF デバイスが接続されると、校正パネルは *Disabled* にロックされ、接続時にデバイスから送られた読み取り専用の工場テーブル(モデル / ファームウェア / シリアル、周波数 × パワーの電圧グリッド全体、周波数ごとのプロット、CSV エクスポート)が表示されます。工場校正はデバイス内部で適用されるため、ユーザー校正は無効になり、二重補正は発生しません。

<img width="1913" height="1050" alt="image" src="https://github.com/user-attachments/assets/dcfbd7bc-3c20-424d-aad2-d680f0d8e613" />

<img width="1910" height="1047" alt="image" src="https://github.com/user-attachments/assets/e18f8692-6edf-4691-92e1-07a8dd4675c4" />

<img width="1916" height="1054" alt="2026-06-21_05-08" src="https://github.com/user-attachments/assets/14eaf50d-dd13-4266-aeab-cc6431516562" />

<img width="1919" height="1056" alt="2026-06-29_14-01" src="https://github.com/user-attachments/assets/ed90837b-c411-41ed-891e-a6b421474a9d" />

## インストール

ビルド済みの RPM(Fedora、RHEL など)は COPR にあります。下のリンクからどうぞ。

[<img src="https://copr.fedorainfracloud.org/coprs/yura/qtrfpowermeter/package/qtrfpowermeter/status_image/last_build.png"></img>](https://copr.fedorainfracloud.org/coprs/yura/qtrfpowermeter/)

```
$ sudo dnf copr enable yura/qtrfpowermeter
$ sudo dnf install qtrfpowermeter
```

他の OS 向けのビルド済みパッケージはこちらにあります。

https://github.com/coozoo/qtrfpowermeter/releases

[<img src="https://github.com/coozoo/qtrfpowermeter/workflows/Release_Version/badge.svg"></img>](https://github.com/coozoo/qtrfpowermeter/releases/latest)

Launchpad に deb リポジトリがあります。次のコマンドでインストールできます。

```
sudo add-apt-repository ppa:coozoo/qtrfpowermeter
sudo apt update
sudo apt-get install qtrfpowermeter
```

Mac ユーザー向け

起動するには少し手間がかかります。アプリを展開したら、macOS のセキュリティ(年々厳しくなっています)に対して許可を与える必要があります。

```
# アプリケーションの場所は環境に合わせて調整してください
xattr -dr com.apple.quarantine /Applications/qtjsondiff.app
codesign --force --deep --sign - /Applications/qtjsondiff.app
```

自分でビルドする場合:

Qt6 が必要です。qmake はお使いのシステムに合わせて読み替えてください。

```
qmake6
make -j$(nproc)
```

### 対応ビルドタグ

コミットメッセージまたはプルリクエストのタイトル/本文に次のタグを含めることで、特定のビルドジョブを起動または制御できます。

| タグ                | 効果                                                         |
|---------------------|--------------------------------------------------------------|
| `[build mac dmg]`   | macOS の DMG パッケージをビルド                              |
| `[build mac zip]`   | macOS の ZIP パッケージをビルド                              |
| `[build mac]`       | macOS の DMG パッケージをビルド(`[build mac dmg]` の別名)   |
| `[build win]`       | Windows リリースをビルド                                     |
| `[build linux]`     | Linux リリースをビルド                                       |
| `[skip ci]`         | このコミットまたは PR のすべての CI ジョブをスキップ         |

**注意:**  
ビルドタグがない場合、デフォルトで**すべてのプラットフォーム**をビルドします。  
意図的にビルドとワークフローの実行をスキップするには `[skip ci]` を使用してください。

## コントリビュート

パッチを歓迎します。見落としやすいプロジェクト固有のルールがいくつかあります。

### プルリクエストは `main` ではなく `slave` へ

`slave` が統合ブランチです。リリースビルドの CI は `slave` 宛てのプルリクエストでのみ実行されます。

```yaml
# .github/workflows/main.yml
on:
  pull_request:
    branches: [ slave ]
```

`main` 宛ての PR ではリリースビルドが実行されないため、Windows や macOS での検証がされないままマージされてしまいます。`main` は `slave` からのマージのみを受け付けます。

したがって、`slave` からブランチを作成してください。

```bash
git remote add upstream https://github.com/coozoo/qtrfpowermeter.git
git fetch upstream
git switch -c my-fix upstream/slave
```

すでに `main` からブランチを作ってしまった場合は、GitHub の UI でベースを切り替えるだけでなく、リベースしてください。ベースを変更するだけでは、PR が `main` のマージコミットを `slave` に持ち込んでしまいます。

```bash
git rebase --onto upstream/slave upstream/main my-fix
git push --force-with-lease
```

### push する*前*にベースを変更する

先に force-push してからベースを変更すると、リリースワークフローが開始されません。ベースの変更は `edited` タイプの `pull_request` イベントを発生させますが、これはデフォルトのトリガータイプ(`opened`、`synchronize`、`reopened`)に含まれないため、実行が単に作成されないのです。

先にベースを `slave` に設定してから push するか、その後にもう一度 push して `synchronize` イベントを発生させてください。

### PR の説明を最新に保つ

force-push してもプルリクエストの説明は自動では書き換わりません。作業の一部を削除・変更した場合は、説明も編集してください。そうしないと、差分に含まれない変更を説明に残したままになります。

### 1つの PR につき1つの関心事

バグ修正とビルド設定の変更を同じ PR にまとめないでください。特に、リリース時のログのデフォルトには手を加えないでください。

```qmake
CONFIG(release, debug|release):DEFINES += QT_NO_DEBUG_OUTPUT
```

リリースビルドは意図的に静かにしています。`QT_NO_DEBUG_OUTPUT` は実行時チェックではなく、`qDebug()` を `while (false) ...` に展開するため、引数は構築すらされません。これを外すと、シリアル読み取りのチャンクごとの経路やリアルタイムチャートを含むすべての呼び出し箇所で、引数の完全なフォーマット処理が有効になります。コンソールのない Windows の GUI ビルドでは `qDebug` は `OutputDebugString` に流れ、システム全体のミューテックスの背後でカーネル遷移が発生します。これはデバイススレッドでのシリアル読み取りにバックプレッシャーをかけ、サンプルの欠落を引き起こす可能性があります。

作業中に `qDebug()` の出力が必要な場合は、リリースのデフォルトを変更するのではなく、デバッグモードでビルドしてください。

```bash
qmake6 CONFIG+=debug
```

### Windows のデータモデルに注意

Windows は LLP64 で、`long` は **32ビット**です(Linux と macOS では64ビット)。周波数の値に `L` サフィックスだけでは不十分です。2^31 を超える値には固定幅の型を使用してください。そうしないと Windows でのみ黙ってオーバーフローし、`-O2` ではコンパイラが証明可能なオーバーフローを到達不能とみなしてトラップを生成することがあります。

```cpp
m_freqAxisHz[k] = 100000000L   * (k - 1);   // 誤り: Windows でオーバーフロー
m_freqAxisHz[k] = 100000000ULL * (k - 1);   // 正しい
```

サフィックスを完全に省くのはさらに悪い点にご注意ください。`100000000 * (k - 1)` は `int` で計算されるため、代入先が `quint64` であっても*すべての*プラットフォームでオーバーフローします。

### 提出前にテストを実行する

CI と同じ手順です。

```bash
mkdir -p build/Desktopqt6-Tests
cd build/Desktopqt6-Tests
qmake6 ../../tests/tests.pro CONFIG+=debug
make -j$(nproc)
QT_QPA_PLATFORM=offscreen make check
```

テストは Linux でのみ実行されるため、テストが通っても Windows での正しさは保証されません。実際にテストしたデバイスとプラットフォームを PR に記載してください。

### フォークからコントリビュートする場合

- 新しいコントリビューターの最初の PR は、CI が開始される前にメンテナーによるワークフロー実行の承認が必要です。これは通常の動作ですので、そのままお待ちください。
- フォークからのプルリクエストにはリポジトリのシークレットが渡されないため、リリースワークフローの一部のステップがパッチと無関係な理由で失敗することがあります。気にする必要はありません。重要なのはユニットテストの実行結果です。
- ビルド対象のプラットフォームを絞りたい場合は、[対応ビルドタグ](#対応ビルドタグ) を参照してください。
