# Translation 초기화 보장과 Phase 경계

날짜 2026-12-04. 검토 후보이며 Phase 계약은 미확정이다.

- `InitTypeParams`가 생성 직후 실행되는 경로에서는 생성 과정의 불변식으로 충분해 보인다. `RStructFuncDecl::Init`도 Phase4에서 `AddFunc`보다 먼저 실행된다. 이후 사용처가 요구하는 조건은 해당 함수 하나의 초기화와 오버로드 후보 전체의 등록 완료에 따라 달라진다.
- `REnumElemVarDecl`은 Phase1에서 생성되고 Phase4에서 `InitDeclType` 후 `AddVar`로 등록된다. 중간 객체는 task가 보유하므로 조회 경계에서는 enum element의 필드 목록 완료가 우선 검토 대상이다.
- 작업 트리에서는 `RTraitTypeDecl::Init`이 Phase2에 배치되어 있다. `SmTranslateTraitType`에서 `RTraitDecl::AddMember`는 호출하지 않으므로, 제약 초기화와 trait 멤버 등록은 별도 사실이다.
- Phase6의 memberwise ctor 합성은 Phase4에서 완성된 struct 필드를 읽는다. `AddCtor`는 Phase4 명시적 생성자와 Phase6 합성 생성자에 모두 쓰인다. 전체 생성자 후보를 읽는 body lookup은 Phase6 종료 이후에 실행된다.
- 여러 task의 산출물이 함께 필요한 곳은 기존 `SmPhaseManager` 순회의 완료 계약으로 표현하는 안을 먼저 검토한다. 같은 Phase에서 특정 task의 결과를 먼저 읽는 경로가 필요해지면 그 의존성은 별도로 다룬다. `ImplTrait`의 부모 초기화·멤버 완성·검사 배치는 작업 트리에서 진행 중이다.

관련 논의는 [Phase Task 배치 기준](2026-12-02-phase-task-placement-strategy.md)을 참고한다.

## 소비자가 전제하는 완성

현재 작업 트리의 `SmTranslator` 호출 경로를 기준으로 한다. Phase1은 `SmPhaseManager::Run`에 진입하기 전의 script 선언 수집을 가리킨다. 표의 범위는 각 소비가 필요로 하는 최소 정보이며, 현재 단계 경계는 그 정보를 여러 선언에 걸쳐 함께 준비한다.

