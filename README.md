<div align="center">

# MARROW

### Your AI coding agent doesn't have a coding problem. It's navigating your repo blind.

**A 3.1 MB local GPU brain for Claude Code, Codex, Cursor & Antigravity — built natively in [BLOOD](https://blood-lang.org/).**

[![CI](https://github.com/BigBellLab/marrow/actions/workflows/ci.yml/badge.svg)](https://github.com/BigBellLab/marrow/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/BigBellLab/marrow?color=ff2e4c&label=release)](https://github.com/BigBellLab/marrow/releases)
[![BLOOD 94.6%](https://img.shields.io/badge/BLOOD-94.6%25-ff2e4c.svg)](https://blood-lang.org/)
[![License: MIT](https://img.shields.io/badge/license-MIT-2ec4b6.svg)](LICENSE)
[![Size](https://img.shields.io/badge/binary-3.1%20MB-ffd166.svg)](#quickstart)
[![Local Only](https://img.shields.io/badge/cloud-zero%20%7C%20100%25%20local-181a24.svg)](#why-marrow)

**Free (MIT). Zero cloud. Zero API keys. Zero Electron, Node, or Python. Never drops files into your repo.**

</div>

---

## Set It Up in 30 Seconds (One Prompt)

Paste this straight into **Claude Code, Codex, Antigravity, or Cursor**:

```text
Set up Marrow on this repo from https://github.com/BigBellLab/marrow using the MARROW skill.
```

Your agent downloads the verified `3.1 MB` native binary, indexes your repo in place (read-only), and wires **MCP + automatic hooks + [`SKILL.md`](skills/marrow/SKILL.md)** with one command (`marrow setup all --apply`).

---

## See Your Whole Codebase Live on Your GPU

Open `marrow view` for a real **60fps native GPU desktop map** (Direct3D 12 on Windows, Metal on macOS, Vulkan/Wayland on Linux) that updates automatically on every file edit:

| Zoom & Shatter Galaxy Map (`marrow view galaxy`) | Click Any Function → Live Call Rays (`Crimson` in · `Gold` out) |
|---|---|
| ![Marrow Live GPU Galaxy Demo](docs/screenshots/marrow-galaxy-demo.gif) | ![Marrow Live GPU Spotlight Demo](docs/screenshots/marrow-spotlight-demo.gif) |

---

## Why Marrow?

If you build real apps with AI coding agents, you've already hit this wall:

- You hit your usage cap on Claude, switch to Codex or Antigravity, hand it your docs and transcripts — and it **burns half your quota just reading files** and STILL misses how your app fits together.
- Instead of editing the system you already built, it proudly creates **`auth_v2.ts`**, **`new_router.ts`**, or **`helper_FINAL.ts`** right next to it.
- Switching between agents means endlessly copy-pasting context and re-explaining decisions you already made twice.

**Marrow fixes all of it locally in 3.1 MB:**

1. **Slash token waste by up to 97% (`marrow pack`)** — Instead of letting your agent blindly read 500 files, Marrow compiles only the exact 3–5 files, callers, tests, and decisions needed for the task (plus a short list of what it skipped so nothing is hidden).
2. **Catch duplicate files BEFORE a single byte is written** — Marrow's native pre-write hook checks both filenames *and* your proposed file's symbols and call graph in memory. If your agent tries sneaking a renamed duplicate, Marrow blocks it and points straight to the real file that already owns that job.
3. **Switch between Claude, Codex, Cursor & Antigravity with zero copy-paste** — Hit your usage cap and jump tools? Live sessions, soft file leases (so parallel agents don't overwrite each other), test results, handoffs, and human-approved decisions carry straight over.
4. **13+ languages, live on every edit** — Real structural symbol & call-graph indexing across **TypeScript/JS (JSX/TSX), Python, Rust, Go, C/C++, Java, C#, Kotlin, Swift, SQL, BLOOD, Markdown, and JSON/TOML/YAML** — with real `.gitignore` support, fuzzy search (`aplyev` → `apply_event`), and instant single-file refreshes after edits.
5. **Your repo stays 100% clean** — Marrow never writes config bloat, `.marrow/` folders, or index files inside your Git tree. Everything stays isolated outside your project under your local user folder.

---

## Quickstart

### 1. Install `marrow`

**Windows (PowerShell):**
```powershell
Invoke-WebRequest -UseBasicParsing https://raw.githubusercontent.com/BigBellLab/marrow/main/tools/install/install.ps1 -OutFile "$env:TEMP\marrow-install.ps1"
powershell -ExecutionPolicy Bypass -File "$env:TEMP\marrow-install.ps1"
marrow --version
```

**macOS / Linux:**
```sh
curl -fsSL https://raw.githubusercontent.com/BigBellLab/marrow/main/tools/install/install.sh -o /tmp/marrow-install.sh
sh /tmp/marrow-install.sh
export PATH="$HOME/.marrow/bin:$PATH"
marrow --version
```

<details>
<summary>Or build from source (requires BLOOD 0.0.25+ and Clang 16+)</summary>

```sh
git clone https://github.com/BigBellLab/marrow.git
cd marrow
blood pkg fetch
blood check
blood lint
blood test --engine vm

# macOS / Linux (Linux needs libssl-dev + Wayland/X11/Vulkan dev headers)
blood build marrow.cli.main --release -o dist/marrow

# Windows (ensure lld-link.exe is on PATH)
blood build marrow.cli.main --release -o dist/marrow.exe
```

</details>

### 2. Wire Your Repo & Agents in 2 Commands

```sh
# 1. Index any repo in place (writes zero files inside your repo)
cd /path/to/your/project
marrow init

# 2. Auto-wire MCP + automatic hooks + SKILL.md (creates backups first)
marrow setup all --apply          # or: claude | codex | cursor | antigravity
```

What `marrow setup --apply` turns on automatically (zero bash/Python/Node glue scripts — pure native `marrow hook`, silently ignored on non-Marrow folders):
- **Auto-orient on session start:** Every new chat starts with your live Git state, active decisions, latest handoff, and what sibling agents are currently editing.
- **Pre-write duplicate & collision guard:** Flags duplicate bolt-on files (even renamed ones) and sibling file-lease conflicts *before* writes hit disk. Add `--strict` if you want it to pause for confirmation.
- **Instant post-edit refresh:** Updates the live graph in $O(1)$ after every edit without re-scanning your repo.

### 3. Open the Native GPU App (`marrow view`)

```sh
marrow view galaxy      # Zoomable Galaxy Constellation -> Shattered Spheres -> Call-Ray Spotlight
marrow view map         # Hub-ranked Focus Graph (click any node to fly through dependencies)
marrow view topology    # 4-Tier Whole-System Dependency Map (Core -> Subsystems -> Pipeline -> Entrypoints)
marrow view dashboard   # Token-savings telemetry, coverage & live agent sessions
marrow view inbox       # 1-Click Accept / Reject / Undo for agent-proposed decisions
marrow view notes       # "Where we left off" + verified file/line citations
```

Press **`Ctrl+K`** (or click **`[ project ▾ ]`**) inside the app to switch live between any initialized project without relaunching.

---

## Everyday CLI Cheatsheet

```sh
marrow brief                              # "Where we left off" + Git + live agents + handoffs
marrow pack "fix auth token refresh"      # Minimal task brief pack (-75% to -97% token bloat)
marrow owner-check src/new_router.ts      # Check if another file already owns this job
marrow symbols rtjb                       # Fuzzy-search definitions across 13+ languages
marrow callers src/router.ts::routeJob    # Find every caller across imports & aliases
marrow tests src/router.ts::routeJob      # Find the tests covering a symbol
marrow checkin codex-1 codex "Refactor" "src/router.ts"
marrow checkout codex-1 codex "Done; tests green."
```

---

## More Views Inside `marrow view`

<details>
<summary>Click to expand all native GPU desktop views (Focus Graph, 4-Tier Topology, Telemetry Dashboard, 1-Click Review Inbox & Notes)</summary>

| Focus Graph (`marrow view map`) | 4-Tier Topology (`marrow view topology`) |
|---|---|
| ![Marrow Focus Graph](docs/screenshots/focus-map.png) | ![Marrow 4-Tier Topology](docs/screenshots/architecture-map.png) |

| Workspace Telemetry (`marrow view dashboard`) | 1-Click Review Inbox (`marrow view inbox`) |
|---|---|
| ![Marrow Telemetry Dashboard](docs/screenshots/dashboard.png) | ![Marrow Review Inbox](docs/screenshots/review-inbox.png) |

| Where We Left Off & Citations (`marrow view notes`) | Galaxy Macro Constellation (`marrow view galaxy`) |
|---|---|
| ![Marrow Where We Left Off](docs/screenshots/where-we-left-off.png) | ![Marrow Galaxy Macro Constellation](docs/screenshots/galaxy-map.png) |

</details>

---

## Platform Support & Security

| Platform | Live OS File Watch | OS SHA-256 & Safe I/O | Native GPU Desktop App (`marrow view`) |
|---|---|---|---|
| **Windows x64** | Win32 `FindFirstChangeNotificationW` | Win32 `CreateFileW` + `BCrypt` | **BLOOD `pkg/ui` (Direct3D 12)** |
| **macOS arm64** | Native `kqueue` (`EVFILT_VNODE`) | POSIX `openat(O_NOFOLLOW)` + `CommonCrypto` | **BLOOD `pkg/ui` (Metal)** |
| **Linux x86_64** | Native `inotify` | POSIX `openat(O_NOFOLLOW)` + `OpenSSL EVP` | **BLOOD `pkg/ui` (Vulkan / Wayland / X11)** |

- **Audited OS crypto only** (`BCrypt`, `CommonCrypto`, `OpenSSL EVP`) — never unaudited pre-1.0 crypto.
- **No symlink escapes or secret indexing** — skips `.env*`, `.ssh`, `*.pem`, `*.key`, credentials, and build caches automatically.
- **Agents can propose decisions, never self-approve them** — you don't need the desktop app running; your agent tells you in chat whenever a proposal is waiting, and you can approve anytime via CLI (`marrow accept`) or 1-click in `marrow view inbox` (with crash-safe receipts and 1-click undo).
- **Use as a BLOOD library too:** see [`examples/consumer/`](examples/consumer/).

See [`SECURITY.md`](SECURITY.md) and [`CONTRIBUTING.md`](CONTRIBUTING.md) for details.

---

## License

[MIT](LICENSE) — Copyright (c) 2026 Big Bell Lab.
