<p align="right">
<a href="README.md">简体中文</a> | <a href="README.en.md">English</a> | <strong>日本語</strong> | <a href="README.ko.md">한국어</a>
</p>

# HOI4 IME 候補ウィンドウ修正

『Hearts of Iron IV』（HOI4）の入力メソッドエディタ（IME）候補ウィンドウ修正プロジェクトです。

作者：**COOOER（海藻怡 / Haizaoyi）**

オリジナル版ゲームで中国語入力をすると、「入力はできるのに候補ウィンドウが表示されない」状態になり、ブラインドタッチするしかありません。本プラグインは `version.dll` のプロキシローダーによって自動的に読み込まれ、`hoi4.exe` プロセス内で `SDL_IME_SHOW_UI=1` を設定し、ゲームに内蔵された SDL2 にシステム IME の候補ウィンドウを表示させます。さらに `ImmSetCompositionWindow` / `ImmSetCandidateWindow` に渡されるすべての IME 座標（読み込み時に書き込まれる `CFS_FORCE_POSITION (1,1)` を含む）をフックし、ゲーム UI スレッド上の 40ms ウィンドウタイマーで組字ウィンドウ／候補ウィンドウの位置を継続的に更新して、ゲーム内テキスト入力欄でも候補ウィンドウがマウス付近に追従するようにし、中国語の自己診断ログを書き込み、「プラグイン状態」（`hoi4_plugin_doctor`）から実際の読み込み状態を取得できます。

## 実際の効果

- IME 候補ウィンドウが表示されない問題を完全に修正；
- 候補ウィンドウがマウス付近に追従して表示（メインメニューとゲーム内テキスト入力欄の両方でリアルタイムに有効、左上 `0,0` に固定されなくなりました）；
- フルスクリーン、枠なしウィンドウ、ウィンドウモードのすべてで使用可能；
- Microsoft IME（拼音）およびサードパーティ製 IME が使用可能（実測では Microsoft IME と搜狗/Sogou の両方がマウス追従を確認）；
- IME を切り替えるときにウィンドウが見える；
- 起動後に自己診断ログを書き込み、プラグインの読み込みと環境変数の反映を記録；
- `hoi4_plugin_doctor.dll`（プラグイン状態）と併用すると「正常」と表示；
- マウス追従フックが有効な場合、ログに `ime_position=OK candidate=1 composition=1` を記録。

## 注意事項

- IME の広告や他ソフトのポップアップも表示される場合があります（システム IME 側の表示であり、ゲーム自体のものではありません）。

## 既知の問題

- `hoi4.exe` は Windows のフルスクリーン最適化を使用できません。使用すると、ゲームがインストールフォルダ内の `version.dll` を読み込めなくなります。
- ゲーム内でテキスト入力欄でなくても、IME キーを押すと IME ウィンドウがポップアップします。
- 候補ウィンドウの位置補正は `ImmSetCandidateWindow` / `ImmSetCompositionWindow` のすべての呼び出しをフックし、ゲーム UI スレッドの 40ms ウィンドウタイマーで IME 位置を更新します。純粋な TSF や自前描画の IME ではシステム座標に従わない場合があります。

## 仕組み

『Hearts of Iron IV』は静的リンクされた SDL2 を使用しており、exe 内に `SDL_IME_SHOW_UI` ヒントが含まれていますが、デフォルトでは無効になっています。無効の場合、SDL2 は組み立て/確定したテキストだけをゲームに送り、システム IME の UI を表示しないため、「ブラインドタッチはできるが候補ウィンドウが見えない」状態になります。

本プロジェクトの `hoi4_ime_ui.dll` は `DllMain` の `DLL_PROCESS_ATTACH` 段階で次を呼び出します：

```c
SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1");
```

`version.dll` はゲーム起動のごく早い段階で `<ゲームフォルダ>\plugins\*.dll` を自動読み込みし、SDL がヒントを読み取るより前に動作します。そのため、この設定は現在の `hoi4.exe` プロセスにのみ適用され、レジストリを変更せず、他のプログラムにも影響しません。

プラグインはゲームウィンドウのハンドルをキャッシュし、ゲームが渡す座標に関係なく `ImmSetCompositionWindow` / `ImmSetCandidateWindow` をラップし、ゲームウィンドウに 40ms の `SetTimer` タイマーを設定して IME の基準位置をマウスに追従させます。

詳細は [docs/TECHNICAL.md](docs/TECHNICAL.md) を参照してください。

