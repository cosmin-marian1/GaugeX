# CI

`github-workflow.yml` is the GitHub Actions definition for the firmware:
host unit tests, the headless LVGL UI test, and the headless simulator.

It lives here (not in `.github/workflows/`) because the local GitHub token
lacks the `workflow` scope (`refusing to allow an OAuth App ... without
workflow scope`). To enable CI:

- grant the scope, then move it:
  ```bash
  gh auth refresh -s workflow
  mkdir -p .github/workflows
  git mv firmware/ci/github-workflow.yml .github/workflows/firmware.yml
  ```
- or add the file through the GitHub web UI at
  `.github/workflows/firmware.yml`.
