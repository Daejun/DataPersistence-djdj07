# CLAUDE.md

json_crud 저장소에서 작업할 때 참고할 요약. 상세 내용은 각 문서를 따라간다.

## 프로젝트

JSON 파일을 파싱하고 CRUD, 검색/필터링, 스키마 검증, 백업/변경이력을 제공하는 C++17/CMake 콘솔 애플리케이션.
전체 요구사항은 [prd.md](prd.md), 남은 작업은 [TODO.md](TODO.md) 참고.

## 아키텍처 (자세한 내용은 [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md))

```
Repl / CommandDispatcher (콘솔 I/O 전용 얇은 어댑터)
  └─ CommandProcessor (순수 로직, std::string 반환, I/O 없음)
       ├─ JsonDocument (로드/저장, atomic write, mutate()로만 쓰기)
       ├─ Crud / Search / SchemaValidator / History / Backup
```

## 핵심 규칙

- JSON 타입은 항상 `nlohmann::ordered_json` (키 순서 보존). `nlohmann::json`을 쓰면 컴파일이 깨진다.
- `CommandProcessor`는 I/O를 하지 않는다 — 결과는 `std::string`으로 반환, 콘솔 출력은 `CommandDispatcher`가 담당.
- 오류는 예외로 던지고 `CommandProcessor::execute`의 단일 catch에서 `"오류: " + e.what()`로 통일한다.
- `JsonDocument::root()`는 const만 공개, 쓰기는 `mutate()`로만.

## 빌드 & 테스트

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## 새 명령/기능 추가

[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)의 "새 명령 추가하는 법" 절차를 따른다: CommandProcessor에 순수 로직 추가 → dispatch table 등록 → help 갱신 → 테스트 추가.

## 진행 중인 작업

[plan.md](plan.md): 테스트용 더미 JSON 데이터 생성 도구(`json_crud_dummygen`) 추가 계획 — `json_crud_core`를 재사용하는 별도 CMake 실행 타겟으로, random/schema/edge 세 가지 생성 모드를 지원한다.
