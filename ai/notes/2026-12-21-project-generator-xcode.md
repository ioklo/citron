# Xcode 프로젝트 생성기 1차 구현과 검증

[Windows 인수인계](2026-12-21-project-generator-mac-handoff.md) 기준으로 소스 배치와 기존 프로젝트를 유지했다. [빌드·재생성 명령](../../pg/README.md)

- Xcode 27.3, arm64-osx, 루트 manifest 설치. 생성기 자체는 C++20, Citron과 CitronPP는 C++23이다. 재생성 시 VS 260개와 Xcode 239개 모두 쓰기 0개. Mac에서 기존 VS 결과와 Git 차이가 없다. 두 IDE는 헤더 생성과 링크 의존성 계산을 공유하고 프로젝트 목록을 각각 복사한다.
- 워크스페이스 Scheme 26개를 xcodebuild로 확인했다. Debug Shared에서 Windows 인수인계의 Citron 16개와 CitronPP 3개가 빌드됐다. Apple Clang에 필요한 표준 헤더와 RTypeArguments 정의를 포함하고 ICU 경로 대소문자, QEvaluator의 의존 템플릿 호출과 타입명 가림을 수정했다.
- TextAnalysis.Tests는 Debug Shared, Debug Static, Release Shared에서 각각 130개 통과했다. otool로 Shared의 @rpath와 Static의 Citron dylib 의존성 부재를 확인했다. 기본 Shared로 복원했다.
- Xcode가 Frameworks 단계의 libFoo.a를 -lFoo로 링크하면 이전 Shared 산출물을 고를 수 있었다. Static 프로그램에는 전이 의존성의 아카이브 경로를 직접 지정했다. 소형 테스트에서 기존 dylib를 남긴 채 전환하고, 두 모드에서 원본 헤더 수정 후 재생성 없이 실행 결과가 바뀌는지 검증했다. 파일 이동 후 ID 유지, 공개 해제, 개인 설정 보존과 LLVM Scheme 포함 여부도 확인했다.
- 전체 Citron Scheme은 SmTranslator의 기존 RTypeAliasDecl 초기화·phase task 오류로 실패한다. QEvaluator.Tests는 NSymbol/NGlobalFuncDecl.h가 없다. EvalTests, Builder.Tests, QlTranslator는 실행하지 않았다. Release에서 Unreachable.h의 assert가 사라져 noreturn 경고가 발생한다.
- Intel은 ARCHS=x86_64에서 x64-osx 경로 선택만 확인했다. Windows에서 새 생성기 빌드와 두 출력 비교, 실제 LLVM 연결, IDE에서 정의로 이동, 전체 Static 빌드는 남아 있다. 파일 재배치와 기존 경로 제거는 별도 결정한다.
