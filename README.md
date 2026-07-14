# json_crud

JSON 파일을 파싱하고 CRUD, 검색/필터링, 스키마 검증, 백업/변경이력을 제공하는 C++ 콘솔 애플리케이션. 상세 요구사항은 [prd.md](prd.md) 참고.

## 빌드

```
cmake -S . -B build
cmake --build build
```

CMake의 `FetchContent`가 빌드 시 [nlohmann/json](https://github.com/nlohmann/json)과 [GoogleTest](https://github.com/google/googletest)를 자동으로 내려받는다(인터넷 연결 필요).

## 실행

```
./build/src/json_crud                                   # REPL 모드
./build/src/json_crud examples/sample.json get users[0].name   # 단일 명령 모드
```

전체 명령어와 사용 예시, 경로 문법, 오류 메시지 설명은 **[docs/USAGE.md](docs/USAGE.md)** 참고.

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
docs/                  사용/개발 가이드
```

새 명령을 추가하거나 코드를 수정하려면 **[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)** 참고.

## 남은 작업

PRD 대비 남은 기능과 알려진 한계는 [TODO.md](TODO.md)에 정리되어 있다.
