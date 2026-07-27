# Validation status

Validated in the artifact-generation environment:

- The standalone C++17 selector unit test compiles and passes.
- The overlay patcher inserts the selector include and hook at the expected VTM-24.0 anchors in a synthetic VTM-shaped tree.
- Python scripts pass byte-code compilation.
- Shell scripts pass `bash -n` syntax validation.
- The experiment manifest is valid JSON.

Not validated in this environment:

- A complete VTM-24.0 build, because the container cannot resolve the upstream GitLab host from its local shell.
- A real YUV encoding campaign.
- Windows PowerShell execution.

The included GitHub Actions workflow bootstraps the official pinned VTM-24.0 tag and performs the complete Linux build. The first action after extraction should be to run that workflow or build locally before starting experiments.