## 設定

初回起動時に `plugins\hoi4_ime_ui\config.ini`（UTF-8 BOM 付き）を自動生成します：

```ini
[ime]
; 候補ウィンドウのマウス追従：yes=有効、no=無効（デフォルト yes）
follow_mouse=yes
```

- `yes`：候補ウィンドウのマウス追従を有効にします（デフォルト）；
- `no`：マウス追従のみを無効にし、`SDL_IME_SHOW_UI=1` による候補ウィンドウ表示は維持します；
- 変更後はゲームを再起動してください。ファイル欠落、読み取り失敗、キー不在時は `yes` にフォールバックします。

## パフォーマンスへの影響

- 監視スレッドは 150ms ごと（約 6～7 回/秒）にフォアグラウンドウィンドウを確認し、ゲームウィンドウを検出するとゲーム UI スレッドに 40ms の `WM_TIMER` を設定します（約 25 回/秒）。
- 各コールバックは `GetCursorPos`、`GetClientRect`、`ScreenToClient`、`ImmGetContext/ImmReleaseContext` と座標比較などの軽量なシステム呼び出しのみを行い、マウスが 3 ピクセル以上移動した時だけ `ImmSetCompositionWindow` / `ImmSetCandidateWindow` で位置を更新します。
- 描画・GPU・ファイル I/O・ネットワーク・動的メモリ確保は関与しません。`WM_TIMER` は低優先度メッセージなので、UI スレッドが混んでいても遅延するだけで滞留しません。
- 1 回のコールバックは数マイクロ秒～数十マイクロ秒程度、25 回/秒でもシングルコアの 0.1% 未満であり、フレームレートやゲーム性能への影響は無視できます。不要な場合は `plugins\hoi4_ime_ui\config.ini` で `follow_mouse=no` にして再起動すると、タイマーと座標フックはインストールされません。

## 自己診断ログ

プラグインは読み込み後に次のフォルダを作成し、ログを書き込みます：

```text
<ゲームフォルダ>\plugins\hoi4_ime_ui\hoi4_ime_ui.log
```

ログは UTF-8（BOM 付き）で、起動のたびに上書きされます。`loaded=1`、PID、DLL パス、設定ファイルパス、`config_state=created/loaded/default`、`follow_mouse=yes/no`、`SDL_IME_SHOW_UI` の設定前後の値、`set=OK/FAIL`、`verify=OK/FAIL`、`ime_position=OK/FAIL/DISABLED`、`candidate=1/0`、`composition=1/0`、`status=OK/FAIL` を記録します。`follow_mouse=no` の場合は `ime_position=DISABLED candidate=0 composition=0` になります。

- ログは最新の起動結果のみを保持します；
- ログを書き込めない場合でも環境変数の確認は有効で、プラグイン状態は理由付きで「警告」になります。

## ディレクトリ構成

```text
hoi4-ime-fix/
├─ README.md                      プロジェクト説明（中国語、デフォルト）
├─ README.en.md                   英語版
├─ README.ja.md                   このファイル（日本語）
├─ README.ko.md                   韓国語版
├─ LICENSE                        MIT ライセンス（本プロジェクトのオリジナル部分）
├─ THIRD_PARTY_NOTICES.md         version.dll のサードパーティ声明
├─ CMakeLists.txt                 Windows x64 クロスコンパイル設定
├─ .editorconfig / .gitattributes リポジトリの書式ルール
├─ .github/workflows/release.yml  v* タグでの自動ビルド・リリース
├─ docs/
│  ├─ INSTALL.md                  リリースパッケージのインストール手順
│  └─ TECHNICAL.md                技術詳細
└─ src/
   └─ hoi4_ime_ui.c               プラグインソース（CRT 非依存の最小 DLL）
```

リポジトリは `release/` 内のバイナリを直接管理せず、`v*` タグをプッシュした際に GitHub Actions がビルドして GitHub Releases に公開します。

## インストール

[GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases) から最新の `HOI4-IME-Fix-*.zip` をダウンロードし、ゲームのルートフォルダ（`hoi4.exe` と同じ階層）へ解凍します：

```text
<ゲームフォルダ>\
├─ hoi4.exe
├─ version.dll
└─ plugins\
   └─ hoi4_ime_ui.dll
```

説明：

