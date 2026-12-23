# Visual Studio 프로젝트 관리와 XcodeProjGenerator 설계

2026-12-22 합의 · 5단계 검증 중

**Windows에서 직접 관리하는 Visual Studio 프로젝트를 구성의 기준으로 삼는다.** VS에서 파일을 추가하고 저장하면 별도 프로젝트 생성 없이 컴파일할 수 있어야 한다. Mac에서는 필요할 때 VS 파일을 읽어 Xcode 프로젝트를 생성한다.

## 현재 구현과 변경 이유

VS 설정 이식, 공개 헤더 복원과 XcodeProjGenerator 구현을 마쳤다. [Windows 검증과 Mac 후속 작업](../../notes/2026-12-22-xcode-proj-generator-handoff.md)을 참고한다. `pg/`와 `proj/`는 이전 구현을 참고하기 위해 Mac 검증까지 남겨 둔다. 새 경로에서는 사용하지 않는다. [이전 설계와 검증 기록](../../notes/2026-12-22-project-generator-before-xcode-only.md)

주로 VS 필터로 파일을 찾고 탐색기에서 물리적 디렉터리를 직접 열 일은 드물다. 필터에 맞춰 파일을 옮기면 전달 헤더 갱신과 VS 프로젝트 재로드가 일상적인 개발에 추가된다. 기존 물리적 배치와 필터를 유지한다. 파일 수가 많으면 컴포넌트의 책임과 의존성 경계를 검토하되, 파일 수만으로 프로젝트를 나누지 않는다.

## 1~4. 파일 배치와 Git 관리

```text
src/
  Citron.slnx
  Citron.xcodeproj/                  생성, Git 제외
  Props/                            Common, UtfCpp, GoogleTest, LLVM
  Infra/
    Infra.vcxproj
    Infra.vcxproj.filters
    Public/Infra/
      InfraConfig.h
      IWriter.h
      StringWriter.h
    StringWriter.cpp
pp/
  CitronPP.slnx
  CitronPP.xcodeproj/                생성, Git 제외
  Props/                            Common
  CodeGenerator/
  TestGenerator/
  DocUpdater/
  XcodeProjGenerator/
    XcodeProjGenerator.vcxproj
    XcodeProjGenerator.xcodeproj/    직접 관리, Git 포함
task/
  generate-xcode.ps1
vcpkg.json
vcpkg-configuration.json
```

1. 기존 `src/`, `pp/`에 솔루션과 개별 VS 프로젝트를 유지한다. 기존 GUID와 필터를 보존한다.
2. `pp/XcodeProjGenerator/`를 CitronPP 솔루션에 등록한다. Mac에서는 직접 관리하는 전용 Xcode 프로젝트로 독립 빌드한다. 생성된 CitronPP 프로젝트에서는 생성기 자체를 제외한다.
3. 각 `.slnx` 옆에 같은 이름의 `.xcodeproj`를 생성한다. 두 프로젝트를 묶는 별도 `.xcworkspace`는 만들지 않는다.
4. Git 제외 경로는 `/src/Citron.xcodeproj/`, `/pp/CitronPP.xcodeproj/`와 생성된 조합용 설정이다. `*.xcodeproj` 전체를 제외하면 생성기 자체 프로젝트가 누락된다. 수동 설정, VS 프로젝트, 생성기 소스와 실행 스크립트는 추적한다. 개인 설정과 로컬 LLVM 경로는 제외한다.

## 5. VS 빌드 설정 이식

- 기존 vcxproj에 `proj/vs/`의 공통 설정과 외부 라이브러리별 속성 시트를 이식한다. 기존 프로젝트별 소스, 필터, 참조와 GUID를 유지한다.
- 저장소 루트 manifest를 공유한다. VS는 vcpkg MSBuild integration으로 자동 설치·링크·DLL 복사를 처리한다. Mac은 생성 전 패키지를 수동 설치한다. 대상에 맞게 `vcpkg_installed/<triplet>/`을 사용한다. Windows는 x64·ARM64, Mac은 arm64·x86_64를 구분한다.
- 최종 산출물은 `build/<triplet>-<소문자 구성명>/bin/`, 중간 산출물은 같은 구성의 `obj/<프로젝트명>/`에 둔다. 설정 파일 위치가 바뀌므로 저장소 루트 계산도 점검한다.
- 컴파일러 라이브러리는 Shared만 지원한다. 생산자에만 `CITRON_<프로젝트명 대문자>_EXPORTS`를 설정한다. 소스의 Config 헤더를 직접 관리한다. RuntimeLibrary는 정적 라이브러리로 유지한다. 향후 컴파일러 Static 지원을 재개하면 생산자와 소비자 모두 `CITRON_STATIC`을 정의한다.

