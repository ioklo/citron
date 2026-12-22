# 이전 ProjectGenerator 설계 보관본

2026-12-22 · 아래는 VS와 Xcode 양쪽을 생성하던 설계의 마지막 상태다. [새 합의와 12번 이행 순서](../wiki/process/project-generator.md)를 우선한다. 이전 인수인계의 물리적 파일 재배치와 기존 VS 프로젝트 삭제 계획은 폐기했다.

Windows에서 공용 전달 헤더 181개와 직접 관리하는 Config 14개를 적용한 뒤 기존·신규 VS 경로에서 각각 16개 프로젝트를 빌드하고 TextAnalysis.Tests 130개를 통과했다. 신규 CitronPP 3개와 생성기 테스트도 통과했다. Xcode 파일 참조 488개의 경로와 ID를 확인했다. 이 마지막 변경 이후 Mac 실제 빌드는 미검증이다.

---

# Citron 프로젝트 생성과 빌드 설계

2026-12-20 합의안 · 2026-12-21 VS·Xcode 1차 구현 · 괄호 안 번호는 최초 검토 목록의 항목이다.

**`pg/`에는 프로젝트를 만드는 도구를, `proj/`에는 그 도구가 만든 Visual Studio와 Xcode 프로젝트 및 IDE별 설정을 둔다.** 두 IDE는 같은 C++ 소스와 프로젝트 정의를 사용한다. 새로 clone한 개발자는 의존성을 설치한 뒤 바로 IDE에서 빌드할 수 있어야 한다. 이를 위해 IDE 프로젝트, Config 헤더, 전달 헤더를 소스와 함께 커밋한다.

이 문서는 이행 후의 목표를 설명한다. 현재는 기존 빌드 경로와 새 `proj/vs/`, `proj/xcode/`가 공존한다. 공개 헤더에는 `// @public`을 적용했고 파일 위치는 유지했다. 파일 재배치는 아직 진행하지 않았다. [Mac 구현과 검증 결과](2026-12-21-project-generator-xcode.md) [Mac 인수인계와 Windows 검증 결과](2026-12-21-project-generator-mac-handoff.md)

**현재 지원 범위** — 컴파일러 라이브러리는 Shared만 지원한다. 공용 전달 헤더와 소스 Config를 적용했고 기존 `--static` 옵션을 제거했다. 이행 중에는 소스 Config가 기존 VS와 CMake의 export 매크로도 인식한다.

## 1. 저장소 배치 (1~4, 19~24, 37)

아래는 Infra를 예로 든 목표 구조다. 중복되는 프로젝트와 파일은 일부만 표시했다.

```text
citron/
├── pg/                           ProjectGenerator 자체를 직접 관리
│   ├── ProjectGenerator.cpp
│   ├── ProjectGenerator.vcxproj
│   └── ProjectGenerator.xcodeproj/
├── src/                          Citron 솔루션의 소스
│   ├── Infra/
│   │   ├── InfraConfig.h
│   │   └── 01_Utility/
│   │       ├── Expected.h
│   │       └── Expected.cpp
│   └── Tools/SyntaxPrinter/
├── pp/                           CitronPP 솔루션의 소스
│   ├── CodeGenerator/
│   ├── TestGenerator/
│   └── DocUpdater/
├── proj/
│   ├── forwarding-headers/_Infra/Infra/
│   │   ├── Expected.h
│   │   └── InfraConfig.h
│   ├── vs/
│   │   ├── Citron.slnx
│   │   ├── CitronPP.slnx
│   │   ├── Infra.vcxproj
│   │   ├── Infra.vcxproj.filters
│   │   └── Common.props
│   └── xcode/
│       ├── Citron.xcworkspace/
│       ├── Citron.xcodeproj/
│       ├── CitronPP.xcodeproj/
│       └── Common.xcconfig
├── vcpkg.json
├── vcpkg-configuration.json
├── vcpkg_installed/              외부 라이브러리 설치 결과
└── build/                        Citron 빌드 산출물
```

ProjectGenerator는 C++ 표준 라이브러리만 사용한다. 자체 프로젝트 파일은 사람이 관리한다. 자기 자신을 생성 대상에 넣지 않으므로 생성기의 소스 구성이 바뀌어도 독립적으로 빌드할 수 있다. 별도 Bootstrap 스크립트는 두지 않는다.