- `version.dll` は透過的な DLL プロキシローダーで、`<ゲームフォルダ>\plugins\*.dll` を列挙して読み込みます。
- `version.dll` は「钢4性能插件」（HOI4 性能プラグイン）MOD 由来で、DLL プロキシローダーの機能のみを借用してそのまま再配布しています。詳細は [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) を参照してください。
- すでに「钢4性能插件」MOD を導入している場合は、その `version.dll` と `hoi4_perf_accel.dll` を残し、`hoi4_ime_ui.dll` を同じ `plugins` フォルダに入れるだけで共存できます。`version.dll` を上書きする必要はありません。
- `plugins\hoi4_ime_ui` フォルダ（`config.ini` と `hoi4_ime_ui.log` を含む）は起動時に自動で作成されます；
- `hoi4_plugin_doctor.dll` が導入されている場合、エクスポート関数 `Hoi4Plugin_GetStatus` を読み取り、実際の状態を表示します。

完全なパッケージ説明は [docs/INSTALL.md](docs/INSTALL.md) を参照してください。

## ビルド

ソースは純粋な C で CRT 依存がなく（`KERNEL32.dll` のみインポート）、CMake と zig でクロスコンパイルできます：

```bash
printf '#!/bin/sh\nexec zig cc "$@"\n' > zig-cc
chmod +x zig-cc
cmake -S . -B build -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER="$PWD/zig-cc" \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

出力先は `build/plugins/hoi4_ime_ui.dll` です。従来の直接コマンドも使用できます：

```bash
zig cc -target x86_64-windows-gnu -shared -O2 -nostdlib \
  -fno-builtin -Wl,--entry,DllMainCRTStartup -lkernel32 \
  -o hoi4_ime_ui.dll src/hoi4_ime_ui.c
```

## バージョン説明

- 旧リリース（タグ `钢4输入法修复`）は引き続き利用可能です。環境変数のみを設定し、自己診断ログや状態エクスポートはありません；
- v1.1.0 で自己診断ログと `Hoi4Plugin_GetStatus` エクスポートを追加しました；
- v1.1.1 で自己診断ログフォルダを `输入法修复 log` から `hoi4_ime_ui_log` に変更しました；
- 以降のバージョンではリポジトリ規範設定、CMake ビルド、自動リリースを採用し、ソースをより整理された構成にリファクタリングしつつ、中国語のログと状態メッセージを維持しています；
- v1.3.0 で `IMM32` IAT フックにより `(0,0)` 座標をマウス付近へ移動する機能を追加し、ログに `ime_position=OK candidate=1 composition=1`、状態メッセージに「候補框跟随鼠标已启用」を追加しました；
- v1.3.1 でデータフォルダを `hoi4_ime_ui_log` から `hoi4_ime_ui` に改名し、`config.ini` を自動生成、`follow_mouse=yes/no` スイッチ（デフォルト `yes`）を追加しました；
- v1.3.2 でゲーム内で候補ウィンドウが左上に残る問題を修正：`(0,0)` のみを対象にせず、すべての `ImmSetCandidateWindow` / `ImmSetCompositionWindow` 座標を上書きするように変更。ゲーム UI スレッドの 40ms ウィンドウタイマーで組字／候補アンカーをマウス付近に更新し続け、キャッシュしたゲームウィンドウハンドルによりフォアグラウンド変更時も失敗しません。
- v1.3.3 で、画面下端で候補ウィンドウがマウスの上側に反転した後、Y 軸だけが固定されて追従しなくなる（X 軸は追従する）問題を修正：端での回避用予約サイズを 360×110 から 480×160 に拡大し、アンカーとワークエリア下端の間隔を十分に確保することで、搜狗入力方式が内部で「アンカーより上」モードへ切り替わって以降の Y 座標更新を無視する状態を避けます。画面下端・右下角・画面中央へ戻した場合のいずれも X/Y が正常に追従することを実測確認しました。

## サードパーティファイルの声明

リリースパッケージ内の `version.dll` は本プロジェクトのオリジナルではなく、『Hearts of Iron IV』の「钢4性能插件」MOD（HOI4 性能加速プラグイン / `hoi4_perf_accel`）由来です。本プロジェクトはその DLL プロキシローダー機能を借用してそのまま再配布しているだけで、このファイルには MIT License は適用されません。`version.dll` 以外の本リポジトリのソースコード、ドキュメント、`hoi4_ime_ui.dll` はすべて本プロジェクトのオリジナルです。

## ライセンス

本プロジェクトのオリジナル部分は [MIT License](LICENSE) で公開されています。サードパーティ製の `version.dll` は MIT の対象外です。