## 6~7. VS 파일 읽기와 XML 파서

| 입력 | 읽을 정보 |
|---|---|
| `.slnx` | 프로젝트 경로, ID, Solution Folder와 계층 |
| `.vcxproj` | `ConfigurationType`, `ClCompile`, `ClInclude`, `ProjectReference`, 속성 시트 `Import` |
| `.vcxproj.filters` | Filter 계층과 파일별 소속 |

- MSBuild 전체를 평가하지 않는다. 컴파일·링크 옵션, 검색 경로, 전처리기 정의와 산출물 경로는 플랫폼별 설정과 생성기 규칙으로 관리한다.
- 파일 경로는 vcxproj 기준 상대 경로다. 프로젝트 종류, 파일 목록, 의존성은 모든 구성과 플랫폼에서 같아야 한다. 구성별로 반복되는 동일한 종류는 허용한다. 조건부 파일·참조, 지원하지 않는 `ExcludedFromBuild` 등은 입력 위치와 함께 오류로 보고한다.
- 루트 vcpkg baseline을 갱신하고 `pugixml`을 추가한다. 개별 버전 예외 없이 1.16 설치 여부와 ICU·Boost·GoogleTest 버전 변화를 확인한다. XML 의존성은 생성기에 한정한다. 파싱 실패와 필수 속성 누락을 진단하고, 문서가 소멸한 뒤에도 필요한 값은 자체 모델에 복사한다.

## 8. 속성 시트와 외부 의존성

각 솔루션의 `Props/`에 `Common`을 포함한 동명 `.props`와 `.xcconfig`를 둔다. vcxproj에서 해당 디렉터리의 속성 시트를 직접 Import한 순서대로 대응하는 `.xcconfig`를 조합한다. 시트 내부의 중첩 Import는 생성기가 해석하지 않는다.

TextAnalysis는 Common과 UtfCpp를 가져온다. ICU, BoostAlgorithm, PugiXml 전용 시트는 필요 없다. 조합 파일은 `<솔루션>.xcodeproj/Configs/<프로젝트>.xcconfig`에 생성하며 직접 관리하는 `Props/` 파일은 덮어쓰지 않는다.

- Windows에서는 `Common.props`가 저장소 루트 manifest, 공통 설치 위치와 Debug/Release 구성을 지정한다. GoogleTest는 gmock보다 먼저 gtest를 선택하도록 `gtest.lib`와 `gtest_main.lib`를 명시한다.
- XcodeProjGenerator는 각 솔루션의 `Configs/VcpkgArchives.xcconfig`에 arm64-osx와 x64-osx의 Debug·Release별 정적 라이브러리 목록을 기록한다. `debug/lib/` 또는 `lib/` 바로 아래의 `.a`만 정렬해 실행 파일과 동적 라이브러리에 전달한다. `manual-link/`와 테스트 실행 진입점은 제외한다. GoogleTest 전용 설정이 테스트 진입점을 연결한다.
- 설치된 패키지나 대상 아키텍처가 바뀌면 Mac에서 생성기를 다시 실행한다. 전용 Xcode 프로젝트는 생성 전에 빌드해야 하므로 Common을 사용하고 pugixml을 직접 링크한다.

| 의존성 | 사용처 | 공급 방식 |
|---|---|---|
| ICU, UtfCpp | TextAnalysis | 각각 루트 vcpkg, `externals/utfcpp` 서브모듈 |
| GoogleTest | Builder.Tests, QEvaluator.Tests, TextAnalysis.Tests, EvalTests | 루트 vcpkg |
| BoostAlgorithm | DocUpdater, TestGenerator | 루트 vcpkg |
| PugiXml | XcodeProjGenerator | 루트 vcpkg |
| LLVM | QlTranslator | 별도 설치 및 로컬 설정. 기본 빌드에서 제외 |

## 9. VS 필터와 Xcode Group

Solution Folder와 Filter는 이름과 중첩 구조를 그대로 가상 Group으로 옮긴다. 빈 필터와 Header Files, Source Files, Public Headers 같은 기본 필터도 유지한다. 프로젝트 Group은 실제 프로젝트 디렉터리에 대응한다. 파일은 프로젝트 기준 경로로 찾아 같은 필터의 헤더와 cpp를 물리적 위치와 무관하게 함께 표시한다.

- `.filters`가 없거나 파일에 필터 지정이 없으면 해당 프로젝트 Group 바로 아래에 표시한다.
- `.filters`에만 있는 파일은 경고 후 무시한다. 파일 목록은 vcxproj가 결정한다.
- 같은 파일에 서로 다른 필터가 지정되면 오류로 보고한다.

