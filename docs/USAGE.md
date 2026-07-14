# 사용 가이드

`json_crud`로 JSON 파일을 조회·수정·검증하는 방법을 실제 명령/출력 예시와 함께 설명한다. 빌드 방법은 [../README.md](../README.md) 참고.

이 문서의 모든 예시는 [`examples/sample.json`](../examples/sample.json)을 기준으로 한다.

```json
{
  "users": [
    { "id": 1, "name": "Alice", "age": 30 },
    { "id": 2, "name": "Bob", "age": 25 }
  ]
}
```

## 실행 모드 두 가지

### REPL 모드 (대화형)

인자 없이 실행하면 REPL로 들어간다. 한 세션 안에서 여러 명령을 이어서 실행할 수 있다.

```
$ ./build/src/json_crud
json_crud REPL. 'help' 입력, 'exit'로 종료.
> load examples/sample.json
로드 완료: examples/sample.json
> get users[0].name
"Alice"
> exit
```

### 단일 명령 모드 (스크립트/자동화용)

`json_crud <file> <command> [args...]` 형태로, 파일 로드와 명령 실행을 한 번에 넘긴다.

```
$ ./build/src/json_crud examples/sample.json get users[0].name
로드 완료: examples/sample.json
"Alice"
```

> **왜 `load`를 따로 실행할 수 없나?** 실행할 때마다 완전히 새 프로세스가 뜨기 때문에, `json_crud examples/sample.json load`처럼 파일 로드만 따로 실행해도 그 상태는 프로세스가 끝나는 순간 사라진다. 그래서 파일 경로와 실제 명령을 항상 한 번에 넘겨야 한다. 여러 명령을 이어서 실행하려면 REPL 모드를 쓰거나, 매 호출마다 `<file> <command>...`를 반복한다.

`json_crud help`만 예외적으로 파일 없이 실행할 수 있다.

## 경로(Path) 문법

JSON 트리 내부의 위치는 아래 문법으로 가리킨다.

| 문법 | 의미 | 예시 |
|---|---|---|
| `key` | 객체의 키 | `name` |
| `key.nested` | 중첩 객체의 키 (점으로 연결) | `address.city` |
| `array[N]` | 배열의 N번째 요소 (0부터 시작) | `users[0]`, `users[0].name` |
| `array[]` | 배열 끝에 추가 (`add` 전용) | `users[]` |
| `array[*]` | 와일드카드 — **CRUD 명령에는 사용 불가**, 여러 요소를 찾을 때는 `search` 명령을 대신 쓴다 | — |

## 명령어 레퍼런스

인자를 잘못 넘기거나(`오류: 사용법: ...`), 파일을 아직 로드하지 않았거나(`오류: 먼저 'load <file>' 명령으로 JSON 파일을 로드하세요`), 알 수 없는 명령을 입력하면(`오류: 알 수 없는 명령어입니다: ...`) 항상 `오류: ` 접두사가 붙은 메시지가 출력된다.

### `load <file>`

JSON 파일을 읽어들인다. REPL에서 다른 명령을 쓰려면 먼저 이 명령이 필요하다.

```
> load examples/sample.json
로드 완료: examples/sample.json
```

### `get <path>`

경로의 값을 들여쓰기 2칸으로 포맷해 출력한다.

```
> get users[0].name
"Alice"
> get users
[
  {
    "id": 1,
    "name": "Alice",
    "age": 30
  },
  {
    "id": 2,
    "name": "Bob",
    "age": 25
  }
]
> get nope
오류: 경로를 찾을 수 없습니다: nope
```

### `set <path> <json_value> [--force]`

기존 값을 새 값으로 교체한다. `<json_value>`는 유효한 JSON이어야 한다 — 문자열이면 큰따옴표로 감싼다(`"Alicia"`). 파일에 즉시 저장되고 백업·이력이 남는다.

```
> set users[0].name "Alicia"
수정 완료: users[0].name
```

`schema` 명령으로 스키마가 연동돼 있으면 적용 전에 자동으로 검증하며, 위반 시 `--force`가 필요하다(아래 "스키마 연동" 참고).

### `add <path> <json_value> [--force]`

배열 끝에 값을 추가(`path[]`)하거나, 존재하지 않는 키에 값을 새로 만든다. 중간 경로가 없으면 자동으로 생성한다(예: 빈 객체에 `a.b.c[]`를 추가하면 `a`, `a.b`, `a.b.c`가 순서대로 만들어진다).

