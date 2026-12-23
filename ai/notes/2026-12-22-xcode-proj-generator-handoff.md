# XcodeProjGenerator 이행과 Mac 검증

[확정 설계](../wiki/process/project-generator.md) · [Windows 빌드](../wiki/process/windows-build-and-test.md)

## 구현 범위

- `a68792bf`는 구 구현의 마지막 전달 헤더 공유 상태이고 `5372d317`은 VS 중심 설계 합의다. 아래 변경은 그 이후 작업이다.
- 루트 vcpkg baseline을 `0cd8f102740ded67d1f23db399054666f3b95c90`으로 올렸다. ICU 79.1, Boost 1.92.0, GoogleTest 1.18.0, pugixml 1.16을 사용한다. Windows에서 CMake 3.31.6의 pugixml 압축 해제 문제는 Windows 빌드 문서를 참고한다.
- `src/`, `pp/`의 VS 프로젝트가 기준이다. 솔루션별 `Props/`에 공통 설정과 외부 라이브러리 설정을 뒀다. 공개 헤더는 `Public/<프로젝트명>/` 아래에 유지한다. 같은 프로젝트의 헤더는 파일명으로 참조한다. CodeGenerator를 수정하고 생성 헤더를 갱신했다.
- `pp/XcodeProjGenerator/`의 vcxproj와 전용 xcodeproj는 직접 관리한다. 두 slnx를 읽어 각각 이웃한 xcodeproj를 만든다. 생성기 자체는 CitronPP의 Xcode 타깃에서 제외한다. 별도 workspace는 없다. 조합 설정은 각 패키지의 `Configs/`에 생성된다.
- 이전 생성기는 더 이상 실행하지 않는다. Mac 검증 전에는 `pg/`, `proj/`, 기존 CMake와 중복 설정을 지우지 않는다.

## 2026-12-23 vcpkg 연동 변경

- Windows는 루트 manifest와 설치 경로를 명시하고 vcpkg MSBuild integration을 켰다. Debug에서 Release DLL을 선택하지 않도록 VcpkgConfiguration을 Configuration에 맞춘다. GoogleTest는 gmock이 테스트 등록 심볼을 먼저 제공해 테스트가 0개 실행되는 문제가 있어 gtest.lib를 우선 링크한다. 종료 코드와 실제 테스트 수를 함께 확인한다.
- ICU, BoostAlgorithm, PugiXml의 중복 props와 xcconfig를 제거했다. 전용 Xcode 프로젝트만 초기 빌드를 위해 pugixml을 직접 링크한다.
- Mac에서 패키지를 설치한 후 생성해야 한다. 패키지 변경 시 재생성한다. 두 패키지의 Configs/VcpkgArchives.xcconfig에 실제 설치한 아키텍처와 구성의 .a 파일이 들어 있는지 확인한다. Windows에서는 가상 설치 트리로 정렬, 구성 분리, manual-link 제외와 목록 갱신을 검증했다. pkg-config는 검토 후보이며 적용하지 않았다.

## Windows 확인

- x64 Debug와 Release에서 루트 패키지 설치 후 각각 Citron 16개와 CitronPP 4개(XcodeProjGenerator 포함)를 빌드했다. TextAnalysis.Tests는 각 구성에서 130개 모두 통과했다. Citron은 아래 16개만 선택했고 ARM64는 실행하지 않았다.
- 두 구성의 XcodeProjGenerator로 아래 PowerShell 테스트를 통과했다. 실제 저장소에서 두 번째 실행 시 생성 파일 56개 중 다시 쓴 파일은 0개였다. `--llvm`을 지정할 때만 Citron 전체 스킴에 QlTranslator가 포함되는 것도 확인했다. 실제 Xcode 빌드와 LLVM 링크는 확인하지 않았다.
- Infra 복사본에 새 공개 헤더와 cpp를 등록한 뒤 생성기를 거치지 않고 MSBuild로 빌드했다. VS UI 조작은 확인하지 않았다.
- 생성물과 VS 입력의 파일 목록 488개, cpp 198개를 대조했다. Citron 21개, CitronPP 3개 타깃과 총 26개 공유 스킴을 확인했다. 객체 ID와 스킴 참조도 대조했다.
- `task/tests/generate-xcode.tests.ps1`은 임시 솔루션으로 중첩 그룹, 빈 필터, 한글 필터 변경, 참조, 설정 순서, 재실행, 잘못된 조건·필터·시트 진단, 개인 파일 보존과 삭제된 타깃 정리를 검사한다.

## Mac에서 이어갈 순서

1. 새 작업 트리에서 `externals/utfcpp` 서브모듈과 루트 vcpkg를 확인한다. 아래는 Apple Silicon 기준이다. Intel은 `x64-osx`를 사용한다. 저장소 루트에서 PowerShell 7로 실행한다.

```powershell
vcpkg install --triplet arm64-osx
pwsh -NoProfile -File ./task/generate-xcode.ps1
pwsh -NoProfile -File ./task/tests/generate-xcode.tests.ps1 -Generator ./pp/XcodeProjGenerator/bin/Debug/XcodeProjGenerator
xcodebuild -list -project pp/CitronPP.xcodeproj
xcodebuild -list -project src/Citron.xcodeproj
xcodebuild -project pp/CitronPP.xcodeproj -scheme CitronPP -configuration Debug
xcodebuild -project src/Citron.xcodeproj -scheme TextAnalysis.Tests -configuration Debug
& ./build/arm64-osx-debug/bin/TextAnalysis.Tests --gtest_brief=1
```

2. Xcode에서 `pp/XcodeProjGenerator/XcodeProjGenerator.xcodeproj`를 직접 열고 Cmd+R로 재생성한다. 프로젝트 생성 전에도 빌드되는지, 변경 없는 파일의 수정 시간이 보존되는지, 개인 설정과 직접 관리하는 프로젝트가 남는지 확인한다.
3. 아래 16개 성공 대상은 개별 스킴으로 검증한다. 전체 Citron 스킴에는 기존 실패 대상도 포함된다.

```powershell
$targets = 'Infra','Logging','Syntax','ESymbol','NSymbol','RSymbol','MIR','QIR','QEvaluator','MqTranslator','RuntimeLibrary','Builder','TestConsole','TextAnalysis','SyntaxPrinter','TextAnalysis.Tests'
foreach ($target in $targets) {
    xcodebuild -project src/Citron.xcodeproj -scheme $target -configuration Debug
    if ($LASTEXITCODE) { throw "$target failed" }
}
```

4. 기존 실패 및 제외 사유는 SmTranslator 컴파일 오류, QEvaluator.Tests 누락 헤더, EvalTests 선행 의존성, Builder.Tests 미구현 API, QlTranslator 별도 LLVM 설치다. 이전 Mac 결과와 새 생성기의 결과를 구별한다.
5. 양쪽 플랫폼 검증 후 설계 문서 12절의 6~7단계를 진행한다. 구 경로를 참조하는 task, 문서, 로컬 설정과 중복 manifest를 먼저 점검한다. 수동 관리하는 VS 프로젝트·필터와 전용 Xcode 프로젝트를 보존한다.
