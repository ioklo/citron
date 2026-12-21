- 헤더 상단은 다음 순서로 작성한다. 해당하지 않는 항목은 생략한다.
  1. 공개 헤더인 경우 첫 줄에 `// @public`
  2. `#pragma once`
  3. 자기 프로젝트의 Config 헤더는 해당 헤더에서 API 매크로를 사용할 때만 포함한다. 예를 들어 `RSYMBOL_API`를 사용할 때는 `"RSymbol/RSymbolConfig.h"`를 다른 헤더보다 먼저 포함한다.
  4. 시스템 헤더 (예: `<concepts>`, `<variant>`)
  5. 다른 프로젝트의 헤더 (`Infra` → `Logging` → `Syntax` → `ESymbol` → `NSymbol` → `RSymbol` → `MIR` → `QIR` 등 프로젝트 순서)
  6. 자기 프로젝트의 나머지 헤더

- 공개 헤더와 비공개 헤더는 다음 규칙에 따라 참조한다.
  - ProjectGenerator는 이 표시를 보고 다른 프로젝트에서 `"프로젝트명/헤더이름.h"`로 참조할 수 있도록 전달 헤더를 만든다.
  - 공개 헤더에서 다른 공개 헤더를 include할 때는 **같은 프로젝트, 같은 디렉터리에 있어도 프로젝트명을 붙인다.** 다른 프로젝트에서 이 헤더를 읽을 때도 내부 include를 찾을 수 있어야 한다.
  - 공개 헤더에서는 비공개 헤더를 include하지 않는다. `.cpp`와 비공개 헤더에서는 같은 프로젝트의 헤더를 파일명만으로 참조한다.
  - 예를 들어 Infra의 공개 헤더 `StringWriter.h`에서는 다음과 같이 쓴다.

  ```cpp
  // @public
  #pragma once
  #include "Infra/InfraConfig.h"
  #include "Infra/IWriter.h"
  ```

- ```std::expected```는 접두사 ```e_```를, ```std::optional```은 접두사 ```o_```를 붙인다
사용할때 ```*```로 참조해야할거라는걸 알게된다
```cs

std::expected<MLoc*, DiagPtr> GetMLoc();
std::optional<size_t> GetIndex();

auto e_mLoc = GetMLoc();
auto o_index = GetIndex(); 
```

- 접두어만 다른 리턴값을 가지는 interface는 Get다음에 접두어를 붙인다

```
GetBaseStruct는

NStructDecl* GetNBaseStruct(); // GetBaseNStruct하면 N을 어디에 붙일지 헷갈리기 시작한다 
RStructDecl* GetRBaseStruct(); // 무조건 Get다음에 붙이는 것으로
```

- ```std::variant```는 직접 노출하지 않고 class로 감싸서 사용한다
  - wrapper class 내부에 ```using Variant = std::variant<...>;```를 둔다.
  - forwarding constructor를 두되 자기 자신 타입은 제외한다.
  - 필요하면 ```Visit``` member function으로 ```std::visit```을 감싼다.

```cpp
class RName
{
    using Variant = std::variant<RName_Normal, RName_Reserved>;

    Variant v;

public:
    template<typename T> requires (!std::same_as<std::remove_cvref_t<T>, RName>) && std::constructible_from<Variant, T&&>
    RName(T&& t) : v{std::forward<T>(t)} {}

    template<typename... TArgs>
    auto Visit(TArgs&&... args) { return std::visit(std::forward<TArgs>(args)..., v); }
};
```

- class member 순서는 대략 다음 순서를 따른다
  - nested type 정의
  - member variable
    - 생성자에서 바로 세팅되는 변수
    - 동적으로 채워지는 변수
    - component
    - 외부에서 주입한 dependency
  - class의 일반 함수
  - class의 interface 함수
    - 상속 순서대로 배치한다.
    - interface section은 ```public: // from Interface``` 형태로 표시한다.

- override하는 interface 함수는 특별한 이유가 없으면 cpp에 구현한다

- 다중 interface 구현 중 이름이 충돌하면 interface 이름을 함수 이름 앞에 붙인다
  - 예: ```RTypeDecl_GetDecl()```, ```RFuncDecl_GetDecl()```
  - 되도록 대표 함수 하나만 노출하고, 중복되는 함수는 제거한다.
  - 다른 interface의 같은 개념이 필요하면 해당 interface를 통해 대표 declaration을 얻은 뒤 호출한다.

- reference parameter와 reference/value return helper를 사용한다
  - 실제 ```const T``` 객체는 사용하지 않는다.
  - ```const std::vector<T>&``` parameter는 ```std::span<T>```로, ```const std::string&``` parameter는 ```std::string_view```로 쓴다. view는 값으로 전달한다.
  - 그 외 ```const T&``` parameter는 ```InRef<T>```로 쓴다.
  - ```T&```와 ```T&&``` parameter는 각각 그대로 쓴다.
  - ```TakeRef<T>```는 별도의 semantic 분류가 아니라 lvalue(```T&```)와 rvalue(```T&&```)를 모두 받아야 할 때 사용하는 도구다. forwarding reference를 우선 사용하고, 복잡해지면 ```TakeRef<T>```를 사용한다.
  - ```TakeRef<T>```를 값으로 저장할 때는 ```Take()```를 사용한다. lvalue 입력은 복사하고 rvalue 입력은 이동한다.
  - ```std::shared_ptr<T>```에는 ```InRef<std::shared_ptr<T>>``` / ```TakeRef<std::shared_ptr<T>>``` 대신 ```InRefPtr<T>``` / ```TakeRefPtr<T>```를 사용한다. ```(*t)->``` 대신 ```t->```로 접근한다.
  - ```InRefPtr<T>```는 wrapper 그대로 전달하고, 소유권을 공유하여 저장할 때 ```Share()```를 호출한다. ```TakeRefPtr<T>```는 lvalue/rvalue에 따른 복사/이동이 필요할 때 사용한다.
  - helper와 view는 원본을 소유하지 않는다. 호출 이후 보관할 때는 원본 수명을 보장하거나 소유하는 값으로 복사/이동한다.
  - 상세 결정은 [Ref parameter 및 view 사용 규칙](../ai/notes/2026-11-25-ref-parameter-and-view-policy.md)을 참고한다.
  - 함수 return에서 ```T&```와 ```T```를 모두 허용해야 하면 ```RefOrOwn<T>```를 쓴다.

- component는 private inheritance보다 member variable로 포함한다

- constructor만으로 완성하기 어려운 객체는 constructor와 ```Init...``` 함수로 단계 초기화를 분리할 수 있다
  - 순환 참조, factory 구성, type parameter와 body 정보의 지연 주입처럼 한 번에 완성하기 어려운 경우에만 사용한다.
  - 현재는 ```Init...``` 호출 누락을 강제 확인하는 공통 장치가 없으므로, 새로 도입할 때는 호출 순서와 소유자를 명확히 둔다.