### 프로젝트를 등록하는 기준

- Generator 코드에 솔루션, 프로젝트 이름과 루트 경로, 종류, 표시 순서, 직접 의존성 및 외부 라이브러리를 명시한다. IDE의 표시 순서와 의존성에 따른 빌드 순서는 구분한다.
- `src/`와 `pp/` 아래에서 등록된 루트까지의 중간 디렉토리는 허용한다. 예를 들어 `src/Tools/SyntaxPrinter/`를 등록하면 `Tools/` 자체는 프로젝트가 아니다. 루트 내부도 아니고 등록 경로의 조상도 아닌 디렉토리는 오류다.
- 루트 안에서는 하위 디렉토리를 자유롭게 구성한다. Generator가 재귀적으로 파일을 수집한다. 기능별로 헤더와 구현을 나란히 두고 실제 디렉토리 이름에 `01_`, `02_` 등을 붙여 정렬한다.
- 한 프로젝트 안의 파일명은 확장자를 포함해 대소문자를 무시하고 비교한다. `A.h`와 `A.cpp`는 공존할 수 있다. 다른 폴더에 있는 `A.h`와 `a.h`는 충돌하며 같은 규칙을 `.cpp`에도 적용한다.

## 2. 헤더 공개와 참조 (5~18)

헤더 첫 줄이 `// @public`이면 공개한다. 표시는 `#pragma once` 앞에 둔다. Config 헤더와 `.g.h`도 같은 규칙을 따른다. 공개 여부를 관리하는 별도 파일 목록은 두지 않는다.

```cpp
// @public
#pragma once

#include "Infra/InfraConfig.h"
#include "Infra/Ref.h"
#include <string>
```

### include 표기

| 참조하는 파일 | 같은 프로젝트의 공개 헤더 | 같은 프로젝트의 비공개 헤더 | 직접 의존하는 다른 프로젝트의 공개 헤더 |
|---|---|---|---|
| .cpp 또는 비공개 헤더 | `"A.h"` | `"Helper.h"` | `"Infra/Expected.h"` |
| 공개 헤더 (예시 프로젝트 RSymbol) | `"RSymbol/A.h"` | 금지 | `"Infra/Expected.h"` |

Citron 내부 참조에는 큰따옴표를, 표준 및 외부 라이브러리에는 `<vector>`, `<gtest/gtest.h>`처럼 꺾쇠를 쓴다. 공개 헤더끼리는 같은 디렉토리에 있어도 컴포넌트명을 쓴다. 소비 프로젝트에서 중첩된 include를 해석할 때도 같은 원본을 찾기 위해서다. 내부 폴더 이름과 정렬 번호는 공개 경로에 넣지 않는다.

### 검색 경로와 의존성

1. 프로젝트 자체 루트와 모든 하위 디렉토리를 내부 검색 경로에 추가한다.
2. 자기 자신과 직접 의존하는 프로젝트의 공개 검색 루트를 추가한다. 예를 들어 Infra의 검색 루트는 두 IDE 모두 `proj/forwarding-headers/_Infra/`다. 상위 디렉토리 전체나 다른 프로젝트의 소스 디렉토리를 노출하지 않는다.
3. include 의존성은 전이하지 않으며 Public/Private으로 나누지 않는다. `NSymbol/NFactory.cpp`가 `RSymbol/RFactory.h`를 읽고 그 헤더가 `Infra/Ref.h`를 읽는다면 NSymbol이 RSymbol과 Infra를 모두 선언한다. 빌드 선후 관계와 정적 라이브러리의 최종 링크는 별개다.

Generator는 소스의 `#include` 지시문을 분석하지 않는다. 컴파일러가 찾을 수 없는 헤더는 진단하지만, 원본 옆의 비공개 헤더나 우연히 이름이 같은 파일이 검색되면 규약 위반을 놓칠 수 있다.

### 전달 헤더가 원본을 찾는 방식

`proj/forwarding-headers/_<프로젝트>/<프로젝트>/<파일명>`에 원본을 상대 경로로 include하는 파일을 생성한다. 두 IDE가 공유하는 내부 빌드용 경로다. 첫 번째 `_Infra`는 검색 루트이고 두 번째 `Infra`는 소스에서 사용하는 이름이다.

예를 들어 `proj/forwarding-headers/_Infra/Infra/Expected.h`의 내용은 다음 한 줄이다.

