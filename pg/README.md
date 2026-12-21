# ProjectGenerator

저장소 루트에서 생성기를 실행하면 `proj/vs/`와 `proj/xcode/`를 함께 갱신합니다. 생성기 자체는 C++20 표준 라이브러리만 사용합니다.

## macOS

Apple Silicon 기준입니다. Intel에서는 `arm64-osx` 대신 `x64-osx`를 사용합니다. 최초 빌드 전에 utfcpp 서브모듈과 패키지를 준비합니다.

```sh
git submodule update --init externals/utfcpp
vcpkg install --triplet arm64-osx
xcodebuild -workspace proj/xcode/Citron.xcworkspace -scheme TextAnalysis.Tests -configuration Debug
build/arm64-osx-debug/bin/TextAnalysis.Tests
xcodebuild -workspace proj/xcode/Citron.xcworkspace -scheme CitronPP -configuration Debug
```

Xcode에서는 `proj/xcode/Citron.xcworkspace`를 열고 실행 파일의 Scheme을 선택해 Run으로 실행합니다. GoogleTest 개별 실행은 Run 인자에 `--gtest_filter=Suite.Case`를 추가합니다. CitronPP 도구는 저장소 루트를 작업 디렉터리와 첫 인자로 사용합니다. 전체 Citron Scheme에는 아직 컴파일되지 않는 SmTranslator와 QEvaluator.Tests가 포함됩니다.

파일 목록이나 설정이 바뀌면 `pg/ProjectGenerator.xcodeproj`에서 Run을 실행하거나 다음 명령을 사용합니다.

```sh
xcodebuild -project pg/ProjectGenerator.xcodeproj -scheme ProjectGenerator -configuration Debug
pg/bin/Debug/ProjectGenerator
```

`--llvm`은 Citron Scheme에 QlTranslator를 추가합니다. `proj/xcode/LLVM.local.xcconfig`에 `LLVM_ROOT`와 링크 옵션 `LLVM_LIBRARIES`를 설정합니다. 이 파일은 Git에서 제외합니다.

## Windows

Visual Studio 2026의 C++ 도구 집합 v145로 빌드합니다. 두 솔루션은 저장소 루트의 `vcpkg_installed/<triplet>/`만 사용합니다. 최초 빌드 전에 저장소 루트에서 utfcpp와 패키지를 준비합니다. ARM64는 `arm64-windows`를 사용합니다.

```powershell
git submodule update --init externals/utfcpp
vcpkg install --triplet x64-windows
```

저장소 루트에서 Developer PowerShell로 실행합니다. 생성기와 MSBuild는 패키지를 설치하지 않습니다.

```powershell
msbuild pg/ProjectGenerator.vcxproj /p:Configuration=Debug /p:Platform=x64
pg/bin/x64-Debug/ProjectGenerator.exe
msbuild proj/vs/CitronPP.slnx /p:Configuration=Debug /p:Platform=x64
msbuild proj/vs/Citron.slnx /p:Configuration=Debug /p:Platform=x64
```

- `--llvm`은 QlTranslator를 솔루션 기본 빌드에 포함합니다. `proj/vs/LLVM.local.props`의 PropertyGroup에 `LLVMRoot`와 세미콜론으로 구분한 `LLVMLibraries`를 설정합니다. Builder.Tests는 구현 중인 API를 사용해 기본 빌드에서 제외했습니다.

## 공통 동작

- 기본값은 Shared입니다. `--static`으로 컴파일러 라이브러리를 일괄 변경합니다. RuntimeLibrary는 항상 Static입니다. 옵션 없이 다시 실행하면 기본 설정으로 돌아갑니다.
- 직접 관리하는 .props와 .xcconfig는 덮어쓰지 않습니다. `ProjectGenerator.files`는 사라진 생성물을 정리할 때 사용하므로 생성물과 함께 관리합니다.
- 프로젝트 등록과 의존성은 `ProjectGenerator.cpp`의 `Projects()`에서 관리합니다. 소스 파일을 추가하거나 이동한 뒤에는 생성기를 다시 실행합니다. 헤더 첫 줄에 `// @public`을 적으면 전달 헤더가 생성됩니다.
- 이행 중에는 기존 `Public/<프로젝트>/`의 헤더도 공개합니다. 기존 Config 파일이 있으면 `LegacyConfig.h`를 강제 포함해 같은 폴더의 Config를 읽은 뒤 생성된 API 정의를 적용합니다. 기존 Config를 제거하면 이 호환 처리는 자동으로 빠집니다.
- 로컬 빌드 디렉터리와 기존 CMake 전용 도구인 `pp/CMakeSourcesGenerator`는 수집에서 제외합니다.

## 검증

macOS에서는 PowerShell 7으로 `pwsh -File pg/Test-ProjectGenerator.ps1 -Generator pg/bin/Debug/ProjectGenerator -Xcode`를 실행합니다. 별도 트리에서 전달 헤더 이동, 증분 빌드, Shared에서 Static으로 전환한 뒤 실제 링크 결과를 확인합니다.

Windows에서는 PowerShell 7에서 `pwsh -File pg/Test-ProjectGenerator.ps1`을 실행합니다. 아래 명령은 별도의 테스트 트리에서 Shared, 증분 빌드, Static 링크까지 검사합니다. 테스트 산출물은 `pg/obj/tests/`에 남습니다.

```powershell
pwsh -File pg/Test-ProjectGenerator.ps1 -MSBuild (Get-Command msbuild.exe).Source
```
