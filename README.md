# GD Replay Studio (Geode 모드 + 리플레이 관리 UI)

지오메트리 대쉬 **Geode(v6.1.0 / GD 2.2091 최신 버전)** 기반 인게임 리플레이 녹화/재생 모드와, 저장된 `.gdrep.json` 리플레이 파일을 분석·편집할 수 있는 웹 UI 앱입니다.

---

## 프로젝트 구성

- `gd-replay-mod/` : Geode C++ 인게임 리플레이 모드 소스 코드
- `replay-manager-ui/` : 리플레이 타임라인 시각화 및 편집 웹 UI 앱

---

## 1. 리플레이 관리 UI 앱 바로 실행하기

1. `replay-manager-ui\실행하기.bat` 파일을 더블클릭합니다.
2. 브라우저가 열리면 **샘플 리플레이 열기**를 눌러 타임라인, 궤적, 입력 테이블, 틱 오프셋 편집 기능을 바로 체험할 수 있습니다.
3. 인게임 모드에서 저장한 `.gdrep.json` 파일을 드래그 앤 드롭하면 실제 플레이 데이터를 분석하고 수정할 수 있습니다.

---

## 2. Geode 인게임 모드 빌드 및 설치 방법 (Windows)

현재 PC에 Geode 개발 도구(SDK, C++ 컴파일러)가 없다면 아래 순서대로 1회만 설정하면 됩니다.

### 1) Visual Studio Build Tools 설치
1. [Visual Studio 다운로드 페이지](https://visualstudio.microsoft.com/ko/downloads/)에서 **Build Tools for Visual Studio** 또는 **Community** 버전을 설치합니다.
2. 설치 항목(워크로드)에서 **"C++를 사용한 데스크톱 개발"**을 체크하고 설치합니다.

### 2) Geode CLI & Geode SDK 설치
1. [Geode CLI 공식 릴리스](https://github.com/geode-sdk/cli/releases)에서 Windows용 인스톨러를 받아 설치합니다.
2. PowerShell을 열고 아래 명령어로 Geode SDK를 내려받습니다:
   ```powershell
   geode sdk install
   geode sdk install-binaries
   ```

### 3) 모드 빌드하기
1. `gd-replay-mod\build_mod.bat`을 더블클릭하거나 PowerShell에서 아래를 실행합니다:
   ```powershell
   cd gd-replay-mod
   geode build
   ```
2. 빌드가 성공하면 생성된 `chae.gd-replay-studio.geode` 파일을 지오메트리 대쉬 설치 폴더 내 `geode\mods\`에 넣습니다. (`geode build`가 자동으로 설치 경로에 복사해 주기도 합니다.)

---

## 3. 인게임 사용법 & 단축키

- **일시정지 메뉴(PauseLayer)**의 **Replay** 버튼 클릭 또는 **F9** : GD Replay Studio 팝업 열기
- **F10** : 녹화 시작 / 중지 (`REC [입력수]` HUD 표시)
- **F11** : 불러온(또는 방금 녹화한) 리플레이 재생 / 중지 (`PLAY [T:틱]` HUD 표시)
- **연습 모드(Practice Mode)** : 체크포인트를 저장하고 되돌아가면 녹화 중인 입력도 체크포인트 시점으로 깔끔하게 복원됩니다.
- **리플레이 파일 저장 위치** :
  `%LOCALAPPDATA%\GeometryDash\geode\mods\chae.gd-replay-studio\replays\`