## 10. 공개 헤더와 include 규칙

`Public/<프로젝트명>/` 아래의 헤더를 공개한다. `// @public`과 전달 헤더를 제거한다. 필터 이름은 공개 여부에 영향을 주지 않는다.

| 참조 대상 | cpp·비공개 헤더 | 공개 헤더 |
|---|---|---|
| 같은 프로젝트의 공개 헤더 | `"A.h"` | `"A.h"` |
| 같은 프로젝트의 비공개 헤더 | `"Helper.h"` | 금지 |
| 직접 의존하는 다른 프로젝트의 공개 헤더 | `"Infra/A.h"` | `"Infra/A.h"` |

자기 프로젝트의 Config도 `"InfraConfig.h"`처럼 파일명만 사용한다. 다른 프로젝트에는 직접 의존하는 대상의 `Public/`만 검색 경로로 제공한다. `.g.h`, `.g.cpp`는 해당 생성기를 수정한 뒤 재생성한다.

## 11. Mac 작업 흐름

Windows에서는 VS에서 파일을 추가·삭제하고 솔루션, 프로젝트, 필터 변경을 소스와 함께 커밋한다. Mac에서 프로젝트 구성이 바뀌었을 때는 다음 절차를 따른다.

```powershell
pwsh -NoProfile -File ./task/generate-xcode.ps1
```

- 기존 task 도구와 같이 PowerShell 7을 사용한다. 별도 sh 스크립트는 두지 않는다. 스크립트 위치를 기준으로 저장소 루트를 계산한다.
- 스크립트가 `xcodebuild`로 직접 관리하는 생성기 프로젝트를 빌드한 뒤 생성기를 실행한다. 생성기는 두 Xcode 프로젝트와 조합 설정을 갱신한다. 최초 실행에 생성된 프로젝트가 필요하지 않아야 한다.
- 생성기를 디버깅할 때는 전용 프로젝트를 열고 Cmd+R로 실행한다. 개발할 때는 `src/Citron.xcodeproj` 또는 `pp/CitronPP.xcodeproj`를 직접 연다. 생성물을 편집해도 VS로 역반영하지 않는다.

## 12. 확정한 이행 순서

1. **루트 vcpkg baseline 갱신과 pugixml 추가.** 패키지 버전과 기존 빌드 영향을 확인한다.
2. **기존 VS 프로젝트 설정 이식.** 솔루션별 Props, 루트 패키지, 공통 출력 경로, export 매크로를 적용한다.
3. **공개 헤더 복원.** 표시를 제거하고 같은 프로젝트 include를 파일명으로 되돌린다. CodeGenerator를 수정하고 재생성한다. 이 단계에서 `src/RULES.md`도 맞춘다.
4. **XcodeProjGenerator 구현.** 이전 Xcode 출력 코드를 재사용하고 XML 입력, Group 변환, 설정 조합, 직접 관리하는 자체 프로젝트와 PowerShell 실행 경로를 구현한다.
5. **Windows·Mac 검증.** 아래 기준으로 개발 흐름과 생성 결과를 확인한다.
6. **검증 후 구 경로 제거.** 재사용할 코드와 설정을 모두 옮긴 뒤 `pg/`, `proj/`, CMake 파일, CMakeSourcesGenerator와 중복 vcpkg 설정을 제거한다. `src/`, `pp/`의 기존 VS 프로젝트와 필터는 유지한다.
7. **문서와 Git 제외 규칙 정리.** 실제 명령, 새 경로, 생성물과 수동 관리 파일의 구분을 반영한다.

### 검증 기준

- Windows에서 VS로 새 파일을 추가한 직후 생성기 없이 빌드한다. Mac에서 생성물이 없는 상태에서 시작해 스크립트와 전용 프로젝트 양쪽으로 갱신한다. 재실행, 필터 변경, 설정 순서, 개인 설정 보존과 지원하지 않는 입력 진단을 확인한다.
- 기존 성공 기준은 Citron 16개 프로젝트, CitronPP 도구 3개, TextAnalysis.Tests 130개다. 새 생성기 자체는 별도로 검증한다. [기존 대상 목록과 제외 사유](../../notes/2026-12-21-project-generator-mac-handoff.md)를 참고한다.
- 이전에 확인한 SmTranslator 오류, QEvaluator.Tests의 누락 헤더, EvalTests의 선행 의존성, Builder.Tests의 미구현 API, QlTranslator의 LLVM 요구사항은 이행 중 생긴 회귀와 구분한다. 기존 Mac 결과는 새 생성기의 검증을 대신하지 않는다.