```cpp
#include "../../../../src/Infra/01_Utility/Expected.h"
```

원본 내용을 바꾸면 다음 컴파일부터 반영된다. 빌드 도중 헤더를 복사하거나 동기화하지 않는다. 전달 헤더에는 읽기 전용 속성을 부여하지 않는다. 원본이 이동해도 공개 이름이 같으면 전달 경로만 갱신하면 된다.

설치할 때는 별도 절차로 `include/Infra/Expected.h`에 원본을 배치하고 같은 빌드에 사용한 Config 헤더를 함께 배포한다. 설치된 헤더에서 개발 머신의 소스 트리를 참조할 필요가 없어야 한다.

## 3. IDE 프로젝트와 설정 (22, 26~30)

| 구성 단위 | Visual Studio | Xcode |
|---|---|---|
| 전체 작업 환경 | 솔루션별로 열기 | `Citron.xcworkspace`에 두 프로젝트 포함 |
| src / pp | `Citron.slnx` / `CitronPP.slnx` | `Citron.xcodeproj` / `CitronPP.xcodeproj` |
| 개별 컴포넌트 | 프로젝트별 `.vcxproj` | 해당 솔루션의 Xcode 프로젝트 안에 Target 하나 |
| 프로젝트 묶음과 소스 폴더 | Solution Folder와 `.vcxproj.filters` | Group |
| 직접 관리하는 공통 설정 | `proj/vs/Common.props` | `proj/xcode/Common.xcconfig` |

Visual Studio의 솔루션과 프로젝트, 필터 파일은 모두 `proj/vs/` 바로 아래에 둔다. 두 IDE의 공통 설정 파일에는 각 도구의 컴파일러 옵션과 공통 경로 규칙을 둔다. Generator는 이 파일들을 참조하고 프로젝트별 소스 목록, 검색 경로, 정의와 의존성을 생성한다. 호스트 OS가 출력 가능한 IDE를 제한하지 않는다.

### ID와 사용자 설정

- 객체 종류와 논리적인 이름을 입력으로 매번 동일한 ID를 계산한다. OS, 절대 경로, 파일 탐색 순서에 의존하지 않는다. ID 목록을 따로 저장하거나 기존 프로젝트 파일에서 읽지 않는다. 서로 다른 객체의 ID가 충돌하면 오류를 낸다.
- Visual Studio의 기존 프로젝트 GUID는 이행 시 한 번 교체한다. 솔루션과 프로젝트 간 참조는 같은 GUID를 사용한다. 필터의 선택적 GUID는 생략한다.
- Xcode의 파일 참조 ID는 프로젝트명과 파일명으로 정해 프로젝트 내부 이동 시 유지한다. 빌드 참여 객체는 참조 객체와 구분하며 Target과 빌드 단계도 입력에 넣는다.
- Generator는 관리하는 파일만 갱신·삭제하고 내용이 같으면 다시 쓰지 않는다. 프로젝트 패키지나 디렉토리 전체를 지우지 않는다. 개인 설정은 유지하며 최초 이행 시 자동 이관하지 않는다.

## 4. 라이브러리와 외부 의존성 (31~32)

### Citron 라이브러리

**컴파일러 라이브러리는 현재 Shared만 지원한다.** Citron 프로그램용 RuntimeLibrary의 별도 정적 라이브러리 구성은 유지한다.

기존 `src/`의 `*Config.h` 원본을 직접 관리한다. IDE, 플랫폼, 빌드 구성에 따라 파일을 다시 생성하지 않는다. 첫 줄에 `// @public`을 두고 일반 공개 헤더와 동일하게 전달 헤더만 생성한다. 별도 `config-headers/` 디렉토리는 두지 않는다.

Shared에서는 생산자에만 `CITRON_<컴포넌트명 대문자>_EXPORTS`를 정의한다. 예를 들어 Infra를 빌드할 때만 `CITRON_INFRA_EXPORTS`를 설정한다. 같은 `InfraConfig.h`에서 플랫폼과 이 정의에 따라 `INFRA_API`의 export/import를 결정한다.

#### Static 지원 보류

현재 사용처가 없어 새 Config 방식에서 Static 지원은 구현하지 않는다. 기존 Static 검증 결과는 이전 생성 방식에 해당한다. Static이 다시 필요해지면 다음 규칙을 적용한다.

