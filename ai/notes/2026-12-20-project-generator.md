# ProjectGenerator 검토 항목

[최종 설계](../wiki/process/project-generator.md)에 이르는 검토 이력이다. 아래에는 폐기된 후보와 이전 경로도 포함되어 있다. 최종 이름은 `pg/`와 `proj/`다. 번호는 최초 논의 목록 기준이다.

- 1. 등록 경로의 조상만 중간 디렉토리로 인정한다. 기존 src/cmake-build-*와 pp/cmake-build-* 등 로컬 산출물을 이행 중 어떻게 처리할지 정해야 한다.
- 13. 직접 명시로 확정했다. NSymbol/NFactory.cpp → RSymbol/RFactory.h → Infra/Ref.h가 실제 사례다. NSymbol.vcxproj는 이미 둘 다 참조한다. 링크 의존성은 별도로 판단한다.
- 14. MIR 5개와 RSymbol 3개 공개 헤더가 타입 선언 뒤에 Visitor.g.h를 include한다. 초반만 검사하면 누락되고 전체 스캔은 복잡해 generator 검사를 생략하기로 했다. 소비자가 해당 헤더를 컴파일하지 않거나 같은 이름의 다른 헤더를 찾으면 위반을 놓칠 수 있다.
- 14-1. Infra는 Citron 내부 컴포넌트이므로 컴포넌트 간 참조에도 큰따옴표를 유지한다. src에서 프로젝트명으로 시작하는 리터럴 include 911건이 이미 이 표기다.
- 15. B안으로 확정했다. include/_Infra/Infra/Expected.h에서 _Infra는 검색 루트, Infra는 소스에 쓰는 컴포넌트 이름이다.
- 18. 첫 줄을 가공하면 비교가 복잡해지므로 원본 그대로 복사하고 사본만 읽기 전용으로 설정한다. 수동 sync 전에는 소비자가 이전 버전을 볼 수 있다. IDE에서 사본을 잘못 편집하거나 오래된 헤더로 빌드하는 문제가 생기면 symlink, 전달 헤더, sync 시점 등을 재검토한다.
- 17 재검토 실험. macOS에서 Git에 등록된 src와 pp의 Public 아래 .h 181개(421,394바이트)와 임시 사본을 Python으로 비교했다. 파일 목록 준비와 캐시 예열 후 변경 없는 31회 중앙값은 양쪽 크기·수정 시각 비교 1.04ms, 전체 바이트 비교 5.11ms였다. IDE 단계와 프로세스 시작, 탐색, 쓰기 비용은 제외했다. 빌드당 한 번 전체 비교하는 방안은 후보이며 수동 sync 규칙 변경은 미확정이다.
- 22~23. projects/vs 바로 아래에 모든 vcxproj를 두고 projects/xcode와 분리한다. IDE 프로젝트 파일은 Git으로 관리한다. include/의 공개 헤더 사본은 Git에서 제외할 중간 산출물로 보는 방향이다. 새 clone 후 첫 빌드 전에 ProjectGenerator로 복원해야 한다. Config 헤더 생성 원본의 추적 여부는 별도다.
- 26~27. 솔루션별 xcodeproj와 프로젝트별 target을 채택했다. src와 pp를 각각 열거나 전체 xcworkspace에서 함께 작업할 수 있다. 폴더는 Group으로 구성한다.
- 28. 현재 동일한 src/Common.props와 pp/Common.props를 projects/vs/Common.props로 통합하고 Xcode용 Common.xcconfig와 함께 수동 관리한다.
- 29. src 21개와 pp 3개의 기존 VS GUID는 이행 시 교체한다. 두 IDE 모두 ID 생성 규칙만 코드에 두고 실행 시 값을 계산하기로 했다.
- 30. 최초 이행 시 자동 이관은 생략하고 이후 재생성 시 사용자 설정 파일을 보존한다. 구현 시 .gitignore에 xcuserdata/를 추가한다.
- 31. 컴파일러 라이브러리는 일괄 선택하고 RuntimeLibrary는 별도 처리한다. ProjectGenerator가 종류별로 Config 헤더를 생성한다. 기존 INFRA_EXPORTS와 BUILDER_EXPORT 등은 CITRON_INFRA_EXPORTS, CITRON_BUILDER_EXPORTS 형식으로 통일한다. 설치 시 해당 바이너리와 같은 종류로 생성한 헤더를 함께 배포하는 안을 검토한다.
- 31-3. B안 채택. projects/vs/generated/Infra와 projects/xcode/generated/Infra에 각각 둘 경우 공용 include/_Infra/Infra로 sync할 내용이 같아야 한다. 하나의 헤더 내용을 생성해 두 IDE에 기록하고 공개 사본은 한 번만 갱신하는 안을 검토한다. static 링크 처리는 미정이다.
- 32-1~2. src와 pp의 vcpkg manifest는 루트에 통합한다. 두 vcpkg-configuration.json은 현재 동일하다. 설치 경로는 build를 정리해도 유지되는 루트 vcpkg_installed/로 확정했다.
- 32-3. 수동 설치로 확정했다. 이행 시 Visual Studio에서 manifest 연동은 유지하되 VcpkgManifestInstall을 false로 설정한다.
- 32-4. 네 triplet을 빌드 대상에 맞춰 자동 선택한다. 필요한 triplet 설치는 수동이다.
- 32-5. 외부 의존성은 Generator에 선언하고 구체적인 설정은 IDE별 파일에 둔다. TextAnalysis는 ICU, 테스트 네 프로젝트는 GoogleTest, DocUpdater와 TestGenerator는 Boost.Algorithm을 사용한다.
- LLVM 검토. QlTranslator.cpp만 LLVM 헤더를 직접 사용한다. 해당 파일의 NSymbol/NFuncDecl.h는 현재 저장소에 없고 EvalTests의 LLVM 호출은 주석 상태다. vcxproj의 Debug ARM64도 x64-debug-static 절대 경로를 사용한다. 기존 vcpkg baseline 271a5b88의 llvm 18.1.6#5는 arm & windows를 제외한다. 이 Mac의 llvm-config는 21.1.8로 core support에 -lLLVM-21을 반환한다. LLVM 별도 설치와 QlTranslator 선택 빌드로 확정했다. 버전을 고정하지 않고 설치 경로와 링크 방식은 각 IDE의 LLVM.local 설정에 둔다. 구현 시 두 로컬 파일을 .gitignore에 추가한다. QlTranslator를 항상 생성하되 기본 빌드에서 제외하는 방안은 후보이다.
- 34-1은 A안, 34-2는 B안 채택. build/<triplet>-<configuration>/ 아래 src와 pp의 bin은 공유하고 obj는 프로젝트명으로 분리한다.
- 35. 세 Generator는 독립적으로 수동 실행한다. 기존 생성 소스는 Git으로 관리하며 필요할 때만 ProjectGenerator를 별도로 실행한다.
- 36. 기존 GoogleTest 실행 파일을 유지하고 VS는 Test Explorer, Xcode는 실행 파일별 Run Scheme으로 시작한다. XCTest 어댑터와 Test Navigator 개별 실행 검증은 후속 작업이다.
- 39. vcxproj 목록과 디스크의 차이를 이행 전에 보고한다. 현재 RSymbol/Public/RSymbol/RStructDecl.cpp는 vcxproj에 포함되지만 CMakeSources.g.txt에는 없다.