```
> add users[] {"id": 3, "name": "Carol", "age": 40}
추가 완료: users[]
```

### `delete <path> [--force]`

경로의 값을 삭제한다. **REPL에서는 삭제 전 확인을 받는다** — `--force`를 붙이면 확인 없이 즉시 삭제한다(스크립트/단일 명령 모드에서 유용).

```
> delete users[1]
'users[1]' 경로를 삭제할까요? 계속하려면 y를 입력하세요: y
삭제 완료: users[1]
```

### `search <key>`

트리 전체에서 주어진 이름의 키를 재귀적으로 찾아 경로와 값을 모두 출력한다(중첩된 배열/객체 안까지 포함). 값 조건 필터링(`==`, `>`, `contains` 등)은 아직 지원하지 않는다 — [TODO.md](../TODO.md) 참고.

```
> search name
users[0].name = "Alicia"
users[1].name = "Bob"
users[2].name = "Carol"
3개 일치
> search missing_key
0개 일치
```

### `validate <schema_file>`

현재 로드된 문서를 한 번만 스키마 파일과 비교한다(연동은 하지 않음 — 상태를 남기려면 `schema` 명령 사용).

```
> validate examples/schema.json
검증 통과
```

위반이 있으면 `경로: 메시지` 형식으로 한 줄씩 나열한다.

스키마는 다음 키를 지원한다: `type`(`object`/`array`/`string`/`number`/`integer`/`boolean`/`null`), `required`(문자열 배열), `properties`(중첩 스키마, 임의 깊이까지 재귀), `items`(배열 원소 스키마), `pattern`(문자열 정규식), `minimum`/`maximum`(숫자 범위).

### `schema <schema_file>` / `schema`

스키마를 "연동"해서 이후의 모든 `set`/`add`가 적용 전에 자동으로 검증받도록 한다. 인자 없이 `schema`만 입력하면 연동을 해제한다.

```
> schema examples/schema.json
스키마 연동 완료: examples/schema.json (이후 set/add 시 자동 검증)
> set users[0].age "old"
오류: 스키마 위반으로 적용이 취소되었습니다 ($.users[0].age: 타입이 스키마와 일치하지 않습니다: integer) — 강행하려면 --force를 추가하세요
> set users[0].age 31 --force
수정 완료: users[0].age
> schema
스키마 연동을 해제했습니다
```

### `history`

현재 파일에 적용된 변경 이력을 시간순으로 보여준다(`<타임스탬프> [작업] 경로`).

```
> history
2026-07-14T13:05:51 [set] users[0].name
2026-07-14T13:05:51 [add] users[]
2026-07-14T13:05:51 [set] users[0].age
```

### `help` / `exit`

`help`는 명령어 목록을 출력한다. `exit`(또는 `quit`)는 REPL을 종료한다.

## 저장 시 자동으로 생기는 것들

`set`/`add`/`delete`로 파일을 바꿀 때마다:

- **백업**: 로드한 파일과 같은 작업 디렉터리의 `.backup/`에 `{원본이름}_{타임스탬프}_{순번}.{확장자}` 형태로 변경 전 스냅샷이 남는다. 개수 제한이 없어 계속 쌓인다(정책은 아직 미구현, [TODO.md](../TODO.md) 참고).
- **변경 이력**: `<파일경로>.history.jsonl`에 한 줄씩(JSON Lines) 기록된다. `history` 명령으로 읽을 수 있다.

## 흔한 오류

| 메시지 | 원인 |
|---|---|
| `오류: 먼저 'load <file>' 명령으로 JSON 파일을 로드하세요` | `load` 전에 다른 명령을 실행했다 |
| `오류: 사용법: <명령> ...` | 필수 인자를 빠뜨렸다 |
| `오류: 경로를 찾을 수 없습니다: <key>` | `get`/`set`/`delete` 대상 경로가 존재하지 않는다 |
| `오류: 배열 인덱스 범위 초과: N` | 배열 크기보다 큰 인덱스를 지정했다 |
| `오류: [json.exception.parse_error...]` | `set`/`add`의 `<json_value>`가 유효한 JSON이 아니다(문자열이면 따옴표를 빠뜨렸을 가능성이 높다) |
| `오류: 스키마 위반으로 적용이 취소되었습니다 (...)` | `schema`로 연동된 스키마를 어기는 `set`/`add`를 시도했다 — `--force`로 강행하거나 값을 고친다 |
| `오류: 알 수 없는 명령어입니다: ...` | 오타이거나 지원하지 않는 명령이다 — `help` 참고 |
