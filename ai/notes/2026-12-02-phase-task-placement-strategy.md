# Symbol의 Phase Task 배치 기준

날짜: 2026-12-02
상태: 논의한 배치 방향에 동의. 개별 task 이동과 구체적인 Phase 완료 계약은 미확정.

## 배경

두 전략을 비교했다.

- 가능한 한 앞 Phase에 배치하고 의존성이 생길 때마다 뒤로 옮긴다.
- Phase별 역할을 정하고 해당 역할에 맞는 Phase에서 처리한다.

두 번째를 기본으로 하되, Phase의 역할을 Symbol 종류보다 해당 단계가 끝났을 때 완성되어 있다고 보장하는 정보로 정의하는 방향에 동의했다. 예를 들어 Phase4의 계약은 단순히 NonType Symbol을 만드는 것이 아니라 모든 함수·변수의 signature와 필요한 멤버 등록이 완성되는 것으로 설명할 수 있다. 이는 계약의 예시이며 전체 Phase 계약을 확정한 것은 아니다.

## 배치 원칙

각 작업에 대해 다음을 먼저 확인한다.

1. 실행 전에 어떤 정보가 완성되어 있어야 하는가?
2. 실행 후 어떤 정보가 완성되는가?
3. 그 결과가 필요한 최초 단계는 어디인가?

이 조건을 만족하면서 역할이 맞는 Phase에 배치한다. 더 이른 단계에서 결과를 요구하는 실제 소비자가 생기면 작업의 분리·이동 또는 Phase 경계를 재검토한다. 일찍 실행할 수 있다는 사실만으로 앞당기지는 않는다.

가능한 한 앞에 배치하는 전략은 선언별 완성 시점을 추적하게 하고, 의존성이 추가되어 작업을 뒤로 옮길 때 기존 소비자도 확인해야 하는 비용이 있다. Phase 완료 계약을 두면 소비자는 선언별 처리 시점 대신 단계 경계를 전제로 삼을 수 있다. 다만 종류만으로 작업을 묶으면 서로 다른 선행 조건이 가려질 수 있으므로 작업을 정보 단위로 나눈다.

## 생성·등록·완성의 구분

- 선언 객체 생성과 identity·outer 설정: 필요한 입력이 있으면 Phase1에서 준비하는 방향이다.
- 선참조를 위한 이름 등록: 해당 이름을 조회하는 단계보다 먼저 수행한다.
- 타입·signature 해석과 overload 등록: 필요한 타입 정보가 보장되는 단계에서 수행한다.
- 선언 간 일치·충족 검사: 비교 대상의 완성이 보장된 다음 단계에서 수행한다.

이 구분은 이전 Phase1 선언 쉘 논의와 연결된다. 모든 선언의 Phase1 생성을 강제하는 규칙과 구체적인 등록 API는 아직 미확정이다. 객체 생성, tree 연결, 이름 lookup 등록, signature를 사용하는 overload 등록을 하나의 작업으로 취급하지 않는다.

## NonType Symbol의 예

Hierarchy에 의존하지 않는 NonType 작업도 그 이유만으로 Phase2에 옮기지는 않는다.

- 객체와 이름만 일찍 필요하면 Phase1에서 쉘과 이름을 준비하고 signature 완성은 Phase4에 둘 수 있다.
- Phase2 작업이 완성된 NonType 정보를 실제로 요구하면 필요한 부분을 분리해 앞당기거나 Phase 경계를 재검토한다.
- 앞당긴 결과를 사용하는 작업이 없다면 Phase4에 유지한다.

같은 Phase에 배치했다는 사실은 내부 실행 순서를 보장하지 않는다. A의 Phase2가 B의 Phase2 결과를 읽는다면 별도 완료 보장이나 단계 분리가 필요하다. `EnsurePhaseNComplete`의 세부 설계는 여전히 미확정이다.

## STraitTypeDecl에 적용

`STraitTypeDecl`은 trait 내부의 associated type requirement이며 `traits`는 해당 associated type의 trait 제약 목록이다. 현재 Phase3 작업은 제약 syntax를 trait 참조로 해석하고 저장한다. 구현체의 제약 충족 검사는 이 작업에 포함되지 않는다.

struct의 trait 목록은 Phase2에서 같은 `TranslateSTypeExpToRTrait` 경로로 해석한다. 확인한 코드에서는 associated type 제약 해석이 반드시 Phase3이어야 하는 의존성을 찾지 못했다. 다만 Phase2에서 실행 가능하다는 사실만으로 이동을 결정하지는 않는다. Associated type 제약 해석을 Phase2의 완료 계약에 포함할지 정한 뒤 이동하는 것이 이번 배치 기준에 맞는다.

앞선 답변에서 Phase2 이동을 바로 권한 것은 가능 여부만으로 배치를 판단한 것이므로, 이번 논의에서 위 기준으로 보완했다. 실제 task 이동과 소스 수정은 수행하지 않았다.

## 후속 쟁점

- Phase2·Phase3·Phase4가 각각 보장하는 완료 정보의 구체적인 범위
- Associated type 제약 해석을 어느 Phase의 완료 계약에 포함할지
- 같은 Phase 내부의 의존성을 보장하는 방법

관련 기록: [Phase1 선언 쉘과 ImplTrait 번역 순서](2026-12-01-phase1-declaration-shells-and-impl-trait.md), [번역 task 스케줄링](../wiki/compiler/translation-task-scheduling.md), [선언 모델](../wiki/compiler/declaration-model.md).
