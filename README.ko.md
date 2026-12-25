<p align="right">
<a href="README.md">简体中文</a> | <a href="README.en.md">English</a> | <a href="README.ja.md">日本語</a> | <strong>한국어</strong>
</p>

# HOI4 IME 후보 창 수정

『Hearts of Iron IV』(HOI4) 입력기(IME) 후보 창 수정 프로젝트입니다.

작성자: **COOOER (海藻怡 / Haizaoyi)**

원본 게임에서 중국어 입력을 하면 "입력은 되는데 후보 창이 표시되지 않는" 상태가 되어, 눈으로 보지 않고 타이핑할 수밖에 없습니다. 이 플러그인은 `version.dll` 프록시 로더가 자동으로 불러오며, `hoi4.exe` 프로세스 내에서 `SDL_IME_SHOW_UI=1`을 설정하여 게임에 내장된 SDL2가 시스템 IME 후보 창을 표시하도록 합니다. 또한 `ImmSetCompositionWindow` / `ImmSetCandidateWindow`에 전달되는 모든 IME 좌표(로딩 중 기록되는 `CFS_FORCE_POSITION (1,1)` 포함)를 후킹하고, 게임 UI 스레드의 40ms 윈도우 타이머로 조합 창/후보 창 위치를 계속 갱신하여 게임 내 텍스트 입력 필드에서도 후보 창이 마우스를 실시간으로 따라가게 하며, 중국어 자가 점검 로그를 기록, 「플러그인 상태」(`hoi4_plugin_doctor`)에서 실제 로드 상태를 확인할 수 있습니다.

## 실제 효과

- IME 후보 창이 표시되지 않는 문제를 완전히 수정；
- 후보 창이 마우스 근처를 따라 표시(메인 메뉴와 게임 내 텍스트 입력 필드 모두 실시간 적용, 더 이상 왼쪽 위 `0,0`에 고정되지 않음)；
- 전체 화면, 테두리 없는 창 모드, 창 모드 모두 사용 가능；
- 마이크로소프트 IME(중국어 병음) 및 서드파티 IME 사용 가능(실측: 마이크로소프트 IME와 소고우/Sogou 모두 마우스 추적 확인)；
- 입력기를 전환할 때 창이 보입니다；
- 시작 후 자가 점검 로그를 기록하여 플러그인 로드와 환경 변수 적용 여부를 확인；
- `hoi4_plugin_doctor.dll`(플러그인 상태)와 함께 사용하면 「정상」으로 표시됩니다；
- 마우스 추적 훅이 활성화되면 로그에 `ime_position=OK candidate=1 composition=1`을 기록합니다.

## 주의사항

- IME 광고나 다른 소프트웨어의 팝업도 함께 표시될 수 있습니다(시스템 IME의 표시이며 게임 자체의 것이 아닙니다).

## 알려진 문제

- `hoi4.exe`는 Windows 전체 화면 최적화(Fullscreen Optimizations)를 사용할 수 없습니다. 사용하면 게임이 설치 폴더의 `version.dll`을 읽지 못합니다.
- 게임 내에서 텍스트 입력 필드가 아니어도 IME 키를 누르면 IME 창이 팝업됩니다.
- 후보 창 위치 보정은 모든 `ImmSetCandidateWindow` / `ImmSetCompositionWindow` 호출을 후킹하고 게임 UI 스레드의 40ms 윈도우 타이머로 IME 위치를 갱신합니다. 일부 순수 TSF 또는 자체 그리기 IME는 시스템 후보 위치를 따르지 않을 수 있습니다.

## 원리

『Hearts of Iron IV』는 정적으로 링크된 SDL2를 사용하며, exe 안에 `SDL_IME_SHOW_UI` 힌트가 포함되어 있지만 기본적으로 꺼져 있습니다. 꺼져 있으면 SDL2는 조합/확정된 텍스트만 게임으로 보내고 시스템 IME UI를 표시하지 않으므로 "눈으로 보지 않고 타이핑은 되지만 후보 창은 보이지 않는" 상태가 됩니다.

본 프로젝트의 `hoi4_ime_ui.dll`은 `DllMain`의 `DLL_PROCESS_ATTACH` 단계에서 다음을 호출합니다:

```c
SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1");
```

`version.dll`은 게임 시작 초기에 `<게임 폴더>\plugins\*.dll`을 자동으로 로드하며, SDL이 힌트를 읽기보다 먼저 동작합니다. 따라서 이 설정은 현재 `hoi4.exe` 프로세스에만 적용되고, 레지스트리를 수정하지 않으며 다른 프로그램에 영향을 주지 않습니다.

플러그인은 게임 창 핸들을 캐시하고, 게임이 전달하는 좌표와 관계없이 `ImmSetCompositionWindow` / `ImmSetCandidateWindow`를 래핑하며, 게임 창에 40ms `SetTimer` 타이머를 설정해 IME 기준 위치가 마우스를 계속 따라가도록 합니다.

