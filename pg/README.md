# ProjectGenerator

Visual Studio 2026의 C++ 도구 집합 v145로 빌드합니다. 생성기 자체는 표준 라이브러리만 사용합니다. 저장소 루트에서 Developer PowerShell로 실행합니다.

```powershell
msbuild pg/ProjectGenerator.vcxproj /p:Configuration=Debug /p:Platform=x64
pg/bin/x64-Debug/ProjectGenerator.exe
msbuild proj/vs/CitronPP.slnx /p:Configuration=Debug /p:Platform=x64
msbuild proj/vs/Citron.slnx /p:Configuration=Debug /p:Platform=x64
```

- 기본값은 Shared입니다. `--static`으로 컴파일러 라이브러리를 일괄 변경합니다. RuntimeLibrary는 항상 Static입니다. 옵션 없이 다시 실행하면 기본 설정으로 돌아갑니다.
- `--llvm`은 QlTranslator를 솔루션 기본 빌드에 포함합니다. `proj/vs/LLVM.local.props`의 PropertyGroup에 `LLVMRoot`와 세미콜론으로 구분한 `LLVMLibraries`를 설정합니다. Builder.Tests는 구현 중인 API를 사용해 기본 빌드에서 제외했습니다.
- 새 환경에서는 utfcpp 서브모듈을 준비하고 루트에서 `vcpkg install --triplet x64-windows`를 실행합니다. ARM64는 `arm64-windows`를 사용합니다. 루트 설치가 없으면 기존 `src/vcpkg_installed`를 읽습니다. 생성기와 MSBuild는 패키지를 설치하지 않습니다.
- 결과는 `proj/vs/`에 생성됩니다. 직접 관리하는 .props는 덮어쓰지 않습니다. `ProjectGenerator.files`는 사라진 생성물을 정리할 때 사용하므로 생성물과 함께 관리합니다.
- 프로젝트 등록과 의존성은 `ProjectGenerator.cpp`의 `Projects()`에서 관리합니다. 소스 파일을 추가하거나 이동한 뒤에는 생성기를 다시 실행합니다. 헤더 첫 줄에 `// @public`을 적으면 전달 헤더가 생성됩니다.
- 이행 중에는 기존 `Public/<프로젝트>/`의 헤더도 공개합니다. 기존 Config 파일이 있으면 `LegacyConfig.h`를 강제 포함해 같은 폴더의 Config를 읽은 뒤 생성된 API 정의를 적용합니다. 기존 Config를 제거하면 이 호환 처리는 자동으로 빠집니다.
- 로컬 빌드 디렉터리와 기존 CMake 전용 도구인 `pp/CMakeSourcesGenerator`는 수집에서 제외합니다.

## 검증

PowerShell 7에서 `pwsh -File pg/Test-ProjectGenerator.ps1`을 실행합니다. 아래 명령은 별도의 테스트 트리에서 Shared, 증분 빌드, Static 링크까지 검사합니다. 테스트 산출물은 `pg/obj/tests/`에 남습니다.

```powershell
pwsh -File pg/Test-ProjectGenerator.ps1 -MSBuild (Get-Command msbuild.exe).Source
```
