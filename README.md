# json_crud

JSON 파일을 파싱하고 CRUD, 검색/필터링, 스키마 검증, 백업/변경이력을 제공하는 C++ 콘솔 애플리케이션. 상세 요구사항은 [prd.md](prd.md) 참고.

## 빌드

```
cmake -S . -B build
cmake --build build
```

CMake의 `FetchContent`가 빌드 시 [nlohmann/json](https://github.com/nlohmann/json)과 [GoogleTest](https://github.com/google/googletest)를 자동으로 내려받는다(인터넷 연결 필요).

## 실행

REPL 모드:

```
./build/src/json_crud
> load examples/sample.json
> get users[0].name
> set users[0].name "Alicia"
> delete users[1]
'users[1]' 경로를 삭제할까요? 계속하려면 y를 입력하세요: y
> delete users[1] --force
> search name
> validate examples/schema.json
> schema examples/schema.json
> set users[0].age "not-a-number"
> set users[0].age 31 --force
> schema
> history
> exit
```

단일 명령 모드(`<file> <command> [args...]` — 매 실행마다 새 프로세스이므로 파일 로드와 명령 실행을 함께 전달해야 한다):

```
./build/src/json_crud examples/sample.json get users[0].name
./build/src/json_crud examples/sample.json set users[0].name '"Alicia"'
./build/src/json_crud help
```

## 테스트

```
ctest --test-dir build
```

## 프로젝트 구조

```
src/
  JsonPath.*          경로 문법(예: users[0].name, items[*], items[]) 파싱
  JsonDocument.*       JSON 파일 로드/저장(atomic write)
  Crud.*               경로 기반 조회/생성/수정/삭제
  Search.*             키 기반 트리 검색
  SchemaValidator.*     type/required/properties/items/pattern/min·max 재귀적 스키마 검증
  History.*            변경 이력 기록(JSON Lines)
  Backup.*             저장 전 백업 파일 생성(시계 주입 가능)
  CommandProcessor.*    명령 해석/실행(순수 로직, std::string 반환)
  CommandDispatcher.*   CommandProcessor 결과를 콘솔에 출력하는 얇은 어댑터
  Repl.*                대화형 콘솔 루프
  main.cpp              REPL / 단일 명령 모드 진입점
tests/                 GoogleTest 기반 단위 테스트
examples/              샘플 JSON 및 스키마
```

## 현재 범위 및 남은 작업

이 구조는 PRD의 뼈대를 코드로 옮긴 초기 스캐폴드다. 아래는 PRD 대비 단순화되었거나 아직 구현되지 않은 부분이다.

- 검색은 아직 키 이름 완전 일치만 지원(PRD F-13의 비교 연산자 `==`, `>`, `contains` 등은 다음 작업)
- 키 삽입 순서는 `nlohmann::ordered_json` 사용으로 보존되지만(F-3 일부), 원본의 들여쓰기 스타일이나 주석까지 보존하지는 않는다(JSON 자체가 주석을 지원하지 않고, DOM 기반 파서라 원본 공백을 기억하지 않음 — 완전한 바이트 단위 보존은 범위 밖)
- 백업/이력 보관 정책(최대 개수, 만료 기간) 및 롤백 명령 미구현

리팩토링 진행 상황과 남은 구조적 이슈는 [TODO.md](TODO.md)를 참고.
