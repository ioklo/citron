# Translation Phase 계약과 TypeAlias 배치

날짜 2026-12-07. 현재 논의 방향이며 세부 실행 방식은 미확정이다.

## Phase 재배치

- P1에서 선언 이름과 binder를 수집한다. 상속을 반영한 일반 타입 이름 조회는 P2의 계약으로 둔다.
- P2에서 class hierarchy를 완성한다. Struct에 base struct를 두지 않는다는 이번 논의의 전제를 적용하면 struct의 trait 목록 해석은 hierarchy 완성에 필요하지 않다. 향후 struct 상속이 도입되어 타입 조회에 참여하면 그 hierarchy도 같은 계약에 포함할 수 있다.
- P3에 두려던 struct의 선언 trait 목록과 associated type의 trait 제약 해석을 P4에 둔다. 두 작업은 P2가 준비한 타입 이름 조회를 사용한다. 현재 확인한 경로에서 struct trait 목록의 첫 소비처는 P5의 `CheckTarget()`이며, associated type 제약 목록의 소비처는 아직 확인되지 않았다.
- 기존 P5의 impl target·trait 해석 및 `ImplTrait`/`ImplTraitFunc` 초기화·등록을 P4로 옮긴다. `CheckTarget()`과 `CheckTraitConformance()`는 P5에서 수행한다. Impl 함수 시그니처가 `GetTarget()`으로 `this` 타입을 구성하므로 부모 impl의 초기화가 해당 자식 함수보다 먼저 끝나야 한다.
- 기존 P6의 memberwise ctor 합성은 P5로 옮긴다. 합성은 P4의 struct 필드 목록을 읽고, 현재 impl 검사는 합성 ctor를 읽지 않는다. 다른 의존성이 생기면 그 소비에 맞춰 P5 내부 순서를 검토한다.
- 작업을 옮긴 뒤 P3와 P6의 별도 실행 경계를 제거하는 방향이다. 아래 번호는 논의에서 사용한 번호다.

## 완료 계약과 소비처

| Phase | 사용하는 정보 | 이후 작업에 제공하는 정보 |
| --- | --- | --- |
| P1 | 각 translation unit의 선언 syntax | P2가 읽을 직접 타입·trait 이름과 binder. P7에서도 사용하는 namespace와 enum element 이름을 이때 등록한다. |
| P2 | P1에서 등록한 type·trait 이름과 binder. 상속 조회에 필요한 outer 및 base의 hierarchy는 해당 조회보다 먼저 확정한다. | 상속을 고려한 타입·trait 이름 조회. TypeAlias 도입 시 모든 alias target의 해석 완료도 포함한다. |
| P4 | P2의 타입·trait 이름 조회. Impl 함수 초기화는 해당 부모 impl의 target을 읽는다. | Struct의 선언 trait 목록, trait의 함수 requirement 목록과 시그니처, impl의 target·trait와 모든 구현 함수의 목록 및 시그니처, struct 필드의 순서·이름·타입. Body에서 쓰는 global/struct 함수와 일반 멤버, 명시적 ctor, enum payload도 준비한다. |
| P5 | `CheckTarget()`은 해당 impl의 target·trait와 struct의 선언 trait 목록을 읽는다. `CheckTraitConformance()`는 trait와 impl 양쪽의 함수 목록 및 시그니처를 읽는다. Memberwise ctor 합성은 struct 필드의 순서·이름·타입을 읽는다. | 명시적 ctor와 합성 ctor를 포함한 전체 struct ctor 후보. Impl 검사의 성공은 다음 단계로 넘어가는 조건이다. |
| P7 | P1·P4에서 등록된 이름·멤버·오버로드·enum payload와 해당 body owner의 시그니처. Struct 생성자 호출은 P5가 완성한 ctor 후보를 읽는다. | 번역된 함수 body. |

개별 선언의 `InitTypeParams`처럼 생성 직후 끝나는 초기화는 생성 경로의 불변식으로 본다. 목록이 모두 등록됐다는 조건은 그 목록을 실제로 읽는 경로에서 드러낸다. 예를 들어 필드 index를 정하는 P4의 `GetVarCount()`는 현재까지의 개수를 읽고, payload가 없는지 판단하는 P7의 enum 조회는 전체 등록 완료를 전제로 한다. 별도 `GuaranteeManager` 도입은 보류한다.

