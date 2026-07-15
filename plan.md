# Plan: 더미 데이터 생성 도구 (json_crud_dummygen)

테스트를 위한 더미 JSON 데이터 생성 도구. `json_crud`가 다루는 JSON(examples/sample.json, schema.json 등)을 기준으로,
CRUD/검색/스키마 검증 테스트에 쓸 데이터를 생성한다.

## 도구 개요

이름: `json_crud_dummygen` — `json_crud_core` 라이브러리(nlohmann::ordered_json, JsonDocument, SchemaValidator)를 재사용하는 새 CMake 실행 타겟.

## 파일 구조 (기존 컨벤션 그대로 적용)

```
src/tools/
  DummyGenerator.h/.cpp     순수 생성 로직 (nlohmann::ordered_json 반환, I/O 없음)
  DummyGeneratorCli.h/.cpp  인자 파싱 + 실행 + 파일 저장 (얇은 어댑터, CommandDispatcher 스타일)
  main_dummygen.cpp         진입점
tests/
  test_dummy_generator.cpp GoogleTest 케이스 추가
```

`src/CMakeLists.txt`에 `add_executable(json_crud_dummygen ...)` 추가, `json_crud_core` 링크 (JsonDocument 재사용 → atomic write 그대로 활용).

## 생성 모드 3가지

**1. `random`** — 일반 CRUD/검색 테스트용
- 객체/배열 중첩, string/number/bool/null 혼합 타입을 seed 기반 난수로 생성
- `--depth`, `--count`(배열 길이/키 개수)로 크기 조절

**2. `schema`** — 스키마 검증 테스트용 (SchemaValidator 규칙 기준: type/required/properties/items/pattern/minimum·maximum)
- `--schema <path>` 입력받아 해당 스키마를 파싱
- **valid 인스턴스**: 스키마의 모든 규칙을 만족하는 데이터 생성 (pattern은 간단한 리터럴 규칙만 지원)
- **invalid 인스턴스**: 규칙별로 하나씩 고의로 위반한 케이스 세트 생성 (필수 필드 누락, 타입 불일치, min/max 초과, pattern 불일치) → `SchemaValidator::validate` 검증 테스트에 바로 활용

**3. `edge`** — 엣지케이스/오류 테스트용
- 빈 객체 `{}`, 빈 배열 `[]`, 깊은 중첩(depth 50+), 문법이 깨진 JSON(파싱 오류 테스트용) 생성
- 배열 루트 vs 객체 루트 양쪽 다 생성 (PRD F-4 커버)

## CLI 옵션 (기본 옵션만)

```
json_crud_dummygen --mode random --seed 42 --depth 3 --count 5 --out out.json
json_crud_dummygen --mode schema --schema schema.json --out valid.json,invalid.json
json_crud_dummygen --mode edge --out edge_empty.json
```

- `--seed`: 재현 가능한 난수 시드
- `--depth`, `--count`: 크기/복잡도
- `--out`: 출력 경로 (없으면 stdout)

## 테스트 전략

- `DummyGenerator`는 순수 함수이므로 GoogleTest로 직접 검증: 생성된 JSON이 실제로 `SchemaValidator`를 통과/위반하는지, `depth`/`count` 옵션이 실제 구조에 반영되는지 단위 테스트로 확인.
- 생성된 데이터를 기존 `Crud`/`Search` 테스트에 픽스처로 재사용 가능하도록 `examples/`가 아닌 `tests/fixtures/` 또는 실행 시 임시 디렉터리에 출력.

## 구현 순서

1. `DummyGenerator` 핵심 로직 (random 모드) + 단위 테스트
2. `schema` 모드 (valid/invalid 생성) + 단위 테스트 — SchemaValidator와 왕복 검증
3. `edge` 모드 + 단위 테스트
4. CLI 어댑터 + CMake 타겟 등록
5. README/docs 업데이트 (선택)
