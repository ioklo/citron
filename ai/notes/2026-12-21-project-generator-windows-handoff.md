# ProjectGenerator · Mac에서 Windows로 인수인계

기준은 `develop`의 구현 커밋 `d2aa1c49`다. **Windows에서 최신 생성기를 빌드하고 VS와 Xcode를 모두 재생성해 Mac 결과와 비교하는 것이 다음 작업이다.** 그다음 x64 Debug Shared 빌드와 테스트를 확인한다. 소스 재배치와 기존 빌드 경로 제거는 아직 결정하지 않았다.

[Mac 검증 결과](2026-12-21-project-generator-xcode.md) · [이전 Windows 기준](2026-12-21-project-generator-mac-handoff.md) · [생성기 사용법](../../pg/README.md) · [설계](../wiki/process/project-generator.md)

## 1. 재생성 비교

저장소 루트에서 VS 2026 v145의 x64 Developer PowerShell과 PowerShell 7을 사용한다. [개발 셸 초기화](../wiki/process/windows-build-and-test.md)를 참고한다. 먼저 HEAD와 로컬 변경을 확인한다. 특히 proj 아래에 개인 수정이 있으면 재생성 전에 보존한다.

```powershell
git log -2 --oneline
git status --short
git submodule status externals/utfcpp
msbuild pg/ProjectGenerator.vcxproj /p:Configuration=Debug /p:Platform=x64
if ($LASTEXITCODE) { throw 'ProjectGenerator build failed' }
$pg = '.\pg\bin\x64-Debug\ProjectGenerator.exe'
1..2 | ForEach-Object {
    & $pg
    if ($LASTEXITCODE) { throw 'Generation failed' }
}
git status --short -- proj/vs proj/xcode
git diff --stat -- proj/vs proj/xcode
```

옵션 없이 실행하면 Shared로 생성하고 기본 빌드에서 QlTranslator와 Builder.Tests를 제외한다. 두 번째 실행은 VS `260 files, 0 written`, Xcode `239 files, 0 written`이 기준이다. Git 차이도 없어야 한다. 첫 실행에서만 쓰기가 발생하면 `git ls-files --eol -- proj/vs proj/xcode`로 checkout 줄 끝을 확인한다. 차이가 남으면 경로 구분자, 정렬, ID, 줄 끝 차이를 조사한다. 생성물은 직접 수정하지 않는다.

## 2. Windows 빌드 및 테스트

utfcpp가 초기화되지 않았다면 `git submodule update --init externals/utfcpp`를 실행한다. 루트 manifest 기준 패키지 설치 명령은 `vcpkg install --triplet x64-windows`다. 루트의 `vcpkg_installed/x64-windows/include`가 없으면 VS가 기존 src 설치로 대체하므로 어느 경로로 검증했는지 기록한다. 생성기 자체는 패키지 설치 없이 빌드할 수 있다.

```powershell
pwsh -File pg/Test-ProjectGenerator.ps1 -Generator $pg -MSBuild (Get-Command msbuild.exe).Source
if ($LASTEXITCODE) { throw 'Generator fixture failed' }
$opts = @('/p:Configuration=Debug', '/p:Platform=x64')
msbuild proj/vs/CitronPP.slnx @opts
if ($LASTEXITCODE) { throw 'CitronPP build failed' }
$targets = @(
    'Infra', 'Logging', 'Syntax', 'ESymbol', 'RSymbol', 'NSymbol', 'MIR', 'QIR',
    'QEvaluator', 'TextAnalysis', 'TextAnalysis.Tests', 'MqTranslator',
    'RuntimeLibrary', 'Builder', 'SyntaxPrinter', 'TestConsole'
)
foreach ($name in $targets) {
    msbuild "proj/vs/$name.vcxproj" @opts
    if ($LASTEXITCODE) { throw "Build failed for $name" }
}
& .\build\x64-windows-debug\bin\TextAnalysis.Tests.exe
if ($LASTEXITCODE) { throw 'TextAnalysis.Tests failed' }
```

기준은 소형 프로젝트 테스트 통과, CitronPP 도구 3개와 Citron 16개 빌드 성공, TextAnalysis.Tests 130개 통과다. 소형 테스트는 별도 트리에서 Shared·증분 빌드·Static 링크를 검사하고 Xcode 그룹 경로와 이동 전후 파일 ID도 확인한다. Windows에서는 `-Xcode`를 지정하지 않는다.

전체 솔루션에는 알려진 문제가 있다. SmTranslator의 RTypeAliasDecl 초기화 및 phase task 오류, QEvaluator.Tests의 NSymbol/NGlobalFuncDecl.h 누락이 Mac에서도 재현됐다. EvalTests는 SmTranslator에 의존한다. 프로젝트 생성기 검증 중 기존 소스 오류를 발견하면 원인과 수정 후보를 먼저 보고하고 임의로 고치지 않는다.

## 3. Mac에서 결정한 사항과 남은 범위

- 생성기 한 번으로 두 IDE를 갱신한다. VS와 Xcode는 Config·전달 헤더 생성과 링크 입력 계산을 공유하며 IDE마다 프로젝트 목록을 복사한다. 생성기 소스 변경 시 pg의 두 자체 프로젝트에 함께 등록한다.
- Xcode의 솔루션 폴더는 가상 그룹이고 컴포넌트 그룹은 실제 소스 루트에 대응한다. 하위 그룹과 파일은 부모 기준 경로를 쓴다. 생성된 Config만 별도 경로와 표시 이름을 쓴다. 변경 전후 490개 참조의 실제 경로와 ID를 대조했다.
- `generated/`와 `include/` 통합은 보류했다. 내부 헤더 검색 경로도 유지한다. Config include 순서는 [src/RULES.md](../../src/RULES.md)를 따른다. RNamespace.h는 기존처럼 RNamespaceDeclContainerComponent.h를 통해 RSYMBOL_API를 간접 참조한다.
- Mac에서 Debug Shared·Static과 Release Shared로 TextAnalysis.Tests가 각각 130개 통과했다. 전체 Static 검증은 남아 있다. VS에서도 실제 Static 전환을 시험하면 DLL 의존성을 확인하고, 옵션 없이 다시 생성해 기본값과 Git 상태를 복원한다.
- 양쪽 IDE에서 정의로 이동 시 원본에 도달하는지, LLVM 설치 환경에서 선택 빌드가 되는지, Intel Mac 및 Windows ARM64에서 실제 빌드되는지 확인할 여지가 있다. 이후 기존 filters를 활용한 파일 재배치와 LegacyConfig·구 프로젝트·CMake 제거 시점을 논의한다.