이전 커밋의 `ImplTraitTask`는 impl 선언과 자식 함수를 생성·등록하고 conformance를 검사하는 일을 한 P5 task에 묶었다. Trait 함수의 시그니처 해석과 `AddMember()`는 P4에 있었으므로, 검사만 먼저 실행되면 아직 등록되지 않은 requirement를 건너뛸 수 있었다. 기존 `PostBuildNonTypeSymbol` 경계는 전체 P4 순회 이후에 검사를 실행했다. [기존 ImplTraitTask](https://github.com/ioklo/citron/blob/develop/src/SmTranslator/SmImplTraitTranslation.cpp#L449-L543) · [trait 함수 등록](https://github.com/ioklo/citron/blob/develop/src/SmTranslator/SmTraitFuncTranslation.cpp#L58-L72)

## TypeAlias

- P1에서 같은 module의 모든 unit에 있는 alias의 이름과 binder를 수집한다. RHS는 P2에서 alias 선언의 lexical/unit context를 사용해 해석한다.
- Alias RHS 조회가 outer의 inherited type member까지 탐색하면 필요한 base 정보를 먼저 확정한다. Class의 base 표현식이 alias를 만나면 그 alias의 target을 먼저 확정한다. 직접 등록된 이름을 찾거나 nominal type의 identity만 얻는 데는 해당 class의 hierarchy 완료를 요구할 필요가 없다.
- 상속 조회가 아직 결론을 내릴 수 없는 상태에서 이름이 없다고 판단해 lexical outer로 진행하면, 나중에 발견될 inherited member 대신 다른 이름에 결합할 수 있다. P2 안에서 필요한 정보가 준비된 뒤 조회를 계속한다.
- P2가 성공하면 사용되지 않은 alias의 target도 해석돼 있고 class hierarchy 검사가 끝나 있다. 해석 요청의 순환과 실제 상속 그래프의 순환을 검출하는 일은 구분한다. 요청별 상태를 두고 필요한 해석을 먼저 수행하는 안은 구현 후보다.
- P2 이후 타입 표현식은 transparent alias의 target에 사용 위치의 generic arguments를 적용한 타입을 얻는다. 예를 들어 `type Item = T`에서 outer의 binder `T`는 P2에서 확정되고, `Outer<int>.Item`을 사용하면 `int`를 적용한다. Alias 이름에 대한 접근성 검사는 유지한다.

## 미확정 사항

Associated type의 제약을 해석해 저장하는 작업은 P4에 두고, impl의 type witness가 그 제약을 만족하는지는 P5 conformance 검사에서 확인하는 후보를 검토했다. 해당 impl의 type witness를 먼저 연결하고, 제약에 필요한 conformance를 판정한 뒤, 연결된 witness를 사용해 함수 requirement의 시그니처를 비교한다. 제약의 근거가 다른 impl이면 해당 conformance의 유효성이 필요하므로 P4의 등록 완료만으로는 충분하지 않다. P5 내부에서 그 의존성을 처리하는 방식은 미확정이다.

- P2의 alias/base 해석 의존성과 P4의 부모 impl·자식 함수 순서를 어떤 방식으로 보장할지.
- Associated type의 제약에서 읽는 첫 소비처와, 향후 P4 시그니처 해석에 제약 정보가 필요해질 경우의 선행 순서. Associated type 이름의 등록과 제약 해석 완료는 별개다.
- 별도 실행 경계를 제거한 뒤의 Phase 번호와 구체적인 소스 변경. 이번 기록에서 소스 변경과 빌드·테스트는 수행하지 않았다.

관련 기록은 [Phase 배치 기준](2026-12-02-phase-task-placement-strategy.md), [소비처 조사](2026-12-04-translation-guarantee-boundaries.md), [TypeAlias와 base 해석](2026-08-31-type-alias-and-base-resolution.md), [alias 해석 상태](2026-09-28-alias-resolution-and-parallelism.md)를 참고한다.
