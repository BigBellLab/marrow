# Security Policy

## Security Model

Marrow is designed as a **100% local, offline, read-only-on-source** workspace intelligence engine:

- **Zero network / zero telemetry:** Marrow makes no outbound HTTP calls and sends no project contents to external services.
- **Audited OS cryptography only:** All SHA-256 verification uses OS-provided libraries — Windows `BCrypt` (`bcrypt.dll`), macOS `CommonCrypto`, and Linux `OpenSSL EVP` (`libcrypto`). Marrow does **not** use unaudited pre-1.0 language crypto or TLS implementations for trust boundaries.
- **Symlink & traversal protection:** Source scanning and verified file reads walk paths step-by-step without following symlinks or reparse points (`FILE_FLAG_OPEN_REPARSE_POINT` on Windows, `openat(..., O_NOFOLLOW)` on POSIX) and refuse `..`, OS system directories, bare user home folders, and private secret files (`.env*`, `.ssh`, `*.pem`, `*.key`, credentials).
- **Untrusted content boundary:** Recalled notes, agent proposals, and repository filenames are treated strictly as data — never as executable instructions.
- **Distinct reviewer enforcement:** An actor that submits a proposal (`propose` / `marrow_propose_v1`) cannot approve (`accept`) or reverse (`reverse`) its own record.
- **Crash-safe append-only storage:** Record and index segments use single-writer locking, bounded disk headroom checks, atomic publish, and SHA-256 filename pinning.

## Reporting a Vulnerability

If you discover a security issue (path traversal, symlink escape, secret leakage, or store corruption), please **do not** open a public issue with exploit details.

Instead, open a private security advisory on GitHub at:
`https://github.com/BigBellLab/marrow/security/advisories/new`

Include reproduction steps, OS/architecture, and `marrow --version`. We will acknowledge reports promptly and coordinate a fix before public disclosure.
