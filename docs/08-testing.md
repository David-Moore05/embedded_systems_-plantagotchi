# Plantagotchi – Testing

How we check that every requirement in [04-requirements.md](04-requirements.md) is met. There are three kinds of test:

1. **Unit tests:** small tests in code that check one module on its own.
2. **Manual tests:** a person runs them on the real hardware. They're the only way to check timing, voltages and how the device behaves.
3. **Agent checks:** AI agents, each in its own fresh context, read the code and report whether each requirement is met, with evidence.

Run the tests before merging a PR.

## Unit tests

Write a unit test file after every major piece of work, such as a driver, the mood rules, the waterer or the protocol. Put it in the same PR as the code it tests.

- **One file per module,** in a `test/` folder inside that module's component, e.g. `firmware/components/logic/test/test_mood.c`.
- **Use Unity,** the test framework that comes with ESP-IDF.
- **Plain C modules (logic, protocol, and the drivers' `sensor_math`) run their tests on the computer,** with no board: add a `run.sh` next to the test file, like `firmware/components/protocol/test/run.sh`. Run it from `firmware/` with ESP-IDF activated: `sh components/logic/test/run.sh`, `sh components/protocol/test/run.sh` or `sh components/drivers/test/run.sh`. The logic and drivers ones run every `test_<module>.c` in their folder.
- **In a driver, keep the maths apart from the hardware calls** (like `sensor_math.c` beside `sensors.c`), so the maths can be unit tested without a board.
- **Test the behaviour the requirements describe,** including the edges: thresholds, hysteresis, timeouts and bad input.
- **Every test passes** before the PR is merged.

## Agent checks

Each agent checks one group of requirements by reading the code. An agent runs in a **separate, fresh context**, such as a new Claude Code session or subagent. It has no memory of writing the code, so it checks what the code actually does, not what someone meant it to do.

### Rules for every agent

- **Read only.** Don't change any code. Report problems and leave the fixes to the owner of that code.
- **Trust the code, not the comments.** A comment or doc saying something is done is not evidence. Find the line that does it.
- **Give evidence.** Every verdict cites `file:line`.
- **Say what you can't check.** Timing, voltages and anything physical are "needs manual test".
- **One verdict per requirement:** `MET`, `PARTLY MET`, `NOT MET` or `NEEDS MANUAL TEST`.

### Prompt

Start each agent with this prompt, filling in the requirement IDs it should check:

```
You are checking whether the Plantagotchi firmware meets requirements
<RT1–RT8>.

Read docs/04-requirements.md for the requirements, and docs/05-architecture.md
and docs/08-testing.md for the design and these rules. Then read the code.

For each requirement, give one verdict (MET, PARTLY MET, NOT MET or NEEDS MANUAL
TEST), the file:line evidence, and one sentence explaining why. Judge only what
the code does; don't count comments or docs as evidence. Don't edit any files.

Write the report to docs/test-reports/<YYYY-MM-DD>-<IDs>.md using the format in
docs/08-testing.md, and end with a list of the NOT MET and PARTLY MET items.
```

### Report format

```markdown
# RT1–RT8 – 2026-12-14 – commit abc1234

| ID | Verdict | Evidence | Why |
| --- | --- | --- | --- |
| RT2 | MET | firmware/components/drivers/tick.c:31 | ISR only calls vTaskNotifyGiveFromISR and yields |
| RT6 | NEEDS MANUAL TEST | – | Jitter can only be measured on the device |

## To fix
- RT5 (NOT MET): ctrl_task.c:88 sends to telemetry_q with portMAX_DELAY instead of 0.
```

Reports go in `docs/test-reports/`. The owner of each failing item fixes it, and the same agent check is run again on the new commit.
