# TODO

PRD([prd.md](prd.md)) 대비 현재 스캐폴드에서 비어 있거나 단순화된 부분을 정리한 목록. README의 "현재 범위 및 남은 작업"과 빌드 검증 중 발견한 이슈를 통합했다.

## 버그 / 설계 결함

- [x] ~~단일 명령 모드가 상태를 유지하지 못함~~ → CLI 문법을 `json_crud <file> <command> [args...]`로 바꿔 `load`와 실제 명령이 항상 같은 프로세스 안에서 함께 실행되도록 했다(`main.cpp`). `json_crud help`만 파일 없이 예외적으로 허용한다. REPL 모드(인자 없이 실행)는 그대로 유지(PRD F-25).
- [x] ~~삭제 시 확인 프롬프트 없음~~ → `CommandDispatcher`(콘솔 I/O 담당 계층)에 확인 프롬프트를 추가했다. `CommandProcessor`(순수 로직)는 손대지 않고, I/O 어댑터인 `CommandDispatcher::execute`에서 `delete` 명령을 가로채 `'경로' 경로를 삭제할까요? ... y`를 확인한 뒤에만 실제 삭제를 위임한다. `delete <path> --force`로 확인을 건너뛸 수 있다(PRD F-10). REPL/스모크 테스트로 취소·확인·`--force` 세 경로 모두 확인함.

## 기능 미구현 (PRD 대비)

- [ ] **검색 조건 연산자**: 현재 `search <key>`는 키 이름 완전 일치만 지원. `==`, `!=`, `>`, `<`, `contains` 등 비교 연산자 기반 필터링 미구현(F-13).
- [ ] **검색 결과 연계 일괄 작업**: 필터링된 결과에 대해 일괄 삭제/수정하는 기능 없음(F-15).
- [x] ~~스키마 검증 심화~~ → 3단계에서 이미 만든 재귀 구조(`validateNode`)에 `items`(배열 원소 스키마, 중첩 배열-객체 조합까지 재귀 확인), `pattern`(`std::regex`), `minimum`/`maximum`(숫자 범위) 검사를 추가했다. 새 테스트 5개(`tests/test_schema_validator.cpp`, 총 11케이스)로 검증(F-17).
- [x] **원본 포맷 보존(키 순서만)**: `nlohmann::json`(내부적으로 키를 알파벳순 정렬)을 `nlohmann::ordered_json`(삽입 순서 유지)으로 전면 교체했다. `JsonDocument`/`Crud`/`Search`/`SchemaValidator`/`History`/`CommandProcessor`와 관련 테스트 전부를 이 타입으로 바꿨다. `HistoryEntry`는 `NLOHMANN_DEFINE_TYPE_INTRUSIVE`가 내부적으로 `nlohmann::json`을 하드코딩하고 있어 `ordered_json`과 호환되지 않는 것을 발견해, 수동 `to_json`/`from_json` 프렌드 함수로 대체했다. **범위 밖으로 남긴 것**: JSON은 주석을 지원하지 않고 DOM 파서는 원본 공백/들여쓰기를 기억하지 않으므로, 완전한 바이트 단위 포맷 보존(주석, 커스텀 들여쓰기)은 이번에 다루지 않았다 — 필요하다면 원본 텍스트를 별도로 보관하고 diff 패치를 적용하는 식의 훨씬 큰 작업이 된다.
- [ ] **백업/이력 보관 정책**: 백업 최대 개수, 보관 기간 등의 정책 미구현(F-24). 현재는 무한정 누적됨.
- [ ] **롤백 명령**: 이력 조회(`history`)는 되지만 특정 시점으로 되돌리는 `rollback` 명령이 없음(F-23).
- [x] ~~자동 스키마 검사 연동~~ → `schema <file>` 명령으로 활성 스키마를 지정하면(`schema`만 입력 시 해제) 이후 `set`/`add`가 적용 전 미리보기 사본에 대해 자동으로 `SchemaValidator::validate`를 실행하고, 위반 시 예외로 적용을 취소한다(PRD가 말한 "확인"은 `CommandProcessor`가 대화형 I/O를 갖지 않는 현재 구조상 인터랙티브 확인 대신 기본 거부 + `--force` 강행으로 구현). 이 과정에서 `Repl::tokenize`가 여전히 "명령어, 인자1, 나머지 줄"의 3토큰 파서라 `set age 99 --force`가 인자2 하나로 뭉쳐 JSON 파싱에 실패하는 걸 발견해, 공백 분리 + 따옴표/중괄호/대괄호 인지 토크나이저로 교체했다(아래 "보류" 항목도 함께 해소)(F-19).

