# 핸드오프의 일직선 커밋 이력 전송

- 사용자 합의: 수신 측이 앞서면 HEAD를 유지한 채 송신 stash를 적용하고, 송신 측이 앞서면 수신 현재 브랜치를 fast-forward한 뒤 적용한다. 양쪽 이력이 갈라졌으면 수동 merge/rebase를 안내한다.
- 커밋만 있고 미커밋 변경이 없는 경우도 `pull-from.ps1`으로 인계한다. 동일 HEAD이고 미커밋 변경도 없으면 기존처럼 빈 인계 오류를 낸다.
- 전송 ref는 `citron-handoff-v1` 메시지의 합성 commit을 가리킨다. 첫 부모는 송신 HEAD, 선택적 둘째 부모는 stash다. 합성 commit 자체로 HEAD를 이동하지 않는다. 기존 stash 전송 ref도 수신할 수 있지만 양쪽 기기의 스크립트를 함께 갱신해야 한다.
- 수신 측 clean/진행 중 Git 작업 검사는 유지한다. 이력 비교는 fetch 후 수행하므로 갈라진 이력으로 거부될 때 송신 변경은 이미 stash에 보관되어 있을 수 있다.
- 수신 측이 앞선 경우 stash 적용 충돌이 가능하다. 실패 시 HEAD가 이미 fast-forward되었을 가능성, worktree/index 확인 필요성과 복구용 incoming ref/stash OID를 안내한다. 자동 rollback은 하지 않는다.
- 사용자 결정: 정리는 수동으로 한다. 송신 stash, outgoing ref, remote 전송 ref 및 incoming ref를 자동 삭제하지 않으며 정리용 별도 기록도 추가하지 않는다. outgoing ref는 전송 실패 시 합성 commit을 보존하기 위한 복구 ref다.
- 검증: `pwsh -NoProfile -File task/tests/handoff.tests.ps1` 통과. 로컬 임시 bare 저장소와 SSH 대역으로 왕복, index 보존, ahead/behind, 커밋 전용, legacy stash, 이력 분기, 적용 충돌 및 전송 실패의 백업 보존과 Windows SSH 우회를 검증했다. 실제 기기 간 SSH 및 macOS 검증은 미실행.
