# ProjectGenerator · Windows 작업 결과와 Mac 인수인계

2026-12-21 · 기준 커밋 `b2ec74bb` (VS 생성기), `087a381d` (공개 헤더 적용)

**Mac에서 먼저 할 일은 현재 파일 배치를 유지하면서 Xcode 출력을 추가하는 것이다.** 기존 VS 프로젝트와 CMake도 아직 사용한다. 파일 이동과 기존 빌드 설정 정리는 양쪽 IDE 검증 이후의 후보 작업이다.

- [공통 설계와 이행 기준](../wiki/process/project-generator.md) · [최초 논의 기록](2026-12-20-project-generator.md)
- [생성기 사용법](../../pg/README.md) · [공개 헤더 규칙](../../src/RULES.md) · [기존 Mac CMake 절차](../process/build-and-test-macos.md)

## Mac에서 시작할 순서

1. 위 두 커밋이 반영된 작업 트리와 `externals/utfcpp` 서브모듈을 확인한다. 생성기는 표준 라이브러리만 사용한다. Citron 빌드용 패키지는 루트 manifest로 수동 설치한다. Apple Silicon은 `vcpkg install --triplet arm64-osx`, Intel은 `x64-osx`를 사용한다. IDE 빌드나 생성기가 설치를 실행하지 않는다.
2. 사람이 관리하는 `pg/ProjectGenerator.xcodeproj`를 만든다. [VS 자체 프로젝트](../../pg/ProjectGenerator.vcxproj)처럼 C++20으로 시작하고 실행 작업 디렉터리는 저장소 루트로 둔다. 생성기 자체는 생성 대상에 넣지 않는다. 새 소스는 두 자체 프로젝트에 모두 등록한다.
3. Xcode 출력 추가 전에 Mac에서 현재 생성기를 실행해 VS 출력이 같은지 확인한다. 기본 실행은 Shared, LLVM 제외다. 기존 생성물에 로컬 변경이 없는 상태에서 `git diff -- proj/vs`와 `git status --short -- proj/vs`를 확인한다. Windows 기준은 260개 관리 파일, 재실행 시 쓰기 0개다.
4. 같은 프로젝트 정의에서 `proj/xcode/Citron.xcworkspace`, `Citron.xcodeproj`, `CitronPP.xcodeproj`를 생성한다. 컴포넌트별 Target, 솔루션 폴더와 실제 디렉터리에 대응하는 Group, 직접 의존성, 빌드 단계, 실행·테스트 Scheme을 구성한다. 공통 설정과 외부 의존성별 `.xcconfig`는 직접 관리한다. 호스트 OS에 관계없이 양쪽 IDE 출력을 만들 수 있어야 한다.
5. Xcode에서 열고 `xcodebuild -list -workspace proj/xcode/Citron.xcworkspace`로 Scheme을 확인한다. Infra → Syntax → TextAnalysis → TextAnalysis.Tests 순으로 범위를 넓힌다. CitronPP 도구 3개도 빌드한다. 아래 Windows 기준과 비교하되 Mac 결과는 별도로 기록한다.

## 구현을 이어갈 때 주의할 점

- [Project.h](../../pg/Project.h)와 [ProjectGenerator.cpp](../../pg/ProjectGenerator.cpp)의 `Projects()`, `Scan()`, `Collect()`가 공통 정의와 수집을 담당한다. Citron 21개, CitronPP 3개다. `main()`은 현재 `GenerateVS()`와 `Save("proj/vs", ...)`만 호출한다. `--static`, `--llvm` 옵션이 있다.
- [VisualStudio.cpp](../../pg/VisualStudio.cpp)의 `Headers()`가 `Project.files`와 `publicHeaders`에 VS용 Config 경로를 삽입한다. 같은 객체를 다음 출력에 그대로 넘기면 VS 경로가 섞인다. IDE별 복사본을 쓰거나 생성 파일을 공통 입력과 분리하는 방안을 검토한다.
- `Save()`는 이전 `ProjectGenerator.files`에 기록된 파일만 정리하고 변경된 내용만 쓴다. 현재 삭제 허용 목록은 VS 파일과 헤더에 한정된다. Xcode 패키지 내부의 관리 파일을 구분하고 `xcuserdata`, 수동 설정, `LLVM.local.xcconfig`를 보존한다. 기존 패키지 전체를 삭제하지 않는다.
- Xcode 객체 ID는 종류와 논리 이름 기반으로 결정한다. 파일 이동 시 참조 ID 유지, 빌드 단계별 객체 구분, 충돌 진단을 확인한다. 같은 입력으로 두 번 실행하고 다른 OS에서도 비교한다.
- 공개 검색 경로는 자기 자신과 직접 의존 프로젝트의 `include/_<이름>/`만 노출한다. Static의 최종 링크 의존성은 별도로 계산한다. Xcode의 헤더 맵이나 검색 경로가 누락된 직접 의존성을 가리는지도 확인한다.
- VS는 `proj/vs/Common.props`를 사용한다. 기존 `src/Common.props`에는 자기 `Public/` 검색 경로를 추가해 기존 프로젝트도 유지했다. VS의 `src/vcpkg_installed` fallback은 이행용이다. 루트 설치만으로 빌드되는지 아직 검증하지 않았다.

## 공개 헤더 적용 결과