## 품질 / 인프라

- [x] ~~`get`이 내부적으로 `nlohmann::json` 전체를 복사(`Crud::get`)해서 조회함~~ → `stepConst(const json*, PathSegment)` 헬퍼를 추가해 문서 전체가 아니라 최종 노드 하나만 복사하도록 바꿨다. `Append` 세그먼트(`path[]`로 끝나는 조회)만 예외인데, 기존에는 복사본에 실제로 push_back한 뒤 그 값(항상 `null`)을 반환했었다 — 이제는 정적 `null` 상수를 반환해 관측 가능한 결과(항상 `null`)를 그대로 유지한다.
- [x] ~~CRUD/Search/History/Backup 각각에 대한 단위 테스트 없음~~ → `Crud`/`Search`/`SchemaValidator`/`Backup`/`History` 전부 테스트 추가 완료(`tests/test_crud.cpp`, `tests/test_search.cpp`, `tests/test_schema_validator.cpp`, `tests/test_backup.cpp`, `tests/test_history.cpp`). `History`는 실제 파일 I/O를 임시 디렉터리에 대해 직접 수행하는 방식으로 테스트(`record`→`load` 라운드트립, 다중 기록 순서 보존, 존재하지 않는 로그 파일 조회, null old/new 값 보존).
- [ ] 대용량 파일(NF-1)에 대한 성능 측정/스트리밍 파싱 검토 없음.
- [x] ~~`CommandProcessor`는 이제 테스트 가능하지만 아직 테스트가 없음~~ → `tests/test_command_processor.cpp`(13케이스) 추가: load/get/set/add/delete/search/validate/history 각각의 성공 경로, set의 디스크 반영 확인, 로드 전 명령·인자 누락·알 수 없는 명령어의 통일된 `오류: ` 접두사 확인. `CommandDispatcher`의 삭제 확인 프롬프트(콘솔 I/O)는 여전히 자동화 테스트 없이 수동 스모크 테스트로만 검증했다 — 필요해지면 `std::cin`을 주입 가능하게 바꿔야 한다.

## 리팩토링 로드맵 (클린 코드 → 실행 순서)

아래는 같은 이슈들을 "무엇이 문제인가"가 아니라 "어떤 순서로, 어떤 안전장치를 갖추고 고쳐야 하는가"로 재구성한 것이다. 원칙은 하나: **테스트 없는 리팩토링은 리팩토링이 아니라 도박이다.** 커버리지가 없는 `CommandDispatcher`/`Repl`을 먼저 손대면 회귀를 발견할 방법이 없으므로, 안전망(0단계)을 깔기 전에는 구조를 바꾸지 않는다. 각 단계는 앞 단계가 만든 이음매(seam)에 의존하므로 순서를 건너뛰면 다음 단계가 더 위험해진다.

### 0단계 — 안전망 확보 (Characterization Test), 다른 모든 단계의 전제조건

