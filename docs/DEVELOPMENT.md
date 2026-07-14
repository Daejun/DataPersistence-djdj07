# 개발 가이드

이 프로젝트를 수정하거나 새 명령을 추가하려는 개발자를 위한 문서. 사용자 관점의 명령어 설명은 [USAGE.md](USAGE.md), 빌드 방법은 [../README.md](../README.md) 참고.

## 아키텍처

```
main.cpp
  └─ REPL(대화형) 또는 CommandDispatcher.execute(argv)를 직접 호출(단일 명령 모드)

Repl                     — std::cin에서 한 줄씩 읽어 토큰화하고 CommandDispatcher에 넘김
  └─ CommandDispatcher    — 콘솔 I/O 전용 얇은 어댑터: 결과를 출력하고, delete 확인 프롬프트만 담당
       └─ CommandProcessor — 순수 로직: 결과를 std::string으로 반환, std::cout/std::cin 없음
            ├─ JsonDocument     — 로드/저장(atomic write), root()는 const만 공개, 쓰기는 mutate()로만
            ├─ Crud             — 경로 기반 조회/생성/수정/삭제 (JsonPath로 경로 파싱)
            ├─ Search           — 키 이름으로 트리 전체 탐색
            ├─ SchemaValidator  — type/required/properties/items/pattern/min·max 재귀 검증
            ├─ History          — 변경 이력을 JSON Lines로 기록/조회
            └─ Backup           — 저장 전 백업 파일 생성 (시계 주입 가능)
```

핵심 설계 결정:

- **`CommandProcessor`는 I/O를 하지 않는다.** 모든 `cmd*` 메서드는 `std::string`을 반환하고, 콘솔 출력은 `CommandDispatcher`(딱 한 줄, `std::cout << processor_.execute(args) << "\n";`)가 담당한다. 이 덕분에 `tests/test_command_processor.cpp`가 `std::cout`을 가로챌 필요 없이 반환값만 비교해서 모든 명령을 테스트한다.
- **오류는 항상 예외로 던진다.** 인자 누락이든(`std::invalid_argument`) 도메인 오류든(`std::runtime_error`) `CommandProcessor::execute`의 단일 `catch` 블록에서 `"오류: " + e.what()`로 통일해서 반환한다. 새 명령을 추가할 때도 이 규칙을 따른다 — "사용법 출력하고 그냥 return" 같은 두 번째 오류 처리 경로를 만들지 않는다.
- **`JsonDocument`는 쓰기를 `mutate()`로만 허용한다.** `root()`는 `const` 참조만 반환하므로, 값을 바꾸려면 반드시 `document_.mutate([&](nlohmann::ordered_json& root) { ... });`를 거친다. `Crud::set/add/remove`는 여전히 평범한 `nlohmann::ordered_json&`를 받는 순수 함수라 `JsonDocument` 없이도(테스트에서처럼) 그대로 쓸 수 있다.
- **JSON 타입은 `nlohmann::ordered_json`이다(`nlohmann::json`이 아님).** 키 삽입 순서를 보존하기 위해서다. 새 코드에서 실수로 `nlohmann::json`을 쓰면 `JsonDocument`/`Crud` 등과 타입이 맞지 않아 컴파일이 깨진다 — 항상 `nlohmann::ordered_json`을 사용한다. `NLOHMANN_DEFINE_TYPE_INTRUSIVE`는 내부적으로 `nlohmann::json`을 하드코딩하고 있어 `ordered_json`에는 못 쓴다는 점도 기억해 둘 것(`History.h`의 수동 `to_json`/`from_json`이 그 예).

## 새 명령 추가하는 법

예: `count <key>` 명령(주어진 키가 몇 번 나오는지 세는 명령)을 추가한다고 하자.

1. **`src/CommandProcessor.h`**에 private 메서드 선언을 추가한다.
   ```cpp
   std::string cmdCount(const std::vector<std::string>& args) const;
   ```
2. **`src/CommandProcessor.cpp`**에 구현한다. 규칙:
   - `ensureLoaded()`로 시작(파일이 필요한 명령이라면).
   - 인자가 부족하면 `throw std::invalid_argument("사용법: count <key>");` — 사용법 메시지를 직접 출력하지 않는다.
   - 결과는 `return`으로 문자열을 돌려준다. `std::cout`을 쓰지 않는다.
   ```cpp
   std::string CommandProcessor::cmdCount(const std::vector<std::string>& args) const {
       ensureLoaded();
       if (args.empty()) {
           throw std::invalid_argument("사용법: count <key>");
       }
       auto matches = Search::findByKey(document_.root(), args[0]);
       return std::to_string(matches.size());
   }
   ```
3. **`execute()`의 dispatch table**(`CommandProcessor.cpp`)에 한 줄 추가한다.
   ```cpp
   if (command == "count") return cmdCount(rest);
   ```
4. **`cmdHelp()`** 문자열에 사용법을 추가한다.
5. 명령이 콘솔에서만 필요한 부가 동작(확인 프롬프트 등)을 요구하면 `CommandDispatcher::execute`에 그 부분만 추가한다(예: `delete`의 확인 프롬프트가 이 계층에 있다) — `CommandProcessor`에 I/O를 넣지 않는다.
6. **`tests/test_command_processor.cpp`**에 성공 케이스와 오류 케이스(인자 누락 등)를 추가한다. `tests/CMakeLists.txt`에 새 테스트 파일을 만들었다면 등록한다.
7. 빌드하고 테스트한 뒤(아래 참고), 필요하면 [USAGE.md](USAGE.md)와 [../README.md](../README.md)를 갱신한다.

## 빌드 & 테스트

```
cmake -S . -B build
cmake --build build
ctest --test-dir build          # 또는 ./build/tests/json_crud_tests
```

Windows에서 새 셸을 열면 MinGW 도구 PATH가 비어 있을 수 있다:

```powershell
$env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")
```

## 테스트 작성 규칙

- `Crud`/`Search`/`SchemaValidator`처럼 순수 함수형 클래스는 협력 객체 없이 직접 테스트한다(`tests/test_crud.cpp` 등 참고).
- `Backup`/`History`처럼 파일 I/O가 필요한 클래스는 `std::filesystem::temp_directory_path()` 아래 임시 파일/디렉터리를 만들어 테스트하고, 테스트 끝에 반드시 정리한다. `Backup`은 시계를 생성자에 주입할 수 있으므로(`Backup(dir, [fixedTime]{ return fixedTime; })`) 실제 시계에 의존하지 않는다.
- `CommandProcessor`는 실제로 파일을 로드/저장하므로 임시 파일 기반으로 테스트한다(`tests/test_command_processor.cpp`의 `writeTempFile`/`cleanupArtifacts` 패턴을 따른다). `.backup/`은 항상 현재 작업 디렉터리 기준으로 생기므로 테스트 정리 시 `std::filesystem::remove_all(".backup")`도 함께 지운다.
- `CommandDispatcher`/`Repl`은 `std::cin`/`std::cout`에 직접 결합돼 있어 자동화 테스트가 없다 — 수동으로 REPL을 통해 스모크 테스트한다(입력 이음매가 필요해지면 그때 추가로 다룬다).

## 남은 작업

[TODO.md](../TODO.md) 참고.