- `src/*/Public/<프로젝트>/`의 헤더 181개에 첫 줄 `// @public`을 넣고, 공개 헤더 안의 include 371건을 프로젝트명으로 한정했다. 같은 프로젝트라도 `"Infra/IWriter.h"`로 쓴다. 공개 헤더에서 비공개 헤더를 참조하지 않는다. **일반 .cpp와 비공개 헤더는 같은 프로젝트 안에서 파일명만 쓰는 규칙을 유지한다.**
- [SyntaxCodeGenerator.cpp](../../pp/CodeGenerator/SyntaxCodeGenerator.cpp)와 [VisitorGenerator.cpp](../../pp/CodeGenerator/VisitorGenerator.cpp)를 수정하고 CodeGenerator로 공개 `.g.h` 9개를 갱신했다. 비공개 Visitor는 그대로다. 생성 파일은 직접 고치지 않는다.
- 기존 `Public/<프로젝트>/` 자동 공개 판정과 원본 Config 14개가 남아 있다. VS는 `generated/<프로젝트>/LegacyConfig.h`를 강제 포함해 기존 Config와 생성된 API 정의를 조정한다. Xcode에서도 현재 배치에서 의도한 Config가 선택되는지 확인한다. 새 Config와 전달 헤더는 IDE별로 생성한다.

## Windows 검증 기준

x64 Debug, Shared, Visual Studio 2026 v145에서 확인했다. 전체 솔루션 성공으로 간주하지 않는다.

| 대상 | 결과 |
|---|---|
| 기존 `src/Citron.slnx` 및 신규 `proj/vs/Citron.slnx` | 아래 16개를 골라 양쪽 모두 빌드 성공 |
| TextAnalysis.Tests | 기존·신규 실행 파일 각각 130개 통과 |
| 신규 CitronPP | CodeGenerator, DocUpdater, TestGenerator 모두 빌드 성공 |
| [생성기 테스트](../../pg/Test-ProjectGenerator.ps1) | 별도 소형 프로젝트에서 재생성, 공개 헤더 이동·공개 해제, 개인 설정 보존, 미등록 경로·중복 파일명 진단, Shared·증분 빌드·Static 링크 확인 |

성공한 16개는 Infra, Logging, Syntax, ESymbol, NSymbol, RSymbol, MIR, QIR, QEvaluator, TextAnalysis, TextAnalysis.Tests, MqTranslator, RuntimeLibrary, Builder, SyntaxPrinter, TestConsole이다. 검증용 로컬 솔루션 필터는 저장소에 포함하지 않았다.

| 제외 또는 실패한 대상 | Windows에서 확인한 상태 |
|---|---|
| SmTranslator | `SmTypeTranslationContexts.eventHandler` 누락, `RTypeAliasDecl::Init` 인자 불일치 등 기존 컴파일 오류 |
| EvalTests | SmTranslator에 의존해 검증하지 못함 |
| QEvaluator.Tests | `NSymbol/NGlobalFuncDecl.h` 누락 |
| Builder.Tests | 미구현 API 호출로 새 솔루션 기본 빌드에서 제외 |
| QlTranslator | LLVM 선택 대상이라 미검증. 기존 `NSymbol/NFuncDecl.h` 참조 문제도 확인 필요 |

실제 Citron 전체 Static 링크, Release, Windows ARM64, LLVM 설치 유무별 동작, IDE 정의로 이동, Mac 빌드는 미검증이다. 새 IDE에서 전달 헤더를 거쳐 원본을 수정한 뒤 생성기 재실행 없이 증분 빌드되는지, Shared 실행 시 dylib를 찾는지도 확인한다.

## 양쪽 IDE 검증 후 논의할 작업

다음은 재배치 후보이며 아직 파일을 옮기지 않았다. 기존 vcxproj와 CMake가 현재 경로를 참조하므로 전환 시점을 먼저 정한다.

1. 기존 `src/`, `pp/`의 `.vcxproj.filters`를 일회성 기준으로 삼아 기능별 디렉터리를 만든다. 예를 들어 `RDecls\06 Class`는 `RDecls/06_Class/`로 정리한다. 일반적인 Header Files, Source Files, Public Headers는 기능 분류에서 제외한다. 이후 실제 디렉터리가 기준이다.
2. 조사 시점의 공개 헤더 181개 중 88개는 동명 cpp 옆에, 42개는 기능 필터 위치에 둘 수 있다. 모호한 37개는 우선 프로젝트의 `Public/` 바로 아래에 두는 안이다. 남은 14개는 Config다. 필터에서 빠진 `RSymbol/Public/RSymbol/RFuncDeclVisitor.g.h`, `SmTranslator/ISmTypeTranslationEventHandler.h`와 Public 아래의 `RStructDecl.cpp`를 따로 확인한다.
3. 출력 경로가 바뀌는 CodeGenerator와 TestGenerator를 먼저 조정하고 재생성한다. 구 Config를 대체할 때 자동 공개 fallback, `LegacyConfig.h`, 강제 include를 함께 정리한다. 양쪽 IDE를 재생성하고 검증한다.
4. 기존 기능을 모두 대체한 뒤 구 IDE 프로젝트, CMake와 CMakeSourcesGenerator, 이전 vcpkg 경로를 정리한다. 빌드 문서를 갱신한다. 설치 절차와 XCTest 어댑터는 후속 작업이다.