- [x] **Crud/Search/SchemaValidator에 특성화 테스트 추가**: 셋 다 순수 함수형(입출력만 있고 `cout`/`cin`/파일시스템 협력 객체 없음)이라 지금 당장 테스트 비용이 가장 싸다. 아래 1~4단계에서 이 세 클래스의 내부 구조를 바꿀 것이므로, 그 전에 현재 동작을 고정하는 테스트부터 채운다. 순서를 반대로 하면(코드 먼저 바꾸고 테스트는 나중에) 리팩토링이 새 버그를 심었는지 알 방법이 없다. → `tests/test_crud.cpp`(15케이스), `tests/test_search.cpp`(2케이스), `tests/test_schema_validator.cpp`(4케이스) 추가, 전체 24케이스/45assertion 통과.
- [x] ~~CommandDispatcher/Repl에 출력 이음매(seam) 도입~~ → 2단계에서 `CommandProcessor`를 분리하며 해결. 별도 `Sink` 인터페이스 대신 `cmd*`가 `std::string`을 반환하게 해서 그 반환값 자체가 이음매가 되도록 했다(테스트가 `cout`을 가로챌 필요가 없어짐). `Repl`은 여전히 `std::cin`에 직접 결합되어 있으나, `CommandDispatcher`/`CommandProcessor`는 이제 완전히 테스트 가능하다 — `Repl`의 입력 이음매는 필요해지면 별도로 다룬다.

### 1단계 — 저위험 추출 (동작 변경 없음, 순수 기계적 리팩토링)

0단계 테스트가 있으면 아래는 Extract Method/Constant 수준의 기계적 변경이라 가장 먼저, 가장 안전하게 처리할 수 있다.

- [x] **Extract Method — `CommandDispatcher::applyChange(op, path, oldValue, newValue)`**: `cmdSet`/`cmdAdd`/`cmdDelete`에 반복되는 `save(); history_->record({...})` 블록을 하나로 합친다. 세 곳을 동시에 고치다 하나를 빠뜨리는 사고를 원천적으로 막는다.
- [x] **Extract Method — `Crud::ensureContainer(current, wantArray, createMissing)`**: `step()`의 `Kind::Key`/`Kind::Append` 분기에 복붙된 "타입 불일치 → createMissing이고 null이면 변환, 아니면 throw" 구조를 하나의 헬퍼로 합친다.
- [x] **Replace Magic Literal with Named Constant**: `.backup`, `.history.jsonl`, `.tmp`, `dump(2)`의 들여쓰기 폭, `SchemaValidator`의 `"$"`/`"$."` 경로 접두사를 각 클래스의 `static constexpr`로 추출한다. 동작은 그대로이므로 테스트로 즉시 확인 가능.
- [x] **Introduce to_json/from_json — `HistoryEntry`**: `History::record`/`load`가 각각 손으로 나열하는 5개 필드 매핑을 `NLOHMANN_DEFINE_TYPE_INTRUSIVE(HistoryEntry, ...)`로 단일화해 두 함수가 어긋날 가능성을 제거한다.

### 2단계 — 책임 분리 (SRP), 1단계가 끝난 뒤에만 안전

1단계에서 로직이 이미 헬퍼로 뽑혀 있어야 클래스를 가르는 경계가 명확해진다. 순서를 뒤집으면(먼저 클래스를 가르고 나중에 중복 제거) 중복 코드가 두 클래스에 걸쳐 퍼지게 된다.

- [x] **Extract Class — CommandDispatcher를 "명령 처리(순수 로직)"와 "콘솔 출력"으로 분리**: 애초 계획한 `OutputSink` 인터페이스 주입 대신, `cmd*`가 `std::cout` 없이 결과를 `std::string`으로 반환하는 더 단순한 형태로 구현했다(반환값 자체가 이미 이음매라 별도 인터페이스가 불필요했다). 새 `CommandProcessor`(순수 로직, `execute(args) -> std::string`)와 `CommandDispatcher`(그 결과를 `std::cout`에 출력만 하는 얇은 어댑터)로 분리. `main.cpp`/`Repl.cpp`는 `CommandDispatcher` 호출부를 그대로 쓰므로 변경 없음.
- [x] **Unify Error Handling Policy**: 인자 검증도 `std::invalid_argument`를 던지도록 통일해 `CommandProcessor::execute`의 단일 `catch` 블록에서 전부 `"오류: " + e.what()`로 반환한다. **의도된 표시 문구 변경**: 기존에는 "사용법: ...", "스키마 파일을 열 수 없습니다: ...", "알 수 없는 명령어입니다: ..."가 접두사 없이 출력됐지만, 이제 다른 오류들과 동일하게 `오류: ` 접두사가 붙는다(예: `오류: 사용법: get <path>`). 정상 응답(로드/수정/추가/삭제 완료, 검색/이력 결과)의 텍스트는 리팩토링 전과 동일.
- [x] **Encapsulate Field — `JsonDocument::root()`**: 가변 `root()` getter를 제거하고 `mutate(std::function<void(json&)>)`를 추가했다. `Crud::set/add/remove`의 시그니처는 그대로 두어(`nlohmann::json&`를 직접 받음) 기존 `Crud` 단위 테스트가 전부 그대로 통과하도록 하고, `CommandProcessor`가 `document_.mutate([&](auto& root){ Crud::set(root, ...); })` 형태로 감싸 호출하도록만 바꿨다.