- 생산자와 소비자 모두 `CITRON_STATIC`을 정의한다. 저장소 내부에서는 ProjectGenerator가 관련 타깃에 설정하고 외부 소비자는 자신의 빌드 설정에 추가한다.
- Config 헤더는 `CITRON_STATIC`을 먼저 검사해 `INFRA_API` 같은 API 매크로를 빈 값으로 정의한다. 빌드 방식에 따라 헤더를 교체하지 않는다.
- 최종 실행 파일의 전이 링크 의존성과 Citron 공유 라이브러리 의존성 부재를 검증한다.

### vcpkg와 IDE별 설정

생성된 Citron과 CitronPP 프로젝트는 루트의 `vcpkg.json`과 `vcpkg-configuration.json`을 공유한다. 직접 의존성은 `icu`, `boost-algorithm`, `gtest`다. 설치 결과는 `vcpkg_installed/<triplet>/`에 두어 `build/`를 정리해도 남도록 한다.

설치와 갱신은 수동으로 실행한다. ProjectGenerator와 IDE 빌드는 설치를 실행하지 않는다. MSBuild에서도 자동 설치를 끈다. 패키지 검색 경로와 triplet은 선택한 빌드 대상으로 결정한다.

| IDE | 빌드 대상 | triplet |
|---|---|---|
| Visual Studio | x64 | `x64-windows` |
| Visual Studio | ARM64 | `arm64-windows` |
| Xcode | x86_64 | `x64-osx` |
| Xcode | arm64 | `arm64-osx` |

프로젝트별 외부 의존성은 Generator에 선언한다. 각 의존성의 검색 경로, 컴파일 및 링크 옵션은 IDE별 `.props`와 `.xcconfig`에 분리하고 해당 프로젝트가 참조하도록 한다.

| 의존성 | 현재 사용처 |
|---|---|
| ICU | TextAnalysis |
| Boost.Algorithm | DocUpdater, TestGenerator |
| GoogleTest | Builder.Tests, TextAnalysis.Tests, QEvaluator.Tests, EvalTests |
| LLVM | QlTranslator |

LLVM은 별도 설치하며 버전을 고정하지 않는다. 설치 경로와 LLVM의 Static/Shared 링크 방식은 `proj/vs/LLVM.local.props` 또는 `proj/xcode/LLVM.local.xcconfig`에서 지정한다. LLVM과 로컬 설정이 없어도 QlTranslator를 제외한 나머지 프로젝트는 빌드할 수 있어야 한다.

## 5. 개발 흐름과 생성물 관리 (16~18, 23~25, 33~37)

### 처음 빌드할 때

1. 저장소를 clone하고 루트에서 대상별 외부 의존성을 설치한다. 예를 들어 Apple Silicon에서는 `vcpkg install --triplet arm64-osx`를 실행한다.
2. Windows에서는 `proj/vs/Citron.slnx` 또는 `proj/vs/CitronPP.slnx`, macOS에서는 `proj/xcode/Citron.xcworkspace`를 연다. Xcode 프로젝트를 개별적으로 열어도 된다.
3. 대상 아키텍처와 Debug 또는 Release를 선택해 빌드한다. QlTranslator가 필요한 경우에만 LLVM을 별도 구성한다.

출력 루트는 `build/<triplet>-<소문자 구성명>/`이다. 같은 빌드 대상에서 src와 pp의 최종 산출물은 공용 `bin/`에, 중간 산출물은 프로젝트별 `obj/<ProjectName>/`에 둔다.

```text
build/arm64-osx-debug/
├── bin/
│   ├── libInfra.dylib
│   ├── EvalTests
│   └── TestGenerator
└── obj/
    ├── Infra/
    ├── EvalTests/
    └── TestGenerator/
```

### 변경할 때 어떤 도구를 실행하는가

세 도구는 독립적으로 수동 실행한다. 서로 자동으로 호출하지 않는다. ProjectGenerator는 `pg/`의 자체 프로젝트에서, 나머지 두 도구는 CitronPP에서 빌드한다.

