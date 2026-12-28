# Marrow

**Local-first workspace intelligence, living GPU architecture map, project memory, and multi-harness coordination — built natively in [BLOOD](https://blood-lang.org/).**

Zero cloud. Zero API keys. Zero Electron, React, Node.js, or Python runtime. Never writes files inside your repository.

---

## Plug Into Any AI Agent in One Prompt

Drop [`skills/marrow/SKILL.md`](skills/marrow/SKILL.md) into your agent (Claude Code, Codex, Antigravity, Cursor) — or just paste this into chat:

> **"Set up Marrow on this repo from `https://github.com/BigBellLab/marrow` using the MARROW skill."**

Marrow installs a single native binary, runs `marrow init` in place (read-only on your repo), and wires **MCP + automatic lifecycle hooks (`SessionStart`, `PreToolUse`, `PostToolUse`) + `SKILL.md`** into Claude Code, Codex, Cursor, or Antigravity in one command (`marrow setup <harness> --apply`) — so every session auto-orients, catches duplicate bolt-on files and sibling soft-lease conflicts before writes, and auto-refreshes the index after every edit.

---

## Built Natively on BLOOD's GPU `pkg/ui` Stack

*Real hardware-accelerated desktop UI (`marrow view`) rendered directly through BLOOD's official `pkg/ui` + `ui.app` (Direct3D 12 on Windows, Metal on macOS, Vulkan/Wayland on Linux) with live GPU-animated `Drift.Slide` dependency pulses, rotating orbital reticles, and diagonal hatched benchmark bars:*

### Focus Graph — Live Dependency Traversal (`marrow view map`)
![Marrow Focus Graph](docs/screenshots/focus-map.png)

### Hierarchical LOD Galaxy Constellation (`marrow view galaxy`)
*1-click toggle between `FOCUS [F]`, `GALAXY [G]`, and `TOPOLOGY [T]`: macro single-dot clusters (`< 145%`) shatter into tight, self-contained Bone & Crimson crystalline symbol spheres (`>= 145%`), and clicking any symbol fires GPU-pulsing Arterial Crimson incoming caller rays and Marrow Gold outgoing callee rays:*

| LOD 0 — Macro Constellation (`100%`) | LOD 1 — Shattered Spheres (`260%`) |
|---|---|
| ![Marrow Galaxy Macro Constellation](docs/screenshots/galaxy-map.png) | ![Marrow Galaxy Shattered Spheres](docs/screenshots/galaxy-shatter.png) |

| LOD 2 — Symbol Call-Ray Spotlight (`290%`) | 4-Tier Architectural Topology (`marrow view topology`) |
|---|---|
| ![Marrow Galaxy Symbol Spotlight](docs/screenshots/galaxy-symbol.png) | ![Marrow 4-Tier Topology](docs/screenshots/architecture-map.png) |

| Workspace Telemetry & Hatched Benchmarks (`marrow view dashboard`) | 1-Click Proposal Review Inbox (`marrow view inbox`) |
|---|---|
| ![Marrow Workspace Telemetry](docs/screenshots/dashboard.png) | ![Marrow Review Inbox](docs/screenshots/review-inbox.png) |

| Where We Left Off & Citation Recall (`marrow view notes`) | |
|---|---|
| ![Marrow Where We Left Off](docs/screenshots/where-we-left-off.png) | |

---

## Why Marrow Exists

AI coding agents lose architectural memory between sessions, re-read entire repositories to burn context budgets, accidentally create duplicate parallel modules ("bolt-on drift"), and step on each other when you switch between harnesses like Claude Code, Codex, and Antigravity.

Marrow solves all five deterministically on your machine:

1. **13+ Language Structural Code Graph + Import/Alias Resolution** — Incremental, local structural parsing across **BLOOD, TypeScript/JavaScript (JSX/TSX + `import * as` namespace tracking), Rust, Python (`import mod as`), Go (packages & aliases), Java, C#, Kotlin, Swift, C/C++, SQL, Markdown, and JSON/TOML/YAML** (`symbols`, `calls`, `callers`, `references`, `trace`, `tests`), with real `.gitignore` walking (including negation and nested `.gitignore`), IDE-grade scored fuzzy search (`aplyev` -> `apply_event`), and explicit parser-gap reporting.
2. **Canonical Ownership + Semantic Pre-Write Guard** — Automatically maps canonical owners per capability across your repo. Before creating any new file, agents check `marrow owner-check <path>` — and Marrow's native `pre-write` hook also inspects the proposed file's **defined symbols and internal call neighborhood in memory** to catch renamed bolt-on duplicates (e.g., `traffic_director.ts` defining `routeJob` or calling the same 3+ internal targets as `router.ts`) *before a single byte hits disk*.
3. **Context-Diet Task Brief Packs & $O(1)$ Incremental Refresh** — Compiles minimal whole-file task packs (`marrow pack "<task>"`) using graph neighbors, linked tests, active decisions, and historical precision — paired with an explicit **Named Omission Manifest** and measured token-savings receipt (typically saving 75–97% of workspace bytes without mid-file truncation). After edits, `marrow hook post-edit` runs an **$O(1)$ single-file refresh** without re-walking the repo tree.
4. **Lean Memory Split & Multi-Harness Coordination** — Separates **auto-captured mechanical facts** (Git branch/commit/worktree, file deltas, test runs, reopened stale citations — zero approval friction) from **human-reviewed decisions** (propose-only from agents, distinct-reviewer `accept` / `reject` / `reverse`, crash-safe metadata-only `receipt` lookups). Adds live **multi-harness check-in, advisory soft file leases (with automatic TTL expiry), overlap detection, and zero-copy-paste handoffs**.
5. **Native BLOOD GPU Desktop UI + 1-Click Project Switcher** — Built directly on BLOOD's official `pkg/ui` + `ui.app`: 1-click toggleable **Focus Graph** (hub-ranked for large monorepos; click any caller or dependency to fly through your architecture with animated GPU pulses), **Hierarchical LOD Galaxy Constellation** (macro Bone & Crimson cluster dots shatter on zoom into tight crystalline file/symbol spheres with GPU-pulsing incoming Crimson & outgoing Gold call rays), **4-Tier Topology Map** (domain-neutral dependency-graph layering: `CORE` -> `SUBSYSTEMS` -> `PIPELINE` -> `ENTRYPOINTS`, with drag-pan and wheel-zoom), **1-Click Project Switcher** (`[ <project> ▾ ]` / `Ctrl+K`) to flip live between any initialized repo without relaunching, **Workspace Telemetry** with diagonal hatched metric bars, 1-click **Review Inbox**, keyboard-only navigation, accessible list parity, and SHA-256 verified selective `export` / `import`.

---

## Quickstart

### 1. Install `marrow`

**Prebuilt verified release (once a release tag is published on [Releases](https://github.com/BigBellLab/marrow/releases)):**

- **macOS / Linux:**
  ```sh
  curl -fsSL https://raw.githubusercontent.com/BigBellLab/marrow/main/tools/install/install.sh -o /tmp/marrow-install.sh
  sh /tmp/marrow-install.sh
  export PATH="$HOME/.marrow/bin:$PATH"
  marrow --version
  ```
- **Windows (PowerShell 5.1+ / 7+):**
  ```powershell
  Invoke-WebRequest -UseBasicParsing https://raw.githubusercontent.com/BigBellLab/marrow/main/tools/install/install.ps1 -OutFile "$env:TEMP\marrow-install.ps1"
  powershell -ExecutionPolicy Bypass -File "$env:TEMP\marrow-install.ps1"
  marrow --version
  ```

**Or build from source (requires [BLOOD](https://blood-lang.org/) `0.0.25+` and Clang 16+):**

```sh
git clone https://github.com/BigBellLab/marrow.git
cd marrow
blood check
blood lint
blood test --engine vm

# macOS / Linux (Linux requires OpenSSL + X11/Wayland/Vulkan dev headers)
blood build marrow.cli.main --release -o dist/marrow

# Windows (ensure lld-link.exe is on PATH)
blood build marrow.cli.main --release -o dist/marrow.exe
```

### 2. Initialize any repository in 1 command

```sh
cd /path/to/your/project
marrow init
```

All Marrow state is stored strictly **outside** your repository under `MARROW_HOME` (`%LOCALAPPDATA%\Marrow` on Windows, `~/.marrow` or `$XDG_DATA_HOME/marrow` on macOS/Linux). Nothing is written into your Git tree.

### 3. Use via CLI, MCP, or Native GPU Desktop UI

```sh
# Orient immediately ("Where we left off" + Git + live sessions + handoffs + reviews)
marrow brief

# Get a minimal Context-Diet task pack with Named Omissions
marrow pack "fix auth token refresh"

# Prevent duplicate bolt-on modules before creating a file
marrow owner-check src/new_router.ts

# Navigate code structurally across 13+ languages (with IDE-grade fuzzy search)
marrow symbols rtjb
marrow callers src/router.ts::routeJob
marrow tests src/router.ts::routeJob

# Coordinate parallel agents with soft file leases & zero-copy-paste handoffs
marrow checkin codex-1 codex "Refactor router" "src/router.ts"
marrow record-test passed 0 "npm test" "src/router.ts"
marrow checkout codex-1 codex "Router refactor done; all tests green."

# Open the native BLOOD GPU desktop UI
marrow view map         # Interactive Focus Graph (animated GPU dependency pulses)
marrow view galaxy      # Hierarchical LOD Galaxy Constellation (Macro -> Shattered Spheres -> Call-Ray Spotlight)
marrow view topology    # 4-Tier Whole-System Architectural Topology
marrow view dashboard   # Workspace Telemetry & Diagonal Hatched Benchmarks
marrow view inbox       # 1-Click Proposal Review Inbox
marrow view notes       # Where We Left Off & Verified Citations
```

### 4. Auto-Wire Claude Code, Codex, Antigravity, or Cursor in 1 Command (MCP + Lifecycle Hooks + Skill)

```sh
# Preview exact files to be created or non-destructively merged (dry-run by default)
marrow setup all

# Apply cleanly (creates timestamped .marrow-bak-* backups of any existing config first)
marrow setup claude --apply       # or: codex | cursor | antigravity | all

# Optional: escalate pre-write duplicate-owner / sibling-lease warnings to interactive confirmation
marrow setup all --apply --strict
```

What `marrow setup --apply` wires automatically (using Marrow's native compiled `marrow hook` command — zero bash/Python/Node glue scripts, fails open silently on non-Marrow folders):
- **MCP server (`mcp-agent`):** non-destructively merges `marrow` into `~/.claude.json`, `~/.codex/config.toml`, `~/.cursor/mcp.json`, or `~/.gemini/config/mcp_config.json` while preserving all existing servers and settings.
- **`SessionStart` hook (`marrow hook session-start`):** auto-injects a compact live workspace brief (Git state, active accepted decisions, stale citations, active sibling sessions, latest handoff) at the start of every session.
- **`PreToolUse` hook (`marrow hook pre-write`):** before a new file is created or edited, automatically checks the **Canonical Ownership & Semantic Overlap Guard** (flags both name collisions and renamed semantic/call-neighborhood duplicates pointing to the canonical owner) and **active sibling soft leases**.
- **`PostToolUse` / `afterFileEdit` hook (`marrow hook post-edit`):** runs an **$O(1)$ single-file incremental refresh** of the live index and mechanical facts after every edit and flags newly-stale decision citations.
- **`SKILL.md`:** installs the portable Marrow skill into the harness's skills directory.

Add `--workspace` to write project-local configs instead of global user configs, or wire read-only MCP manually with `["mcp", "--project", "/path/to/repo"]`.

---

## Use Marrow as a BLOOD Library

Marrow is structured as both a standalone binary and a reusable BLOOD library package (`package.blood`). See [`examples/consumer/`](examples/consumer/) for a standalone BLOOD package importing `marrow`:

```blood
Package {
    name: "my_tool"
    version: "0.1.0"
    entry: "my_tool.main"
    deps: [
        Dep {
            name: "marrow"
            source: .Path { path: "../marrow" }
            allow_ffi: true
        }
    ]
}
```

---

## Platform Support (`v0.1.0`)

| Platform | CLI, Hooks & Live OS File Watch | Crash-Safe Storage & OS SHA-256 | Native GPU Desktop UI (`marrow view`) | Verification Status |
|---|---|---|---|---|
| **Windows x64** | Full + Win32 `FindFirstChangeNotificationW` | Win32 `CreateFileW` + `BCrypt` | **BLOOD `pkg/ui` (Direct3D 12)** | Locally build, 78-test, live-proof & GPU-screenshot verified |
| **macOS arm64** | Full + native `kqueue` (`EVFILT_VNODE`) | POSIX `openat(O_NOFOLLOW)` + `CommonCrypto` | **BLOOD `pkg/ui` (Metal)** | Built & tested via GitHub Actions `macos-15` CI |
| **Linux x86_64** | Full + native `inotify` | POSIX `openat(O_NOFOLLOW)` + `OpenSSL EVP` | **BLOOD `pkg/ui` (Vulkan / Wayland / X11)** | Built & tested via GitHub Actions `ubuntu-latest` CI |

---

## Security & Architecture Boundaries

- **Audited OS cryptography only:** Uses Windows `BCrypt`, macOS `CommonCrypto`, and Linux `OpenSSL EVP` for all SHA-256 checks — never unaudited pre-1.0 language crypto.
- **No symlink escapes or secret indexing:** Walks paths without following symlinks/reparse points and automatically skips `.env*`, `.ssh`, `*.pem`, `*.key`, credentials, OS system directories, and build caches.
- **Untrusted content boundary:** Recalled notes, proposals, and filenames are treated strictly as data.
- **Distinct reviewer enforcement:** An actor that proposes a record cannot self-approve or self-reverse it.
- **Zero-discovery pinned mode:** For locked-down host automation, `marrow connect <profile.marrow-profile> <sha256>` verifies an exact SHA-256 pinned read-only profile with zero directory discovery.

See [`SECURITY.md`](SECURITY.md) and [`CONTRIBUTING.md`](CONTRIBUTING.md) for details.

---

## License

[MIT](LICENSE) — Copyright (c) 2026 Big Bell Lab.