자세한 내용은 [docs/TECHNICAL.md](docs/TECHNICAL.md)를 참고하세요.

## 설정

첫 실행 시 `plugins\hoi4_ime_ui\config.ini`(UTF-8 BOM 포함)를 자동 생성합니다:

```ini
[ime]
; 후보 창 마우스 추적: yes=사용, no=사용 안 함 (기본 yes)
follow_mouse=yes
```

- `yes`: 후보 창 마우스 추적 사용(기본값);
- `no`: 마우스 추적만 끄고 `SDL_IME_SHOW_UI=1`의 후보 창 표시는 유지;
- 수정 후 게임을 재시작하세요. 파일 누락, 읽기 실패, 키 없음 시 기본값 `yes`로 동작합니다.

## 성능 영향

- 감시 스레드는 150ms마다(약 6~7회/초) 전경 창을 확인하고, 게임 창을 찾으면 게임 UI 스레드에 40ms `WM_TIMER`를 설정합니다(약 25회/초).
- 각 콜백은 `GetCursorPos`, `GetClientRect`, `ScreenToClient`, `ImmGetContext/ImmReleaseContext`와 좌표 비교 등 가벼운 시스템 호출만 수행하며, 마우스가 3픽셀 이상 이동할 때만 `ImmSetCompositionWindow` / `ImmSetCandidateWindow`로 위치를 갱신합니다.
- 렌더링, GPU, 파일 I/O, 네트워크, 동적 메모리 할당은 관여하지 않습니다. `WM_TIMER`는 낮은 우선순위 메시지라 UI 스레드가 바쁠 때 지연될 뿐 쌓이지 않습니다.
- 콜백 1회당 몇 마이크로초~수십 마이크로초 수준이며, 초당 25회도 단일 코어의 0.1% 미만이라 프레임률과 게임 성능에 대한 영향은 무시할 수 있습니다. 필요 없다면 `plugins\hoi4_ime_ui\config.ini`에서 `follow_mouse=no`로 설정하고 재시작하면 타이머와 좌표 훅이 설치되지 않습니다.

## 자가 점검 로그

플러그인은 로드된 후 다음 폴더를 만들고 로그를 기록합니다:

```text
<게임 폴더>\plugins\hoi4_ime_ui\hoi4_ime_ui.log
```

로그는 UTF-8(BOM 포함)이며 시작할 때마다 덮어씁니다. `loaded=1`, PID, DLL 경로, 설정 파일 경로, `config_state=created/loaded/default`, `follow_mouse=yes/no`, `SDL_IME_SHOW_UI` 설정 전후 값, `set=OK/FAIL`, `verify=OK/FAIL`, `ime_position=OK/FAIL/DISABLED`, `candidate=1/0`, `composition=1/0`, `status=OK/FAIL`을 기록합니다. `follow_mouse=no`이면 `ime_position=DISABLED candidate=0 composition=0`을 기록합니다.

- 로그는 가장 최근 시작 결과만 보관합니다；
- 로그를 쓸 수 없어도 환경 변수 확인은 유효하며, 플러그인 상태는 원인과 함께 「경고」로 표시됩니다.

## 디렉터리 구조

```text
hoi4-ime-fix/
├─ README.md                      프로젝트 설명(중국어, 기본)
├─ README.en.md                   영어판
├─ README.ja.md                   일본어판
├─ README.ko.md                   이 파일(한국어)
├─ LICENSE                        MIT 라이선스(본 프로젝트 오리지널 부분)
├─ THIRD_PARTY_NOTICES.md         version.dll 서드파티 고지
├─ CMakeLists.txt                 Windows x64 크로스 컴파일 설정
├─ .editorconfig / .gitattributes 저장소 서식 규칙
├─ .github/workflows/release.yml  v* 태그 자동 빌드 및 릴리스
├─ docs/
│  ├─ INSTALL.md                  릴리스 패키지 설치 안내
│  └─ TECHNICAL.md                기술 상세
└─ src/
   └─ hoi4_ime_ui.c               플러그인 소스(CRT 의존성 없는 최소 DLL)
```

저장소는 더 이상 `release/` 아래의 바이너리 파일을 직접 추적하지 않으며, `v*` 태그를 푸시하면 GitHub Actions가 빌드하여 GitHub Releases에 게시합니다.

## 설치

[GitHub Releases](https://github.com/COOOER/hoi4-ime-fix/releases)에서 최신 `HOI4-IME-Fix-*.zip`을 다운로드하여 게임 루트 폴더(`hoi4.exe`와 같은 위치)에 압축을 풉니다:

```text
<게임 폴더>\
├─ hoi4.exe
├─ version.dll
└─ plugins\
   └─ hoi4_ime_ui.dll
```

설명:

- `version.dll`은 투명한 DLL 프록시 로더로, `<게임 폴더>\plugins\*.dll`을 열거하여 로드합니다.
- `version.dll`은 「钢4性能插件」(HOI4 성능 플러그인) 모드에서 가져온 것으로, DLL 프록시 로더 기능만 빌려 그대로 재배포합니다. 자세한 내용은 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)를 참고하세요.
- 이미 「钢4性能插件」 모드를 설치했다면 해당 `version.dll`과 `hoi4_perf_accel.dll`을 유지하고, `hoi4_ime_ui.dll`을 같은 `plugins` 폴더에 넣기만 하면 공존합니다. `version.dll`을 덮어쓸 필요는 없습니다.
- `plugins\hoi4_ime_ui` 폴더(`config.ini`, `hoi4_ime_ui.log` 포함)는 시작 시 자동으로 생성됩니다；
- `hoi4_plugin_doctor.dll`이 설치되어 있으면 내보낸 `Hoi4Plugin_GetStatus` 함수를 읽어 실제 상태를 표시합니다.