### 3단계 — 설계 재구성 (동작이 바뀌는, 위험도가 더 높은 변경)

여기부터는 단순 추출이 아니라 구조 자체를 바꾸는 리팩토링이라, 0~2단계의 테스트/이음매가 갖춰진 뒤에 진행한다.

- [x] **Replace Flat Validation with Recursive Structure — SchemaValidator**: 공개 API(`validate(data)`)는 그대로 두고, 내부에 `validateNode(schema, data, path, errors)` 재귀 헬퍼를 추가했다. `properties`를 순회하다 자식 필드가 있으면 그 하위 스키마/데이터/경로로 재귀 호출해 `type`/`required`/`properties`를 임의 깊이까지 검사한다. 기존 4개 테스트는 문자 그대로 통과하고, 중첩 `object` 검증(`$.address.city` 같은 경로)과 중첩 타입 불일치(`$.address`)를 확인하는 테스트 2개를 추가했다(`tests/test_schema_validator.cpp`). 배열 아이템 스키마·패턴/범위 검사는 여전히 "기능 미구현"(F-17) 섹션에 남아 있지만, 이제 구조상 재귀 케이스가 이미 있으므로 증분 추가가 가능하다.
- [x] **Introduce Seam — Backup의 시계 의존성 주입 + 충돌 해결**: `Backup` 생성자가 `Clock`(`std::function<system_clock::time_point()>`)을 받도록 바꿔(기본값은 `system_clock::now`) 테스트에서 고정된 시각을 주입할 수 있게 했다. 추가로 인스턴스별 시퀀스 카운터를 파일명에 붙여 같은 밀리초에 여러 번 백업해도 파일명이 겹치지 않도록 했다(`{stem}_{ms}_{seq}{ext}`로 파일명 형식이 바뀜 — 디스크에 남는 백업 파일명 포맷이 달라지는 의도된 변경이며, 이 이름을 파싱하는 다른 코드는 없음을 확인함). 실제 파일시스템 호출(`std::filesystem::create_directories`/`copy_file`)은 추상화하지 않았다 — 임시 디렉터리로 충분히 테스트 가능해 별도 인터페이스 도입은 과도하다고 판단(`tests/test_backup.cpp` 2개 케이스로 검증).

### 해소된 YAGNI 항목

- [x] ~~Repl::tokenize의 3토큰 전용 파서~~ → F-19(자동 스키마 검사의 `--force`)에서 실제로 3개 이상의 인자가 필요해지자 곧바로 문제가 됐다(`set age 99 --force`가 인자2 하나로 뭉쳐 파싱 실패). 예고했던 대로 이 시점에 공백 분리 + `"..."`/`{...}`/`[...]` 괄호 인지 토크나이저로 교체했다(`Repl.cpp`). 내부에 공백이 있는 JSON 값(`{"name": "Bob Smith"}`)은 여전히 괄호 안이라 한 토큰으로 유지되고, 그 외에는 공백 기준으로 몇 개든 인자를 나눌 수 있다.
