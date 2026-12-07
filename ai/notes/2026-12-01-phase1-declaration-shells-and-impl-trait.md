# Phase1 선언 쉘과 ImplTrait 번역 순서

날짜: 2026-12-01  
상태: 설계 논의. Phase1의 일반 규칙과 `EnsurePhaseNComplete`의 세부 구현은 미확정.

## 기존에 ImplTrait를 Phase5에서 만드는 이유

커밋 `15ca40f2` 기준으로 분석했다. 당시 작업 중인 working copy는 분석에 사용하지 않았다.

- Phase1에서 `RTraitDecl`을 생성하고 type parameter를 초기화한 뒤 이름 lookup에 등록한다.
- Phase2에서 대상 struct의 trait 목록을 해석하고 초기화한다.
- Phase4에서 trait requirement 함수의 시그니처를 초기화하고 trait의 멤버 목록에 등록한다.
- Phase5의 `SmImplTraitTask::RunPhase5()`는 impl 생성, target과 trait 해석, `CheckTarget()`, impl 함수 생성·초기화·등록, `CheckTraitConformance()`를 한 작업으로 수행한다. impl 함수 body 번역은 Phase7이다.

Phase5 경계가 보장하는 것은 `CheckTraitConformance()`가 읽는 trait requirement의 시그니처와 멤버 목록의 완성이다. trait 이름은 Phase1 이후 찾을 수 있고, 대상 struct의 trait 목록은 Phase2 이후 읽을 수 있다. impl 객체 생성과 검사가 한 작업에 묶여 있어서 생성도 Phase5에서 일어난다. 이는 코드에서 확인한 의존 관계이며 최초 작성 의도는 확인하지 않았다.

## Phase1에서 무엇을 준비할지

권장 방향은 Phase1에서 선언 영역의 syntax를 모두 방문해 각 `SmTranslate*`에서 후속 task를 등록하고, 뒤 단계가 이름으로 선참조할 선언을 lookup에 올리는 것이다. 소스에 명시된 선언의 `RDecl*`도 해당 함수에서 만드는 것을 기본 패턴으로 두면 생성 위치와 task 등록 위치를 함께 찾기 쉽다.

선참조를 보장하려면 쉘 할당과 이름 등록을 구분해야 한다. 예를 들어 `impl S : Tr`이 `S`와 `Tr`보다 앞에 있어도 Phase1이 끝나면 두 이름이 lookup에 있어야 한다. `EnsurePhaseNComplete`는 찾아낸 선언에서 필요한 초기화를 완료하는 데 사용한다. 반면 시그니처가 필요한 key나 overload 등록은 초기화 단계까지 미룰 수 있다.

모든 `RDecl*`의 Phase1 생성을 강제할 필요는 없다. Phase6에서 합성하는 생성자와 body 번역 중 발견하는 lambda는 생성되는 단계에 둔다. 일반 이름 lookup에 노출되지 않는 `RImplTraitDecl`과 `RImplTraitFuncDecl`도 이번 구조에서는 Phase1에서 만드는 편이 자연스럽다. 부모 쉘을 자식 번역 함수에 넘겨 자식 쉘과 task를 등록할 수 있기 때문이다.

## ImplTrait 분리안

| 단계 | 작업과 선행 조건 |
| --- | --- |
| Phase1 | `SmTranslateImplTrait`에서 부모 쉘과 task를 만들고, 자식 syntax를 방문해 `SmTranslateImplTraitFunc`에서 자식 쉘과 Phase4·Phase7 task를 등록한다. |
| Phase4, impl | target과 trait를 해석하고 impl을 초기화·등록한 뒤 `CheckTarget()`을 수행한다. struct의 trait 목록은 기존 Phase2 경계로 보장된다. struct에는 별도 Phase4 task가 없다. |
| Phase4, impl 함수 | 부모 impl의 Phase4 완료를 보장한 뒤 자체 시그니처와 `this`를 초기화하고 부모의 멤버 목록에 등록한다. 여기서 requirement 매칭을 하지 않는다면 trait의 전체 requirement 시그니처를 기다릴 필요는 없다. |
| Phase5, impl | trait requirement와 impl 함수의 Phase4 작업이 모두 끝난 뒤 `CheckTraitConformance()`를 실행한다. 전역 Phase4 순회를 유지하면 기존 경계가 이 조건을 보장한다. |
| Phase7, impl 함수 | 함수 body를 번역한다. |

부모 impl의 Phase4 완료는 자신의 초기화와 등록을 뜻한다. 자식 함수는 부모 Phase4에 의존하므로 부모 Phase4에서 자식 전체의 완료를 요구하면 순환한다. impl의 lexical outer는 target 해석 전에 사용할 수 있어야 한다. Phase1에서 자식의 generic index나 선언 context까지 구성한다면 부모 generic binder도 그 시점에 준비한다. canonical impl key와 그 key를 이용한 등록은 Phase4에서 확정할 수 있다.

`EnsurePhaseNComplete`는 phase 순회 안에서 필요한 task를 먼저 실행하는 후보다. 도입한다면 `(task, phase)`별로 실행 상태를 관리해 바깥 순회에서의 중복 실행을 막고, 실행 중인 작업에 재진입하면 순환으로 진단하며, 실패는 호출자에게 전파한다. 이번 분리에서 필요한 같은 단계 의존성은 impl 함수 Phase4가 부모 impl Phase4를 요구하는 것이다. Phase5를 개별 선행 실행하도록 확장할 때는 양쪽 멤버의 Phase4 완료를 명시적으로 보장해야 한다.

관련 기록: [선언 모델](../wiki/compiler/declaration-model.md), [번역 task 스케줄링](../wiki/compiler/translation-task-scheduling.md), [coroutine scheduler 철회](2026-11-06-coroutine-scheduler-withdrawal.md).