## Header map 실험 (17번 대안)
Apple Clang에서 임시 .hmap과 -fms-extensions + -include aliases.h (#pragma include_alias)를 각각 시험했다. Infra/A.h와 Infra/B.h만 서로 다른 원본 디렉토리로 매핑하면 A.h 안의 "B.h"는 두 방식 모두 실패했고 "Infra/B.h"는 성공했다. src의 기존 Public 헤더 181개 중 115개에서 같은 컴포넌트 공개 헤더를 파일명으로 참조하는 구문 371건을 찾았다(Config 80건 포함). MSVC의 /FI와 include_alias, VS IntelliSense 및 Xcode 탐색은 실제 IDE에서 검증이 필요하다. sync 대체 여부는 미정이다.

내부/외부 map 분리 실험. Apple Clang에서 Infra 내부 map으로 A.h → B.h는 성공했다. Client가 외부 map으로 Infra/A.h를 읽을 때 A.h 내부의 "B.h"는 외부 map만 있으면 실패했고, Client 내부 map에 B.h가 있으면 Client 파일을 선택했다. 두 내부 map을 함께 주면 검색 순서에 따라 선택이 달라졌다. 공개 헤더 안에서 다른 디렉토리의 같은 컴포넌트 공개 헤더를 참조할 때만 컴포넌트명을 붙이는 안을 검토한다. 기존 규칙은 미변경이다.

논의 방향은 디렉토리와 관계없이 공개 헤더가 다른 공개 헤더를 참조할 때 컴포넌트명을 쓰는 것이다. Config 헤더도 포함한다. .cpp와 private 헤더에는 기존 내부 검색 경로를 유지할 수 있다. 이 규칙이면 내부용 map 없이 자기 컴포넌트와 직접 의존성의 공개 map을 쓰거나, 같은 키를 상대 경로 전달 헤더로 구현할 수 있다. sync 대체 여부와 기존 규칙 변경은 확정 전이다.

## 개발용 전달 헤더와 설치용 원본 분리 실험
임시 트리에서 projects/vs/include/_Infra/Infra/A.h가 상대 경로로 원본을 포함하고 원본이 Infra/B.h와 Infra/InfraConfig.h를 포함하도록 구성했다. Apple Clang C++23 구문 검사에서 B.h의 상수 변경이 전달 헤더 재생성 없이 반영됐다. A.h, B.h 원본과 생성된 static Config를 install/include/Infra에 복사하고 기존 트리 경로를 바꾼 후에도 같은 소비 코드가 통과했다. MSVC 및 실제 IDE 증분 빌드는 미검증이다. 개발과 설치가 동일한 공개 헤더 목록을 사용하고 출력 방식만 바꾸는 안을 선호한다.

## 전달 헤더 채택
위 실험 뒤 10, 15~18, 31번의 변경안을 확정했다. IDE별로 generated/와 include/를 두며, 개발 중 헤더 복사와 빌드 시 sync는 생략한다. 설치 시 실물 헤더를 배포하는 절차는 나중에 별도로 설계한다.

## 36번 Xcode와 GoogleTest 실험
Xcode 27.3과 로컬 vcpkg GoogleTest 1.17.0으로 임시 C++ 테스트 두 건을 빌드했다. 일반 실행 파일의 필터 실행과 Objective-C++ XCTest 래퍼를 통한 xcrun xctest 실행이 성공했다. 한 메서드로 묶으면 한 건으로 집계됐다. 개별 래퍼 두 개로 분리한 실험에서는 두 건 집계 및 한 건 선택 실행이 가능했다. 동일 프로세스 내 RUN_ALL_TESTS 반복은 실제 설계에서 피한다. Test Navigator UI와 Citron 전체 테스트는 미검증이다.

## 37번 최초 빌드 재검토
전달 헤더에는 원본 코드가 없어 사본을 원본으로 오인할 가능성이 낮다. 읽기 전용 속성은 생략하고 전달 헤더와 Config 헤더를 IDE 프로젝트와 함께 커밋해 clone 직후 별도 생성 단계를 없앤다. ProjectGenerator 자체는 독립적인 IDE 프로젝트로 직접 관리한다. 생성기 자체는 pg/, IDE별 프로젝트는 proj/로 확정했다.