| 소비처와 실행 시점 | 읽는 정보와 필요한 완성 | 현재 공급 경계 |
| --- | --- | --- |
| Phase2의 `SmStructTask::RunPhase2`, `SmTraitTypeTask::RunPhase2`와 Phase4의 시그니처·필드 타입 해석 | `SmTypeResolveScope::ResolveTypeIdentifier`가 읽는 binder와 탐색 대상 scope의 type 이름 및 arity. 이름이 없으면 outer로 진행하므로 탐색하는 각 scope의 type 이름 등록이 완료되어야 한다. | Phase1에서 구현된 nominal type 이름과 binder 등록. 함수 자신의 binder는 해당 선언 생성 경로에서 준비한다. |
| `SmImplTraitTask::RunPhase5`의 target 해석 | lexical outer의 direct type 이름과 target의 type parameter arity. target의 이름이 없다는 판단도 이 목록을 전제로 한다. | Phase1 선언 수집 종료. |
| `SmImplTraitTask::CheckTarget` | 해당 impl의 target·trait 초기화와 target struct의 적용된 trait 목록 전체. 목록을 전부 비교한 뒤 일치 항목이 없다는 진단을 낸다. | struct 목록은 Phase2의 `InitTraits`. 해당 impl의 target·trait는 검사 전에 초기화한다. |
| `SmImplTraitTask::CheckTraitConformance`와 `HasCorrespondFunc` | 해당 trait의 함수 requirement 목록과 각 시그니처, 해당 impl의 함수 목록과 각 시그니처. trait 목록 누락은 requirement 검사를 건너뛰게 하고 impl 목록 누락은 잘못된 불충족 진단을 낼 수 있다. | trait 함수는 Phase4의 `Init` 및 `AddMember`. impl 쪽은 해당 impl 함수 등록이 모두 끝난 뒤에 검사할 수 있으며, Phase5 내부 배치는 작업 중이다. |
| `SmStructTask::SynthesizeMemberwiseCtor`, Phase6 | 대상 struct의 `GetUnboundVars()` 전체와 필드 순서·이름·타입. 이 목록으로 ctor 파라미터를 구성한다. | Phase4의 struct 필드 생성 및 `AddVar` 종료. Phase4에서 필드 index를 매길 때 쓰는 `GetVarCount()`는 그 시점까지의 누적 개수다. |
| `SmDeclContext::ResolveIdentifier`, `SExp_MemberToImExp`, Phase7 | 탐색하는 scope의 namespace·type·함수·필드 또는 enum element 이름 표면. lookup miss로 outer로 넘어가는 결정과 이후 호출이 비교할 오버로드 후보 전체가 이 표면에 의존한다. | Phase1의 namespace·type·enum element 이름 등록과 Phase4의 global/struct 함수 및 struct 필드 등록. |
| struct 호출 해석의 `GetUnboundCtors`, Phase7 | 해당 struct의 전체 ctor 후보와 각 시그니처. | Phase4의 명시적 ctor와 Phase6의 memberwise ctor 등록 종료. |
| enum element의 값 변환과 호출 해석, Phase7 | `ImExpToReExp`는 `GetVarCount() == 0`으로 payload가 없는지 판단한다. `SExp_CallToImExp`는 `GetVarCount`·`GetUnboundVar`로 필드 개수·순서·타입을 읽는다. | element 이름은 Phase1, 해당 element의 payload 필드와 타입은 Phase4의 `InitDeclType` 및 `AddVar` 종료. |
| 함수별 `RunPhase7`과 `SmPhase7Context::Translate` | 그 body의 owner 선언, generic binder, 함수 signature 및 body context가 쓰는 `this` 정보. body 내 다른 이름의 조회에는 위 lookup 계약이 적용된다. | 해당 선언의 초기화 작업 종료. 예를 들어 global/struct 함수와 명시적 ctor는 Phase4에서 준비된다. |

## 소비 경로를 더 확인할 항목

- `SmImplTraitFuncTask::RunPhase5`는 `GetTarget()`으로 `this` 타입을 만들기 때문에 해당 부모 impl의 초기화를 먼저 요구한다. 자식들을 독립 task로 실행한다면 `CheckTraitConformance`는 해당 impl의 마지막 자식 등록 뒤에 실행되어야 한다. 작업 트리의 `SmImplTraitTranslation.cpp`는 전환 중이므로 현재 두 순서가 보장된다고 판단하지 않았다.
- `RTraitTypeDecl::Init`은 Phase2에서 제약을 저장한다. 조사한 경로에서는 해당 제약 목록을 읽는 소비처를 찾지 못했다. `SmTranslateTraitType`에 멤버 등록 호출이 없으며 `RTraitDecl::GetTypeMember`는 `nullptr`을 반환한다. 작업 트리의 Phase3 순회에는 구체적인 `RunPhase3` task 구현을 찾지 못했다.
- struct dtor body는 해당 task가 Phase4에서 만든 선언을 Phase7에 사용한다. 조사한 번역 경로의 `StructDtorTask::RunPhase4`에는 `AddDtor` 호출이 없으므로, 이를 근거로 dtor 목록 등록 완료를 Phase4 계약에 넣을 수 없다. Class 상속 및 type alias 경로도 구현 상태상 별도 검토가 필요하다.

우선 기존 단계 경계로 설명되는 의존성은 type 이름과 binder 수집, struct trait 목록 해석, 명시적 signature·필드 등록, 합성 ctor 등록이다. Phase4에서 함께 끝나는 정보도 소비 범위는 다르다. Phase5의 conformance 검사는 trait 함수 requirement만 읽고, Phase6의 합성은 struct 필드만 읽는다. `GetVarCount()`처럼 부분 상태도 정상인 getter에는 전체 완료 검사를 일괄 적용하기 어렵다.
