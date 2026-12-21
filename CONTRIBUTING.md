# Contributing

Start with the [technical guide](docs/RENDERER.md). Describe the scene that exposes the issue, then isolate one rendering or installer change. Attach the latest race status and a gameplay-only capture. Crop account details, chats and file paths. Never attach game binaries, personal saves, third-party vehicle assets or credentials.

For a performance change, add paired captures with the [measurement protocol](performance/README.md). Include regressions, the preset, the baseline and what changed. Do not replace existing release archives. Maintainers can publish a new version after verification.

Before opening a pull request, run the [build checks](docs/BUILD.md). An issue is the best starting point for new shader signatures. State the game edition and the draw behavior you observed.
