# Contributing to Marrow

Thank you for helping improve **Marrow**!

## Architecture Rules

1. **BLOOD-first core & GPU UI:** Keep all indexing, structural parsing, ownership analysis, Context-Diet packing, coordination, memory rules, CLI, MCP, and GPU desktop UI (`pkg/ui` + `ui.app`) in pure `.blood` modules under `namespace marrow`.
2. **Narrow OS FFI (`mrw_*`):** Platform C files under `native/` (`read_win.c` / `read_posix.c`) exist strictly for audited OS SHA-256 (BCrypt / CommonCrypto / OpenSSL EVP), symlink-safe verified file reads (`CreateFileW` / `openat(O_NOFOLLOW)`), single-writer locks, and bounded atomic append. Never use unaudited language crypto/TLS for security boundaries.
3. **Read-only on user source trees:** Marrow never writes indexes, caches, or locks inside an indexed repository. All mutable state lives in `MARROW_HOME` (`%LOCALAPPDATA%\Marrow` on Windows, `~/.marrow` or `$XDG_DATA_HOME/marrow` on macOS/Linux).
4. **Separate human review:** Agents may observe mechanical facts (`facts`, `sessions`, `record-test`) with zero friction, and submit decision drafts (`propose`), but human review (`accept` / `reject` / `reverse`) always requires a distinct reviewer.
5. **Project-agnostic:** Never hardcode personal paths, workspace names, or single-project conventions into Marrow.

## Local Development Loop

Requires **BLOOD `0.0.25+`** and Clang 16+ (plus `lld-link` on Windows or OpenSSL `libssl-dev` on Linux).

```sh
# Fast inner loop (targeted VM test)
blood test init_tests.blood --engine vm

# Full verification gate before opening a PR
blood check
blood lint
blood test --engine vm
blood build marrow.cli.main --release -o dist/marrow
blood build marrow_consumer.main --release -o dist/marrow-consumer
```

## Pull Request Checklist

- [ ] `blood check` exits `0`
- [ ] `blood lint` reports `0` lint findings
- [ ] `blood test --engine vm` passes 100% across `marrow` and `marrow_consumer`
- [ ] New behavior includes focused unit tests
- [ ] No compiled binaries, local stores, or personal paths are committed
