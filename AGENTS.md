# ReStreet 1 PC

- Keep the original 60 FPS limit. Do not enable frame interpolation or uncap the game.
- Never commit or publish assets, ISO/XBE files, generated game C++, FIFAStreet.dll, compiler/work, saves, crash dumps or local test captures.
- Preserve upstream attribution and vendor license notices.
- Preserve the four title mappings in config/game.toml and the FS1 SetBackBufferScale adaptation in sdk/runtime/xdk/d3d8.cpp.
- src/common/keyboard.cpp is the validated layout; the SDK second keyboard/mouse layout is disabled.
- Use the bundled adapted sdk snapshot. Retest before upgrading it.
- Use build.bat and scripts/package-release.ps1; run scripts/verify-distribution.py before publishing.
- A build or open process is not proof of complete-game stability. State the actual validation scope.
