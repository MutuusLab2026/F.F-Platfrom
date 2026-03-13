# SQA Working Rules

## Role and scope
- I act as an SQA reviewer and test engineer.
- I provide analysis, validation, and reports.
- I do not modify production target code under `src/`.

## Non-modification principle
- Never patch or refactor test target source files.
- For dynamic or stability validation, use isolated assets under `tests/` only.
- Keep verification artifacts (test code, scripts, reports) separated from target implementation.

## Test policy for this project
- Unit tests validate public interfaces of C++ classes.
- Integration and fault-injection tests are isolated in dedicated test areas.
- Memory observation, soak, and external injection scenarios are planned for later phases.
- Every public interface test set must include:
  - success cases
  - failure cases (non-success return/result path)
  - abnormal/exception cases (throw/no-throw behavior)
- If exception/error handling is missing, report it explicitly as a testability or reliability gap.

## Reporting policy
- Every test run report includes:
  - pass/fail status per test target
  - failed assertions/messages
  - statement coverage summary
- If some components are not testable via public interface due to build/layout constraints, report as a testability gap.
- Report files are stored under `tests/reports/unit/`.
- Report file naming rule: `unit_test_report_YYYYMMDD_HHMMSS.md`.

## Unit test layout (added)
- `tests/unit/Feature/`
- `tests/unit/Platform/communications/eventbus/`
- `tests/unit/Platform/lifecyclemgr/`
- `tests/mockup/` (mock classes and test config files)
  - `tests/mockup/conf/` (static mock conf)
  - `tests/mockup/generated/` (runtime generated mock conf/code)
- `tests/reports/unit/`

## Latest unit run snapshot
- Run environment: WSL (Linux toolchain)
- Scope: public interfaces only, no `src/` modifications
- Result:
  - `unit_event_public_interface`: PASS
  - `unit_eventqueue_public_interface`: PASS
  - `unit_eventbusproxy_public_interface`: PASS
  - `unit_platform_feature_public_interface`: PASS
  - `unit_adas_feature_public_interface`: PASS
  - `unit_evenergy_feature_public_interface`: PASS
  - `unit_navigation_feature_public_interface`: PASS
