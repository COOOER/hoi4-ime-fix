<p align="right">
<a href="README.md">简体中文</a> | <a href="README.en.md">English</a> | <a href="README.ja.md">日本語</a> | <strong>한국어</strong>
</p>

# HOI4 IME 후보 창 수정

『Hearts of Iron IV』(HOI4) 입력기(IME) 후보 창 수정 프로젝트입니다.

작성자: **海藻怡 (Haizaoyi)**

원본 게임에서 중국어 입력을 하면 "입력은 되는데 후보 창이 표시되지 않는" 상태가 되어, 눈으로 보지 않고 타이핑할 수밖에 없습니다. 이 플러그인은 `version.dll` 프록시 로더가 자동으로 불러오며, 하는 일은 단 하나, `hoi4.exe` 프로세스 내에서 `SDL_IME_SHOW_UI=1`을 설정하여 게임에 내장된 SDL2가 시스템 IME 후보 창을 표시하도록 하는 것입니다.

## 실제 효과

- IME 후보 창이 표시되지 않는 문제를 완전히 수정；
- 전체 화면, 테두리 없는 창 모드, 창 모드 모두 사용 가능；
- 마이크로소프트 IME(중국어 병음) 사용 가능；
- 서드파티 IME 사용 가능(실측: 소고우/Sogou만 확인)；
- 입력기를 전환할 때 창이 보입니다.

## 주의사항

- IME 광고나 다른 소프트웨어의 팝업도 함께 표시될 수 있습니다(시스템 IME의 표시이며 게임 자체의 것이 아닙니다).

## 알려진 문제

- `hoi4.exe`는 Windows 전체 화면 최적화(Fullscreen Optimizations)를 사용할 수 없습니다. 사용하면 게임이 설치 폴더의 `version.dll`을 읽지 못합니다.
- 게임 내에서 텍스트 입력 필드가 아니어도 IME 키를 누르면 IME 창이 팝업됩니다.

## 원리

『Hearts of Iron IV』는 정적으로 링크된 SDL2를 사용하며, exe 안에 `SDL_IME_SHOW_UI` 힌트가 포함되어 있지만 기본적으로 꺼져 있습니다. 꺼져 있으면 SDL2는 조합/확정된 텍스트만 게임으로 보내고 시스템 IME UI를 표시하지 않으므로 "눈으로 보지 않고 타이핑은 되지만 후보 창은 보이지 않는" 상태가 됩니다.

본 프로젝트의 `hoi4_ime_ui.dll`은 `DllMain`의 `DLL_PROCESS_ATTACH` 단계에서 다음을 호출합니다:

```c
SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1");
```

`version.dll`은 게임 시작 초기에 `<게임 폴더>\plugins\*.dll`을 자동으로 로드하며, SDL이 힌트를 읽기보다 먼저 동작합니다. 따라서 이 설정은 현재 `hoi4.exe` 프로세스에만 적용되고, 레지스트리를 수정하지 않으며 다른 프로그램에 영향을 주지 않습니다.

자세한 내용은 [docs/TECHNICAL.md](docs/TECHNICAL.md)를 참고하세요.

## 디렉터리 구조

```text
hoi4-ime-fix/
├─ README.md                      프로젝트 설명(중국어, 기본)
├─ README.en.md                   영어판
├─ README.ja.md                   일본어판
├─ README.ko.md                   이 파일(한국어)
├─ LICENSE                        MIT 라이선스(본 프로젝트 오리지널 부분)
├─ THIRD_PARTY_NOTICES.md         version.dll 서드파티 고지
├─ docs/
│  └─ TECHNICAL.md                기술 상세
├─ src/
│  └─ hoi4_ime_ui.c               플러그인 소스(CRT 의존성 없는 최소 DLL)
└─ release/
   ├─ version.dll                 서드파티 DLL 프록시 로더(钢4性能插件 모드 유래)
   ├─ README.txt                  릴리스 패키지 사용 설명
   └─ plugins/
      └─ hoi4_ime_ui.dll          컴파일된 플러그인
```

## 설치

`release/`의 내용을 원래 디렉터리 구조 그대로 게임 루트 폴더(`hoi4.exe`와 같은 위치)에 복사합니다:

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

## 컴파일

소스는 순수 C이며 CRT 의존성이 없습니다(`KERNEL32.dll`의 `DisableThreadLibraryCalls`와 `SetEnvironmentVariableW`만 임포트). zig로 크로스 컴파일할 수 있습니다:

```bash
zig cc -target x86_64-windows-gnu -shared -O2 -nostdlib \
  -Wl,--entry,DllMainCRTStartup -lkernel32 \
  -o hoi4_ime_ui.dll src/hoi4_ime_ui.c
```

## 서드파티 파일 고지

`release/version.dll`은 본 프로젝트의 오리지널이 아니며, 『Hearts of Iron IV』의 「钢4性能插件」 모드(HOI4 성능 가속 플러그인 / `hoi4_perf_accel`)에서 유래했습니다. 본 프로젝트는 해당 DLL 프록시 로더 기능을 빌려 그대로 재배포할 뿐이며, 이 파일에는 MIT License가 적용되지 않습니다. `version.dll`을 제외한 이 저장소의 나머지 소스 코드, 문서, `hoi4_ime_ui.dll`은 모두 본 프로젝트의 오리지널입니다.

## 라이선스

본 프로젝트의 오리지널 부분은 [MIT License](LICENSE)로 공개되어 있습니다. 서드파티 파일 `version.dll`은 MIT 범위에 포함되지 않습니다.