| 변경 | 필요한 작업 |
|---|---|
| 기존 .cpp 또는 헤더의 본문만 수정 | IDE에서 빌드 |
| 소스 추가·삭제·이동·이름 변경, 공개 여부 변경 | ProjectGenerator 실행. 사라진 공개 헤더의 전달 파일도 제거 |
| 프로젝트 구성, 의존성, 라이브러리 종류 변경 | ProjectGenerator 실행 후 양쪽 IDE의 변경 결과 확인 |
| Syntax, Visitor 등의 생성 규칙 변경 | CodeGenerator 실행 |
| 테스트 입력 데이터 변경 | TestGenerator 실행 |
| 위 두 도구의 출력 파일 목록·경로·공개 여부 변경 | 해당 도구 실행 후 ProjectGenerator 별도 실행 |
| 외부 패키지 목록 변경 | 대상 triplet에 대해 vcpkg 수동 갱신. 프로젝트의 의존성 선언도 변경했다면 ProjectGenerator 실행 |
| ProjectGenerator 자체 소스 구성 변경 | `pg/` 안의 두 IDE 프로젝트를 직접 갱신 |

### Git 관리 범위

| 대상 | 관리 방법 |
|---|---|
| `src/`, `pp/`의 소스, `pg/`의 소스와 자체 프로젝트, 루트 manifest, 공통 및 외부 의존성 설정 | 직접 관리하고 커밋 |
| `proj/`의 생성된 솔루션·프로젝트·필터·워크스페이스와 공용 `forwarding-headers/` | ProjectGenerator 결과를 검토하고 함께 커밋 |
| 소스 트리의 `.g.h`, `.g.cpp` | 생성 도구 또는 입력을 고친 뒤 다시 생성하여 커밋 |
| `build/`, `vcpkg_installed/`, `.vs/`, `*.vcxproj.user`, `xcuserdata/`, LLVM 로컬 설정 | Git에서 제외 |

### 테스트 실행

기존 GoogleTest 실행 파일 네 개를 유지한다. Visual Studio에서는 Test Explorer를 사용한다. Xcode에서는 실행 파일별 Run Scheme으로 실행·디버깅한다. 개별 테스트는 실행 인자에 `--gtest_filter=Suite.Case`를 지정한다. 두 플랫폼 모두 CLI에서 같은 실행 파일을 직접 사용할 수 있다. XCTest 어댑터를 통한 Test Navigator 연동은 후속 작업이다.

## 6. 이행 기준과 미검증 사항 (38~39)

**기존 `.vcxproj`를 마이그레이션 기준으로 삼는다.** 현재 소스 목록, 프로젝트 참조와 플랫폼별 설정을 대조하고 기존 기능을 모두 대체한 뒤 CMake를 제거한다. 이행 중에는 기존 빌드 경로를 유지한다.

다음은 구현 시 검증할 사항이다. 세부 구현 방식은 아직 정하지 않았다.

- **입력 목록** — 기존 프로젝트와 디스크의 누락·중복을 대조한다. 예를 들어 `RSymbol/Public/RSymbol/RStructDecl.cpp`는 기존 vcxproj에 있지만 CMake 소스 목록에는 없다. 기존 로컬 빌드 디렉토리가 미등록 경로 검사와 충돌하는지도 확인한다.
- **헤더 이행** — 기존 공개 헤더, Config 헤더, CodeGenerator가 내보내는 헤더의 공개 표시와 중첩 include를 점검한다. 양쪽 IDE에서 원본 편집 후 증분 빌드, 정의로 이동, 이동·삭제 후 재생성을 확인한다.
- **재현성** — 같은 입력으로 두 번 생성해 Git 차이가 없는지, 다른 OS에서 같은 결과가 나오는지, 개인 설정이 유지되는지 확인한다.
- **빌드와 링크** — Shared 실행 시 DLL과 dylib를 찾을 수 있는지 확인한다. LLVM 미설치 환경과 설치 환경을 나눠 시험한다. 기존 QlTranslator의 누락된 `NSymbol/NFuncDecl.h` 참조와 ARM64 설정의 x64 절대 경로도 정리해야 한다.
- **테스트와 설치** — 네 GoogleTest 실행 파일을 두 IDE에서 검증한다. 설치 절차를 구현할 때는 소스 트리 없이 설치 헤더만으로 소비 코드를 빌드한다.

임시 Apple Clang 실험에서는 전달 헤더를 통한 중첩 참조와 원본 변경 반영, 설치용 헤더 분리를 확인했다. 이 결과만으로 전체 Citron 빌드나 MSVC 및 IDE 동작이 검증된 것은 아니다. [설계 검토와 실험 기록](2026-12-20-project-generator.md)
