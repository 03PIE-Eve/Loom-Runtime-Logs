# Run Logs

Run Logs records and serves workbench archives. It builds the `platform.desktop.logs` service package and the read-only `plugin_runtime_log_query` command. The plugin version comes from `project()` in `CMakeLists.txt`. This build requires Workbench SDK 2.2.0, PluginRuntime SDK 1.0.0 and bundle contract 9.

## Build

Use an x64 Visual Studio 2022 developer shell with CMake 3.21 or newer, Ninja, Qt 5.15.2 for MSVC x64, and the matching Release Workbench SDK.

```powershell
$env:PLUGIN_RUNTIME_WORKBENCH_SDK = 'D:\SDK\PluginRuntime'
$env:PLUGIN_RUNTIME_QT5152_ROOT = 'E:\Qt\5.15.2\msvc2019_64'
cmake --preset msvc-release
cmake --build --preset msvc-release
ctest --preset msvc-release
```

The package is generated at `build/msvc-release/bin/system/packages/plugin_runtime_desktop_logs.pluginpkg`. Use this archive for platform assembly. The standalone query tool is `build/msvc-release/bin/plugin_runtime_log_query.exe`. Install the logs package and query tool into a local prefix with `cmake --install build/msvc-release --prefix <staging-directory>`.

## Archive storage and retention

Each run writes to `.workbench/logs` beneath its workspace. If the workspace archive cannot be opened, Run Logs tries `logs/<SHA-256 of the absolute workspace path>` under the workbench's local application data directory. On Windows, the standard workbench directory is `%LOCALAPPDATA%\PluginWorkbench-79f2e725`. Diagnostics report the fallback path or a persistence problem if both locations fail. The writer retries when the archive becomes available and reports discarded or unconfirmed records from its bounded queue.

JSON Lines event segments rotate at 8 MiB by default. Retention removes eligible segments from closed runs after 14 days or to bring the archive root closer to its 256 MiB soft limit. Active runs keep their segments. The recent in-memory snapshot has separate limits.

## Command-line query

Run `plugin_runtime_log_query.exe` with a matching PluginRuntime SDK and Qt runtime on `PATH`. Point it at an existing workspace. It reads the workspace archive without opening a writer. To include fallback archives, pass the current distribution's absolute user-data directory with `--data-root`.

```powershell
$env:Path = "$(Join-Path $env:PLUGIN_RUNTIME_WORKBENCH_SDK 'bin');$(Join-Path $env:PLUGIN_RUNTIME_QT5152_ROOT 'bin');$env:Path"
$query = 'D:/Tools/PluginRuntime-Run-Logs/plugin_runtime_log_query.exe'
$workspace = 'D:/Workspaces/Example'
& $query --workspace $workspace

$runId = Read-Host 'Run ID from the first column'
& $query --workspace $workspace --run $runId --sources

$sourceId = Read-Host 'Source ID from the first column'
& $query --workspace $workspace --run $runId --source $sourceId --level warning

$eventId = Read-Host 'Event ID from the log or diagnostic'
& $query --workspace $workspace --run $runId --event $eventId
```

Without `--run`, the tool lists runs. With `--run`, it writes a text export to standard output unless you select `--sources` or `--event`. Export supports filters for source, module, instance, channel, severity, text and inclusive ISO 8601 time bounds. Use `--help` for the full argument list.

When the source catalog encounters a damaged segment, `--sources` still prints readable sources, writes the diagnostic to standard error and exits with a nonzero status. Scripts can check `$LASTEXITCODE` for completeness. An exact event lookup exits with `2` for a missing event, `3` for an expired event, or `4` for an unavailable event.

## GitHub Release

Build from the `msvc-release` preset. Use a tag matching the plugin version, such as `v2.2.0`, and attach `plugin_runtime_desktop_logs.pluginpkg` and `plugin-release.json` from `build/msvc-release/bin/system/packages/` before publishing an immutable Release. The manifest records the exact archive digest and the installed Workbench SDK version and bundle contract. Keep both filenames as generated.

If you cannot upload from the build machine, run **Stage release assets** on `main` with the `plugin-release-assets` artifact ID and the ID of a draft targeting the same commit. The shared [Loom upload workflow](https://github.com/03PIE-Eve/Loom/blob/sdk-v2.0.0/.github/workflows/stage-release.yml) checks both attachments without granting write access to package builds. It leaves publication to the release owner.

## License

First-party code uses the [MIT License](LICENSE). The packaged extension includes its license text.