전체 패키지 안내는 [docs/INSTALL.md](docs/INSTALL.md)를 참고하세요.

## 컴파일

소스는 순수 C이며 CRT 의존성이 없습니다(`KERNEL32.dll`만 임포트). CMake와 zig로 크로스 컴파일할 수 있습니다:

```bash
printf '#!/bin/sh\nexec zig cc "$@"\n' > zig-cc
chmod +x zig-cc
cmake -S . -B build -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER="$PWD/zig-cc" \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

출력 위치: `build/plugins/hoi4_ime_ui.dll`. 기존 직접 명령도 사용할 수 있습니다:

```bash
zig cc -target x86_64-windows-gnu -shared -O2 -nostdlib \
  -fno-builtin -Wl,--entry,DllMainCRTStartup -lkernel32 \
  -o hoi4_ime_ui.dll src/hoi4_ime_ui.c
```

## 버전 안내

- 구버전 릴리스(태그 `钢4输入法修复`)는 계속 제공됩니다. 환경 변수만 설정하며 자가 점검 로그와 상태 내보내기 기능은 없습니다；
- v1.1.0에서 자가 점검 로그와 `Hoi4Plugin_GetStatus` 내보내기를 추가했습니다；
- v1.1.1에서 자가 점검 로그 폴더를 `输入法修复 log`에서 `hoi4_ime_ui_log`로 변경했습니다；
- 이후 버전은 저장소 규범 설정, CMake 빌드, 자동 릴리스를 도입하고 소스를 더 명확한 모듈 구조로 리팩터링하면서 중국어 로그와 상태 문구를 유지합니다；
- v1.3.0에서 `IMM32` IAT 훅으로 `(0,0)` 좌표를 마우스 근처로 이동하는 기능을 추가하고, 로그에 `ime_position=OK candidate=1 composition=1`, 상태 문구에 「候选框跟随鼠标已启用」를 추가했습니다；
- v1.3.1에서 데이터 폴더를 `hoi4_ime_ui_log`에서 `hoi4_ime_ui`로 변경하고 `config.ini`를 자동 생성하며, `follow_mouse=yes/no` 스위치(기본 `yes`)를 추가했습니다.
- v1.3.2에서 게임 내 후보 창이 왼쪽 위에 남는 문제를 수정: 더 이상 `(0,0)`만 가로채지 않고 모든 `ImmSetCandidateWindow` / `ImmSetCompositionWindow` 좌표를 덮어쓰며, 게임 UI 스레드의 40ms 윈도우 타이머로 조합/후보 앵커를 마우스 근처로 계속 갱신하고 캐시된 게임 창 핸들로 포그라운드가 바뀌어도 실패하지 않습니다.
- v1.3.3에서 화면 하단 가장자리에서 후보 창이 마우스 위로 뒤집힌 뒤 Y축만 고정되어 따라오지 않고 X축만 따라오는 문제를 수정: 가장자리 회피 예약 영역을 360×110에서 480×160으로 늘려 앵커와 작업 영역 하단 사이에 충분한 여유를 두어, 搜狗 입력기가 내부적으로 "앵커 위" 모드로 전환한 뒤 이후 Y 좌표 갱신을 무시하는 상태를 피하도록 했습니다. 화면 하단, 오른쪽 아래 모서리, 다시 화면 중앙으로 이동하는 경우 모두 X/Y가 정상 추종함을 실측 확인했습니다.

## 서드파티 파일 고지

릴리스 패키지의 `version.dll`은 본 프로젝트의 오리지널이 아니며, 『Hearts of Iron IV』의 「钢4性能插件」 모드(HOI4 성능 가속 플러그인 / `hoi4_perf_accel`)에서 유래했습니다. 본 프로젝트는 해당 DLL 프록시 로더 기능을 빌려 그대로 재배포할 뿐이며, 이 파일에는 MIT License가 적용되지 않습니다. `version.dll`을 제외한 이 저장소의 나머지 소스 코드, 문서, `hoi4_ime_ui.dll`은 모두 본 프로젝트의 오리지널입니다.

## 라이선스

본 프로젝트의 오리지널 부분은 [MIT License](LICENSE)로 공개되어 있습니다. 서드파티 파일 `version.dll`은 MIT 범위에 포함되지 않습니다.
